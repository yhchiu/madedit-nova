#!/bin/sh
# Run from the build directory. Never send keystrokes to a user's display.
set -eu

if [ "${1-}" != --in-xvfb ]; then
    [ "$(uname -s)" = Linux ] || exit 77
    for command in xvfb-run Xvfb xauth xdotool timeout; do
        if ! command -v "$command" >/dev/null 2>&1; then
            echo "Skipping wxGTK smoke test because $command is unavailable"
            exit 77
        fi
    done
    exec xvfb-run -a timeout 90 "$0" --in-xvfb "$@"
fi

work=$(mktemp -d)
export HOME="$work" LC_ALL=C.UTF-8 GDK_BACKEND=x11
export XDG_CONFIG_HOME="$work/config" XDG_DATA_HOME="$work/data"
export XDG_STATE_HOME="$HOME/state" XDG_CACHE_HOME="$HOME/cache" XDG_RUNTIME_DIR="$HOME/run"
export XDG_CONFIG_DIRS="$HOME/system/config" XDG_DATA_DIRS="$HOME/system/share:/usr/share"
mkdir -m 700 -p "$XDG_RUNTIME_DIR"
log="$work/madedit-nova.log"
cleanup() {
    result=$?
    if [ -n "${pid-}" ]; then
        kill "$pid" 2>/dev/null || true
        wait "$pid" 2>/dev/null || true
    fi
    if [ "$result" -ne 0 ] && [ -s "$log" ]; then
        cat "$log" >&2
    fi
    rm -rf "$work"
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM

wait_window() {
    # A window can disappear while xdotool enumerates X11 attributes.
    # Retry only that race, sharing the original deadline across attempts.
    timeout 15 sh -c '
        until window=$(xdotool search --sync --onlyvisible --limit 1 --name "$1" 2>"$2"); do
            grep -q BadWindow "$2" || exit 1
            sleep .1
        done
        printf "%s\n" "$window"
    ' sh "$1" "$work/window-search.err" || {
        if [ "$?" -eq 124 ]; then
            echo "Timed out waiting for window matching $1" >&2
        else
            echo "Window search failed for $1" >&2
        fi
        cat "$work/window-search.err" >&2
        return 1
    }
}

check_dialog() {
    title=$1
    shift
    xdotool windowfocus --sync "$main" key --delay 100 "$@"
    dialog=$(wait_window "^$title$")
    xdotool windowfocus --sync "$dialog" key Escape
    timeout 5 sh -c 'while xdotool search --onlyvisible --name "$1" >/dev/null; do sleep .1; done' sh "^$title$"
}

# GTK 3.24.5 in Buster only accepts a single character per Compose rule.
compose=輸入
if [ "${2-}" = --single-compose ]; then compose=輸; fi
export GTK_IM_MODULE=gtk-im-context-simple
printf '<Multi_key> <q> <q> : "%s"\n' "$compose" > "$HOME/.XCompose"
printf '中 甲 中 中\n' > "$work/matches.txt"
printf 'abc繁體中文\n' > "$work/first.txt"
printf 'second\n' > "$work/分頁.txt"
# Exercise the installed executable and resources when running under CTest.
if [ -f cmake_install.cmake ]; then
    cmake --install . --prefix "$work/app" >/dev/null
    cd "$work/app"
