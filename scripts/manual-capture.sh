#!/bin/sh
# Capture real wxGTK windows on a private display. Run from the checkout.
set -eu
if [ "${1-}" != --inside ]; then
    exec xvfb-run -a -s '-screen 0 1280x900x24' timeout 70 sh "$0" --inside "$1" "$2"
fi
work=$(mktemp -d)
export HOME="$work" XDG_CONFIG_HOME="$work/config" XDG_DATA_HOME="$work/data"
export XDG_STATE_HOME="$HOME/state" XDG_CACHE_HOME="$HOME/cache" XDG_RUNTIME_DIR="$HOME/run"
export XDG_CONFIG_DIRS="$HOME/system/config" XDG_DATA_DIRS="$HOME/system/share:/usr/share"
mkdir -m 700 -p "$XDG_RUNTIME_DIR"
export LC_ALL=C.UTF-8 GDK_BACKEND=x11 GSETTINGS_BACKEND=memory NO_AT_BRIDGE=1
trap 'if [ -n "${pid-}" ]; then kill "$pid" 2>/dev/null || :; fi; rm -rf "$work"' EXIT
mkdir -p "$XDG_CONFIG_HOME/madedit-nova" "$3"
out=$3
cp -R docs/manual/examples "$work/demo"
# Keep screenshots out of the checkout until visually reviewed.
cc -x c -o "$work/grab" - $(pkg-config --cflags --libs gdk-x11-3.0) <<'C'
#include <gdk/gdkx.h>
#include <stdlib.h>
int main(int argc, char **argv) {
    gdk_init(&argc, &argv);
    GdkWindow *w = gdk_x11_window_foreign_new_for_display(
        gdk_display_get_default(), strtoul(argv[1], NULL, 10));
    if (!w) return 1;
    GdkPixbuf *picture = gdk_pixbuf_get_from_window(
        w, 0, 0, gdk_window_get_width(w), gdk_window_get_height(w));
    return !picture || !gdk_pixbuf_save(picture, argv[2], "png", NULL, NULL);
}
C
cat > "$XDG_CONFIG_HOME/madedit-nova/madedit-nova.cfg" <<'PROFILE'
[MadEdit]
WindowWidth=984
WindowHeight=530
TextFontSize=11
ShowSpaceChar=0
ShowEndOfLine=0
ShowTabChar=0
DisplayLineNumber=1
IncrementalDiff=1
Minimap=1
ColourMinimap=1
AutoFold=1
[KeyBindings]
F4= * menuOpenProject
F9= * menuOptions
Ctrl-8= * menuSideBar
Ctrl-9= * menuDarkTheme
PROFILE

window() {
    timeout 7 xdotool search --sync --onlyvisible --limit 1 --name "$1"
}
keys() {
    xdotool key --delay 130 "$@"
}
focus() {
    xdotool windowfocus --sync "$1"
    sleep .2
}
shot() {
    sleep .5
    "$work/grab" "$1" "$out/$2.png"
    echo "Captured $2"
}
"$2/madedit-nova" "$work/demo/src/report.py" &
pid=$!
main=$(window '^MadEdit Nova - .*report[.]py')
focus "$main"
keys F4
focus "$(window '^Open Project$')"
keys ctrl+l
xdotool type --delay 13 "$work/demo/demo.mad-project"
keys Return
sleep .8
focus "$main"
keys ctrl+8 ctrl+shift+p
panel=$(window '^Command Palette$')
focus "$panel"
xdotool type 'goto'
shot "$panel" palette
keys Return
panel=$(window '^Goto Anything$')
focus "$panel"
xdotool type --delay 80 '@report'
shot "$panel" symbol
keys Return
sleep .4
focus "$main"
keys ctrl+Home ctrl+g
focus "$(window '^Go To Line$')"
keys 6 Return
focus "$main"
keys Home Right Right Right Right Right ctrl+d ctrl+d
shot "$main" selections
xdotool type 'subtotal'
sleep .5
keys Escape ctrl+w ctrl+9 ctrl+alt+2 ctrl+Home ctrl+g
focus "$(window '^Go To Line$')"
keys 1 0 Return
focus "$main"
keys ctrl+alt+bracketleft
shot "$main" split
keys ctrl+alt+bracketright ctrl+alt+1 ctrl+9 ctrl+q ctrl+Home F8 alt+F8
preview=$(window '^Preview Change$')
shot "$preview" change
focus "$preview"
keys Escape
focus "$main"
keys Escape ctrl+Home ctrl+f
search=$(window "^Search$")
focus "$search"
keys ctrl+a
xdotool type --delay 60 items
shot "$search" search
keys ctrl+Return
sleep .4
focus "$main"
keys r
shot "$main" batch
keys ctrl+z Escape alt+3 ctrl+Home
shot "$main" hex
keys alt+1 F9
dialog=$(window '^Options$')
focus "$dialog"
xdotool windowsize "$dialog" 810 594
keys ctrl+f
xdotool type --delay 50 PerformanceMode
keys ctrl+a BackSpace
shot "$dialog" performance
