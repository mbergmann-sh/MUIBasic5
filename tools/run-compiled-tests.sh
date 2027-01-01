#!/bin/sh
# Makes build/emu-run/c* for tests/emu/compiled.script: compiled programs and
# what the interpreter writes on this computer. Needs build/mb5.host and the
# runtime files.
#   wsl sh tools/run-compiled-tests.sh
#   powershell ... tools\run-uae.ps1 tests\emu\compiled.script -Files
#       build\emu-run\c000,build\emu-run\c020,build\emu-run\f020,build\emu-run\f040,build\emu-run\extra
set -e
root=$PWD
tool=$root/build/mb5.host
make_target() {
    to=$root/build/emu-run/$1
    shift
    mkdir -p "$to"
    cd "$to"
    : >all.script
    for t in control text subs files maths limits logic using misc val more first arith format functions whole real rest; do
        from=$root/tests/run/$t.bas
        [ -f "$from" ] || from=$root/tests/amigabasic/$t.bas
        [ -f "$from" ] || from=$root/tests/emu/$t.bas
        cp "$from" .
        "$tool" --run $t.bas >/dev/null 2>&1 </dev/null || true
        [ -f $t.out ] && mv $t.out $t.expected
        "$tool" "$@" --compile $t.bas p_$t >/dev/null
        echo "p_$t <NIL: >NIL:" >>all.script
    done
    # one starts the next: CHAIN
    cp "$root"/tests/run/link?.bas .
    "$tool" --run link1.bas >/dev/null 2>&1 </dev/null
    mv link.out link.expected
    for t in link1 link2 link3 link4; do
        "$tool" "$@" --compile $t.bas $t >/dev/null
    done
    echo "link1 <NIL: >NIL:" >>all.script
    cd "$root"
}
make_target c000 --cpu 68000
make_target c020 --cpu 68020
make_target f020 --cpu 68020 --fpu
make_target f040 --cpu 68040 --fpu
mkdir -p build/emu-run/bench
cp tests/emu/bench.b build/emu-run/bench/one.b
sed 's/^n%=1$/n%=20/' tests/emu/bench.b >build/emu-run/bench/many.b
cd build/emu-run/bench
"$tool" --dialect amigabasic -O0 --compile one.b b000slow
"$tool" --dialect amigabasic --compile one.b b000one
"$tool" --dialect amigabasic --compile many.b b000
"$tool" --dialect amigabasic --cpu 68020 --compile many.b b020
"$tool" --dialect amigabasic --cpu 68020 --fpu --compile many.b b020f
cd "$root"
mkdir -p build/emu-run/extra
cd build/emu-run/extra
cp "$root/tests/emu/speed.bas" "$root/tests/emu/functions.bas" .
"$tool" --run functions.bas
mv functions.out functions.expected
echo 'PRINT "compiled on the Amiga";1/3#' >own.bas
"$tool" --cpu 68060 --fpu --compile own.bas p060
echo 'This program needs a 68060 processor with FPU.' >cpu.expected
"$tool" --cpu 68000 --compile speed.bas s000
"$tool" --cpu 68020 --compile speed.bas s020
"$tool" --cpu 68040 --fpu --compile speed.bas s040