elif [ -f config.status ] && [ ! -f syntax/syntax_cpp.syn ]; then
    # Out-of-tree Autotools builds have no syntax files beside the binary.
    # F12 requires the C++ definition, even before the first system install.
    syntax=$(dirname "$0")/../syntax
    mkdir -p "$work/app/syntax"
    cp ./madedit-nova "$work/app/"
    cp "$syntax"/*.syn "$syntax"/*.sch "$syntax"/*.list "$work/app/syntax/"
    cd "$work/app"
fi
# Upgrade from a profile that explicitly opted into inline changes.
mkdir -p "$HOME/.madedit"
printf '[MadEdit]\nIncrementalDiff=1\n' > "$HOME/.madedit/madedit.cfg"
printf '[ContextShortcuts]\nBindings=text | Ctrl-K Ctrl-D | menuDuplicateLines\n' >> "$HOME/.madedit/madedit.cfg"
cp "$HOME/.madedit/madedit.cfg" "$work/legacy.cfg"
./madedit-nova "$work/first.txt" > "$log" 2>&1 &
pid=$!
main=$(wait_window 'MadEdit Nova - .*first[.]txt')
test -n "$(find "$XDG_RUNTIME_DIR/madedit-nova" -type s -print -quit)"
test -n "$(find "$XDG_RUNTIME_DIR/madedit-nova" -name '*.lock' -print -quit)"
xdotool windowfocus --sync "$main"
# A setting in the palette opens Options. Switching categories during
# incremental search must keep subsequent keystrokes in the search box.
xdotool key ctrl+shift+p
palette=$(wait_window '^Command Palette$')
xdotool windowfocus --sync "$palette" type --delay 45 TrimTrailingSpacesOnSave
xdotool key Return
options=$(wait_window '^Options$')
xdotool windowfocus --sync "$options" key --delay 100 ctrl+f
xdotool type --delay 45 PerformanceMode
xdotool key ctrl+a
xdotool type --delay 45 EditingSettings
xdotool key --delay 160 Return space
layers=$(wait_window '^Editing Settings$')
xdotool windowfocus --sync "$layers" key Escape
# Enter on the warning must cancel the reset, reopen the draft and leave
# the original contextual chord available below.
xdotool windowfocus --sync "$options" key ctrl+f
xdotool type --delay 45 ResetKeys
xdotool key --delay 160 Return space Escape
unsaved=$(wait_window '^Unsaved settings$')
# The default response keeps the draft. The explicit save route must
# still show the separate warning about resetting all shortcuts.
xdotool windowfocus --sync "$unsaved" key Return
timeout 5 sh -c 'while xdotool search --onlyvisible --name "^Unsaved settings$" >/dev/null; do sleep .1; done'
xdotool windowfocus --sync "$options" key Escape
unsaved=$(wait_window '^Unsaved settings$')
xdotool windowfocus --sync "$unsaved" key alt+s
review=$(wait_window '^Confirm changes$')
xdotool windowfocus --sync "$review" key Return
options=$(wait_window '^Options$')
# A tool link also applies changes. Declining must not launch the tool,
# including after unchecking the reset and pressing OK again.
xdotool windowfocus --sync "$options" key ctrl+f
xdotool type --delay 45 menuContextShortcuts
xdotool key --delay 160 Return space
review=$(wait_window '^Confirm changes$')
xdotool windowfocus --sync "$review" key Escape
options=$(wait_window '^Options$')
xdotool windowfocus --sync "$options" key ctrl+f
xdotool type --delay 45 ResetKeys
xdotool key --delay 160 Return space alt+o
timeout 5 sh -c 'while xdotool search --onlyvisible --name "^Options$" >/dev/null; do sleep .1; done'
if xdotool search --onlyvisible --name '^Context Shortcuts$' >/dev/null; then exit 1; fi
xdotool windowfocus --sync "$main"
xdotool key ctrl+Home
xdotool type --delay 60 'hello'
xdotool key --delay 100 ctrl+a ctrl+c ctrl+End ctrl+v ctrl+s
wait_window 'first[.]txt\]' >/dev/null
printf 'helloabc繁體中文\nhelloabc繁體中文\n' | cmp - "$work/first.txt"

# Dispatch a chord before the ordinary Ctrl+D accelerator. Cancelling it
# must leave the next character alone.
xdotool key --delay 100 ctrl+Home ctrl+k ctrl+d ctrl+s
wait_window 'first[.]txt\]' >/dev/null
printf 'helloabc繁體中文\nhelloabc繁體中文\nhelloabc繁體中文\n' | cmp - "$work/first.txt"
xdotool key --delay 100 ctrl+z ctrl+Home ctrl+k Escape x ctrl+s
wait_window 'first[.]txt\]' >/dev/null
printf 'xhelloabc繁體中文\nhelloabc繁體中文\n' | cmp - "$work/first.txt"
xdotool key --delay 100 ctrl+z ctrl+s

open_menu() {
    xdotool key --delay 100 "alt+$1"
    wait_window '^madedit-nova([.]bin)?$'
}

# View must fit the document-specific labels on the first opening.
view_size() {
    popup=$(open_menu v)
    xdotool getwindowgeometry --shell "$popup" | grep -E '^(WIDTH|HEIGHT)='
    xdotool key Escape
}
xdotool mousemove 0 0
xdotool windowmove --sync "$main" 80 80
first_size=$(view_size)
test "$first_size" = "$(view_size)"

# Edit and View should open at the same height as the short Help menu,
# even after the window moves.
screen_height=$(xdotool getdisplaygeometry | cut -d' ' -f2)
menu_top() {
    popup=$(open_menu "$1")
    xdotool getwindowgeometry --shell "$popup" | awk -F= -v bottom="$screen_height" '
        /^Y=/ { top = $2 }
        /^HEIGHT=/ {
            if (top + $2 > bottom) exit 1
            print top
        }'
}
for y in 250 350; do
    xdotool windowmove --sync "$main" 80 "$y"
    help_top=$(menu_top h)
    xdotool key Escape
    test "$help_top" -gt "$y"
    for key in e v; do
        test "$(menu_top "$key")" = "$help_top"
        xdotool key --delay 100 End Escape
    done
done

# Overwrite the first byte in hex mode, then switch back to text mode.
xdotool key --delay 100 ctrl+Home alt+3
xdotool type --delay 60 '48'
xdotool key --delay 100 alt+1 ctrl+s
wait_window 'first[.]txt\]' >/dev/null
printf 'Helloabc繁體中文\nhelloabc繁體中文\n' | cmp - "$work/first.txt"

# The view that receives the click must also receive the next key. The
# original side shares the edit and can undo it without another file tab.
width=$(xdotool getwindowgeometry --shell "$main" | sed -n 's/^WIDTH=//p')
xdotool key --delay 120 ctrl+Home ctrl+alt+2
xdotool mousemove --window "$main" $((width * 3 / 4)) 180 click 1
xdotool key --delay 120 ctrl+Home Down q ctrl+s
wait_window 'first[.]txt\]' >/dev/null
printf 'Helloabc繁體中文\nqhelloabc繁體中文\n' | cmp - "$work/first.txt"
xdotool key --delay 120 ctrl+alt+0 ctrl+z ctrl+alt+1 ctrl+s
wait_window 'first[.]txt\]' >/dev/null
printf 'Helloabc繁體中文\nhelloabc繁體中文\n' | cmp - "$work/first.txt"

# A live change can be previewed and restored from disk without Git.
xdotool key --delay 120 ctrl+Home x
wait_window 'first[.]txt[*]' >/dev/null
sleep 1
check_dialog 'Preview Change' ctrl+k alt+F8
xdotool windowfocus --sync "$main" key ctrl+shift+p
xdotool windowfocus --sync "$(wait_window '^Command Palette$')"
xdotool type --delay 45 'revert change'
xdotool key Return
sleep 1
xdotool windowfocus --sync "$main" key ctrl+s
wait_window 'first[.]txt\]' >/dev/null
printf 'Helloabc繁體中文\nhelloabc繁體中文\n' | cmp - "$work/first.txt"

# A second process should hand the Unicode path to the existing notebook.
timeout 15 ./madedit-nova "$work/分頁.txt" >> "$log" 2>&1
test "$(wait_window '分頁[.]txt')" = "$main"
xdotool key F5
test "$(wait_window 'first[.]txt')" = "$main"
xdotool key F6
test "$(wait_window '分頁[.]txt')" = "$main"

# Choose both open tabs, then close the read-only diff without saving.
xdotool windowfocus --sync "$main" key ctrl+shift+p
xdotool windowfocus --sync "$(wait_window '^Command Palette$')"
xdotool type --delay 40 'diff files'
xdotool key Return
for side in Left Right; do
    dialog=$(wait_window "^Diff Files - $side$")
    xdotool windowfocus --sync "$dialog" key --delay 100 Down Return
done
dialog=$(wait_window '^Diff Files$')
xdotool windowfocus --sync "$dialog" key --delay 100 F7 x Escape
timeout 5 sh -c 'while xdotool search --onlyvisible --name "^Diff Files$" >/dev/null; do sleep .1; done'
test "$(wait_window '分頁[.]txt')" = "$main"
printf 'Helloabc繁體中文\nhelloabc繁體中文\n' | cmp - "$work/first.txt"
printf 'second\n' | cmp - "$work/分頁.txt"
xdotool windowfocus --sync "$main" key ctrl+F4
test "$(wait_window 'first[.]txt')" = "$main"

# Ctrl+G still accepts hexadecimal logical lines, independently of byte offsets.
xdotool windowfocus --sync "$main" key ctrl+g
dialog=$(wait_window '^Go To Line$')
xdotool windowfocus --sync "$dialog" type '0x2'
xdotool key Return
timeout 5 sh -c 'while xdotool search --onlyvisible --name "^Go To Line$" >/dev/null; do sleep .1; done'
xdotool windowfocus --sync "$main"
xdotool type 'x'
wait_window 'first[.]txt[*]' >/dev/null
xdotool key ctrl+s
wait_window 'first[.]txt\]' >/dev/null
printf 'Helloabc繁體中文\nxhelloabc繁體中文\n' | cmp - "$work/first.txt"
xdotool key --delay 100 ctrl+z ctrl+s
check_dialog 'Go To Position' ctrl+shift+g

# Find highlights all matches without editing, and F3 still advances
# after the search dialog has been dismissed.
xdotool windowfocus --sync "$main" key --delay 100 ctrl+Home ctrl+f
dialog=$(wait_window '^Search$')
xdotool windowfocus --sync "$dialog" key ctrl+a
xdotool type --delay 50 'abc'
xdotool key --delay 150 Return Escape
timeout 5 sh -c 'while xdotool search --onlyvisible --name "^Search$" >/dev/null; do sleep .1; done'
xdotool windowfocus --sync "$main" key --delay 120 F3 x
wait_window 'first[.]txt[*]' >/dev/null
xdotool key ctrl+s
wait_window 'first[.]txt\]' >/dev/null
printf 'Helloabc繁體中文\nhellox繁體中文\n' | cmp - "$work/first.txt"
xdotool key --delay 100 ctrl+z ctrl+s

# Add the next occurrence from a word, edit both and undo together.
xdotool windowfocus --sync "$main" key --delay 120 ctrl+Home Right Right Right Right Right shift+Right shift+Right shift+Right ctrl+d q ctrl+s
wait_window 'first[.]txt\]' >/dev/null
printf 'Helloq繁體中文\nhelloq繁體中文\n' | cmp - "$work/first.txt"
xdotool key --delay 120 ctrl+z Escape ctrl+s

# Find All turns three Chinese hits into editable ranges. The GTK
# composition must be a single transaction, including after redo.
timeout 15 ./madedit-nova "$work/matches.txt" >> "$log" 2>&1
test "$(wait_window 'matches[.]txt')" = "$main"
xdotool windowfocus --sync "$main" key --delay 100 ctrl+Home shift+Right ctrl+f
dialog=$(wait_window '^Search$')
xdotool windowfocus --sync "$dialog" key ctrl+Return
timeout 5 sh -c 'while xdotool search --onlyvisible --name "^Search$" >/dev/null; do sleep .1; done'
xdotool windowfocus --sync "$main" key --delay 120 ctrl+k Multi_key q q ctrl+s
wait_window 'matches[.]txt\]' >/dev/null
printf '%s 甲 %s %s\n' "$compose" "$compose" "$compose" | cmp - "$work/matches.txt"
xdotool key --delay 120 ctrl+z ctrl+s
wait_window 'matches[.]txt\]' >/dev/null
printf '中 甲 中 中\n' | cmp - "$work/matches.txt"
xdotool key --delay 120 ctrl+shift+z Escape x ctrl+s
wait_window 'matches[.]txt\]' >/dev/null
printf '%sx 甲 %s %s\n' "$compose" "$compose" "$compose" | cmp - "$work/matches.txt"
xdotool key ctrl+F4
test "$(wait_window 'first[.]txt')" = "$main"

check_dialog Search ctrl+f
check_dialog Replace ctrl+h
check_dialog 'Find/Replace In Files' ctrl+shift+f
check_dialog 'Word Count' alt+t w
check_dialog Options alt+t o
check_dialog 'Syntax Highlighting Settings' alt+t s

open_palette() {
    xdotool windowfocus --sync "$main" key ctrl+shift+p
    palette=$(wait_window '^Command Palette$')
    xdotool windowfocus --sync "$palette"
}

# Selecting a command is a preview only. After Escape the editor takes input.
open_palette
xdotool type --delay 40 'word count'
xdotool key --delay 80 Down Up Escape
timeout 5 sh -c 'while xdotool search --onlyvisible --name "^Command Palette$" >/dev/null; do sleep .1; done'
xdotool windowfocus --sync "$main" key ctrl+Home
xdotool type --delay 50 'x'
xdotool key ctrl+s
wait_window 'first[.]txt\]' >/dev/null
printf 'xHelloabc繁體中文\nhelloabc繁體中文\n' | cmp - "$work/first.txt"
xdotool key --delay 100 ctrl+z ctrl+s

# With no filter, New File and Open File are first in the menu's source order.
open_palette
xdotool key --delay 100 Down Return
dialog=$(wait_window '^Open File$')
xdotool windowfocus --sync "$dialog" key Escape
timeout 5 sh -c 'while xdotool search --onlyvisible --name "^Open File$" >/dev/null; do sleep .1; done'

# GTK's Unicode input method must receive Enter before the panel does.
open_palette
xdotool key --delay 100 ctrl+shift+u 4 e 2 d Return
test "$(wait_window '^Command Palette$')" = "$palette"
xdotool key ctrl+a
xdotool type --delay 40 'word count'
xdotool key Return
dialog=$(wait_window '^Word Count$')
xdotool windowfocus --sync "$dialog" key Escape
timeout 5 sh -c 'while xdotool search --onlyvisible --name "^Word Count$" >/dev/null; do sleep .1; done'

if [ -f syntax/syntax_markdown.syn ]; then
    for ext in md markdown json yaml yml; do
        case "$ext" in
            md|markdown) printf '# 標題\n```\ncode\n```\n' ;;
            json) printf '%s\n' '{"鍵":"值","n":-1.2,"ok":true}' ;;
            yaml|yml) printf '%s\n' '鍵: "值#" # 註解' ;;
        esac > "$work/sample.$ext"
        timeout 15 ./madedit-nova "$work/sample.$ext" >> "$log" 2>&1
        test "$(wait_window "sample[.]${ext}[]]")" = "$main"
    done
fi

xdotool windowfocus --sync "$main" key --delay 100 alt+f x
timeout 10 tail --pid="$pid" -f /dev/null
wait "$pid"
pid=
test -s "$XDG_CONFIG_HOME/madedit-nova/madedit-nova.cfg"
cmp "$work/legacy.cfg" "$work/.madedit/madedit.cfg"
test -s "$XDG_CACHE_HOME/madedit-nova/FontWidth.dat"
test ! -e "$XDG_CONFIG_HOME/madedit-nova/FontWidth.dat"
test -z "$(find "$XDG_RUNTIME_DIR/madedit-nova" -mindepth 1 -print -quit)"

# Give Ctrl+W a personal binding, then verify the reversible navigation
# overlay without changing the user's saved command through two restarts.
config="$XDG_CONFIG_HOME/madedit-nova/madedit-nova.cfg"
grep -q '^Ctrl-P= .*menuPrint$' "$config"
grep -q '^Ctrl-W= .*menuWrapByWindow' "$config"
sed -i -e 's/^Ctrl-W=.*/Ctrl-W= * menuWordCount/' -e '/^ReloadFilesList=/d' "$config"
for mode in enable restore; do
    ./madedit-nova "$work/first.txt" >> "$log" 2>&1 &
    pid=$!
    main=$(wait_window 'MadEdit Nova - .*first[.]txt')
    xdotool windowfocus --sync "$main"
    if [ "$mode" = enable ]; then
        check_dialog 'Word Count' ctrl+w
        check_dialog 'Sublime Navigation Shortcuts' alt+t n
        check_dialog 'Word Count' ctrl+w
        xdotool windowfocus --sync "$main" key --delay 100 alt+t n
        dialog=$(wait_window '^Sublime Navigation Shortcuts$')
        xdotool windowfocus --sync "$dialog" key --delay 120 Tab Return
        sleep .3
    else
        timeout 15 ./madedit-nova "$work/分頁.txt" >> "$log" 2>&1
        test "$(wait_window '分頁[.]txt')" = "$main"
        # Preview a second tab, cancel and confirm the same query.
        for action in Escape Return; do
            xdotool windowfocus --sync "$main" key ctrl+p
            panel=$(wait_window '^Goto Anything$')
            xdotool windowfocus --sync "$panel" type --delay 50 'first.txt:2'
            test "$(wait_window 'MadEdit Nova - .*first[.]txt')" = "$main"
            xdotool key "$action"
            timeout 5 sh -c 'while xdotool search --onlyvisible --name "^Goto Anything$" >/dev/null; do sleep .1; done'
            if [ "$action" = Escape ]; then
                test "$(wait_window '分頁[.]txt')" = "$main"
            else
                test "$(wait_window 'first[.]txt')" = "$main"
                xdotool windowfocus --sync "$main" key alt+minus
                test "$(wait_window '分頁[.]txt')" = "$main"
                xdotool windowfocus --sync "$main" key --delay 130 alt+shift+minus
                test "$(wait_window 'first[.]txt')" = "$main"
                xdotool windowfocus --sync "$main" key alt+minus
                test "$(wait_window '分頁[.]txt')" = "$main"
            fi
        done
        xdotool windowfocus --sync "$main" key ctrl+Page_Up
        test "$(wait_window 'first[.]txt')" = "$main"
        xdotool windowfocus --sync "$main" key --delay 100 ctrl+Home ctrl+F2 Down ctrl+F2 F2 shift+F2
        xdotool type 'x'
        wait_window 'first[.]txt[*]' >/dev/null
        xdotool key ctrl+s
        wait_window 'first[.]txt\]' >/dev/null
        printf 'Helloabc繁體中文\nxhelloabc繁體中文\n' | cmp - "$work/first.txt"
        xdotool key --delay 100 ctrl+z ctrl+s
        # Confirm the second in-file match from Goto Anything.
        xdotool windowfocus --sync "$main" key ctrl+p
        panel=$(wait_window '^Goto Anything$')
        xdotool windowfocus --sync "$panel" type --delay 60 '#abc'
        xdotool key --delay 100 Down Return
        timeout 5 sh -c 'while xdotool search --onlyvisible --name "^Goto Anything$" >/dev/null; do sleep .1; done'
        xdotool windowfocus --sync "$main" type 'x'
        wait_window 'first[.]txt[*]' >/dev/null
        xdotool key ctrl+s
        wait_window 'first[.]txt\]' >/dev/null
        printf 'Helloabc繁體中文\nhellox繁體中文\n' | cmp - "$work/first.txt"
        xdotool key --delay 100 ctrl+z ctrl+s
        xdotool key ctrl+Page_Down
        test "$(wait_window '分頁[.]txt')" = "$main"
        xdotool windowfocus --sync "$main" key ctrl+w
        test "$(wait_window 'first[.]txt')" = "$main"
        xdotool key --delay 100 alt+t n
        check_dialog 'Word Count' ctrl+w
    fi
    xdotool windowfocus --sync "$main" key --delay 100 alt+f x
    timeout 10 tail --pid="$pid" -f /dev/null
    wait "$pid"
    pid=
    grep -q '^Ctrl-W= .*menuWordCount$' "$config"
    grep -q '^Ctrl-P= .*menuPrint$' "$config"
    if [ "$mode" = enable ]; then
        grep -q '^SublimeNavigation=1$' "$config"
    else
        grep -q '^SublimeNavigation=0$' "$config"
    fi
