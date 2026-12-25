#!/usr/bin/env bash
# Force relocation with Buster's loader and reject any resolution on the host.
set -euo pipefail
export LC_ALL=C
root=${1:?Debian 10 sysroot required}
program=${2:?Linux executable required}
lib=$root/lib/x86_64-linux-gnu
loader=$lib/ld-linux-x86-64.so.2

dynamic=$(readelf -dW "$program")
if grep -Eq 'NEEDED.*\[(libstdc\+\+|libgcc_s|libwx_|libtiff\.so\.5)|\((RPATH|RUNPATH)\)' <<<"$dynamic"; then
    echo 'Unexpected shared C++ runtime, wxWidgets, legacy libtiff or library search path' >&2
    exit 1
fi

# LD_TRACE_LOADED_OBJECTS can return success despite missing versions or symbols.
# Accept only the expected resolved paths and the kernel-provided vDSO.
unset LD_PRELOAD LD_LIBRARY_PATH LD_AUDIT
LD_TRACE_LOADED_OBJECTS=1 LD_WARN=1 LD_BIND_NOW=1 \
    "$loader" --inhibit-cache --library-path "$lib:$root/usr/lib/x86_64-linux-gnu" \
    "$program" 2>&1 | awk -v root="$root/" '
    $1 == "linux-vdso.so.1" {next}
    $2 == "=>" && index($0, "=> " root) {if ($1 == "libc.so.6") libc = 1; next}
    index($0, root) && $NF ~ /^\(0x[0-9a-f]+\)$/ && $0 !~ /=>/ {next}
    {print > "/dev/stderr"; failed = 1}
    END {exit failed || !libc}'
