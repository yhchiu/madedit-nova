#!/bin/sh
# Supply a package directory. Only exercise the launcher in a private X server.
set -eu
if [ "${1-}" != --inside ]; then
    for tool in Xvfb xvfb-run xdotool xauth timeout; do
        command -v "$tool" >/dev/null || exit 77
    done
    exec xvfb-run -a timeout 40 sh "$0" --inside "$1"
fi
work=$(mktemp -d)
export HOME="$work" XDG_CONFIG_HOME="$work/config" XDG_DATA_HOME="$work/data"
export XDG_STATE_HOME="$HOME/state" XDG_CACHE_HOME="$HOME/cache" XDG_RUNTIME_DIR="$HOME/run"
export XDG_CONFIG_DIRS="$HOME/system/config" XDG_DATA_DIRS="$HOME/system/share:/usr/share"
mkdir -m 700 -p "$XDG_RUNTIME_DIR"
export GDK_BACKEND=x11 LC_ALL=C.UTF-8 PATH="$work:$PATH"
app="$work/Manual 說明"
trap 'if [ -n "${pid-}" ]; then kill "$pid" 2>/dev/null || :; fi; rm -rf "$work"' EXIT
mkdir -p "$app" "$XDG_CONFIG_HOME/madedit-nova"
cp -R "$2/madedit-nova" "$2/help" "$app/"
cat > "$work/xdg-open" <<'LAUNCH'
#!/bin/sh
[ "$#" = 1 ] && [ -f "$1" ] && printf '%s\n' "$1" >> "$HOME/opened"
LAUNCH
chmod +x "$work/xdg-open"
cd "$work"
# A local file in the working directory must never shadow the package.
mkdir -p help/en
touch help/en/index.html
start() {
    "$app/madedit-nova" &
    pid=$!
    main=$(xdotool search --sync --onlyvisible --limit 1 --name '^MadEdit Nova')
    xdotool windowfocus --sync "$main"
    sleep .3
}
start
xdotool key --delay 120 alt+h a
about=$(xdotool search --sync --onlyvisible --limit 1 --name '^About MadEdit Nova$')
xdotool windowfocus "$about" key Return
xdotool windowfocus --sync "$main"
xdotool key F1
timeout 6 sh -c 'until test -s opened; do sleep .1; done'
xdotool key --delay 120 alt+h u
timeout 6 sh -c 'until test "$(wc -l < opened)" -eq 2; do sleep .1; done'
printf '%s\n' "$app/help/en/index.html" "$app/help/en/index.html" | cmp - opened
mv "$app/help" "$app/hidden"
xdotool key F1
dialog=$(xdotool search --sync --onlyvisible --limit 1 --name '^User Manual$')
xdotool windowfocus "$dialog" key Return
sleep .3
xdotool windowfocus "$main" key --delay 100 alt+f x
wait "$pid"
pid=
printf '[KeyBindings]\nF1= * menuFind\n' > "$XDG_CONFIG_HOME/madedit-nova/madedit-nova.cfg"
start
xdotool key F1
xdotool search --sync --onlyvisible --limit 1 --name '^Search$' >/dev/null
test "$(wc -l < opened)" -eq 2
