#!/bin/sh
# Makes build/emu-run/events for tests/emu/events.script.
#   wsl sh tools/run-event-tests.sh
#   powershell ... tools\run-uae.ps1 tests\emu\events.script -Files build\emu-run\events
# Needs build/hand (make hand). Nobody may touch the mouse while it runs.
set -e
tool=$PWD/build/mb5.host
from=$PWD/tests
to=build/emu-run/events
mkdir -p $to
cp tests/emu/wb.bas tests/emu/card.bas tests/emu/sound.bas tests/emu/tone.bas tests/emu/area.bas tests/emu/area.expected tests/emu/events.bas tests/emu/mouse.bas tests/emu/hands $to
cd $to
for t in boxes scroll closed insub zero; do
    cp $from/amigabasic/$t.bas .
    tr -d '\r' <$from/amigabasic/original/$t.out >$t.expected
done
for t in run 000 020 040; do cp $from/emu/events.expected events_$t.expected; done
for t in run 000; do cp $from/emu/sound.expected sound_$t.expected; done
"$tool" --cpu 68000 --compile sound.bas sound_000
for t in run 000; do cp $from/emu/wb.expected wb_$t.expected; done
for t in run rtg; do cp $from/emu/card.expected card_$t.expected; done
"$tool" --cpu 68000 --compile wb.bas wb_000
for t in run 040; do cp $from/emu/mouse.expected mouse_$t.expected; done
"$tool" --cpu 68000 --compile events.bas events_000
"$tool" --cpu 68020 --compile events.bas events_020
"$tool" --cpu 68040 --fpu --compile events.bas events_040
"$tool" --cpu 68040 --fpu --compile mouse.bas mouse_040
# objects.script; the demo of the Extras disk as text is not in the repository
cp $from/amigabasic/obj?.bas .
"$tool" --cpu 68040 --fpu --compile obj2.bas obj2_040
demo=../../../local/Workbench/MUIBasic-Dev/abasic
if [ -f $demo/demo.bas ]; then
    "$tool" --cpu 68040 --fpu --compile $demo/demo.bas demo
    cp $demo/ball .
fi
