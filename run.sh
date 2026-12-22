#!/bin/sh
set -eu
cd "$(dirname "$0")"
[ -f out/os.img ] || python3 restore.py
image=out/os.img
[ "${1-}" != shareware ] || image=out/shareware.img
if [ ! -f "$image" ]; then
  echo "Missing $image. See README.md for the local installer." >&2
  exit 1
fi
if [ "${DISPLAY_MODE-}" = vga ]; then
  exec "${QEMU:-qemu-system-x86_64}" -machine pc -m 256 -smp 1 -accel tcg -vga std \
    -drive "file=$image,format=raw,if=ide" -boot c -snapshot -nic none -serial none \
    -audiodev "${SPORTS_AUDIO:-none},id=music" -device AC97,audiodev=music -no-reboot
fi
exec python3 monitor64.py --image "$image" --audio "${SPORTS_AUDIO:-none}"
