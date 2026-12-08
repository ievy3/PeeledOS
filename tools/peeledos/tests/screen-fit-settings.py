"""Exercise the real launcher's screen-fit setting without device writes."""
from pathlib import Path
import os
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[3]


class ScreenFitSettings(unittest.TestCase):
    def launch(self, settings, env=None):
        with tempfile.TemporaryDirectory(prefix="peel-fit-settings-") as tmp:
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
            script += '\nsh -c \'printf "FIT=%s\\n" "$PEEL_SCREEN_FIT"\'\ncat "$PEEL_OPTS"\n'
            script += 'printf "MESA=%s\\nGBM=%s\\nOPTS=%s\\n" "$LD_LIBRARY_PATH" "$GBM_BACKENDS_PATH" "$PEEL_OPTS"\n'
            run_env = {k: v for k, v in os.environ.items() if k != "PEEL_SCREEN_FIT"}
            run_env["LD_LIBRARY_PATH"] = "/existing-test-lib"
            run_env.update(env or {})
            result = subprocess.check_output(["sh", "-c", script, "run-peel", str(game)], text=True, env=run_env)
            self.assertEqual((runtime / "core-options.cfg").read_text(), options)
            self.assertFalse(list(root.glob("options.*")))
            return result

    def fit(self, settings, env=None):
        lines = [l for l in self.launch(settings, env).splitlines() if l.startswith("FIT=")]
        self.assertEqual(len(lines), 1)
        return lines[0].split("=", 1)[1]

    def test_default_keeps_aspect(self):
        for settings in (None, "", "language = ko\n", "peel_framegen = on\n"):
            self.assertEqual(self.fit(settings), "aspect")

    def test_menu_choice(self):
        for value, expected in (("stretch", "stretch"), ('"stretch"', "stretch"), ("aspect", "aspect"),
                                ("crop", "crop"), ('"half"', "half")):
            self.assertEqual(self.fit(f"peel_screen_fit = {value}\n"), expected)

    def test_invalid_values_keep_aspect(self):
        for value in ("1", "on", "STRETCH", "Crop", "halfway", "broken"):
            self.assertEqual(self.fit(f"peel_screen_fit = {value}\n"), "aspect")

    def test_caller_environment_and_menu_override(self):
        self.assertEqual(self.fit("", {"PEEL_SCREEN_FIT": "stretch"}), "stretch")
        self.assertEqual(self.fit("peel_screen_fit = aspect\n", {"PEEL_SCREEN_FIT": "stretch"}), "aspect")
        self.assertEqual(self.fit("", {"PEEL_SCREEN_FIT": "yes"}), "aspect")
        for value in ("crop", "half"):
            self.assertEqual(self.fit("", {"PEEL_SCREEN_FIT": value}), value)
        self.assertEqual(self.fit("peel_screen_fit = half\n", {"PEEL_SCREEN_FIT": "crop"}), "half")

    def test_menu_values_and_korean_labels_agree(self):
        menu = (ROOT / "ui/src/settings.cpp").read_text(encoding="utf-8")
        self.assertIn('"peel_screen_fit", { "Keep aspect", "Stretch to fill", "Crop sides", "Half-way" }, '
                      '{ "aspect", "stretch", "crop", "half" });', menu)
        defaults = (ROOT / "ui/src/settings_defaults.cpp").read_text(encoding="utf-8")
        self.assertIn('PEEL_FIT[] = { "aspect", "stretch", "crop", "half", nullptr };', defaults)
        self.assertIn('{ "peel_screen_fit", "aspect", ENUM, PEEL_FIT,', defaults)
        rows = (ROOT / "ui/assets/lang/ko.tsv").read_text(encoding="utf-8").splitlines()
        korean = {c[2]: c[3] for c in (r.split("\t") for r in rows) if len(c) == 4 and c[0] == "settings" and not c[1]}
        for english, label in (("Keep aspect", "비율 유지"), ("Stretch to fill", "화면 늘리기"),
                               ("Crop sides", "잘라내기"), ("Half-way", "절충"), ("Screen fit", "화면 맞춤")):
            self.assertEqual(korean.get(english), label)


if __name__ == "__main__":
    unittest.main()
