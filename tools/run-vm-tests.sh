#!/bin/sh
# Makes build/emu-run/run for tests/emu/interpreter.script: the programs of
# tests/run and what the interpreter writes for them on this computer, which
# tests/run/compare.py has compared with the original. Needs build/mb5.host.
#   wsl sh tools/run-vm-tests.sh
#   powershell ... tools\run-uae.ps1 tests\emu\interpreter.script -Files build\emu-run\run
set -e
to=build/emu-run/run
rm -rf build/emu-run
mkdir -p $to
tool=$PWD/build/mb5.host
cp tests/run/*.bas tests/emu/run/* $to
for t in first arith format blocks; do cp tests/amigabasic/$t.bas $to; done
cd $to
for f in *.bas; do
    case $f in chain[2-9].bas|screen.bas) continue;; esac
    $tool --run $f >/dev/null 2>&1 </dev/null
    echo "MB5TEST:build/mb5 <NIL: >NIL: --run $f" >>all.script
done
for f in *.out; do mv $f ${f%.out}.expected; done
find . -type f ! -name '*.bas' ! -name '*.expected' ! -name '*.script' ! -name direct.txt -exec rm {} +
ls
