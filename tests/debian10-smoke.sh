#!/usr/bin/env bash
# Run the installed editor with the same Buster libraries as the release check.
set -euo pipefail
root=${1:?Debian 10 sysroot required}
tests=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d "$PWD/buster-test.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
cmake --install . --prefix "$work" --strip >/dev/null
cd "$work"
mv madedit-nova madedit-nova.bin
# wxStandardPaths uses /proc/self/exe. Keep the loader next to syntax and locale.
cp "$root/lib/x86_64-linux-gnu/ld-linux-x86-64.so.2" ./loader
export BUSTER_LIB="$root/usr/lib/x86_64-linux-gnu"
export BUSTER_SEARCH="$root/lib/x86_64-linux-gnu:$BUSTER_LIB"
pixbuf="$BUSTER_LIB/gdk-pixbuf-2.0"
GDK_PIXBUF_MODULEDIR="$pixbuf/2.10.0/loaders" ./loader --inhibit-cache \
    --library-path "$BUSTER_SEARCH" "$pixbuf/gdk-pixbuf-query-loaders" >loaders.cache

cat >madedit-nova <<'WRAPPER'
#!/bin/sh
export GDK_PIXBUF_MODULE_FILE="$PWD/loaders.cache" GCONV_PATH="$BUSTER_LIB/gconv"
export GIO_MODULE_DIR="$BUSTER_LIB/gio/modules" GSETTINGS_BACKEND=memory
# Avoid mixing host OpenGL drivers with the older GTK runtime.
export GDK_GL=disable
export LD_BIND_NOW=1 GIO_USE_VFS=local NO_AT_BRIDGE=1
exec ./loader --inhibit-cache --library-path "$BUSTER_SEARCH" ./madedit-nova.bin "$@"
WRAPPER
chmod +x madedit-nova
"$tests/wxgtk-smoke.sh" --single-compose
