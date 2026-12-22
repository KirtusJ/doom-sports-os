#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p obj
t=$(mktemp -d obj/test.XXXXXXXX)
trap 'rm -rf "$t"' EXIT
# Keep external paths out of the assembler source and discard the test binary.
cp "${1:-../data/game.wad}" "$t/level.wad"
cat >"$t/data.S" <<EOF
.section .rodata
.global doom_wad_start,doom_wad_end
doom_wad_start:
.incbin "$t/level.wad"
doom_wad_end:
EOF
gcc -no-pie -o "$t/probe" -Wl,-z,noexecstack smoke.c "$t/data.S" engine.o
timeout 25 "$t/probe"
