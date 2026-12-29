#!/bin/sh
# Run in the Windows build or package directory on an x86-64 Linux host.
set -eu

if [ "${1-}" != --in-xvfb ]; then
    [ "$(uname -sm)" = "Linux x86_64" ] || exit 77
    for command in xvfb-run Xvfb xauth xdotool timeout; do
        command -v "$command" >/dev/null || exit 77
    done
    for wine in wine64 wine /usr/lib/wine/wine64; do
        if command -v "$wine" >/dev/null; then
            exec xvfb-run -a timeout 120 "$0" --in-xvfb "$wine" "${1:-win7}"
        fi
    done
    exit 77
fi

case "$3" in
    win7) expected=6.1.7601 ;;
    win8) expected=6.2.9200 ;;
    *) exit 2 ;;
esac

# Use the build filesystem because a fresh Wine prefix can be large.
work=$(mktemp -d "$PWD/wine-test 說明.XXXXXXXX")
export HOME="$work" WINEPREFIX="$work/prefix" LC_ALL=C.UTF-8
export WINEDLLOVERRIDES='mscoree,mshtml=' WINEDEBUG=-all
cleanup() {
    result=$?
    if [ -n "${pid-}" ]; then
        kill "$pid" 2>/dev/null || true
        wait "$pid" 2>/dev/null || true
    fi
    if [ -n "${other_pid-}" ]; then
        kill "$other_pid" 2>/dev/null || true
        wait "$other_pid" 2>/dev/null || true
    fi
    if [ "$result" -ne 0 ] && [ -s "$work/wine.log" ]; then
        cat "$work/wine.log" >&2
    fi
    rm -rf "$work"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM

cp MadEditNova.exe "$work/"
package="$PWD"
if [ -f cmake_install.cmake ]; then
    cmake --install . --prefix "$work/installed" >/dev/null
else
    mkdir "$work/installed"
    cp -R MadEditNova.exe syntax "$work/installed/"
fi
if [ -f process-tests.exe ]; then cp process-tests.exe "$work/"; fi
cd "$work"
printf 'abc\r\n' > first.txt
printf '[MadEdit]\r\nDarkTheme=1\r\nMinimap=1\r\n' > MadEdit.cfg
printf 'WindowTop=440\r\nWindowLeft=80\r\nWindowWidth=640\r\nWindowHeight=360\r\n' >> MadEdit.cfg
printf '[KeyBindings]\r\nF6= * menuFileAssociation\r\n' >> MadEdit.cfg
cp MadEdit.cfg legacy.cfg
touch madedit-nova.portable
# Initialize the prefix before searching for windows. Wine's setup dialog
# can disappear while xdotool is enumerating the X11 window tree.
"$2" wineboot.exe -i >wine.log 2>&1
"$2" winecfg.exe -v "$3" >>wine.log 2>&1
"$2" cmd.exe /c ver >>wine.log 2>&1
grep -Fq "$expected" wine.log
# Route HTML to a local viewer in this disposable prefix only.
"$2" reg.exe add 'HKCR\.html' /ve /d MadEditTestHTML /f >>wine.log 2>&1
"$2" reg.exe add 'HKCR\MadEditTestHTML\shell\open\command' /ve /d 'notepad.exe "%1"' /f >>wine.log 2>&1
if [ -f process-tests.exe ]; then "$2" ./process-tests.exe >>wine.log 2>&1; fi
"$2" ./MadEditNova.exe first.txt >>wine.log 2>&1 &
pid=$!
main=$(timeout 45 xdotool search --sync --onlyvisible --limit 1 --name 'MadEdit Nova - .*first[.]txt')
# The marker in the working directory must not affect a separate installed
# copy. Both instances should own their own window and save different settings.
local_data=$(echo "$WINEPREFIX"/drive_c/users/*/AppData/Local)
test -d "$local_data"
installed="$local_data/madedit-nova/madedit-nova.cfg"
test ! -e "$installed"
mkdir -p installed "$local_data/Programs/MadEdit/syntax"
echo personal > "$local_data/Programs/MadEdit/syntax/custom.att"
printf '[MadEdit]\r\nDarkTheme=0\r\nMinimap=0\r\nLegacyTest=1\r\n' > "$local_data/Programs/MadEdit/MadEdit.cfg"
printf 'test\r\n' > other.ps1
"$2" ./installed/MadEditNova.exe other.ps1 >>wine.log 2>&1 &
other_pid=$!
other=$(timeout 15 xdotool search --sync --onlyvisible --limit 1 --name 'MadEdit Nova - .*other[.]ps1')
test "$main" != "$other"
# Check the installed PowerShell association, then select AngelScript from
# View > Syntax Type. The comment prefix distinguishes the two definitions.
xdotool windowfocus --sync "$other" key --delay 160 ctrl+Home ctrl+a ctrl+m ctrl+s
grep -q '^#' other.ps1
xdotool key --delay 160 alt+v Home Down Right Home Down Return
xdotool key --delay 160 ctrl+Home ctrl+a ctrl+m ctrl+s
grep -q '^//' other.ps1
xdotool windowfocus --sync "$other" key --delay 120 alt+F4
timeout 10 tail --pid="$other_pid" -f /dev/null
wait "$other_pid"
other_pid=
grep -q '^LegacyTest=1' "$installed"
grep -q '^WindowWidth=' "$installed"
test ! -e installed/MadEdit.cfg
test ! -e installed/data
cmp "$local_data/Programs/MadEdit/syntax/custom.att" "$local_data/madedit-nova/syntax/custom.att"
test ! -e data/madedit-nova/syntax/custom.att
test -s "$local_data/madedit-nova/cache/FontWidth.dat"
test ! -e "$local_data/madedit-nova/FontWidth.dat"
# Use a synthetic extension in this private prefix. Cancel is the default
# and rejecting an association change must leave both the draft and registry intact.
xdotool windowfocus --sync "$main" key F6
assoc=$(timeout 10 xdotool search --sync --onlyvisible --limit 1 --name '^File Type Associations$')
xdotool windowfocus --sync "$assoc" key --delay 150 shift+Tab shift+Tab shift+Tab
xdotool type --delay 65 novaguard
xdotool key --delay 150 Tab space Escape
unsaved=$(timeout 8 xdotool search --sync --onlyvisible --limit 1 --name '^Unsaved settings$')
xdotool windowfocus --sync "$unsaved" key alt+s
review=$(timeout 8 xdotool search --sync --onlyvisible --limit 1 --name '^Confirm changes$')
xdotool windowfocus --sync "$review" key Return
timeout 5 sh -c 'while xdotool search --onlyvisible --name "^Confirm changes$" >/dev/null; do sleep .1; done'
xdotool windowfocus --sync "$assoc" key Escape
unsaved=$(timeout 8 xdotool search --sync --onlyvisible --limit 1 --name '^Unsaved settings$')
xdotool windowfocus --sync "$unsaved" key alt+d
timeout 5 sh -c 'while xdotool search --onlyvisible --name "^File Type Associations$" >/dev/null; do sleep .1; done'
if "$2" reg.exe query 'HKCR\.novaguard' >>wine.log 2>&1; then exit 1; fi
# Edit and View must fit below the menu bar just like the short Help menu.
menu_top() {
    xdotool key --delay 120 "alt+$1"
    for window in $(xdotool search --onlyvisible --class '^madeditnova[.]exe$'); do
        if [ "$window" != "$main" ]; then
            xdotool getwindowgeometry --shell "$window" | sed -n 's/^Y=//p'
            return
        fi
    done
    return 1
}
xdotool windowfocus --sync "$main" mousemove 0 0
help_top=$(menu_top h)
xdotool key --delay 100 Escape Escape
test "$help_top" -gt 440
test "$(menu_top e)" = "$help_top"
xdotool key --delay 100 Escape Escape
test "$(menu_top v)" = "$help_top"
# Reach Hex Mode at the bottom of View and overwrite the first byte.
xdotool key --delay 120 End Return
xdotool type --delay 80 '41'
xdotool key --delay 120 alt+1 ctrl+s
printf 'Abc\r\n' | cmp - first.txt

# This private copy contains just the executable. Missing help must be
# recoverable on both minimum Windows versions without starting a browser.
xdotool windowfocus --sync "$main" key F1
notice=$(timeout 10 xdotool search --sync --onlyvisible --limit 1 --name '^User Manual$')
xdotool windowfocus --sync "$notice" key Return
timeout 5 sh -c 'while xdotool search --onlyvisible --name "^User Manual$" >/dev/null; do sleep .1; done'
cp -R "$package/help" .
xdotool windowfocus --sync "$main" key F1
viewer=$(timeout 12 xdotool search --sync --onlyvisible --limit 1 --name 'index[.]html.*Notepad')
xdotool windowfocus --sync "$viewer" key alt+F4
timeout 5 sh -c 'while xdotool search --onlyvisible --name "index[.]html.*Notepad" >/dev/null; do sleep .1; done'
# Exercise nested full screen and distraction free transitions with the
# native menu temporarily hidden. The original view must retain focus.
xdotool windowfocus --sync "$main" key --delay 220 F11 shift+F11 ctrl+Home
xdotool type --delay 80 'hello'
xdotool key --delay 220 shift+F11 F11
# Edit from both views. Switching back restores the first caret and a
# single save must cover the edits at both ends of the line.
xdotool key --delay 120 ctrl+Home ctrl+alt+2 End q ctrl+alt+0 x ctrl+alt+1 ctrl+s alt+F4
timeout 15 tail --pid="$pid" -f /dev/null
wait "$pid"
pid=
printf 'xhelloAbcq\r\n' | cmp - first.txt
# Portable upgrades only read the local legacy file. New settings live in data.
cmp legacy.cfg MadEdit.cfg
grep -q '^WindowWidth=' data/madedit-nova/madedit-nova.cfg
grep -q '^DarkTheme=1' data/madedit-nova/madedit-nova.cfg
grep -q '^DarkTheme=0' "$installed"
test -s data/madedit-nova/cache/FontWidth.dat
test ! -e data/madedit-nova/FontWidth.dat
test ! -e MadEditNova.cfg
