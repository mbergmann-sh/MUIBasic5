#!/bin/sh
# Makes build/emu-run/graph for tests/emu/graphics.script.
#   wsl sh tools/run-graphics-tests.sh
#   powershell ... tools\run-uae.ps1 tests\emu\graphics.script -Files build\emu-run\graph
set -e
tool=$PWD/build/mb5.host
to=build/emu-run/graph
mkdir -p $to
cp tests/amigabasic/draw.bas tests/amigabasic/text.bas tests/amigabasic/windows.bas tests/emu/picture.bas tests/emu/memory.* $to
cd $to
for t in draw text; do
    "$tool" --cpu 68000 --compile $t.bas ${t}_000
    "$tool" --cpu 68020 --compile $t.bas ${t}_020
    "$tool" --cpu 68040 --fpu --compile $t.bas ${t}_040
done
"$tool" --cpu 68020 --compile picture.bas picture
