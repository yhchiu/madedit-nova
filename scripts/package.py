#!/usr/bin/env python3
"""Package a fresh CMake install, never a previously used portable directory."""

import argparse
from pathlib import Path, PureWindowsPath
import re
import shutil
import subprocess
import tarfile
import tempfile

ROOT = Path(__file__).resolve().parents[1]
TARGETS = ("linux-x86_64", "windows-x86_64", "macos-arm64", "macos-x86_64")


def linux(payload, output, version):
    with tarfile.open(f"{output}-portable.tar.gz", "w:gz") as archive:
        archive.add(payload, arcname="MadEditNova")

    deb = payload.parent / "deb"
    for folder in ("DEBIAN", "usr/bin", "usr/lib", "usr/share/applications", "usr/share/pixmaps"):
        (deb / folder).mkdir(parents=True)
    icons = deb / "usr/share/icons/hicolor/256x256/apps"
    icons.mkdir(parents=True)
    shutil.copyfile(ROOT / "images/256x256/madedit-nova.png", icons / "madedit-nova.png")
    payload.rename(deb / "usr/lib/madedit-nova")
    (deb / "usr/bin/madedit-nova").symlink_to("../lib/madedit-nova/madedit-nova")
    shutil.copyfile(ROOT / "madedit-nova.desktop", deb / "usr/share/applications/madedit-nova.desktop")
    shutil.copyfile(ROOT / "madedit-nova.xpm", deb / "usr/share/pixmaps/madedit-nova.xpm")
    (deb / "DEBIAN/control").write_text(f"""Package: madedit-nova
Version: {version}
Architecture: amd64
Section: editors
Priority: optional
Maintainer: MadEdit Nova maintainers <packages@madedit-nova.example>
Depends: libc6 (>= 2.28), libgtk-3-0 (>= 3.24), libsm6, libx11-6, libxkbcommon0,
 libglib2.0-0, libpango-1.0-0, libpangocairo-1.0-0, libpangoft2-1.0-0,
 libatk1.0-0, libcairo2, libgdk-pixbuf-2.0-0 | libgdk-pixbuf2.0-0,
 libpng16-16, libfontconfig1, zlib1g
Description: Text and hex editor with syntax highlighting
""")
    # Buster's dpkg cannot decompress packages using the newer zstd default.
    subprocess.run(["dpkg-deb", "-Zxz", "--root-owner-group", "--build", deb,
                    f"{output}.deb"], check=True)


def windows(payload, output, version):
    shutil.make_archive(f"{output}-portable", "zip", payload.parent, payload.name)
    # Remove only shipped files. Settings and custom syntax files live beside the EXE.
    uninstall = payload.parent / "uninstall.nsh"
    with uninstall.open("w", encoding="utf-8") as script:
        for path in sorted(payload.rglob("*"), reverse=True):
            command = "RMDir" if path.is_dir() else "Delete"
            name = str(PureWindowsPath(path.relative_to(payload))).replace("$", "$$")
            print(f'{command} "$INSTDIR\\{name}"', file=script)
    subprocess.run(["makensis", "-V2", f"-DVERSION={version}", f"-DSOURCE={payload}",
                    f"-DUNINSTALL={uninstall}", f"-DOUTPUT={output}-setup.exe",
                    ROOT / "scripts/madedit-nova.nsi"], check=True)


def macos(payload, output, version):
    app = payload / "MadEdit Nova.app"
    # Seal resources added by cmake --install. This is an ad hoc signature.
    subprocess.run(["codesign", "--force", "--sign", "-", app], check=True)
    subprocess.run(["ditto", "-c", "-k", "--keepParent", app, f"{output}-portable.zip"],
                   check=True)
    subprocess.run(["pkgbuild", "--component", app, "--install-location", "/Applications",
                    "--identifier", "example.madedit.MadEditNova", "--version", version,
                    f"{output}.pkg"], check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("target", choices=TARGETS)
    args = parser.parse_args()
    build = ROOT / "build" / ("linux-debian10-x86_64" if args.target == "linux-x86_64"
                              else args.target)
    cache = (build / "CMakeCache.txt").read_text()
    match = re.search(r"^CMAKE_PROJECT_VERSION:STATIC=([0-9]+\.[0-9]+\.[0-9]+)$", cache, re.M)
    if not match or "CMAKE_PROJECT_NAME:STATIC=MadEditNova" not in cache.splitlines():
        parser.error("Expected a three-part version in the MadEdit Nova CMake build")
    version = match.group(1)
    output = ROOT / "dist/release" / f"MadEditNova-{version}-{args.target}"
    output.parent.mkdir(parents=True, exist_ok=True)
    platform = args.target.split("-")[0]
    with tempfile.TemporaryDirectory(dir=build) as temp:
        payload = Path(temp) / "MadEditNova"
        install = ["cmake", "--install", build, "--prefix", payload]
        if platform != "macos":
            install.append("--strip")
        subprocess.run(install, check=True, stdout=subprocess.DEVNULL)
        package = {"linux": linux, "windows": windows, "macos": macos}[platform]
        package(payload, output, version)


if __name__ == "__main__":
    main()
