#!/usr/bin/env python3
"""Extract the pinned Debian 10 amd64 toolchain and GTK sysroot without installing packages."""

from concurrent.futures import ThreadPoolExecutor
import hashlib
import lzma
import os
from pathlib import Path
import subprocess
import sys
import tempfile


ARCHIVE = "https://archive.debian.org/debian/"
# SHA-256 from the signed Debian 10.13 buster Release file.
INDEX = "dists/buster/main/binary-amd64/Packages.xz"
DIGEST = "62e908201deef3b8e0a7da2e770925b31c8a54a8d22fad7cc058034978859a35"
MANIFEST = Path(__file__).resolve().parents[1] / "cmake/debian10-packages.txt"


def fetch(cache, name, digest):
    path = cache / Path(name).name
    if not path.exists():
        partial = path.with_suffix(path.suffix + ".part")
        subprocess.run(["curl", "-fsSL", "--retry", "2", "--max-time", "180",
                        "-o", partial, ARCHIVE + name],
                       check=True)
    else:
        partial = path
    if hashlib.sha256(partial.read_bytes()).hexdigest() != digest:
        raise ValueError(f"SHA-256 mismatch for {partial}")
    if partial != path:
        partial.replace(path)
    return path


def packages(index):
    missing = set(MANIFEST.read_text().split())
    with lzma.open(index, "rt") as records:
        for line in records:
            if line.startswith("Package: "):
                package = line.split()[1]
            elif line.startswith("Filename: "):
                filename = line.split()[1]
            elif line.startswith("SHA256: ") and package in missing:
                # The pinned index lists one Filename before each SHA256.
                missing.remove(package)
                yield filename, line.split()[1]
    if missing:
        raise ValueError(f"Missing Debian packages: {sorted(missing)}")


def prepare(deps):
    revision = hashlib.sha256(MANIFEST.read_bytes() + DIGEST.encode()).hexdigest()[:12]
    root = deps / ("debian10-" + revision)
    if root.is_dir():
        return root
    cache = deps / "debian10-cache"
    cache.mkdir(parents=True, exist_ok=True)
    index = fetch(cache, INDEX, DIGEST)
    with tempfile.TemporaryDirectory(dir=deps) as work:
        stage = Path(work) / "sysroot"
        with ThreadPoolExecutor(max_workers=4) as pool:
            for deb in pool.map(lambda item: fetch(cache, *item), packages(index)):
                subprocess.run(["dpkg-deb", "-x", deb, stage], check=True)
        # Absolute development symlinks would otherwise resolve against the build host.
        for link in stage.rglob("*"):
            if link.is_symlink():
                target = os.readlink(link)
                if target.startswith("/"):
                    link.unlink()
                    link.symlink_to(os.path.relpath(stage / target[1:], link.parent))
        # Only the compiler's own dependencies belong on its host search path.
        tools = stage / "compiler-libs"
        tools.mkdir()
        for name in ("libisl.so.19", "libmpfr.so.6", "libmpc.so.3", "libgmp.so.10"):
            (tools / name).symlink_to("../usr/lib/x86_64-linux-gnu/" + name)
        stage.rename(root)
    return root


if __name__ == "__main__":
    print(prepare(Path(sys.argv[1]).resolve()))
