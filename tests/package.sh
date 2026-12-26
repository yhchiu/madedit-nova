#!/usr/bin/env bash
# Check both published formats. Use a disposable desktop for the real Windows installer.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
target=${1:?target required}
version=${2:?expected version required}
if [[ $target == windows-x86_64 && ${3:-} != --in-xvfb ]]; then
    exec xvfb-run -a timeout 90 "$0" "$@" --in-xvfb
fi
base="$root/dist/release/MadEdit-$version-$target"
work=$(mktemp -d "$root/build/package-test.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
cd "$work"

case "$target" in
    linux-x86_64)
        tar -xzf "$base-portable.tar.gz"
        [[ $(dpkg-deb -f "$base.deb" Version) == "$version" ]]
        [[ $(dpkg-deb -f "$base.deb" Architecture) == amd64 ]]
        dpkg-deb -x "$base.deb" deb
        [[ deb/usr/bin/madedit -ef deb/usr/lib/madedit/madedit ]]
        [[ -x deb/usr/bin/madedit && -x MadEdit/madedit ]]
        cmp "$root/madedit.desktop" deb/usr/share/applications/madedit.desktop
        cmp "$root/madedit.xpm" deb/usr/share/pixmaps/madedit.xpm
        diff -r MadEdit deb/usr/lib/madedit
        strings -eL MadEdit/madedit | grep -Fx "MadEdit Nova v$version"
        resources=MadEdit
        ;;
    windows-x86_64)
        cmake -E tar xf "$base-portable.zip"
        strings -el MadEdit/MadEdit.exe | grep -Fx "MadEdit Nova v$version"
        export HOME="$work" WINEPREFIX="$work/prefix" WINEDEBUG=-all
        export WINEDLLOVERRIDES='mscoree,mshtml='
        wine=$(command -v wine64 || command -v wine || echo /usr/lib/wine/wine64)
        server=$(command -v wineserver || echo /usr/lib/wine/wineserver)
        "$wine" wineboot.exe -i
        "$wine" "$base-setup.exe" /S
        locations=("$WINEPREFIX"/drive_c/users/*/AppData/Local/Programs/MadEdit)
        installed=${locations[0]}
        diff -r -x Uninstall.exe MadEdit "$installed"
        echo settings > "$installed/MadEdit.cfg"
        echo custom > "$installed/syntax/custom.syn"
        "$wine" "$installed/Uninstall.exe" /S
        "$server" -w
        [[ ! -e "$installed/MadEdit.exe" && ! -e "$installed/help" ]]
        [[ ! -e "$installed/Uninstall.exe" && ! -e "$installed/locale" ]]
        grep -qx settings "$installed/MadEdit.cfg"
        grep -qx custom "$installed/syntax/custom.syn"
        resources=MadEdit
        ;;
    macos-arm64|macos-x86_64)
        ditto -x -k "$base-portable.zip" .
        pkgutil --expand-full "$base.pkg" expanded
        diff -r MadEdit.app expanded/Payload/MadEdit.app
        codesign --verify --strict MadEdit.app
        [[ $(plutil -extract CFBundleShortVersionString raw MadEdit.app/Contents/Info.plist) == "$version" ]]
        exe=MadEdit.app/Contents/MacOS/MadEdit
        [[ $(lipo -archs "$exe") == "${target#macos-}" ]]
        otool -L "$exe" | awk 'NR > 1 && $1 !~ /^\/(System|usr\/lib)\// { print; exit 1 }'
        resources=MadEdit.app/Contents/Resources
        ;;
    *) echo "Unknown target: $target" >&2; exit 2 ;;
esac

for file in help/{en,zh-TW}/index.html help/manual.css syntax/{extension.list,syntax_cpp.syn} \
            locale/{it_IT,ja_JP,zh_CN,zh_TW}/LC_MESSAGES/madedit.mo; do
    [[ -s $resources/$file ]] || { echo "Missing $file" >&2; exit 1; }
done
