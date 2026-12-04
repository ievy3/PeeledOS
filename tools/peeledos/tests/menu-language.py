"""Check the real launcher's UI/game language separation without device writes."""

from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[3]


class MenuLanguage(unittest.TestCase):
    def run_launcher(self, settings):
        with tempfile.TemporaryDirectory(prefix="peel-language-") as tmp:
            root = Path(tmp)
            runtime = root / "runtime"
            runtime.mkdir()
            (runtime / "peel").write_text("#!/bin/sh\nexit 0\n")
            (runtime / "peel").chmod(0o755)
            (runtime / "azahar_libretro.so").touch()
            options = 'citra_language_value = "Korean"\ncitra_resolution_factor = "1"\n'
            (runtime / "core-options.cfg").write_text(options)
            if settings is not None:
                (root / "settings.conf").write_text(settings)
            (root / "game.3dsx").touch()
            script = (ROOT / "system/rootfs/usr/libexec/banana/run-peel").read_text().split("HOME=$state", 1)[0]
            script = script.replace("runtime=/usr/lib/peel", f"runtime={runtime}")
            script = script.replace("state=/data/peel", f"state={root}/state")
            script = script.replace("legacy=/data/3ds-dev", f"legacy={root}/legacy")
            script = script.replace("settings=${BANANA_DATA:-/data/banana}/settings.conf", f"settings={root}/settings.conf")
            script = script.replace("/run/peel-options.XXXXXX", f"{root}/options.XXXXXX")
            script += 'printf "%s\\n" "$PEEL_MENU_LANGUAGE"\ncat "$PEEL_OPTS"\n'
            result = subprocess.check_output(["sh", "-c", script, "run-peel", str(root / "game.3dsx")], text=True)
            self.assertEqual((runtime / "core-options.cfg").read_text(), options)
            self.assertEqual(list(root.glob("options.*")), [])
            return result

    def test_english_ui_does_not_change_korean_game(self):
        result = self.run_launcher('language = en\npeel_language = Korean\n')
        self.assertTrue(result.startswith("en\n"))
        self.assertIn('citra_language_value = "Korean"', result)

    def test_korean_ui_can_launch_english_game(self):
        result = self.run_launcher('language = "ko"\npeel_language = English\n')
        self.assertTrue(result.startswith("ko\n"))
        self.assertIn('citra_language_value = "English"', result)

    def test_last_language_setting_wins(self):
        self.assertTrue(self.run_launcher("language = ko\nlanguage = 'en'\n").startswith("en\n"))

    def test_missing_empty_and_unsupported_ui_language_fall_back_to_english(self):
        for value in (None, "", "language =\n", "language = fr\n"):
            with self.subTest(settings=value):
                self.assertTrue(self.run_launcher(value).startswith("en\n"))


if __name__ == "__main__":
    unittest.main()
