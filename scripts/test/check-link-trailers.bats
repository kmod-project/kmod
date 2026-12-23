#!/usr/bin/env bats
# SPDX-License-Identifier: LGPL-2.1-or-later

bats_require_minimum_version 1.5.0
SCRIPT="$BATS_TEST_DIRNAME/../check-signed-off-by.sh"

setup() {
    export GIT_CONFIG_GLOBAL=/dev/null GIT_CONFIG_NOSYSTEM=1
    export GIT_AUTHOR_NAME=test GIT_AUTHOR_EMAIL=test@example.com
    export GIT_COMMITTER_NAME=test GIT_COMMITTER_EMAIL=test@example.com
    export CHECK_LINK_TRAILERS=true
    cd "$BATS_TEST_TMPDIR"
    git init -q repo
    cd repo
    git commit -q --allow-empty -m base
    BASE=$(git rev-parse HEAD)
}

@test "rejects Link and recommends Reference" {
    git commit -q -s --allow-empty -m change -m 'Link: https://example.org'
    run bash "$SCRIPT" "$BASE" HEAD
    [ "$status" -eq 1 ]
    [[ "$output" == *'use Reference instead'* ]]
}

@test "accepts Reference and commits without trailers" {
    git commit -q -s --allow-empty -m first
    git commit -q -s --allow-empty -m second -m 'Reference: https://example.org'
    run bash "$SCRIPT" "$BASE" HEAD
    [ "$status" -eq 0 ]
}

@test "allows a Link with Lucas's committer metadata" {
    export GIT_COMMITTER_NAME='Lucas De Marchi' GIT_COMMITTER_EMAIL=demarchi@kernel.org
    git commit -q --allow-empty -m change -m 'Link: https://example.org' -m 'Signed-off-by: test <test@example.com>'
    run bash "$SCRIPT" "$BASE" HEAD
    [ "$status" -eq 0 ]
}

@test "checks each commit, not just the head" {
    git commit -q -s --allow-empty -m first -m 'Link: https://example.org'
    git commit -q -s --allow-empty -m second
    run bash "$SCRIPT" "$BASE" HEAD
    [ "$status" -eq 1 ]
}

@test "push checks do not reject Link trailers" {
    export CHECK_LINK_TRAILERS=false
    git commit -q -s --allow-empty -m change -m 'Link: https://example.org'
    run bash "$SCRIPT" "$BASE" HEAD
    [ "$status" -eq 0 ]
}

@test "rejects an empty range" {
    run bash "$SCRIPT" "$BASE" HEAD
    [ "$status" -eq 1 ]
    [[ "$output" == *'No pull request commits found'* ]]
}
