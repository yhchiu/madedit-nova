"""Exercise the maintainer commands on a source tree without Git metadata."""

import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SPECS = ("madedit-nova.spec", "madedit-nova-static.spec")
FILES = ("VERSION", "configure", "debian/changelog", "scripts/version.py", "scripts/package.py", *SPECS)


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

    def version(self, *args, fail=False, **env):
        result = subprocess.run([sys.executable, self.root / "scripts/version.py", *args],
                                cwd=self.root.parent, text=True, capture_output=True,
                                env=dict(os.environ, **env))
        if fail:
            self.assertNotEqual(result.returncode, 0)
            self.assertNotIn("Traceback", result.stderr)
            return result.stderr
        self.assertEqual(result.returncode, 0, result.stderr)
        return result.stdout.strip()

    def test_build_override_requires_explicit_test_mode(self):
        self.assertEqual(self.version("get", "--build", MADEDIT_TEST_BUILD="0",
                                      MADEDIT_VERSION=self.original), self.original)
        test = dict(MADEDIT_TEST_BUILD="1", MADEDIT_VERSION="12.3.4")
        self.assertEqual(self.version("get", "--build", **test), "12.3.4")
        self.assertEqual(self.version("get", **test), self.original)
        self.version("set", "1.2.3")
        self.assertIn("conflicts", self.version("get", "--build", fail=True,
                                               MADEDIT_TEST_BUILD="0", MADEDIT_VERSION="1.2.4"))
        self.version("get", "--build", fail=True, MADEDIT_TEST_BUILD="1", MADEDIT_VERSION="1.2")

    def test_packaging_checks_cache_mode_and_installed_program(self):
        build = self.root / "build/linux-debian10-x86_64"
        build.mkdir(parents=True)
        cache = build / "CMakeCache.txt"
        self.version("set", "1.2.3")
        env = dict(os.environ, MADEDIT_TEST_BUILD="0", MADEDIT_VERSION="1.2.3")
        command = [sys.executable, self.root / "scripts/package.py", "linux-x86_64"]
        for version, testing, error in (("1.2.2", "0", "matching"), ("1.2.3", "1", "matching"),
                                        ("1.2.3", "0", "Installed application")):
            cache.write_text(f"CMAKE_PROJECT_NAME:STATIC=MadEditNova\n"
                             f"CMAKE_PROJECT_VERSION:STATIC={version}\n"
                             f"MADEDIT_TEST_BUILD:INTERNAL={testing}\n")
            (build / "cmake_install.cmake").write_text(
                'file(WRITE "${CMAKE_INSTALL_PREFIX}/madedit-nova" "old binary")\n')
            result = subprocess.run(command, env=env, capture_output=True, text=True)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn(error, result.stderr)
            self.assertFalse(list((self.root / "dist").rglob("MadEditNova-*")))

    @unittest.skipUnless(shutil.which("dpkg-deb") and shutil.which("rpmbuild"),
                         "requires dpkg-deb and rpmbuild")
    def test_isolated_test_packages(self):
        build = self.root / "build/linux-debian10-x86_64"
        build.mkdir(parents=True)
        (build / "CMakeCache.txt").write_text("CMAKE_PROJECT_NAME:STATIC=MadEditNova\n"
                                             "CMAKE_PROJECT_VERSION:STATIC=0.0.0\n"
                                             "MADEDIT_TEST_BUILD:INTERNAL=1\n")
        (build / "madedit-nova").write_bytes("MadEdit Nova v0.0.0\0".encode("utf-32-le"))
        (build / "cmake_install.cmake").write_text(
            'file(COPY "${CMAKE_CURRENT_LIST_DIR}/madedit-nova" DESTINATION "${CMAKE_INSTALL_PREFIX}")\n')
        for name in ("madedit-nova.desktop", "madedit-nova.xpm", "images/256x256/madedit-nova.png"):
            (self.root / name).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy(ROOT / name, self.root / name)
        self.version("set", "1.2.3")
        subprocess.run([sys.executable, self.root / "scripts/package.py", "linux-x86_64"],
                       env=dict(os.environ, MADEDIT_TEST_BUILD="1", MADEDIT_VERSION="0.0.0"),
                       stdout=subprocess.DEVNULL, check=True)
        self.assertFalse((self.root / "dist/release").exists())
        deb = self.root / "dist/test-release/MadEditNova-0.0.0-linux-x86_64.deb"
        actual = subprocess.check_output(["dpkg-deb", "-f", deb, "Version"], text=True)
        self.assertEqual(actual.strip(), "0.0.0-1")
        rpm = self.root / "dist/test-release/MadEditNova-0.0.0-linux-x86_64.rpm"
        tagged = subprocess.check_output(
            ["rpm", "-qp", "--qf", "%{NAME} %{VERSION}-%{RELEASE} %{ARCH}", rpm], text=True)
        self.assertEqual(tagged, "madedit-nova 0.0.0-1 x86_64")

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
