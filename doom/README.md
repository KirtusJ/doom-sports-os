# Doom application • guest port

The desktop links the existing GPL Doom engine as a freestanding x86-64
application. Its upstream is [DoomGeneric by Ozkl and contributors](https://github.com/ozkl/doomgeneric/tree/e257a09527062bfb986b6e5e0780839b6cbd5b71).
The archive used here identified revision `e257a09527062bfb986b6e5e0780839b6cbd5b71`.
The source in src retains its original notices. See LICENSE for GPL version 2.
The new binding and runtime in this directory use GPL-2.0-or-later.

## Build and run a host check

From the project root on x86-64 Linux with GCC, glibc development headers,
GNU binutils and common shell tools, run

```sh
./doom/build.sh
./doom/smoke.sh
```

The first command produces a relocatable engine.o with no host libc linkage.
The second temporarily links it to a small host harness and the default IWAD,
then checks title initialization, map 1, firing, saving via F2, firing again,
reloading the first save slot and movement. Its callback counters test the
presence of music and effect requests. They do not inspect rendered audio.
The screen number printed for each step is a diagnostic rolling checksum.

An optional IWAD file path argument to smoke.sh substitutes another trusted
local game-data file.

## Integration contract

* See bridge.h for the callable surface. The kernel supplies two linked byte
  ranges, its clock, a log sink and the music and effects callbacks.
* game_init sets up the engine once. game_warp queues a new map 1 on medium
  skill. game_restore queues a load of slot 0 if it exists. Feed the foreground
  game 35 calls per second to game_tick. Each advances one simulation tic.
  The initial setup also runs the engine's bootstrap tics.
* The native game renders at 320 × 200 through its original indexed palette.
  DoomGeneric exports a 32-bit RGB conversion surface. The OS can sample it
  into its higher-precision desktop. The engine itself remains C, outside
  the Emperor policy checks. Its colors keep their original precision.
* Keyboard input uses translated set 1, with extended codes using bit 7.
  The game accepts WASD, arrows, Ctrl for fire, Space for use, Shift to run,
  1–7 for weapons and Esc for menus. The host-only engine test uses the original
  F2/F3 bindings. In the guest those keys belong to the desktop. Save via the
  Esc menu and load via that menu or F10 for slot zero. New saves are
  RAM-only for this session.
* game_status is 0 before start, 1 while running, 2 after menu quit, and -1 on
  engine-reported fatal errors. A quit schedules the title on next launch.
  Processor faults and invalid untrusted input are outside this mechanism.

## Source changes, December 2026

The file sources lists the upstream translation units retained. The build
omits other platform launchers and binds no upstream multimedia library.
Headers from the upstream doomgeneric directory are included. The engine's
public symbols are prefixed at relocatable link time to avoid libc collisions.

| File | Adaptation |
|---|---|
| bridge.c | The DoomGeneric callbacks, keyboard queue, RGB surface, single-tic scheduling, title / warp / load control and measurements |
| minic.c | Private 24 MiB coalescing arena including a 16 MiB Doom zone, a read-only IWAD, bounded volatile files and just the C library operations needed here |
| src/d_main.c | Direct frame publication instead of the blocking screen melt |
| src/i_system.c | Return menu quit and engine errors to the desktop |
| src/i_sound.c | Send sample names and volume / separation to the guest mixer |
| src/s_sound.c | Supply the song bytes and looping flag, stop before releasing the data |
| src/p_maputl.c | Make the existing low-word pointer conversion explicit via uintptr_t |

The engine retains upstream compatibility limitations, including vanilla
map restrictions. The private C runtime is a narrow implementation for these
paths. Full libc, persistence, networking, untested campaigns and other WAD
variants are outside the test result.
