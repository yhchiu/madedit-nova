"""Exercise the maintainer commands on a source tree without Git metadata."""

from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SPECS = ("madedit-nova.spec", "madedit-nova-static.spec")
FILES = ("VERSION", "configure", "debian/changelog", "scripts/version.py", *SPECS)


class VersionTest(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        for name in FILES:
            destination = self.root / name
            destination.parent.mkdir(exist_ok=True)
            shutil.copy(ROOT / name, destination)
        (self.root / "src").mkdir()
        (self.root / "src/MadEditApp.cpp").touch()
        self.original = self.read("VERSION").strip()

    def read(self, name):
        return (self.root / name).read_text(encoding="utf-8")

    def version(self, *args, fail=False):
        result = subprocess.run([sys.executable, self.root / "scripts/version.py", *args],
                                cwd=self.root.parent, text=True, capture_output=True)
        if fail:
            self.assertNotEqual(result.returncode, 0)
            self.assertNotIn("Traceback", result.stderr)
            return result.stderr
        self.assertEqual(result.returncode, 0, result.stderr)
        return result.stdout.strip()

    def test_source_and_tag(self):
        self.assertEqual(self.version("get"), self.original)
        self.assertEqual(self.version("check", "--tag", "v" + self.original), self.original)
        for tag in (self.original, "v" + self.original + "-rc.1", "v01.0.0", ""):
            self.assertIn("Expected tag", self.version("check", "--tag", tag, fail=True))

    def test_set_keeps_revisions_and_history(self):
        spec = self.root / SPECS[0]
        spec.write_text(re.sub(r"%define release [0-9]+", "%define release 7", self.read(SPECS[0])))
        self.version("set", "3.2.1")
        history = self.read("debian/changelog")
        self.version("set", "4.20.3")
        self.assertEqual(self.version("check", "--tag", "v4.20.3"), "4.20.3")
        for name in SPECS:
            self.assertIn("%define version 4.20.3\n", self.read(name))
        self.assertIn("%define release 7\n", self.read(SPECS[0]))
        entry = self.read("debian/changelog")
        self.assertTrue(entry.startswith("madedit-nova (4.20.3-1) UNRELEASED"))
        self.assertTrue(entry.endswith(history))
        self.assertNotIn("madedit-nova 3.2.1", self.read("configure"))
        output = subprocess.check_output(["sh", self.root / "configure", "--version"], text=True)
        self.assertIn("madedit-nova configure 4.20.3", output)
        self.version("set", "4.20.3")
        self.assertEqual(self.read("debian/changelog"), entry)

    def test_bump(self):
        self.version("set", "1.2.9")
        for part, expected in (("patch", "1.2.10"), ("minor", "1.3.0"), ("major", "2.0.0")):
            self.assertEqual(self.version("bump", part), expected)
            self.assertEqual(self.version("check"), expected)

    def test_invalid_input_does_not_write(self):
        before = {name: self.read(name) for name in FILES}
        for value in ("v1.2.3", "1.2", "1.2.3.0", "1.2.3-rc.1", "01.2.3", "1.65536.3", "1.2.3\n"):
            self.version("set", value, fail=True)
        self.assertEqual({name: self.read(name) for name in FILES}, before)
        (self.root / "debian/changelog").write_text("broken\n")
        self.version("set", "4.5.6", fail=True)
        for name in ("VERSION", *SPECS, "configure"):
            self.assertEqual(self.read(name), before[name])

    def test_check_detects_drift_without_rewriting(self):
        for name in (*SPECS, "configure", "debian/changelog"):
            with self.subTest(name=name):
                original = self.read(name)
                changed = original.replace(self.original, "56.78.90", 1)
                (self.root / name).write_text(changed)
                self.assertIn(name, self.version("check", fail=True))
                self.assertEqual(self.read(name), changed)
                (self.root / name).write_text(original)


if __name__ == "__main__":
    unittest.main()
