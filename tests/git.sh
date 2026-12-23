#!/bin/sh
set -eu
command -v git >/dev/null || exit 77
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export HOME="$work" GIT_CONFIG_NOSYSTEM=1 LC_ALL=C.UTF-8
unset GIT_DIR GIT_WORK_TREE GIT_INDEX_FILE
sh "$(dirname "$0")/git-fixture.sh" "$work/changes"
"$1" "$work/changes" "$work" changes
test ! -e "$work/changes/filter-called"
test "$(git -C "$work/changes" config filter.fixture.required)" = true
repo="$work/資料 & space"
git init -q -b fresh "$repo"
mkdir "$repo/nested"
"$1" "$repo" "$work" fresh
git -C "$repo" -c user.name=Fixture -c user.email=test@local.example commit -qm base --allow-empty
git -C "$repo" worktree add -q --detach "$work/linked"
mkdir "$work/linked/nested"
"$1" "$work/linked" "$work" detached