done

# An existing personal binding takes precedence over a new default.
grep -q '^Ctrl-Shift-P= .*menuCommandPalette$' "$config"
sed -i 's/^Ctrl-Shift-P=.*/Ctrl-Shift-P= menuFind/' "$config"
./madedit-nova "$work/first.txt" >> "$log" 2>&1 &
pid=$!
main=$(wait_window 'MadEdit Nova - .*first[.]txt')
check_dialog Search ctrl+shift+p
check_dialog 'Command Palette' alt+t p
xdotool windowfocus --sync "$main" key --delay 100 alt+f x
timeout 10 tail --pid="$pid" -f /dev/null
wait "$pid"
pid=
grep -q '^Ctrl-Shift-P= .*menuFind$' "$config"
if grep -E 'assert .* failed|Gtk-CRITICAL|drawing failure|Invalid rectangle' "$log"; then
    exit 1
fi

# Verify a normal exit and restart of the installed program without hooks.
export HOME="$work/hot-exit"
export XDG_CONFIG_HOME="$HOME/config" XDG_DATA_HOME="$HOME/data"
export XDG_STATE_HOME="$HOME/state" XDG_CACHE_HOME="$HOME/cache" XDG_RUNTIME_DIR="$HOME/run"
export XDG_CONFIG_DIRS="$HOME/system/config" XDG_DATA_DIRS="$HOME/system/share:/usr/share"
mkdir -m 700 -p "$XDG_RUNTIME_DIR"
mkdir -p "$XDG_CONFIG_HOME/madedit-nova"
printf '[MadEdit]\nHotExit=1\nReloadFiles=1\nWindowWidth=930\nWindowHeight=600\n' > "$XDG_CONFIG_HOME/madedit-nova/madedit-nova.cfg"
printf 'original' > "$HOME/base.txt"
./madedit-nova "$HOME/base.txt" >> "$log" 2>&1 &
pid=$!
main=$(wait_window 'MadEdit Nova - .*base[.]txt')
# Type with the surrounding controls hidden and restore them by keyboard.
xdotool windowfocus --sync "$main" key --delay 180 shift+F11 ctrl+Home
sleep .4
xdotool getwindowgeometry --shell "$main" | grep -Eq '^WIDTH=[1-9][0-9]{3,}$'
xdotool type --delay 60 'edited'
xdotool key shift+F11
sleep .4
xdotool getwindowgeometry --shell "$main" | grep -q '^WIDTH=930$'
for draft in first second; do
    xdotool key ctrl+n
    xdotool type --delay 60 "$draft"
