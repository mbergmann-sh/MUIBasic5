#!/bin/sh
# Runs build/mb5.host --check over the program collections in local/ (not in
# the repository) and prints how many were accepted. Needs "make test-host".
# Windows: wsl sh tests/core/corpus.sh
ACE=${ACE:-local/ace301-src/ACEBasic-3.0.1}

check() {
    good=0; bad=0
    while IFS= read -r f; do
        if out=$(build/mb5.host -I "$ACE/include" --check "$f" 2>&1); then
            good=$((good + 1))
        else
            bad=$((bad + 1))
            [ "$2" = quiet ] || printf '%s\n' "$out" | head -n 2
        fi
    done
    echo "== $1: $good accepted, $bad refused"
}

find "$ACE/verify/tests/cases" -name '*.b' | grep -v /errors/ | sort | check "ACE tests"
find "$ACE/verify/tests/cases/errors" -name '*.b' | sort | check "ACE error tests" quiet
find "$ACE/examples" "$ACE/submods" "$ACE/utils" -iname '*.b' | sort | check "ACE programs"
find local/test/tokpairs -name '*.tok' | sort | check "AmigaBASIC demos"
