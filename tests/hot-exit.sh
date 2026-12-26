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
    mkdir -p "$HOME"
}
run() {
    echo "Hot Exit $1"
    MADEDIT_TEST_STEP=$1 ./madedit-hot-exit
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
printf invalid > "$HOME/.madedit/session/tabs.bin"
run corrupt
profile recovery
run recovery-seed
printf edit > original.txt
run recovery-reopen
run both-seed
run both-reopen