done
# Full screen keeps the menu usable. A direct exit must save the windowed size.
xdotool key --delay 100 F5 F11
sleep .4
xdotool getwindowgeometry --shell "$main" | grep -Eq '^WIDTH=[1-9][0-9]{3,}$'
xdotool windowfocus --sync "$main" key --delay 100 alt+f x
timeout 10 tail --pid="$pid" -f /dev/null
wait "$pid"
pid=
printf 'original' | cmp - "$HOME/base.txt"
test -s "$XDG_STATE_HOME/madedit-nova/session/tabs.bin"
grep -q '^WindowWidth=930$' "$XDG_CONFIG_HOME/madedit-nova/madedit-nova.cfg"
grep -q '^WindowHeight=600$' "$XDG_CONFIG_HOME/madedit-nova/madedit-nova.cfg"
./madedit-nova >> "$log" 2>&1 &
pid=$!
main=$(wait_window 'MadEdit Nova - .*NoName1[*]')
xdotool windowfocus --sync "$main" key --delay 100 F6
wait_window 'MadEdit Nova - .*NoName2[*]' >/dev/null
xdotool key --delay 100 F6
wait_window 'MadEdit Nova - .*base[.]txt[*]' >/dev/null
printf 'original' | cmp - "$HOME/base.txt"
xdotool key --delay 100 ctrl+s alt+f x
timeout 10 tail --pid="$pid" -f /dev/null
wait "$pid"
pid=
printf 'editedoriginal' | cmp - "$HOME/base.txt"

