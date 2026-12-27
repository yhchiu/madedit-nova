#!/usr/bin/env bash
# Build MadEdit Nova on Linux or macOS, with at most one compiler at a time.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
host=$(uname -s)
arch=$(uname -m)
JOBS=${JOBS:-1}
version=3.4.0
checksum=e23668b201f7be4379db70006e307414657a1739300c3720f5915947533031f9
deps="$root/build/deps"
wx="${WX_SOURCE_DIR:-$deps/wxWidgets-$version}"

usage() {
    echo "Usage: $0 [all | linux | windows | macos] ..."
    echo "Linux builds all targets by default. On macOS the default is macos."
    echo "Set WX_SOURCE_DIR, BOOST_INCLUDE_DIR, MACOS_ARCH or OSXCROSS_CMAKE as needed."
}

require() {
    local tool
    for tool in "$@"; do
        command -v "$tool" >/dev/null || { echo "Missing tool: $tool" >&2; return 1; }
    done
}

prepare_wx() (
    local archive="wxWidgets-$version.tar.bz2" digest
    if [[ -n ${WX_SOURCE_DIR:-} || -f "$wx/include/wx/version.h" ]]; then
        return
    fi
    mkdir -p "$deps"
    cd "$deps"
    if [[ ! -f $archive ]]; then
        require curl
        curl -fL -o "$archive.part" \
            "https://github.com/wxWidgets/wxWidgets/releases/download/v$version/$archive"
        mv "$archive.part" "$archive"
    fi
    digest=$(cmake -E sha256sum "$archive")
    if [[ ${digest%% *} != "$checksum" ]]; then
        echo "SHA-256 mismatch for $deps/$archive" >&2
        return 1
    fi
    mkdir -p unpack
    (cd unpack && cmake -E tar xjf "../$archive")
    mv "unpack/wxWidgets-$version" "$wx"
)

check_memory() {
    if [[ $host == Linux ]] && ! awk '/^MemAvailable:/ {ok = $2 >= 2097152} END {exit !ok}' /proc/meminfo; then
        echo "Less than 2 GiB of available RAM. Stopping before compilation." >&2
        return 1
    fi
}

find_osxcross() {
    local cpu=$1
    local directory launcher
    local -a paths
    IFS=: read -r -a paths <<< "$PATH"
    for directory in "${paths[@]}"; do
        for launcher in "$directory/$cpu-apple-darwin"*-cmake; do
            if [[ -x $launcher ]]; then
                echo "$launcher"
                return
            fi
        done
    done
    echo "macOS needs OSXCross ($cpu-apple-darwin*-cmake) and a macOS SDK with AppKit." >&2
    return 1
}

