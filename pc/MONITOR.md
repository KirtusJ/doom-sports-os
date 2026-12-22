# Native RGBA64 display

From the project root, launch the shared-memory display with

```sh
python3 monitor64.py
```

The window starts dark during boot. Wait for the desktop, then click once
inside the window to capture the mouse. **Right Ctrl** releases capture.
A second click operates the guest. Keyboard input uses physical positions,
including the function keys, left Ctrl, Shift, Alt and arrows. Changing
focus releases held buttons and keys. Close the window to stop the VM.

Use `--image out/os.img` to select an image and optionally `--audio pa` or
`--audio alsa` for a QEMU playback backend. For example,

```sh
python3 monitor64.py --image out/os.img --audio pa
```

Audio defaults to silent. Check `qemu-system-x86_64 -audiodev help` for the
available backends. Use a modest host volume.

## Requirements

The tested host was little-endian x86-64 Linux. Use Python 3 with its standard
library, SDL2, desktop OpenGL with compatibility features, and a QEMU build
with TCG, AC97 and ivshmem-plain. Debian runtime packages include
`libsdl2-2.0-0`, `libgl1`, `libgl1-mesa-dri` and `qemu-system-x86`.
QEMU can be on PATH or selected by setting the QEMU environment variable
to an executable path. No pip packages are required. OpenGL ES and
core-only contexts lack entry points used by this viewer.

## What the monitor receives

QEMU starts with VGA disabled. The guest publishes a complete 1024 × 768
image in a shared PCI memory window. Each pixel carries four little-endian
unsigned 16-bit channels in red, green, blue, alpha order. The stride is
8,192 bytes. The viewer accepts a frame only on stable nonzero even
sequence values bracketing its copy. It can skip frames if rendering
overtakes the reader. The source order is top to bottom.

The viewer checks the four channel widths of a GL_RGBA16 texture, uploads
the full 6,291,456 bytes as GL_RGBA with GL_UNSIGNED_SHORT, and displays
the result with nearest filtering. The image fits the window at 4:3. This
host code displays guest-produced pixels. The menu, cursor and games all
run in the guest.

## Reproducible checks

```sh
SDL_VIDEODRIVER=offscreen LIBGL_ALWAYS_SOFTWARE=1 python3 monitor64.py --test
SDL_VIDEODRIVER=offscreen LIBGL_ALWAYS_SOFTWARE=1 python3 monitor64.py --smoke
```

The first command needs no guest. It uploads an unsigned-short ramp with
all 65,536 values represented across the channels, then compares every byte
retrieved with glGetTexImage. The second command starts the actual VM,
waits up to 90 seconds for a complete guest frame, then issues the same
comparison against those original bytes. It also reports how many channel
values do not equal an 8-bit value multiplied by 257. This helps detect a
source that merely duplicates each 8-bit channel into both bytes.

Both checks passed on Linux with SDL2 offscreen and Mesa llvmpipe. A
separate injected SDL F2 event changed the guest focus from 1 to 2. An
injected mouse movement of +20,+5 changed guest RAM coordinates from
775,546 to 795,551. The offscreen driver does not implement physical pointer
capture. In that case the viewer falls back to mouse motion within its
window. Interactive pointer capture on a real window system is untested.

These checks establish preservation through the texture. The final window,
host compositor, display cable and panel can all use fewer bits. No claim of
a physical 16-bit-per-channel monitor, hidden low-bit precision in the
original game assets, HDR output or real GPU acceleration follows.

## Interface references

- [SDL2 event data](https://wiki.libsdl.org/SDL2/SDL_Event)
- [SDL2 relative mouse capture](https://wiki.libsdl.org/SDL2/SDL_SetRelativeMouseMode)
- [QEMU machine protocol reference](https://www.qemu.org/docs/master/interop/qemu-qmp-ref.html)
- [OpenGL texture format](https://registry.khronos.org/OpenGL-Refpages/gl4/html/glTexImage2D.xhtml)
- [OpenGL texture readback](https://registry.khronos.org/OpenGL-Refpages/gl4/html/glGetTexImage.xhtml)
