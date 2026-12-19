#!/bin/sh
set -eu
for tool in xvfb-run Xvfb xauth; do
    command -v "$tool" >/dev/null || exit 77
done

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export HOME="$work" XDG_CONFIG_HOME="$work/config" XDG_DATA_HOME="$work/data"
export GDK_BACKEND=x11 LC_ALL=C.UTF-8
cmake --install . --prefix "$work/app" >/dev/null
cp ./madedit-integration "$work/app/"
cd "$work/app"
xvfb-run -a ./madedit-integration
