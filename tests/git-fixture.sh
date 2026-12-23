#!/bin/sh
# Create a disposable worktree with independent index and disk changes.
set -eu
unset GIT_DIR GIT_WORK_TREE GIT_INDEX_FILE
export GIT_CONFIG_NOSYSTEM=1
git init -q -b feature "$1"
cd "$1"
git config user.name Fixture
git config user.email test@local.example
git config core.autocrlf false
mkdir nested
printf 'ignored/\n*.log\n' > .gitignore
printf 'before\nsame\n' > versions.txt
printf 'base\n' > conflict.txt
printf 'gone\n' > nested/deleted.txt
printf 'keep\n' > clean.txt
printf 'versions.txt filter=fixture\n' > .gitattributes
git add .
git commit -qm initial
git checkout -qb other
printf 'other\n' > conflict.txt
git commit -qam other
git checkout -q feature
printf 'feature\n' > conflict.txt
git commit -qam feature
if git merge other >/dev/null 2>&1; then exit 1; fi
git rm -q nested/deleted.txt
mkdir -p nested
printf 'index\nsame\n' > versions.txt
printf 'added\n' > nested/added.txt
git add versions.txt nested/added.txt
printf 'disk\nsame\n' > versions.txt
printf 'new\n' > '新 file.txt'
mkdir ignored
printf 'skip\n' > ignored/child.txt
printf 'log\n' > example.log
# Git may run a clean driver just to check a changed working-tree file.
git config filter.fixture.clean 'tee filter-called'
git config filter.fixture.required true
