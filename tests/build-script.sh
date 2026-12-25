#!/usr/bin/env bash
# Check orchestration without downloading sources or invoking a compiler.
set -euo pipefail
[[ $(uname -s) == Linux ]] || exit 77
root=$(cd "$(dirname "$0")/.." && pwd)
mkdir -p "$root/build"
work=$(mktemp -d "$root/build/script-test.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/scripts" "$work/bin" "$work/tests"
cp "$root/scripts/build.sh" "$work/scripts/"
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
[[ $2 == "$PWD/build/linux-debian10-x86_64/madedit" ]]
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
        [[ $* == *-DMADEDIT_TARGET=Linux* ]]
        if [[ $(uname -m) == x86_64 ]]; then
            [[ $* == *"-DCMAKE_SYSROOT=$PWD/build/deps/buster"* ]]
            [[ $* == *"-DCMAKE_TOOLCHAIN_FILE=$PWD/cmake/debian10.cmake"* ]]
            [[ $* == *"-DBOOST_INCLUDE_DIR=$PWD/build/deps/buster/usr/include"* ]]
        fi
        ;;
    --build)
        [[ ${*:3} == '--target madedit -j1' ]]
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
