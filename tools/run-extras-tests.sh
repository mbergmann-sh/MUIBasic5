#!/bin/sh
# Makes build/emu-run/extras for tests/emu/extras.script.
#   wsl sh tools/run-extras-tests.sh
#   powershell ... tools\run-uae.ps1 tests\emu\extras.script -Files build\emu-run\extras
# The programs come from local/basic, narrator.device and translator.library from
# the 1.3 disks in local/test/wb13. None of them is in the repository.
set -e
tool=$PWD/build/mb5.host
from=$PWD
to=build/emu-run/extras
mkdir -p $to/devs $to/libs
cp local/test/wb13/devs/narrator.device $to/devs/
cp local/test/wb13/libs/translator.library $to/libs/
python3 tools/extras-copies.py local/basic $to "$tool"
cp tests/amigabasic/say1.bas tests/amigabasic/pal1.bas tests/amigabasic/held1.bas $to
# what stands behind "two" came later, see dev2.bas
sed '/WIDTH "SCRN:"/,$d' tests/amigabasic/dev1.bas >$to/dev1.bas
echo SYSTEM >>$to/dev1.bas
# the original demo does not notice that its windows are closed: wins is a variable
# of its own in every SUB, and there is a typing error
"$tool" --list local/basic/Demo | sed 's/^  wins = 0.*/  DIM SHARED wins/;s/winds/wins/' >$to/demo.bas
cp local/basic/ball $to/
for p in say1 pal1 held1 dev1; do
    tr -d '\r' <tests/amigabasic/original/$p.out >$to/$p.expected
done
cd $to
printf 'ON ERROR GOTO f\na$=TRANSLATE$("one")\nSAY "AA1"\nON ERROR GOTO 0\nSAY "AA1"\nf:PRINT ERR:RESUME NEXT\n' >say0.bas
cat >show <<'S'
.key NAME/A,SECONDS/A
.bra {
.ket }
Run >NIL: {NAME}
Wait {SECONDS}
Execute MB5TEST:shot {NAME}
Execute stop {NAME}
S
cat >stop <<'S'
.key NAME/A
.bra {
.ket }
Status >number COMMAND={NAME}
Break <number >NIL: ?
Wait 2
Execute ended {NAME}
S
cat >ended <<'S'
.key NAME/A
.bra {
.ket }
Status >NIL: COMMAND={NAME}
If WARN
  Echo "{NAME} has ended"
Else
  Echo "FAIL: {NAME} still runs"
EndIf
S
cat >close <<'S'
; the close gadgets of the four windows of the demo
MB5TEST:build/hand m20,15 l L w20 m319,15 l L w20 m19,100 l L w20 m319,100 l L w20
Wait 3
S
for how in run 000 040; do
    for p in xsave xconv xload xfd; do
        case $how in
        run) echo "MB5TEST:build/mb5 --dialect amigabasic --run $p.bas" ;;
        *)   echo "${p}_$how" ;;
        esac
    done
    echo "Rename demo.ilbm $how.ilbm"
    echo "Rename demo.acbm $how.acbm"
    echo "Rename xload.out $how.load"
    echo "Rename made.bmap $how.made"
done >files
for p in xsave xconv xload xfd; do
    "$tool" --dialect amigabasic --cpu 68000 --compile $p.bas ${p}_000
    "$tool" --dialect amigabasic --cpu 68040 --fpu --compile $p.bas ${p}_040
done
for p in say0 say1 dev1 pal1 held1 demo Terminal Picture2 Library BitPlanes Screen Music ScreenPrint Picture ObjEdit Speech; do
    "$tool" --dialect amigabasic --cpu 68040 --fpu --compile $p.bas $p
done
