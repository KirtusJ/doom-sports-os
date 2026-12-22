# Doom Sports OS • Phobos Club

A bootable x86-64 arcade on a 29 MiB disk. In the Clubhouse, press **F2**
to step into Doom. Fire, walk up the ramp, then hit **F3**. Twelve centered
Ctrl rolls make a perfect game. Return with F2 and pick up the firefight
at the same simulation tick. Even the projectiles wait their turn.

![Clubhouse captured from the native PCI display](evidence/desktop.png)

## Play the prebuilt disk

[Watch the demo](media/club.mp4) · [Compressed boot disk](media/phobos.img.xz) · [Construction review](REVIEW.md)

Clone this repository or extract the source ZIP. Run from the repository root.
The launchers use Python 3 to expand the disk on first use. You can also run
**python3 restore.py** to verify and unpack out/os.img and data/game.wad
offline. The 29 MiB raw disk contains both games. Use a virtual PC in QEMU.
Do not flash physical storage.

**Linux • full 64-bit-per-pixel path.** On a recent x86-64 Debian Linux
desktop with Python 3, SDL2, OpenGL compatibility support and QEMU installed,
run these commands. The first verifies the untouched distribution.
The second opens the monitor, boots the disk and uses the PulseAudio backend.

```sh
sha256sum -c --quiet SHA256SUMS
SPORTS_AUDIO=pa sh run.sh
```

Use `sh run.sh` to start silently, or `SPORTS_AUDIO=alsa sh run.sh` for ALSA.
See `qemu-system-x86_64 -audiodev help` for available backends.
[Monitor setup](pc/MONITOR.md) lists host packages and self-tests. No pip
packages are needed. A dark window for several seconds during startup is normal.
Click once to capture the mouse. Use **right Ctrl** to release it.
Closing the host window ends the session. Saves and scores live in guest RAM.

**Windows.** Install Python 3 with the py launcher. The included launchers are untested on Windows. **Club64.cmd**
runs the same native path inside a configured Linux distribution on WSLg.
It needs the Linux packages above, including a QEMU build with ivshmem-plain.
For the simpler compatibility route, install [QEMU for Windows](https://www.qemu.org/download/#windows)
and open **Play.cmd**. It looks in Program Files and on PATH and uses the
standard 32-bit VGA display with DirectSound. Set SPORTS_AUDIO to none for
a silent start if the selected backend is unavailable. Linux users can
select this display with `DISPLAY_MODE=vga sh run.sh`.

## Original Doom and your locker

The default disk runs the existing [DoomGeneric](https://github.com/ozkl/doomgeneric/tree/e257a09527062bfb986b6e5e0780839b6cbd5b71)
engine with [Freedoom Phase 1](https://freedoom.github.io/about.html) 0.13.0.
The included film uses those assets. The alternative disk runs the original
Doom shareware episode. It was tested with a private copy of DOOM1.WAD from
shareware 1.9. That IWAD and the resulting private disk are excluded.

First run **python3 restore.py** on a fresh checkout. With your own matching IWAD, use the following commands.

```sh
python3 install_wad.py /path/to/DOOM1.WAD
sh run.sh shareware
```

On Windows with the Python launcher, drop DOOM1.WAD on **Original.cmd**.
That refreshes out/shareware.img, preserving out/os.img, and launches the
VGA route. Later, double-click Original.cmd to reopen it or run
`Club64.cmd shareware` with the appropriate WSLg setup. On Linux add
`--replace` to the installer only to refresh an existing alternate disk.
The installer accepts a single known SHA-256. It never downloads game data.

The Locker shows live health, armor and ammunition. Use the Doom Esc menu to save into slot zero. **F10** reloads that slot until reboot.

## At the controls

| Keys or pointer | Effect |
|---|---|
| F1, F2, F3 | Clubhouse, Doom, Barrel Bowl |
| F4, F5 | Personal locker and live system counters |
| F6, F7 | Mute or unmute, cycle three landscapes |
| F8 | Zoom Doom to 960 × 720, or center and spotlight a desktop window. Press again to restore |
| F9, F10 | Start Doom from map one or load RAM slot zero when available |
| F11, F12 | Minimize or close the active window. Both games remain resident |
| Title bar | Drag to move. Red closes, yellow minimizes, green toggles zoom |
| Dock or top menus | Bring an application forward, restore a hidden window or choose an action |
| Doom | WASD moves, arrows turn or move, left Ctrl or click fires, Space uses doors, Shift runs, 1–7 selects a weapon, Esc opens the game menu |
| Barrel Bowl | A/D or arrows aim. Alt and arrows slide. Tap Space to charge, tap again to throw. Click on the lane to aim and throw. Left Ctrl quick-rolls. R resets |

Doom captures the viewport in zoom mode. Use F8 or an application key to
get the pointer back. All function keys belong to the desktop. Use the Doom
Esc menu to save. Switching windows releases held controls and suspends game
logic. One foreground application gets time at a time.

![Perfect game on Phobos Lanes](evidence/bowl.png)

## What is running

* **Emperor** runs 22 native programs for window state, ordering, focus,
  event routing, sound grants, simulation time, bowling frame transitions
  and scoring. Their binary policies live in policies/. The image includes
  five EF01 instruction bodies and 17 P64F row tables using a shared loop.
  Read [the construction review](REVIEW.md) for the four-byte control experiment.
* **C and x86 assembly** provide the boot path, device drivers, binding,
  compositor, visual shell, game code and audio. The guest is one privileged
  address space. It has a fixed application set and volatile storage. It
  does not run Linux or invoke a host game engine.
* **The display** uses four unsigned 16-bit components per pixel, including
  alpha. The native route boots with VGA disabled and publishes 6,291,456
  bytes to a virtual PCI device. The monitor uploads that data to a
  GL_RGBA16 texture. Physical display precision depends on the host. Doom
  retains its 320 × 200 paletted art. The MP4 is a standard viewing copy.
* **The art** uses original mountains, orbital sunsets, glyphs, icons and
  lane work. The menu, Dock and window controls take cues from the Mac.
  [Bowling](bowl/README.md), [audio](audio/README.md), [the engine](doom/README.md),
  [the PC](pc/README.md) and [the checkers](receivers/README.md) have separate notes.

## Rebuild and repeat

Use x86-64 Linux with GCC and glibc development headers, binutils, NASM,
a current stable rustc, POSIX shell, Python 3.10+, coreutils, sed, awk and
findutils. QEMU, SDL2 and OpenGL are needed for the integrated checks.
Host binaries are built locally. No Cargo registry, Lean or internet is
needed. Preserve executable bits when extracting. If necessary, run
`chmod +x *.sh pc/make.sh doom/*.sh receivers/build receivers/check receivers/efcheck`.
Keep the packaged copy as a reference and use a separate extracted copy for builds.

```sh
./build.sh
./verify.sh
```

The first is sufficient to compile and check the disk. The second includes
a full build, differential scoring, the alternate policy control, native
texture readback, actual PS/2 input, save/load and audio tests. It writes
out/logs and out/captures. The original run is in evidence/. To repeat the
optional original game test, build the alternate image and run
`python3 checks/original.py`. The raw game data is never part of the logs.
To make a new 25-second film of the free-content build, run
`python3 checks/film.py` with FFmpeg, libx264 and 4 GB of free temporary space.

The linked game and our new integration are supplied with corresponding
source under GPL v2, with later versions permitted where the source notices
allow. See [the license](doom/LICENSE), upstream source headers, MIT notices
in receivers/, and the Freedoom and DejaVu notices in data/. Freedoom
contributors and individual track authors are credited there.
