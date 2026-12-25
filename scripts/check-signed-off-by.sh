#!/usr/bin/env bash
# SPDX-License-Identifier: LGPL-2.1-or-later
#
# SPDX-FileCopyrightText: 2026 Polly Labs <pollychen.lab@gmail.com>
# SPDX-FileCopyrightText: 2026 Lucas De Marchi <demarchi@kernel.org>

set -euo pipefail

commit_range=${1:-HEAD^..}

check_sob() {
    local -r dependabot_author='dependabot[bot] <49699333+dependabot[bot]@users.noreply.github.com>'
    local -r dependabot_signoff='dependabot[bot] <support@github.com>'
    local -r author="$1"
    local -r trailer="$2"

    if [[ "$author" == "$trailer" ]]; then
            return 0
    fi

    if [[ "$author" == "$dependabot_author" && "$trailer" == "$dependabot_signoff" ]]; then
            return 0
    fi

    return 1
}

check_commits() {
    local IFS=$'\n'
    local commit_data commit author trailer found commit_count=0

    while read -r -d '' commit_data; do
        commit_count=$((commit_count + 1))
        {
            read -r commit
            read -r author
            printf 'Checking commit %s by %s\n' "$commit" "$author"

            found=0
            while read -r trailer; do
                if check_sob "$author" "$trailer"; then
                    found=1
                    break
                fi
            done

            if ((found == 0)); then
                echo "::error::Commit $commit is missing a matching Signed-off-by trailer for $author"
                return 1
            fi
        } <<<"$commit_data"
    done < <(git log --no-merges --reverse -z \
        --format='%H%n%an <%ae>%n%(trailers:key=Signed-off-by,valueonly)' \
        "$commit_range")

    if ((commit_count == 0)); then
        echo "::error::No pull request commits found"
        return 1
    fi
}

check_commits
