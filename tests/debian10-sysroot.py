#!/usr/bin/env python3
"""Exercise sysroot provisioning offline with a tiny local package."""
import hashlib
import lzma
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
import debian10


class SysrootTest(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.deps = Path(temp.name)
        self.cache = self.deps / "debian10-cache"
        self.cache.mkdir()
        self.package = self.cache / "sample.deb"
        source = self.deps / "sample"
        (source / "DEBIAN").mkdir(parents=True)
        (source / "DEBIAN/control").write_text(
            "Package: sample\nVersion: 1\nArchitecture: amd64\n"
            "Maintainer: Test <test@madedit-nova.example>\nDescription: Test package\n")
        (source / "lib").mkdir()
        (source / "lib/libtest.so.1").write_text("sample")
        (source / "lib/libtest.so").symlink_to("/lib/libtest.so.1")
        subprocess.run(["dpkg-deb", "--build", source, self.package], check=True,
                       stdout=subprocess.DEVNULL)
        digest = hashlib.sha256(self.package.read_bytes()).hexdigest()
        self.index = self.cache / "Packages.xz"
        self.index.write_bytes(lzma.compress(
            f"Package: sample\nFilename: pool/sample.deb\nSHA256: {digest}\n".encode()))
        self.manifest = self.deps / "packages"
        self.manifest.write_text("sample\n")
        settings = patch.multiple(debian10, MANIFEST=self.manifest,
                                  DIGEST=hashlib.sha256(self.index.read_bytes()).hexdigest())
        settings.start()
        self.addCleanup(settings.stop)

    def test_local_install_and_reuse(self):
        root = debian10.prepare(self.deps)
        self.assertEqual((root / "lib/libtest.so").resolve(), root / "lib/libtest.so.1")
        self.package.unlink()
        self.assertEqual(debian10.prepare(self.deps), root)

    def test_reject_corrupt_downloads_and_unknown_packages(self):
        self.manifest.write_text("absent")
        with self.assertRaisesRegex(ValueError, "absent"):
            debian10.prepare(self.deps)
        self.manifest.write_text("sample")
        for path in (self.package, self.index):
            path.write_bytes(b"truncated")
            with self.assertRaisesRegex(ValueError, "SHA-256 mismatch"):
                debian10.prepare(self.deps)
            self.assertEqual(list(self.deps.glob("debian10-*")), [self.cache])


if __name__ == "__main__":
    unittest.main()
