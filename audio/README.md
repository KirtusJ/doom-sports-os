# Sound for Phobos Club

Use an emulated AC97 device. For QEMU on Linux a typical live configuration
adds `-device AC97,audiodev=snd -audiodev pa,id=snd` to the command line.
Use `qemu-system-x86_64 -audiodev help` for backend options. The recorder
uses `-device AC97,audiodev=snd -audiodev wav,id=snd,path=capture.wav`.
The WAV backend may complain about the recording inputs ac97.pi and ac97.mc.
The playback path uses PCM out and the test checks the resulting samples.

* The freestanding C driver targets QEMU's emulated Intel 8086:2415 on PCI
  bus 0 with PIO BARs, a BIOS-initialized bus and identity-mapped, coherent
  guest RAM below 4 GiB. It enables PCI I/O and bus mastering. No interrupts,
  filesystem, dynamic allocation or host synthesizer are used by the driver.
* The DMA queue has 32 descriptors. Each contains 480 stereo frames, signed
  16-bit samples, at 48 kHz. We feed seven descriptors counting the current one.
  The foreground must call audio_poll regularly. When the guest stalls, the
  device can exhaust its queue and output silence until the next publication.
* audio_mute controls the codec. audio_game suspends song progression and
  discards outgoing game effects when the window loses the game channel.
  Queued samples can still play for about 70 ms plus host output buffering.
  The system chimes can still play while the game is suspended.
* The driver mixes up to 16 effect voices, including the original synthesized
  startup, UI, bowling and strike sounds. For the game it decodes mono
  unsigned 8-bit DMX DS lumps using header bounds, the 16-sample trim at
  each end and linear interpolation. Missing or unsupported sounds are silent.
  It uses event-time gain and panning. It does not track a moving source
  after its event or reproduce the original mixer's voice-stealing rules.
* The note player in sequencer.inc accepts standard MIDI format 0/1 with
  positive PPQN divisions, or DMX MUS at 140 ticks/s. It supports 48 tracks,
  12 synthesized voices, notes, selected volume/pan/program changes,
  tempo changes and loops. Timing is quantized to 10 ms. It uses its own
  tone and percussion design. Full GM instruments, pitch bends, sustain and
  original OPL timbres are outside scope. It relies on the engine to supply
  a valid immutable music buffer through its stop callback.
* All code here runs in the kernel's trust domain. Only use known assets and
  a disposable VM. The checks do not establish real-hardware compatibility.

## Verification

From the system source root with gcc, Python, NASM and QEMU available, run

```sh
mkdir -p out
gcc -O2 -Wall -Wextra -Werror audio/check.c -o out/audio-check
out/audio-check
python3 audio/probe.py
```

The host-only checker tests the mixer, pauses, the chimes, a synthetic MUS
note, partial MUS input, a DSPISTOL onset and score starts. On the supplied
Freedoom Phase 1 WAD all 41 MIDI tracks initialized and produced measurable
output within 2.5 seconds. This does not establish every event plays correctly.
The test also passed with address and undefined-behavior instrumentation and
leak detection disabled.

probe.py builds a separate temporary sound diagnostic disk with the
project boot code and game WAD. It records AC97 output from that guest
and compares six time windows. One QEMU 10.0.13 run measured RMS levels
503, 1486, 751, 853, 0 and 858 for startup, pistol, strike, level music,
paused and resumed, respectively. Window alignment depends on the host
scheduler. This is component evidence, separate from running the desktop.

## External references

* [QEMU AC97 implementation](https://github.com/qemu/qemu/blob/v10.0.0/hw/audio/ac97.c) for descriptor handling and LVI restart behavior.
* [OSDev AC97](https://wiki.osdev.org/AC97) for the legacy register interface.
* [Chocolate Doom DMX handling](https://github.com/chocolate-doom/chocolate-doom/blob/master/src/i_sdlsound.c) for sample header and trim conventions.
* [Standard MIDI files](https://midi.org/standard-midi-files), [MIDI timing](https://learn.microsoft.com/en-us/windows/win32/multimedia/timing-information) and [MUS](https://moddingwiki.shikadi.net/wiki/MUS_Format) for score structures.
