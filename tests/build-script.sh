#!/usr/bin/env bash
# Check orchestration without downloading sources or invoking a compiler.
set -euo pipefail
[[ $(uname -s) == Linux ]] || exit 77
root=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$root/build"
work=$(mktemp -d "$root/build/script-test.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/scripts" "$work/bin" "$work/tests"
cp "$root/scripts/build.sh" "$root/scripts/version.py" "$work/scripts/"
cp "$root/VERSION" "$work/"
cp "$root/tests/windows7-runtime.sh" "$root/tests/windows7-imports.txt" "$work/tests/"
cd "$work"
export PATH="$work/bin:$PATH" WX_SOURCE_DIR="$work/wx" TRACE="$work/trace"
unset JOBS OSXCROSS_CMAKE MACOS_ARCH BOOST_INCLUDE_DIR

cat >scripts/debian10.py <<'STUB'
import sys
print(sys.argv[1] + "/buster")
STUB

cat >tests/debian10-runtime.sh <<'STUB'
#!/usr/bin/env bash
set -eu
[[ $1 == "$PWD/build/deps/buster" ]]
[[ $2 == "$PWD/build/linux-debian10-x86_64/madedit-nova" ]]
exit 31
STUB
chmod +x tests/debian10-runtime.sh

cat >bin/cmake <<'STUB'
#!/usr/bin/env bash
set -eu
echo "$*" >> "$TRACE"
[[ $TMPDIR == "$PWD/build/tmp" ]]
[[ $CMAKE_BUILD_PARALLEL_LEVEL == 1 && $MAKEFLAGS == -j1 ]]
[[ $(ps -o ni= -p $$) -ge 15 ]]
case "$1" in
    -S)
        if [[ $* == *-DMADEDIT_TARGET=Windows* ]]; then
            [[ $* == *"-DCMAKE_TOOLCHAIN_FILE=$PWD/cmake/mingw64.cmake"* ]]
            exit
        fi
        [[ $* == *-DMADEDIT_TARGET=Linux* ]]
        if [[ $(uname -m) == x86_64 ]]; then
            [[ $* == *"-DCMAKE_SYSROOT=$PWD/build/deps/buster"* ]]
            [[ $* == *"-DCMAKE_TOOLCHAIN_FILE=$PWD/cmake/debian10.cmake"* ]]
            [[ $* == *"-DBOOST_INCLUDE_DIR=$PWD/build/deps/buster/usr/include"* ]]
        fi
        ;;
    --build)
        [[ ${*:3} == '--target madedit-nova -j1' ]]
        exit "${BUILD_EXIT:-23}"
        ;;
    *) exit 99 ;;
esac
STUB
chmod +x bin/cmake

expect_status() {
    local expected=$1 actual=0
    shift
    "$@" >output 2>&1 || actual=$?
    if [[ $actual != "$expected" ]]; then
        cat output >&2
        echo "Expected exit $expected, got $actual" >&2
        exit 1
    fi
}

expect_status 2 env MADEDIT_TEST_BUILD=0 MADEDIT_VERSION=invalid scripts/build.sh linux
grep -q 'conflicts with VERSION' output
expect_status 2 env JOBS=2 scripts/build.sh
expect_status 2 scripts/build.sh linux unknown
expect_status 1 env MACOS_ARCH=unknown scripts/build.sh macos
expect_status 1 flock build/.compile.lock scripts/build.sh linux
grep -q 'Another build is active' output
[[ ! -e $TRACE ]]

# Even with reversed arguments, run Linux first and stop on its first error.
expect_status 23 scripts/build.sh macos windows linux
[[ $(wc -l < "$TRACE") -eq 2 ]]
[[ $(grep '^Building ' output) == 'Building linux' ]]
[[ ! -e dist ]]

# An incompatible Linux build must never reach cmake --install.
if [[ $(uname -m) == x86_64 ]]; then
    expect_status 31 env BUILD_EXIT=0 scripts/build.sh linux
    [[ $(wc -l < "$TRACE") -eq 4 ]]
fi

# Exercise both binutils import formats without requiring a Windows toolchain.
for tool in gcc g++ windres strip; do
    ln -s /bin/false "bin/x86_64-w64-mingw32-$tool"
done
cat >bin/x86_64-w64-mingw32-objdump <<'STUB'
#!/usr/bin/env bash
[[ $1 == -p && $2 == "$PWD/build/windows-x86_64/MadEditNova.exe" ]] || exit 99
cat "$2"
STUB
chmod +x bin/x86_64-w64-mingw32-objdump
mkdir -p build/windows-x86_64
exe=$PWD/build/windows-x86_64/MadEditNova.exe
cat >image <<'IMAGE'
MadEditNova.exe: file format pei-x86-64
MajorOSystemVersion 6
MinorOSystemVersion 1
MajorSubsystemVersion 6
MinorSubsystemVersion 1
Subsystem 00000002 (Windows GUI)
DLL Name: KERNEL32.dll
    vma: Ordinal Hint Member-Name Bound-To
    008830e0 <none> 0001 GetLastError

DLL Name: USER32.dll
    vma: Hint/Ord Member-Name Bound-To
    008830e8 12 MessageBoxW

IMAGE
cp image "$exe"
expect_status 0 tests/windows7-runtime.sh "$exe"
sed 's/MinorSubsystemVersion 1/MinorSubsystemVersion 2/' image >"$exe"
expect_status 1 tests/windows7-runtime.sh "$exe"
sed 's/USER32.dll/unknown.dll/' image >"$exe"
expect_status 1 tests/windows7-runtime.sh "$exe"
sed 's/<none>/0002/' image >"$exe"
expect_status 1 tests/windows7-runtime.sh "$exe"
sed 's/GetLastError/GetSystemTimePreciseAsFileTime/' image >"$exe"
expect_status 1 env BUILD_EXIT=0 scripts/build.sh windows
grep -q 'unreviewed import kernel32.dll!GetSystemTimePreciseAsFileTime' output
! grep -q -- '--install' "$TRACE"

# Verify that the bundle and executable names survive the shell as one path.
cat >bin/mac-cmake <<'STUB'
#!/usr/bin/env bash
set -eu
case "$1" in
    -S) [[ $* == *-DMADEDIT_TARGET=Darwin* ]] ;;
    --build) [[ ${*:3} == '--target madedit-nova -j1' ]] ;;
    --install)
        [[ $3 == --prefix ]]
        mkdir -p "$4/MadEdit Nova.app/Contents/MacOS"
        touch "$4/MadEdit Nova.app/Contents/MacOS/MadEdit Nova"
        ;;
    *) exit 99 ;;
esac
STUB
cat >bin/file <<'STUB'
#!/usr/bin/env bash
set -eu
[[ $# == 2 && $1 == -b && -f $2 ]]
echo "Mach-O 64-bit executable $MACOS_ARCH"
STUB
chmod +x bin/mac-cmake bin/file
for arch in arm64 x86_64; do
    expect_status 0 env OSXCROSS_CMAKE=mac-cmake MACOS_ARCH="$arch" scripts/build.sh macos
done
