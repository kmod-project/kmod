#!/usr/bin/env bash
# SPDX-License-Identifier: LGPL-2.1-or-later
#
# SPDX-FileCopyrightText: 2026 Polly Labs <pollychen.lab@gmail.com>

set -euo pipefail

if [[ $# -ne 2 ]]; then
    echo "Usage: $0 BASE_SHA HEAD_SHA" >&2
    exit 2
fi

base_sha=$1
head_sha=$2
# Use the current target tip so commits that have already landed there are not
# checked again when the target branch advances after the PR was opened.
commit_range="$base_sha..$head_sha"
if [[ "$base_sha" =~ ^0+$ ]]; then
    commit_range=$head_sha
fi

# Dependabot uses different canonical emails for its commit author and trailer.
dependabot_author='dependabot[bot] <49699333+dependabot[bot]@users.noreply.github.com>'
dependabot_signoff='dependabot[bot] <support@github.com>'

check_commits() {
    local IFS=$'\n'
    local commit_data commit author trailer committer link found commit_count=0

    while read -r -d '' commit_data; do
        commit_count=$((commit_count + 1))
        {
            read -r commit
            read -r author
            printf 'Checking commit %s by %s\n' "$commit" "$author"

            found=0
            while read -r trailer; do
                if [[ "$author" == "$trailer" ]] || \
                    [[ "$author" == "$dependabot_author" && "$trailer" == "$dependabot_signoff" ]]; then
                    found=1
                    break
                fi
            done

            if ((found == 0)); then
                echo "::error::Commit $commit is missing a matching Signed-off-by trailer for $author"
                return 1
            fi

            if [[ ${CHECK_LINK_TRAILERS:-false} == true ]]; then
                # Committer metadata is not authenticated; this is a lint check.
                committer=$(git show -s --format='%cn <%ce>' "$commit")
                link=$(git show -s --format='%(trailers:key=Link)' "$commit")
                if [[ -n $link && $committer != 'Lucas De Marchi <demarchi@kernel.org>' ]]; then
                    echo "::error::Commit $commit has a Link trailer; use Reference instead"
                    return 1
                fi
            fi
        } <<<"$commit_data"
    done < <(git log --reverse -z \
        --format='%H%n%an <%ae>%n%(trailers:key=Signed-off-by,valueonly)' \
        "$commit_range")

    if ((commit_count == 0)); then
        echo "::error::No pull request commits found"
        return 1
    fi
}

check_commits
