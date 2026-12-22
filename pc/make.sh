#!/bin/sh
set -eu
# Call from the project root as pc/make.sh OUT kernel.o [other.o ...]
d=${1:?output directory required}
shift
mkdir -p "$d"
nasm -Werror -f elf64 pc/entry.asm -o "$d/pc_entry.o"
${CC:-gcc} -O2 -std=gnu11 -Wall -Wextra -Werror -m64 -ffreestanding -mgeneral-regs-only -fno-stack-protector -fno-pie -mno-red-zone -fno-asynchronous-unwind-tables -c pc/devices.c -o "$d/pc_devices.o"
ld -m elf_x86_64 --build-id=none -z noexecstack -T pc/layout.ld "$d/pc_entry.o" "$d/pc_devices.o" "$@" -o "$d/kernel.elf"
objcopy -O binary "$d/kernel.elf" "$d/kernel.bin"
n=$(( ($(wc -c < "$d/kernel.bin") + 511) / 512 ))
test "$n" -gt 0 && test "$n" -le 131072 || { echo 'expected payload up to 64 MiB' >&2; exit 1; }
nasm -Werror -DKERNEL_SECTORS="$n" -f bin pc/boot.asm -o "$d/boot.bin"
cat "$d/boot.bin" "$d/kernel.bin" > "$d/os.img"
truncate -s $(( ((n + 16 + 2047) / 2048) * 1048576 )) "$d/os.img"
