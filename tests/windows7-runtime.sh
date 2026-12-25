#!/usr/bin/env bash
# Verify the final image, including startup imports from static libraries.
set -euo pipefail
export LC_ALL=C
program=${1:?Windows executable required}
allow=$(dirname "$0")/windows7-imports.txt

x86_64-w64-mingw32-objdump -p "$program" | awk '
    function reject(message) {
        print "Windows 7 compatibility: " message > "/dev/stderr"
        failed = 1
    }
    NR == FNR {
        if (!NF || /^#/) next
        if (/^[^[:space:]]/) library = tolower($1)
        else for (i = 1; i <= NF; ++i) allowed[library, $i] = 1
        next
    }

    /file format pei-x86-64$/ {amd64 = 1}
    $1 == "MajorOSystemVersion" {os = $2}
    $1 == "MinorOSystemVersion" {osMinor = $2}
    $1 == "MajorSubsystemVersion" {subsys = $2}
    $1 == "MinorSubsystemVersion" {subMinor = $2}
    $1 == "Subsystem" && /Windows GUI/ {gui = 1}

    $1 == "DLL" && $2 == "Name:" {
        dll = tolower($3)
        count = 0
        next
    }
    dll && !NF {
        if (!count) reject("empty import table for " dll)
        dll = ""
        next
    }
    dll && $1 != "vma:" {
        # Recent binutils adds an ordinal column before the hint.
        if (NF == 4 && $2 == "<none>") name = $4
        else if (NF == 3 && $2 ~ /^[[:xdigit:]]+$/) name = $3
        else {
            reject("unrecognized or ordinal import in " dll ": " $0)
            next
        }
        if (!((dll, name) in allowed)) reject("unreviewed import " dll "!" name)
        seen[dll] = 1
        ++count
    }
    END {
        if (!amd64 || !gui || os != 6 || osMinor != 1 || subsys != 6 || subMinor != 1)
            reject("expected an x64 GUI executable with OS and subsystem version 6.1")
        if (!seen["kernel32.dll"] || !seen["user32.dll"] || dll)
            reject("missing or incomplete import table")
        exit failed
    }
' "$allow" -