# Verify F12 lands at the definition, past the declaration and call.
export HOME="$work/symbols"
export XDG_CONFIG_HOME="$HOME/config" XDG_DATA_HOME="$HOME/data"
export XDG_STATE_HOME="$HOME/state" XDG_CACHE_HOME="$HOME/cache" XDG_RUNTIME_DIR="$HOME/run"
export XDG_CONFIG_DIRS="$HOME/system/config" XDG_DATA_DIRS="$HOME/system/share:/usr/share"
mkdir -m 700 -p "$XDG_RUNTIME_DIR"
mkdir -p "$HOME"
printf 'int run();\nint test(){ return run(); }\nint run(){ return 1; }\n' > "$HOME/test.cpp"
./madedit-nova "$HOME/test.cpp" >> "$log" 2>&1 &
pid=$!
main=$(wait_window 'MadEdit Nova - .*test[.]cpp')
xdotool windowfocus --sync "$main" key --delay 100 ctrl+Home Right Right Right Right F12
check_dialog 'Goto References' shift+F12
xdotool windowfocus --sync "$main" type 'x'
xdotool key --delay 100 ctrl+s alt+f x
timeout 10 tail --pid="$pid" -f /dev/null
wait "$pid"
pid=
printf 'int run();\nint test(){ return run(); }\nint xrun(){ return 1; }\n' | cmp - "$HOME/test.cpp"