build_target() (
    local target=$1 cpu=$arch cmake=cmake system program format out dir cached kind source=$wx
    local sysroot='' boost=${BOOST_INCLUDE_DIR:-}
    local -a options=(-G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel)
    case "$target" in
        linux)
            [[ $host == Linux ]] || { echo 'Build Linux on a Linux host.' >&2; return 1; }
            system=Linux
            program=madedit-nova
            format='ELF'
            if [[ $cpu == x86_64 ]]; then
                require dpkg-deb curl pkg-config readelf
                check_memory
                sysroot=$(python3 "$root/scripts/debian10.py" "$deps")
                boost=${boost:-$sysroot/usr/include}
                export LD_LIBRARY_PATH="$sysroot/compiler-libs${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
                options+=("-DCMAKE_TOOLCHAIN_FILE=$root/cmake/debian10.cmake"
                          "-DCMAKE_SYSROOT=$sysroot")
            fi
            ;;
        windows)
            require x86_64-w64-mingw32-{gcc,g++,windres,strip,objdump}
            system=Windows
            cpu=x86_64
            options+=("-DCMAKE_TOOLCHAIN_FILE=$root/cmake/mingw64.cmake")
            program=MadEditNova.exe
            format='PE32+*x86-64'
            ;;
        macos)
            system=Darwin
            if [[ $host == Linux ]]; then
                cpu=${MACOS_ARCH:-arm64}
            else
                cpu=${MACOS_ARCH:-$arch}
            fi
            case "$cpu" in
                arm64|x86_64) ;;
                *) echo 'MACOS_ARCH must be arm64 or x86_64.' >&2; return 1 ;;
            esac
            if [[ $host == Linux ]]; then
                cmake=${OSXCROSS_CMAKE:-$(find_osxcross "$cpu")}
                require "$cmake"
            fi
            options+=("-DCMAKE_OSX_ARCHITECTURES=$cpu" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0)
            program="MadEdit Nova.app/Contents/MacOS/MadEdit Nova"
            format="Mach-O*$cpu"
            ;;
    esac
    dir="$root/build/$target-$cpu"
    if [[ -n $sysroot ]]; then dir="$root/build/linux-debian10-$cpu"; fi
    if [[ -n $boost ]]; then options+=("-DBOOST_INCLUDE_DIR=$boost"); fi
    out="$root/dist/$target-$cpu"
    check_memory
    prepare_wx
    # Keep the original path in compiler commands when it names the same
    # source tree through a symlink. Changing it invalidates every wx object.
    if [[ -f $dir/CMakeCache.txt ]]; then
        cached=$(sed -n 's/^WX_SOURCE_DIR:PATH=//p' "$dir/CMakeCache.txt")
        if [[ $cached -ef $wx ]]; then source=$cached; fi
    fi
    "${runner[@]}" "$cmake" -S "$root" -B "$dir" "-DMADEDIT_TARGET=$system" \
        "-DWX_SOURCE_DIR=$source" "${options[@]}"
    check_memory
    "${runner[@]}" "$cmake" --build "$dir" --target madedit-nova -j1
    if [[ -n $sysroot ]]; then
        "$root/tests/debian10-runtime.sh" "$sysroot" "$dir/$program"
    elif [[ $target == windows ]]; then
        "$root/tests/windows7-runtime.sh" "$dir/$program"
    fi
    if [[ $target == macos ]]; then
        "$cmake" --install "$dir" --prefix "$out"
    else
        "$cmake" --install "$dir" --prefix "$out" --strip
    fi
    kind=$(file -b "$out/$program")
    if [[ $kind != $format* ]]; then
        echo "Unexpected executable format for $target: $kind" >&2
        return 1
    fi
    echo "Built $out/$program"
)

if [[ ${1:-} == --help || ${1:-} == -h ]]; then usage; exit 0; fi
if [[ $# == 0 && $host == Darwin ]]; then set -- macos; fi
if [[ $# == 0 || ( $# == 1 && $1 == all ) ]]; then set -- linux windows macos; fi
for target in "$@"; do
    case "$target" in
        linux|windows|macos) ;;
        *) usage >&2; exit 2 ;;
    esac
done
if [[ $JOBS != 1 ]]; then echo "Only JOBS=1 is supported." >&2; exit 2; fi

require cmake ninja file nice python3
python3 "$root/scripts/version.py" get --build >/dev/null
export TMPDIR="$root/build/tmp" CMAKE_BUILD_PARALLEL_LEVEL=1 MAKEFLAGS=-j1
mkdir -p "$TMPDIR"
runner=(nice -n 15)
if [[ $host == Linux ]]; then
    require flock
    exec 9>"$root/build/.compile.lock"
    flock -n 9 || { echo "Another build is active." >&2; exit 1; }
    if command -v systemd-run >/dev/null && systemctl --user show -p Version >/dev/null 2>&1; then
        runner=(systemd-run --user --scope --quiet -p CPUQuota=75% -p MemoryMax=1536M nice -n 15)
    else
        echo "No user systemd manager. Limiting each process to 1536 MiB of virtual memory." >&2
        ulimit -Sv 1572864
    fi
fi

# Process each requested platform once, in a fixed order. Stop on the first error.
for target in linux windows macos; do
    if [[ " $* " == *" $target "* ]]; then
        echo "Building $target"
        build_target "$target"
    fi
done
