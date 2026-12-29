#!/bin/sh
set -eu
for tool in xvfb-run Xvfb xauth; do
    command -v "$tool" >/dev/null || exit 77
done

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export HOME="$work" XDG_CONFIG_HOME="$work/config" XDG_DATA_HOME="$work/data"
export XDG_STATE_HOME="$HOME/state" XDG_CACHE_HOME="$HOME/cache" XDG_RUNTIME_DIR="$HOME/run"
export XDG_CONFIG_DIRS="$HOME/system/config" XDG_DATA_DIRS="$HOME/system/share:/usr/share"
mkdir -m 700 -p "$XDG_RUNTIME_DIR"
export GDK_BACKEND=x11 LC_ALL=C.UTF-8
cmake --install . --prefix "$work/app" >/dev/null
cp -R "$(dirname "$0")/../docs/manual/examples" "$work/app/"
cp ./madedit-integration "$work/app/"
cp "$(dirname "$0")/../madedit-nova.xpm" "$work/app/"
cp "$(dirname "$0")/../images/madedit-nova-menu.xpm" "$work/app/"
if command -v git >/dev/null; then
    sh "$(dirname "$0")/git-fixture.sh" "$work/app/git-project"
fi
tests=$(cd "$(dirname "$0")" && pwd)
cd "$work/app"
if [ "${1:-}" = syntax-extra ]; then
    MADEDIT_SYNTAX_EXTRA=1 xvfb-run -a ./madedit-integration
    exit 0
fi
if [ "${1:-}" = syntax ]; then
    export MADEDIT_SYNTAX_CASES=1
    mkdir build-files
    cp "$tests/../CMakeLists.txt" "$tests/../cmake/mingw64.cmake" build-files/
    cp "$tests/syntax-cases.tsv" .
    printf '%s\n' 'Title=Script Test' 'Lexer=script' 'DirectiveColor=Navy' 'CommentColor=Teal' 'StringColor=Red' > syntax/syntax_script_test.syn
    printf '%s\n' 'Title=Range Test' 'Lexer=script' 'CustomRange=1 < > F8F8F8' > syntax/syntax_range_test.syn
    echo 'mix syntax_script_test.syn' >> syntax/extension.list
    python3 -c 'from pathlib import Path
print("personal.ini\tINI\t" + Path("examples/personal.ini").read_text().replace("\n", "\\n"))' >> syntax-cases.tsv
    python3 -c 'import plistlib; open("binary.plist", "wb").write(plistlib.dumps({"a": 1}, fmt=plistlib.FMT_BINARY))'
    xvfb-run -a ./madedit-integration
    mkdir -p "$XDG_DATA_HOME/madedit-nova/syntax"
    printf '%s\n' 'swift syntax_python.syn' 'dart syntax_python.syn' 'inl syntax_python.syn' 'ini syntax_python.syn' 'json syntax_json.syn' 'jshtml syntax_js_html.syn' > "$XDG_DATA_HOME/madedit-nova/syntax/extension.list"
    echo 'Gemfile syntax_python.syn' > "$XDG_DATA_HOME/madedit-nova/syntax/filename.list"
    printf '%s\n' 'bin/bash syntax_python.syn' '@echo syntax_batch.syn' > "$XDG_DATA_HOME/madedit-nova/syntax/firstline.list"
    python3 - "$XDG_DATA_HOME/madedit-nova/syntax" <<'PYTHON'
from pathlib import Path
import sys
for i in range(145):
    (Path(sys.argv[1]) / f"syntax_extra{i}.syn").write_text(f"Title=ZZ & Example {i:03d}\n")
PYTHON
    mkdir overrides
    cd overrides
    export XDG_CONFIG_HOME="$work/override-config"
    printf 'api.inl\tPython\tpass\nuser.ini\tPython\tpass\nweb.jshtml\tJavaScript in HTML\t<main><!-- async function f() {} -->\t6:main\t1:async\n' > syntax-cases.tsv
    printf 'tsconfig.json\tJSON\t{}\nGemfile\tPython\tpass\ncustom\tPython\t#!/bin/bash\n' >> syntax-cases.tsv
    printf 'app.swift\tPython\tpass\napp.dart\tPython\tpass\nlegacy\tDOS Batch\t@echo off\n' >> syntax-cases.tsv
    MADEDIT_EXTRA_SYNTAX=1 xvfb-run -a ../madedit-integration
    cd ..
    mkdir portable
    cp syntax-cases.tsv portable/
    touch madedit-nova.portable
    cd portable
    xvfb-run -a ../madedit-integration
    exit 0
fi
xvfb-run -a ./madedit-integration
python3 "$tests/manual.py" --keys factory-keys.tsv
