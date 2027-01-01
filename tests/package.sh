#!/usr/bin/env bash
# Check both published formats. Use a disposable desktop for the real Windows installer.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
target=${1:?target required}
version=${2:?expected version required}
if [[ $target == windows-x86_64 && ${3:-} != --in-xvfb ]]; then
    exec xvfb-run -a timeout 90 "$0" "$@" --in-xvfb
fi
folder=release
if [[ ${MADEDIT_TEST_BUILD:-0} == 1 ]]; then folder=test-release; fi
base="$root/dist/$folder/MadEditNova-$version-$target"
work=$(mktemp -d "$root/build/package-test.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
cd "$work"
marker=madedit-nova.portable

case "$target" in
    linux-x86_64)
        tar -xzf "$base-portable.tar.gz"
        deb_version=$(dpkg-parsechangelog -l"$root/debian/changelog" -S Version)
        if [[ $version != "$(cat "$root/VERSION")" ]]; then deb_version="$version-1"; fi
        [[ $(dpkg-deb -f "$base.deb" Version) == "$deb_version" ]]
        [[ $(dpkg-deb -f "$base.deb" Architecture) == amd64 ]]
        [[ $(dpkg-deb -f "$base.deb" Package) == madedit-nova ]]
        dpkg-deb -x "$base.deb" deb
        rpm_release=$(awk '/^%define release / { print $3 }' "$root/madedit-nova-static.spec")
        if [[ $version != "$(cat "$root/VERSION")" ]]; then rpm_release=1; fi
        [[ $(rpm -qp --qf '%{NAME}' "$base.rpm") == madedit-nova ]]
        [[ $(rpm -qp --qf '%{VERSION}-%{RELEASE}' "$base.rpm") == "$version-$rpm_release" ]]
        [[ $(rpm -qp --qf '%{ARCH}' "$base.rpm") == x86_64 ]]
        rpm -qp --requires "$base.rpm" | grep -Fxq 'glibc >= 2.28'
        rpm -qp --requires "$base.rpm" | grep -Fxq 'libgtk-3.so.0()(64bit)'
        mkdir rpm
        (cd rpm && rpm2cpio "$base.rpm" | cpio -idm --quiet)
        [[ deb/usr/bin/madedit-nova -ef deb/usr/lib/madedit-nova/madedit-nova ]]
        [[ rpm/usr/bin/madedit-nova -ef rpm/usr/lib/madedit-nova/madedit-nova ]]
        [[ -x deb/usr/bin/madedit-nova && -x rpm/usr/bin/madedit-nova && -x MadEditNova/madedit-nova ]]
        grep -Fxq 'Name=MadEdit Nova' "$root/madedit-nova.desktop"
        grep -Fxq 'Exec=madedit-nova %f' "$root/madedit-nova.desktop"
        grep -Fxq 'Icon=madedit-nova' "$root/madedit-nova.desktop"
        cmp "$root/madedit-nova.desktop" deb/usr/share/applications/madedit-nova.desktop
        cmp "$root/madedit-nova.xpm" deb/usr/share/pixmaps/madedit-nova.xpm
        cmp "$root/images/256x256/madedit-nova.png" deb/usr/share/icons/hicolor/256x256/apps/madedit-nova.png
        [[ ! -e deb/usr/lib/madedit-nova/$marker && ! -e rpm/usr/lib/madedit-nova/$marker ]]
        diff -r -x "$marker" MadEditNova deb/usr/lib/madedit-nova
        diff -r deb rpm
        strings -eL MadEditNova/madedit-nova | grep -Fx "MadEdit Nova v$version"
        resources=MadEditNova
        ;;
    windows-x86_64)
        cmake -E tar xf "$base-portable.zip"
        strings -el MadEditNova/MadEditNova.exe | grep -Fx "MadEdit Nova v$version"
        strings -el MadEditNova/MadEditNova.exe | grep -Fx "MadEditNova.exe"
        strings -el MadEditNova/MadEditNova.exe | grep -Fx "$version.0"
        export HOME="$work" WINEPREFIX="$work/prefix" WINEDEBUG=-all
        export WINEDLLOVERRIDES='mscoree,mshtml='
        wine=$(command -v wine64 || command -v wine || echo /usr/lib/wine/wine64)
        server=$(command -v wineserver || echo /usr/lib/wine/wineserver)
        "$wine" wineboot.exe -i
        locations=("$WINEPREFIX"/drive_c/users/*/AppData/Local)
        programs="${locations[0]}/Programs"
        installed="$programs/MadEdit Nova"
        profile="${locations[0]}/madedit-nova"
        legacy="$programs/MadEdit/MadEdit.cfg"
        mkdir -p "$programs/MadEdit"
        echo original > "$legacy"
        "$wine" "$base-setup.exe" /S
        [[ ! -e "$installed/$marker" && ! -e "$profile" && ! -e "$installed/MadEdit.cfg" ]]
        diff -r -x Uninstall.exe -x "$marker" MadEditNova "$installed"
        # The largest icon in each executable is the same PNG shipped on Linux.
        python3 - "$root/images/256x256/madedit-nova.png" "$installed/MadEditNova.exe" \
            "$base-setup.exe" "$installed/Uninstall.exe" <<'PYTHON'
from pathlib import Path
import sys

icon = Path(sys.argv[1]).read_bytes()
for exe in sys.argv[2:]:
    if icon not in Path(exe).read_bytes():
        sys.exit(f"Missing MadEdit Nova icon in {exe}")
PYTHON
        key='HKCU\Software\Microsoft\Windows\CurrentVersion\Uninstall\MadEditNova'
        "$wine" reg.exe query "$key" /v DisplayName | grep -F 'MadEdit Nova'
        "$wine" reg.exe query "$key" /v DisplayVersion | tr -d '\r' |
            awk -v expected="$version" '$1 == "DisplayVersion" && $3 == expected { ok=1 } END { exit !ok }'
        mkdir -p "$profile"
        echo settings > "$profile/madedit-nova.cfg"
        echo previous > "$installed/MadEdit.cfg"
        touch "$installed/$marker"
        echo custom > "$installed/syntax/custom.syn"
        "$wine" "$base-setup.exe" /S
        [[ ! -e "$installed/$marker" ]]
        grep -qx settings "$profile/madedit-nova.cfg"
        grep -qx previous "$installed/MadEdit.cfg"
        shell='HKCU\Software\Classes\*\shell'
        command=$("$wine" winepath.exe -w "$installed/MadEditNova.exe" | tr -d '\r')
        "$wine" reg.exe add "$shell\MadEdit Nova\command" /ve /d "\"$command\" \"%1\"" /f
        "$wine" reg.exe add "$shell\MadEdit\command" /ve /d original /f
        "$wine" "$installed/Uninstall.exe" /S
        "$server" -w
        "$wine" reg.exe query "$shell\MadEdit\command" /ve | grep -F original
        if "$wine" reg.exe query "$shell\MadEdit Nova" >/dev/null 2>&1; then exit 1; fi
        "$server" -w
        [[ ! -e "$installed/MadEditNova.exe" && ! -e "$installed/help" ]]
        [[ ! -e "$installed/Uninstall.exe" && ! -e "$installed/locale" ]]
        grep -qx settings "$profile/madedit-nova.cfg"
        grep -qx previous "$installed/MadEdit.cfg"
        grep -qx original "$legacy"
        grep -qx custom "$installed/syntax/custom.syn"
        resources=MadEditNova
        ;;
    macos-arm64|macos-x86_64)
        ditto -x -k "$base-portable.zip" .
        pkgutil --expand-full "$base.pkg" expanded
        app="MadEdit Nova.app"
        installed="expanded/Payload/$app"
        [[ ! -e "$installed/Contents/Resources/$marker" ]]
        # Compare the extracted copies without the two different signatures.
        for bundle in "$app" "$installed"; do
            codesign --verify --strict "$bundle"
            codesign --remove-signature "$bundle"
        done
        diff -r -x "$marker" "$app" "$installed"
        python3 - "$version" <<'PYTHON'
import sys
from xml.etree import ElementTree

if ElementTree.parse("expanded/PackageInfo").getroot().get("version") != sys.argv[1]:
    sys.exit("Unexpected PKG version")
PYTHON
        plist="$app/Contents/Info.plist"
        [[ $(plutil -extract CFBundleShortVersionString raw "$plist") == "$version" ]]
        [[ $(plutil -extract CFBundleVersion raw "$plist") == "$version" ]]
        [[ $(plutil -extract CFBundleName raw "$plist") == "MadEdit Nova" ]]
        [[ $(plutil -extract CFBundleIdentifier raw "$plist") == example.madedit.MadEditNova ]]
        exe="$app/Contents/MacOS/MadEdit Nova"
        [[ $(lipo -archs "$exe") == "${target#macos-}" ]]
        otool -L "$exe" | awk 'NR > 1 && $1 !~ /^\/(System|usr\/lib)\// { print; exit 1 }'
        resources="$app/Contents/Resources"
        [[ $(plutil -extract CFBundleIconFile raw "$plist") == madedit-nova.icns ]]
        cmp "$root/images/madedit-nova.icns" "$resources/madedit-nova.icns"
        ;;
    *) echo "Unknown target: $target" >&2; exit 2 ;;
esac

[[ -f "$resources/$marker" && ! -s "$resources/$marker" ]]
[[ ! -e "$resources/data" && ! -e data ]]
private=$(find "$resources" \( -name madedit-nova.cfg -o -name 'FontWidth*.dat' -o -name tabs.bin \
    -o -name 'draft-*.bin' -o -name '.drafts-imported*' -o -name .syntax-imported \) -print)
[[ -z "$private" ]] || { echo "Unexpected user data in package" >&2; exit 1; }
for page in "$resources"/help/{en,zh-TW}/index.html; do
    grep -Fq '~/.config/madedit-nova/madedit-nova.cfg' "$page"
    grep -Fq '%LOCALAPPDATA%\madedit-nova\cache' "$page"
    grep -Fq '~/Library/Caches/example.madedit.MadEditNova/' "$page"
    grep -Fq 'data/madedit-nova/madedit-nova.cfg' "$page"
done
cmp "$root/LICENSE" "$resources/LICENSE"
for file in "$root"/syntax/*.{syn,sch,list}; do
    cmp "$file" "$resources/syntax/${file##*/}"
done
for file in help/{en,zh-TW}/index.html help/manual.css \
            locale/{it_IT,ja_JP,zh_CN,zh_TW}/LC_MESSAGES/madedit-nova.mo; do
    [[ -s $resources/$file ]] || { echo "Missing $file" >&2; exit 1; }
done
