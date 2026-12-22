#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p obj
export LC_ALL=C
export CC=${CC:-gcc}
export OPT="-m64 -std=gnu11 -Os -ffreestanding -fno-builtin -fno-pie -fno-stack-protector -fwrapv -fno-strict-aliasing -fno-asynchronous-unwind-tables -mno-red-zone -fcommon -DDOOMGENERIC_RESX=320 -DDOOMGENERIC_RESY=200 -D_DEFAULT_SOURCE -DNORMALUNIX -DLINUX -DSNDSERV -I src"
sed 's|^|src/|' sources | xargs -P 5 -n1 sh -c '"$CC" $OPT -c "$1" -o "obj/$(basename "$1" .c).o"' _
"$CC" $OPT -c bridge.c -o obj/bridge.o
"$CC" $OPT -c minic.c -o obj/minic.o
sed -e "s|^|obj/|" -e "s|\.c$|.o|" sources >obj/parts
printf "%s\n" obj/bridge.o obj/minic.o >>obj/parts
sort -o obj/parts obj/parts
ld -r -o obj/all.rel @obj/parts
nm -g --defined-only obj/all.rel | awk '$3!~/^game_(key|init|tick|warp|status|pixels|level|hp|tic|ammo|armor|restore|x|y)$/ {print $3,"dg_"$3}' >obj/remap
objcopy --redefine-syms=obj/remap obj/all.rel obj/engine.tmp
mv obj/engine.tmp engine.o
nm -u engine.o
