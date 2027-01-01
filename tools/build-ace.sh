#!/bin/sh
# Build the ACE 3.0.1 compiler and its 68020 runtime library with vbcc.
# The original makefiles expect an Amiga with a Unix shell; the module lists
# and options here are theirs (src/make/Makefile-ace, Makefile-lib).
# Usage: build-ace.sh <ACE source tree> <vc config file> [directory of vbcc]
# Result: bin/ace-new and lib/new/ inside the source tree.
set -eu
tree=$1 config=$2 bin=${3:-C:/amiga-gcc/bin}
vc="$bin/vc +$config" as="$bin/vasmm68k_mot -Fhunk -quiet"
cd "$tree/src"
rm -rf build; mkdir -p build/ace build/lib ../lib/new
ACE="alloc assign basfun codegen control declare event expr factor file gadget
 gfx invoke lex libfunc memory menu message misc opt parse parsevar print
 screen serial statement sub sym ver window"
LIBC="aceports alloc arg base bevel c_string floatstr fgets filereq files gadget
 gtgadget inpbox input intuievent menu pow print rfiles say scrfunc ser sleep
 sysreq system text val window"
LIBS="ace_clib assert common_data csrpos dispatch fmath file isa file_data gfx
 ieee_math lmath locate logic misc scroll scrwin scrwin_data simple_str sound
 sound_data string string2 string2_data string_data time trace ver windowfunc"
step() { log=$1; shift; "$@" >"$log" 2>&1 || { echo "FAILED: $*"; grep -A2 '^error' "$log" | head; exit 1; }; }
for s in $ACE; do step build/ace/$s.log $vc -c -O2 -cpu=68000 -Iace/c ace/c/$s.c -o build/ace/$s.o; done
(cd build/ace; step link.log $vc -cpu=68000 *.o -lmieee -lamiga -o ../../../bin/ace-new)
for s in $LIBC; do step build/lib/$s.log $vc -c -O2 -cpu=68020 -Ilib/c lib/c/$s.c -o build/lib/$s.o; done
# vbcc 0.9i pre calls its float helpers with one underscore less than the vbcc
# ACE was released with (__ieeeaddl, not ___ieeeaddl). The calling convention is
# the same, so give each helper both names. The source file is not changed.
sed -e 's/^\t*xdef[[:space:]]*_\(__ieee[a-z]*\).*/&\n\txdef\t\1/' \
    -e 's/^_\(__ieee[a-z]*\):.*/&\n\1:/' lib/asm/ieee_math.s >build/lib/ieee_math.s
for s in $LIBS; do
    src=lib/asm/$s.s; [ $s != ieee_math ] || src=build/lib/$s.s
    step build/lib/$s.log $as -o build/lib/$s.o $src
done
step build/lib/startup.log $as -o ../lib/new/startup.lib lib/startup/startup.s
(cd build/lib; for s in $LIBC $LIBS; do cat $s.o; done) >../lib/new/db.lib
echo "Warnings: $(cat build/*/*.log | grep -c '^warning')"
ls -l ../bin/ace-new ../lib/new
