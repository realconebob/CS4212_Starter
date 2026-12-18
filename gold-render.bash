#!/usr/bin/env -S bash

set -euo pipefail

SOMEWHAT_REALDIR="$(realpath "$0")"
FILENAME="${SOMEWHAT_REALDIR##*/}"
PATHTO="${SOMEWHAT_REALDIR/$FILENAME/}"

function runInLocal() {
    if [[ "$(pwd)/" != "$PATHTO" ]]; then
        (cd "$PATHTO" && bash "$FILENAME")
        exit $?
    fi

    return 0
}

function buildAndRun() {
    make o3
    cd ./buildO3/test_snippets/
    ./ts_gold -i ../../scenes/gold-scene.json -o gold_out.png -w 2500 -a 1 -v 20 -d 25 -s 6

    return $?
}

runInLocal && buildAndRun
exit $?
