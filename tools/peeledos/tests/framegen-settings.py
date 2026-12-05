"""Exercise the real launcher's Zest frame-generation setting without device writes."""
from pathlib import Path
import os
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[3]


class FramegenSettings(unittest.TestCase):
    def launch(self, settings, env=None):
        with tempfile.TemporaryDirectory(prefix="peel-fg-settings-") as tmp:
            root = Path(tmp)
            runtime = root / "runtime"
            runtime.mkdir()
            (runtime / "peel").write_text("#!/bin/sh\nexit 0\n")
            (runtime / "peel").chmod(0o755)
            (runtime / "azahar_libretro.so").touch()
            options = 'citra_resolution_factor = "1"\ncitra_language_value = "Korean"\n'
            (runtime / "core-options.cfg").write_text(options)
            if settings is not None:
                (root / "settings.conf").write_text(settings)
            game = root / "game.3dsx"
            game.touch()
            script = (ROOT / "system/rootfs/usr/libexec/banana/run-peel").read_text().split('mkdir -p "$state"', 1)[0]
            for old, new in [
                ("runtime=/usr/lib/peel", f"runtime={runtime}"),
                ("state=/data/peel", f"state={root}/state"),
                ("legacy=/data/3ds-dev", f"legacy={root}/legacy"),
                ("settings=${BANANA_DATA:-/data/banana}/settings.conf", f"settings={root}/settings.conf"),
                ("/run/peel-options.XXXXXX", f"{root}/options.XXXXXX"),
            ]:
                self.assertIn(old, script)
                script = script.replace(old, new)
            # Report what the frontend would inherit from its environment.
            script += '\nsh -c \'printf "FRAMEGEN=%s\\n" "$PEEL_TOP_FRAMEGEN"\'\ncat "$PEEL_OPTS"\n'
            script += 'printf "MESA=%s\\nGBM=%s\\nOPTS=%s\\n" "$LD_LIBRARY_PATH" "$GBM_BACKENDS_PATH" "$PEEL_OPTS"\n'
            run_env = {k: v for k, v in os.environ.items() if k != "PEEL_TOP_FRAMEGEN"}
            run_env["LD_LIBRARY_PATH"] = "/existing-test-lib"
            run_env.update(env or {})
            result = subprocess.check_output(["sh", "-c", script, "run-peel", str(game)], text=True, env=run_env)
            self.assertEqual((runtime / "core-options.cfg").read_text(), options)
            self.assertFalse(list(root.glob("options.*")))
            return result

    def framegen(self, text):
        lines = [line for line in text.splitlines() if line.startswith("FRAMEGEN=")]
        self.assertEqual(len(lines), 1, text)
        return lines[0].split("=", 1)[1]

    def test_default_is_off(self):
        for settings in (None, "", "language = ko\n", "peel_resolution = 2\n"):
            with self.subTest(settings=settings):
                self.assertEqual(self.framegen(self.launch(settings)), "0")

    def test_menu_choice_is_passed_to_peel(self):
        for value, expected in (("on", "1"), ('"on"', "1"), ("'on'", "1"), ("off", "0"), ("  on  ", "1")):
            with self.subTest(value=value):
                self.assertEqual(self.framegen(self.launch(f"peel_framegen = {value}\n")), expected)

    def test_last_value_wins(self):
        self.assertEqual(self.framegen(self.launch("peel_framegen = on\npeel_framegen = off\n")), "0")
        self.assertEqual(self.framegen(self.launch("peel_framegen = off\npeel_framegen = on\n")), "1")

    def test_invalid_values_stay_off(self):
        for value in ("1", "yes", "ON", "default", "broken"):
            with self.subTest(value=value):
                self.assertEqual(self.framegen(self.launch(f"peel_framegen = {value}\n")), "0")

    def test_caller_environment_is_default_and_menu_overrides_it(self):
        self.assertEqual(self.framegen(self.launch("", {"PEEL_TOP_FRAMEGEN": "1"})), "1")
        self.assertEqual(self.framegen(self.launch(None, {"PEEL_TOP_FRAMEGEN": "1"})), "1")
        self.assertEqual(self.framegen(self.launch("peel_framegen = off\n", {"PEEL_TOP_FRAMEGEN": "1"})), "0")
        self.assertEqual(self.framegen(self.launch("", {"PEEL_TOP_FRAMEGEN": "yes"})), "0")

    def test_framegen_leaves_core_options_and_mesa_alone(self):
        text = self.launch("peel_framegen = on\npeel_upscaling = sgsr1\npeel_resolution = 1\n")
        self.assertEqual(self.framegen(text), "1")
        self.assertIn('citra_screen_upscaling = "sgsr1"', text)
        self.assertNotIn("framegen", text.split("FRAMEGEN=", 1)[1].lower())
        self.assertRegex(text, r'(?m)^MESA=.*/runtime/mesa:/existing-test-lib$')
        self.assertRegex(text, r'(?m)^GBM=.*/runtime/mesa/gbm$')

    def test_framegen_alone_creates_no_options_copy(self):
        text = self.launch("peel_framegen = on\n")
        self.assertEqual(self.framegen(text), "1")
        self.assertIn('citra_language_value = "Korean"', text)
        self.assertRegex(text, r'(?m)^OPTS=.*/runtime/core-options\.cfg$')


if __name__ == "__main__":
    unittest.main()
