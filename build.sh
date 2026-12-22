#!/bin/sh
set -eu
cd "$(dirname "$0")"
mkdir -p out
[ -f data/game.wad ] || python3 restore.py --data-only
if [ "${1:-}" != quick ]; then
  ./receivers/build --test
  ./doom/build.sh
fi
python3 link.py prepare
nasm -f elf64 out/objects.asm -o out/objects.o
for a in desk/desktop desk/paint desk/rgba desk/kernel bowl/bowl audio/audio; do
 gcc -std=gnu11 -O2 -m64 -ffreestanding -fno-builtin -fno-stack-protector -mno-red-zone -fno-pie -fno-asynchronous-unwind-tables -Iout -Wall -Wextra -Werror -c "$a.c" -o "out/${a##*/}.o"
done
./pc/make.sh out out/desktop.o out/paint.o out/rgba.o out/kernel.o out/bowl.o out/audio.o out/objects.o doom/engine.o
python3 link.py audit
