# Legacy PC binding

Doom Sports runs on a BIOS PC under QEMU TCG. The tested setup uses
256 MiB of RAM, one virtual x86-64 CPU, standard VGA, a keyboard and a
relative PS/2 mouse. Select IDE primary master for the raw disk. The
optional AC97 device can perform DMA using the identity map. Test only in
an emulator. This loader assumes that specific PC configuration.

## Interface

From the project root with NASM, GCC, GNU Binutils, truncate and QEMU on PATH

```sh
pc/make.sh out kernel.o other.o
qemu-system-x86_64 -machine pc -accel tcg -m 256 -vga std -drive file=out/os.img,if=ide,format=raw -snapshot -nic none -serial none -debugcon file:out/boot.log
```

Replace the example objects with those of the complete application.
All guest code must be linked for a fixed address, System V x86-64,
freestanding, no stack protector, no PIE and no red zone. SSE2 is available.
There is no hosted runtime or global constructor pass. Call pc_init once
from kmain. The interface is in pc.h.

The disk starts with a 16-sector bootstrap. The first sector loads the
remaining 15 via BIOS disk extensions. The loader asks VBE for a linear
1024 × 768 mode, 4096-byte pitch and 8-bit R/G/B fields at bits 16/8/0.
When available this is the **32-bit fallback display sink**. The compositor owns its working pixel
format separately. The loader paints a star and a bar indicating the
fraction of disk sectors read when VGA is present. With VGA disabled, failure
to find a VBE mode leaves the VGA pointer zero and skips the splash. The
kernel then requires the 64-bit shared display in [MONITOR.md](MONITOR.md).
See desk/rgba.c and the [QEMU device specification](https://www.qemu.org/docs/master/specs/ivshmem-spec.html).
The launcher reserves 8 MiB with the tag DSOPS64 followed by a zero byte,
and a little-endian 64-bit size. BAR2 must fit in the low 4 GiB and be 8 MiB
aligned. Header words 2 through 6 contain sequence, width, height, stride
and pixel offset. The guest draws into private RGBA16 memory and publishes
changed rows using a pair of sequence increments per update.

The loader reads the payload beginning at LBA 16
with 28-bit ATA PIO and QEMU's 32-bit data register transfers.

The transition enables A20, protected mode, four-level paging with 2 MiB
leaves, x86-64 long mode and SSE. All 4 GiB from physical 0 are mapped
at equal virtual addresses, including MMIO. A mapped address does not
imply usable RAM. The kernel begins at 2 MiB, zeros BSS and calls kmain.
The gap between __heap_start and __heap_end is available to the application.
The stack grows downward from 256 MiB, above the 240 MiB heap ceiling.
The file payload limit is 64 MiB and BSS shares the RAM budget. Link-time
extent checks assume a trusted build. There is no guest privilege separation.

## Devices and observations

The PIT divisor is 4773, about 250 Hz. IRQ0 advances an unsigned millisecond
counter by four and collects up to 32 controller bytes per wake into a
1024-entry single producer/consumer ring with one spare slot. This is a
guest clock, not a guaranteed wall clock. Host stalls can extend apparent
time. A foreground pc_poll drains the entries present at entry. It invokes
input_key with a translated Set 1 code and a make/break flag. E0 adds 128
to the code. E1 Pause and fake extended shifts are ignored. The standard
three-byte mouse protocol supplies positive right and down deltas and the
left/right/middle button bits. There is no wheel driver or input loss
guarantee under sustained overload. Poll regularly. The timer interrupt
uses only general registers and restores the interrupted machine flags.

Port E9 reports V for video setup, D for disk copy, K for kernel entry and
M for successful mouse setup. A question mark in place of M means the
controller failed to acknowledge mouse initialization. A bang marks
loader failure or a guest fault. The generic fault stub attempts to dump
the vector, error, RIP and CR2 before halting. pc_putc writes E9 and makes
a best-effort nonblocking write to COM1.

## Reproduce the PC-only checks

```sh
python3 pc/probe.py
```

This creates two temporary disks, independent of the delivered desktop.
The first checks every pixel of a 1024 × 768 gradient from an actual
QEMU screen dump, the Up and A make/break transitions, a +34,−26 mouse
motion, and left button press/release. The second loads 63 MiB of labelled
data and checks every word plus 170 MiB of zeroed BSS inside the guest.
Both passed with QEMU 10.0.13. These probes do not test the desktop or
the game. Use checks/vm.py for the integrated VM harness.

## Implementation references

- [VBE mode information and linear framebuffer](https://wiki.osdev.org/VBE)
- [ATA PIO register and transfer sequence](https://wiki.osdev.org/ATA_PIO_Mode)
- [Long-mode setup](https://wiki.osdev.org/Setting_Up_Long_Mode) and [floating-point control](https://wiki.osdev.org/Fpu)
- [PS/2 mouse packet interpretation](https://wiki.osdev.org/PS/2_Mouse)
- [QEMU monitor protocol commands](https://www.qemu.org/docs/master/interop/qemu-qmp-ref.html)
