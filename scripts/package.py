#!/usr/bin/env python3
"""Package a fresh CMake install, never a previously used portable directory."""

import argparse
import os
from pathlib import Path, PureWindowsPath
import plistlib
import shutil
import subprocess
import tarfile
import tempfile

from version import build_version, debian_version, read_version, sync

ROOT = Path(__file__).resolve().parents[1]
TARGETS = ("linux-x86_64", "windows-x86_64", "macos-arm64", "macos-x86_64")
PORTABLE_MARKER = "madedit-nova.portable"


def linux(payload, output, version):
    upstream, revision = debian_version((ROOT / "debian/changelog").read_text(encoding="utf-8"))
    if version != upstream:
        revision = "1"
    with tarfile.open(f"{output}-portable.tar.gz", "w:gz") as archive:
        archive.add(payload, arcname="MadEditNova")
        archive.addfile(tarfile.TarInfo(f"MadEditNova/{PORTABLE_MARKER}"))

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
Version: {version}-{revision}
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
    # Remove only shipped files. Leave any legacy settings and custom syntax intact.
    uninstall = payload.parent / "uninstall.nsh"
    with uninstall.open("w", encoding="utf-8") as script:
        for path in sorted(payload.rglob("*"), reverse=True):
            command = "RMDir" if path.is_dir() else "Delete"
            name = str(PureWindowsPath(path.relative_to(payload))).replace("$", "$$")
            print(f'{command} "$INSTDIR\\{name}"', file=script)
    subprocess.run(["makensis", "-V2", f"-DVERSION={version}", f"-DSOURCE={payload}",
                    f"-DUNINSTALL={uninstall}", f"-DOUTPUT={output}-setup.exe",
                    ROOT / "scripts/madedit-nova.nsi"], check=True)
    (payload / PORTABLE_MARKER).touch(exist_ok=False)
    shutil.make_archive(f"{output}-portable", "zip", payload.parent, payload.name)


def macos(payload, output, version):
    app = payload / "MadEdit Nova.app"
    # Each bundle needs its own ad hoc signature covering its resources.
    sign = ["codesign", "--force", "--sign", "-", app]
    subprocess.run(sign, check=True)
    subprocess.run(["pkgbuild", "--component", app, "--install-location", "/Applications",
                    "--identifier", "example.madedit.MadEditNova", "--version", version,
                    f"{output}.pkg"], check=True)
    (app / "Contents/Resources" / PORTABLE_MARKER).touch(exist_ok=False)
    subprocess.run(sign, check=True)
    subprocess.run(["ditto", "-c", "-k", "--keepParent", app, f"{output}-portable.zip"],
                   check=True)


def verify_payload(payload, platform, version):
    # A successful configure can update CMakeCache.txt before a failed link.
    if platform == "macos":
        plist = payload / "MadEdit Nova.app/Contents/Info.plist"
        info = plistlib.loads(plist.read_bytes())
        matches = all(info.get(key) == version for key in
                      ("CFBundleVersion", "CFBundleShortVersionString"))
    else:
        name, encoding = (("MadEditNova.exe", "utf-16-le") if platform == "windows"
                          else ("madedit-nova", "utf-32-le"))
        matches = f"MadEdit Nova v{version}\0".encode(encoding) in (payload / name).read_bytes()
    if not matches:
        raise ValueError(f"Installed application does not match {version}. Rebuild before packaging.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("target", choices=TARGETS)
    args = parser.parse_args()
    build = ROOT / "build" / ("linux-debian10-x86_64" if args.target == "linux-x86_64"
                              else args.target)
    try:
        version = build_version()
        sync(read_version(), check=True)
        cache = (build / "CMakeCache.txt").read_text().splitlines()
    except (ValueError, OSError) as error:
        parser.error(str(error))
    testing = os.environ.get("MADEDIT_TEST_BUILD") == "1"
    if ("CMAKE_PROJECT_NAME:STATIC=MadEditNova" not in cache or
            f"CMAKE_PROJECT_VERSION:STATIC={version}" not in cache or
            f"MADEDIT_TEST_BUILD:INTERNAL={int(testing)}" not in cache):
        parser.error(f"Expected a matching MadEdit Nova {version} build. Run scripts/build.sh again.")
    folder = "test-release" if testing else "release"
    output = ROOT / "dist" / folder / f"MadEditNova-{version}-{args.target}"
    output.parent.mkdir(parents=True, exist_ok=True)
    platform = args.target.split("-")[0]
    with tempfile.TemporaryDirectory(dir=build) as temp:
        payload = Path(temp) / "MadEditNova"
        install = ["cmake", "--install", build, "--prefix", payload]
        if platform != "macos":
            install.append("--strip")
        subprocess.run(install, check=True, stdout=subprocess.DEVNULL)
        try:
            verify_payload(payload, platform, version)
        except (ValueError, OSError, plistlib.InvalidFileException) as error:
            parser.error(str(error))
        package = {"linux": linux, "windows": windows, "macos": macos}[platform]
        package(payload, output, version)


if __name__ == "__main__":
    main()
