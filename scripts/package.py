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

from version import build_version, debian_version, read_version, rpm_release, sync

ROOT = Path(__file__).resolve().parents[1]
TARGETS = ("linux-x86_64", "windows-x86_64", "macos-arm64", "macos-x86_64")
PORTABLE_MARKER = "madedit-nova.portable"


def linux_tree(payload, tree):
    for folder in ("usr/bin", "usr/lib", "usr/share/applications", "usr/share/pixmaps"):
        (tree / folder).mkdir(parents=True)
    icons = tree / "usr/share/icons/hicolor/256x256/apps"
    icons.mkdir(parents=True)
    shutil.copytree(payload, tree / "usr/lib/madedit-nova")
    (tree / "usr/bin/madedit-nova").symlink_to("../lib/madedit-nova/madedit-nova")
    shutil.copyfile(ROOT / "madedit-nova.desktop", tree / "usr/share/applications/madedit-nova.desktop")
    shutil.copyfile(ROOT / "madedit-nova.xpm", tree / "usr/share/pixmaps/madedit-nova.xpm")
    shutil.copyfile(ROOT / "images/256x256/madedit-nova.png", icons / "madedit-nova.png")


def linux_rpm(tree, output, version, release):
    top = tree.parent / "rpmbuild"
    for folder in ("BUILD", "RPMS", "SOURCES", "SPECS", "SRPMS"):
        (top / folder).mkdir(parents=True)
    spec = top / "SPECS/madedit-nova.spec"
    spec.write_text(f"""Name: madedit-nova
Version: {version}
Release: {release}
Summary: Text and hex editor with syntax highlighting
License: GPL-2.0-only
URL: https://github.com/yhchiu/madedit-nova
BuildArch: x86_64
AutoReqProv: no
Requires: glibc >= 2.28
Requires: libgtk-3.so.0()(64bit)
Requires: libgdk-3.so.0()(64bit)
Requires: libSM.so.6()(64bit)
Requires: libX11.so.6()(64bit)
Requires: libxkbcommon.so.0()(64bit)
Requires: libglib-2.0.so.0()(64bit)
Requires: libpango-1.0.so.0()(64bit)
Requires: libpangocairo-1.0.so.0()(64bit)
Requires: libpangoft2-1.0.so.0()(64bit)
Requires: libatk-1.0.so.0()(64bit)
Requires: libcairo.so.2()(64bit)
Requires: libgdk_pixbuf-2.0.so.0()(64bit)
Requires: libpng16.so.16()(64bit)
Requires: libfontconfig.so.1()(64bit)
Requires: libz.so.1()(64bit)

%description
MadEdit Nova is a cross-platform text and hex editor built with wxWidgets.
It supports multiple encodings, column editing, project navigation and Git.

%install
mkdir -p %{{buildroot}}
cp -a {tree}/. %{{buildroot}}/

%files
%defattr(-,root,root,-)
/usr/bin/madedit-nova
/usr/lib/madedit-nova
/usr/share/applications/madedit-nova.desktop
/usr/share/pixmaps/madedit-nova.xpm
/usr/share/icons/hicolor/256x256/apps/madedit-nova.png
""", encoding="utf-8")
    subprocess.run(["rpmbuild", "-bb", "--define", f"_topdir {top}",
                    "--define", "_build_id_links none",
                    "--define", "debug_package %{nil}",
                    # Keep the already stripped CMake install identical to the DEB.
                    "--define", "__os_install_post %{nil}",
                    # Older RPM tools unpack xz more widely than the zstd default.
                    "--define", "_binary_payload w9.xzdio",
                    str(spec)], check=True)
    built = next((top / "RPMS").rglob("madedit-nova-*.rpm"))
    built.replace(f"{output}.rpm")


def linux(payload, output, version):
    upstream, revision = debian_version((ROOT / "debian/changelog").read_text(encoding="utf-8"))
    release = rpm_release((ROOT / "madedit-nova-static.spec").read_text(encoding="utf-8"))
    if version != upstream:
        revision = "1"
        release = "1"
    with tarfile.open(f"{output}-portable.tar.gz", "w:gz") as archive:
        archive.add(payload, arcname="MadEditNova")
        archive.addfile(tarfile.TarInfo(f"MadEditNova/{PORTABLE_MARKER}"))

    tree = payload.parent / "linux-root"
    linux_tree(payload, tree)

    deb = payload.parent / "deb"
    shutil.copytree(tree, deb, symlinks=True)
    (deb / "DEBIAN").mkdir()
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
    linux_rpm(tree, output, version, release)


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
