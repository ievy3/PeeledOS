"""Exercise the real launcher's SGSR overrides while preserving source options."""
from pathlib import Path
import os
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[3]

class SGSRSettings(unittest.TestCase):
    def launch(self, settings):
        with tempfile.TemporaryDirectory(prefix="peel-sgsr-settings-") as tmp:
            root = Path(tmp)
            runtime = root / "runtime"
            runtime.mkdir()
            (runtime / "peel").write_text("#!/bin/sh\nexit 0\n")
            (runtime / "peel").chmod(0o755)
            (runtime / "azahar_libretro.so").touch()
            options = ('citra_resolution_factor = "1"\n'
                       'citra_screen_upscaling = "sgsr1_edge"\n'
                       'citra_language_value = "Korean"\n')
            (runtime / "core-options.cfg").write_text(options)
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
                script = script.replace(old, new)
            script += '\ncat "$PEEL_OPTS"\n'
            script += 'printf "MESA=%s\\nGBM=%s\\n" "$LD_LIBRARY_PATH" "$GBM_BACKENDS_PATH"\n'
            result = subprocess.check_output(["sh", "-c", script, "run-peel", str(game)], text=True,
                                             env=dict(os.environ, LD_LIBRARY_PATH="/existing-test-lib"))
            self.assertEqual((runtime / "core-options.cfg").read_text(), options)
            self.assertFalse(list(root.glob("options.*")))
            return result

    def test_known_modes_replace_existing_value_once(self):
        for mode in ("off", "sgsr1", "sgsr1_edge"):
            with self.subTest(mode=mode):
                text = self.launch(f"peel_upscaling = {mode}\n")
                self.assertEqual(text.count("citra_screen_upscaling ="), 1)
                self.assertIn(f'citra_screen_upscaling = "{mode}"', text)
                self.assertIn('citra_resolution_factor = "1"', text)

    def test_default_invalid_missing_leave_existing_filter(self):
        for value in ("", "peel_upscaling = default", "peel_upscaling = broken"):
            with self.subTest(value=value):
                self.assertIn('citra_screen_upscaling = "sgsr1_edge"', self.launch(value))

    def test_combined_overrides_and_quoted_last_value(self):
        text = self.launch('peel_upscaling = off\npeel_upscaling = "sgsr1"\n'
                           'peel_resolution = 1.5\npeel_language = English\n')
        self.assertIn('citra_screen_upscaling = "sgsr1"', text)
        self.assertIn('citra_resolution_factor = "1.5"', text)
        self.assertIn('citra_language_value = "English"', text)

    def test_resolution_steps(self):
        for step in ("0.75", "1", "1.25", "1.5", "1.75", "2"):
            with self.subTest(step=step):
                text = self.launch(f"peel_resolution = {step}\n")
                self.assertEqual(text.count("citra_resolution_factor ="), 1)
                self.assertIn(f'citra_resolution_factor = "{step}"', text)
        # Above 2x and unknown values leave the existing option alone
        for value in ("2.25", "3", "0.5", "broken"):
            with self.subTest(value=value):
                self.assertIn('citra_resolution_factor = "1"',
                              self.launch(f"peel_resolution = {value}\n"))

    def test_sgsr_preserves_bundled_mesa_and_existing_library_path(self):
        text = self.launch('peel_upscaling = sgsr1\n')
        self.assertRegex(text, r'(?m)^MESA=.*/runtime/mesa:/existing-test-lib$')
        self.assertRegex(text, r'(?m)^GBM=.*/runtime/mesa/gbm$')

if __name__ == "__main__":
    unittest.main()