# The popup leaves input focus with the editor, including Compose input.
printf 'alpha alphabet\n' > "$HOME/complete.txt"
mkdir -p "$XDG_CONFIG_HOME/madedit-nova"
printf '[MadEdit]\nLiveCompletion=1\n' > "$XDG_CONFIG_HOME/madedit-nova/madedit-nova.cfg"
cp "$work/.XCompose" "$HOME/.XCompose"
./madedit-nova "$HOME/complete.txt" >> "$log" 2>&1 &
pid=$!
main=$(wait_window 'MadEdit Nova - .*complete[.]txt')
xdotool windowfocus --sync "$main" key --delay 60 ctrl+End a l
sleep .5
xdotool key --delay 70 Down Tab space a l
sleep .5
xdotool key --delay 90 Escape space Multi_key q q ctrl+s
wait_window 'complete[.]txt\]' >/dev/null
printf 'alpha alphabet\nalphabet al %s' "$compose" | cmp - "$HOME/complete.txt"
xdotool windowfocus --sync "$main" key --delay 100 alt+f x
timeout 10 tail --pid="$pid" -f /dev/null
wait "$pid"
pid=

# A recording survives a real process restart only when explicitly saved.
printf 'z' > "$HOME/macro.txt"
printf '[MadEdit]\nLiveCompletion=0\n' > "$XDG_CONFIG_HOME/madedit-nova/madedit-nova.cfg"
./madedit-nova "$HOME/macro.txt" >> "$log" 2>&1 &
pid=$!
main=$(wait_window 'MadEdit Nova - .*macro[.]txt')
xdotool windowfocus --sync "$main" key --delay 120 ctrl+Home ctrl+alt+m a b ctrl+alt+m ctrl+shift+p
xdotool windowfocus --sync "$(wait_window '^Command Palette$')" type --delay 40 'save macro'
xdotool key Return
xdotool windowfocus --sync "$(wait_window '^Save Macro$')" type 'demo'
xdotool key Return
timeout 5 sh -c 'while xdotool search --onlyvisible --name "^(Save Macro|Run Saved Macro)$" >/dev/null; do sleep .1; done'
xdotool windowfocus --sync "$main" key --delay 120 ctrl+s
wait_window 'macro[.]txt\]' >/dev/null
xdotool key --delay 100 alt+f x
timeout 10 tail --pid="$pid" -f /dev/null
wait "$pid"
pid=
printf 'abz' | cmp - "$HOME/macro.txt"
grep -q '^demo=v1 U+61 U+62' "$XDG_CONFIG_HOME/madedit-nova/madedit-nova.cfg"
./madedit-nova "$HOME/macro.txt" >> "$log" 2>&1 &
pid=$!
main=$(wait_window 'MadEdit Nova - .*macro[.]txt')
xdotool windowfocus --sync "$main" key --delay 120 ctrl+End ctrl+shift+p
xdotool windowfocus --sync "$(wait_window '^Command Palette$')" type --delay 40 'run saved macro'
xdotool key Return
xdotool windowfocus --sync "$(wait_window '^Run Saved Macro$')" key Return
timeout 5 sh -c 'while xdotool search --onlyvisible --name "^(Save Macro|Run Saved Macro)$" >/dev/null; do sleep .1; done'
xdotool windowfocus --sync "$main" key --delay 120 ctrl+s
wait_window 'macro[.]txt\]' >/dev/null
xdotool key --delay 100 alt+f x
timeout 10 tail --pid="$pid" -f /dev/null
wait "$pid"
pid=
printf 'abzab' | cmp - "$HOME/macro.txt"
