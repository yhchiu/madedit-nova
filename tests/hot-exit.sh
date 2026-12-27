#!/bin/sh
set -eu
if [ "${1-}" != --in-xvfb ]; then
    for tool in xvfb-run Xvfb xauth timeout; do
        command -v "$tool" >/dev/null || exit 77
    done
    exec xvfb-run -a timeout 90 "$0" --in-xvfb
fi

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export GDK_BACKEND=x11 LC_ALL=C.UTF-8
cmake --install . --prefix "$work/app" >/dev/null
cp ./madedit-hot-exit "$work/app/"
cd "$work/app"
profile() {
    export HOME="$work/$1"
    export XDG_CONFIG_HOME="$HOME/config" XDG_DATA_HOME="$HOME/data"
    export XDG_STATE_HOME="$HOME/state" XDG_CACHE_HOME="$HOME/cache" XDG_RUNTIME_DIR="$HOME/run"
    export XDG_CONFIG_DIRS="$HOME/system/config" XDG_DATA_DIRS="$HOME/system/share:/usr/share"
    mkdir -m 700 -p "$XDG_RUNTIME_DIR"
    export MADEDIT_TEST_PROFILE="$XDG_STATE_HOME/madedit-nova"
}
run() {
    echo "Hot Exit $1"
    MADEDIT_TEST_STEP=$1 "$work/app/madedit-hot-exit"
}
profile first
run disabled
run private
run seed
run reopen
# Same size and modification time, externally changed while closed.
touch -r original.txt stamp
printf edit > original.txt
touch -r stamp original.txt
run conflict
run disabled
profile removed
run seed
rm original.txt
run missing
profile external
run seed
run external
run conflict
profile damaged
run seed
printf invalid > "$MADEDIT_TEST_PROFILE/session/tabs.bin"
run corrupt
profile recovery
run recovery-seed
printf edit > original.txt
run recovery-reopen
run both-seed
# Upgrade real, matching Hot Exit and recovery batches left by a crash.
# Reopening must reconcile the newer edits and keep the old bytes intact.
mv "$MADEDIT_TEST_PROFILE" "$HOME/.madedit-nova"
mv "$XDG_CONFIG_HOME/madedit-nova/madedit-nova.cfg" "$HOME/.madedit-nova/"
cp -R "$HOME/.madedit-nova" "$work/before-upgrade"
run both-reopen
run after-upgrade
diff -r "$work/before-upgrade" "$HOME/.madedit-nova"
test -z "$(find "$MADEDIT_TEST_PROFILE/recovery" -name 'draft-*.bin' -print -quit)"

# Run the very same binary from a different working directory. The portable
# copy must ignore both host profiles, including old settings and drafts.
profile portable
cd "$HOME"
test ! -e "$work/app/data"
mkdir -p .madedit .madedit-nova "$XDG_CONFIG_HOME/madedit-nova"
printf '[MadEdit]\nHotExit=1\n' > .madedit/madedit.cfg
cp .madedit/madedit.cfg .madedit-nova/madedit-nova.cfg
cp .madedit/madedit.cfg "$XDG_CONFIG_HOME/madedit-nova/madedit-nova.cfg"
touch "$work/app/madedit-nova.portable"
export MADEDIT_TEST_PROFILE="$work/app/data/madedit-nova"
run recovery-seed
test -s "$MADEDIT_TEST_PROFILE/madedit-nova.cfg"
test -d "$MADEDIT_TEST_PROFILE/recovery"
printf edit > original.txt
run recovery-reopen
test -s "$MADEDIT_TEST_PROFILE/session/tabs.bin"
run both-seed
run both-reopen
test -s "$MADEDIT_TEST_PROFILE/cache/FontWidth.dat"
test ! -e "$MADEDIT_TEST_PROFILE/FontWidth.dat"
test ! -e "$XDG_DATA_HOME/madedit-nova"
test ! -e "$XDG_STATE_HOME/madedit-nova"
test ! -e "$XDG_CACHE_HOME/madedit-nova"
test ! -e "$XDG_RUNTIME_DIR/madedit-nova"
cmp .madedit/madedit.cfg "$XDG_CONFIG_HOME/madedit-nova/madedit-nova.cfg"
test ! -e .madedit-nova/FontWidth.dat
test ! -e .madedit-nova/session
test ! -e .madedit-nova/recovery
cmp .madedit/madedit.cfg .madedit-nova/madedit-nova.cfg
