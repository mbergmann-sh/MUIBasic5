#!/bin/sh
# DOUBLE and SINGLE without FPU: the same results as on this computer?
#   make soft-test    (Windows), then    wsl sh tests/run/soft.sh
VAMOS=${VAMOS:-$HOME/amitools-venv/bin/vamos}
cc -O0 -std=c99 -ffp-contract=off -o build/soft.host tests/core/soft.c -lm || exit 20
cd build || exit 20
./soft.host soft.want "${1:-20000}"
for cpu in 68000 68020; do
    "$VAMOS" -C $cpu -V "root:$PWD" -- soft.$cpu soft.got "${1:-20000}" </dev/null
    if cmp soft.want soft.got; then
        echo "soft $cpu: good"
    else
        echo "soft $cpu: WRONG"
    fi
done
