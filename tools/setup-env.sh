#!/usr/bin/env bash
# MUIBasic5 - set up the build and test environment (Ubuntu/Debian, root or sudo).
# Usage: tools/setup-env.sh [--no-gcc]
#   PREFIX             install directory of the toolchain (default /opt/amiga)
#   TOOLCHAIN_ARCHIVE  archive made with "make package"; skips the source build
#   GCC_REF            tag or branch of AmigaPorts/m68k-amigaos-gcc (default master)
set -euo pipefail

PREFIX=${PREFIX:-/opt/amiga}
GCC_REF=${GCC_REF:-master}
SRC=${SRC:-$HOME/src/m68k-amigaos-gcc}
LOG=${LOG:-/tmp/mb5-gcc-build.log}
SUDO=; [ "$(id -u)" = 0 ] || SUDO=sudo
export PATH="$PREFIX/bin:$PATH" DEBIAN_FRONTEND=noninteractive

echo "== Packages"
$SUDO apt-get update -qq
$SUDO apt-get install -y -qq make curl gcc g++ git flex bison gettext python3 \
    python3-pip rsync libreadline-dev texinfo xz-utils lhasa \
    fs-uae xvfb xdotool imagemagick >/dev/null

echo "== vamos"
command -v vamos >/dev/null ||
    pip install -q amitools machine68k 2>/dev/null ||
    pip install -q --break-system-packages amitools machine68k

if [ "${1:-}" != --no-gcc ] && ! command -v m68k-amigaos-gcc >/dev/null; then
    $SUDO mkdir -p "$PREFIX"; $SUDO chown "$(id -u):$(id -g)" "$PREFIX"
    if [ -n "${TOOLCHAIN_ARCHIVE:-}" ]; then
        echo "== Unpacking $TOOLCHAIN_ARCHIVE"
        top=$(tar tf "$TOOLCHAIN_ARCHIVE" | grep -m1 -E '(^|/)bin/m68k-amigaos-gcc$' || true)
        [ -n "$top" ] || { echo "No m68k-amigaos-gcc in the archive" >&2; exit 1; }
        depth=$(echo "${top#./}" | tr -cd / | wc -c); depth=$((depth - 1))
        case $top in ./*) depth=$((depth + 1));; esac
        tar xf "$TOOLCHAIN_ARCHIVE" -C "$PREFIX" --strip-components="$depth"
    else
        echo "== Building gcc from source (long; log: $LOG)"
        [ -d "$SRC/.git" ] ||
            git clone -q --depth 1 -b "$GCC_REF" \
                https://github.com/AmigaPorts/m68k-amigaos-gcc "$SRC"
        (cd "$SRC" && make update PREFIX="$PREFIX" &&
            make -j"$(nproc)" all PREFIX="$PREFIX") >"$LOG" 2>&1 ||
            { tail -20 "$LOG" >&2; exit 1; }
        echo "   Archive it for next time: cd $SRC && make package"
    fi
fi

echo "== Check"
rc=0
for t in m68k-amigaos-gcc vasmm68k_mot vlink vamos fs-uae Xvfb; do
    if p=$(command -v "$t"); then printf '  ok       %-18s %s\n' "$t" "$p"
    else printf '  MISSING  %s\n' "$t"; rc=1; fi
done
if command -v m68k-amigaos-gcc >/dev/null && command -v vamos >/dev/null; then
    d=$(mktemp -d)
    printf '#include <stdio.h>\nint main(void){puts("MUIBasic5");return 0;}\n' >"$d/t.c"
    if (cd "$d" && m68k-amigaos-gcc -mcrt=nix20 -m68020 -O2 -s t.c -o t &&
        [ "$(vamos -C 68020 t 2>/dev/null)" = MUIBasic5 ]); then
        echo "  ok       compile and run ($(m68k-amigaos-gcc -dumpversion))"
    else echo "  FAILED   compile and run"; rc=1; fi
    rm -rf "$d"
fi
echo "Add to PATH: $PREFIX/bin"
exit $rc
