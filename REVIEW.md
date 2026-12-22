# DOSP-01 • Constructive adversarial claim review

**Verdict — supported for a single virtual PC.** The release boots and runs
Doom and ten-pin bowling. Emperor code and policy data determine which game
advances and what a delivery earns. The full display route transports an
RGBA16 pixel from the guest through a PCI device to a host texture. Physical
panel depth, general-purpose OS support and verification of the C game engine
remain outside this result.

Kirtus Justus commissioned this build and created Adversarial Claim Review.
This is a focused construction using ACR Core 1.0 and Director Codex’s Astra
Strategy 1.0.0 of December 13, 2026. The Core text used for this series has
SHA-256 39efd83b4122545455124f20420f212590a06064f391b259e93ea968449e6b7f.
GPT directed integration and adjudication. Separate work assignments covered
PC devices, the game port, bowling, sound, the window oracle and compatibility
media. Participants shared a workspace. The independent algorithms improve
test diversity, with no claim of blinding, separate hardware, protocol
certification or an enforced PCP-OS register.

## 1 • Target and initial grounding

The [initial contract](CONTRACT.md) requires a real boot disk, an Emperor
decision kernel with an independent checker, interactive Doom and bowling,
a Mac-like desktop, and evidence for 64-bit graphics beyond register width.
The later PCI device and the bowling policies strengthen that contract.

| Evidence consulted | Decision it informed |
|---|---|
| Earlier Phobos Lanes design | Preserve the Ctrl quick roll, Alt slide and ten-frame game. Use live statistics in the Locker |
| [Emperor](https://github.com/KirtusJ/Emperor) and [Splendida](https://github.com/KirtusJ/Splendida) | Restrict claims to accepted binary profiles. Pin the subsets listed in receivers/README.md. Retain five small EF01 primitives from Breakwater |
| [DoomGeneric](https://github.com/ozkl/doomgeneric/blob/e257a09527062bfb986b6e5e0780839b6cbd5b71/README.md), [Freedoom](https://freedoom.github.io/about.html) and [Debian’s package record](https://packages.debian.org/trixie/freedoom) | Separate engine execution from game data. Supply the Phase 1 IWAD from package 0.13.0-2 and support an exact local shareware installation |
| [Shareware IWAD record](https://www.wad-archive.com/wad/5b2e249b9c5133ec987b3ea77596381dc0d6bc1d) | Identify shareware 1.9 by content. The test copy was obtained from the Doom95 distribution in the FU Berlin idgames mirror |
| [Apple window management](https://support.apple.com/en-afri/guide/mac-help/-mchlp2469/mac) | Use familiar title bars, window controls, overlapping layers and Dock restoration. Draw the desktop and icons locally |
| [USBC scoring](https://bowl.com/welcome/keeping-score-7c992ab8f438aa57fac9f9aef753ae44) | Distinguish unsettled bonuses from zeros and test tenth-frame fills. Arcade impacts are a design choice |
| [64-bit four-channel format](https://learn.microsoft.com/en-us/windows/win32/direct3ddxgi/format-support-for-direct3d-11-0-feature-level-hardware), [QEMU PCI interface](https://www.qemu.org/docs/master/specs/ivshmem-spec.html) and [QEMU launch options](https://www.qemu.org/docs/master/system/invocation.html) | Check component width and transport separately. Use the shared BAR, disable VGA and test texture readback |
| [Boot and I/O](pc/README.md) and [audio references](audio/README.md) | Compare device details against QEMU, investigate the physical input path and measure generated PCM independently |

The accepted 4,196,020-byte shareware IWAD has SHA-256
1d7d43be501e67d927e415e0b8f3e29c3bf33075e859721816f652a526cac771.
The free-content IWAD has SHA-256
eacb07ab47aabb14a225d7084acfea1be6fb6a11172b20f0a1a10e4ef9cbf76d.

## 2 • Strongest case

A finite arcade has a useful fit to Emperor. Five windows, fixed operations,
foreground simulation rights, limited elapsed credit, keyboard routing and
ten-pin rules all fit small transition systems. The same binary can be
accepted by both receivers, run as a native function in a PC guest and
exercised by a separate host model. The full Doom engine can keep its own
simulation and use an ordinary port for video, sound, keyboard and files.

An honest measure of Emperor's contribution is the consequence of changing
its decisions. A static instruction count misses the effect of a shared
loop. Counting every row as new machine code would exaggerate it.

## 3 • What would defeat the case

1. A decorative call into Emperor could pass a checker while C makes every
   decision. Change only selected table entries. Reject the claim if the
   targeted behavior stays the same.
2. Both receivers can agree with an incorrect policy. Match an incorrect
   specification and implementation, then ask an independent list model.
3. A static scene or external player could impersonate the game. Send real
   key events, read the engine state and compare the full zoomed game area
   to the live source at two different times.
4. A 32-bit screen widened to 64 bits could duplicate every channel byte.
   Require nonduplicated low bits, an actual 64-bit transport, and both
   synthetic and guest texture readback. Check the VGA branch separately.
5. Save in game, fire again and check whether restoring brings back the earlier ammunition count.
6. A perfect score alone could hide scoring errors. Test arbitrary roll
   sequences against an independently organized bonus calculation and
   compare every settled cell. Verify switching with a key held down.

## 4 • Construction and corrections

The boot sector loads 15 more sectors. The loader reads a flat payload from
IDE and enters long mode at 2 MiB. IRQ0 collects controller input. The event
loop hands scan bytes, targets and elapsed credit to the decision kernel.
The reaction grants time to one foreground game. Scheduling is cooperative.
The tick budget is capped at three for Doom and one update for the lane.
A slow emulator can lose simulation time.

| Native programs | Role |
|---|---|
| pass, block, same, switch, union | EF01 gating, selection, equality, mute toggle and combination |
| window, shown, may_raise, raise, visible_rank, front, run | Visibility, window state, ordering and foreground grants |
| shortcut, accelerator, dispatch, quota | Keyboard routing and game updates |
| mute_key, channel, mode | Sound eligibility and landscape selection |
| tenpin, credits, pinfall | Frame state, bonus lookahead width and carry-count score fold |

These are **five EF01 programs and seventeen P64F programs**. The five
EF01 files total 280 instruction bytes. A shared 66-byte P64F loop uses
34,816 bytes of rows. The row data is separate from those instruction
counts. In policies/ the FT01 files describe the expected transitions.
policy.py authors the P64F ones. link.py emits the dispatch pointers,
extracts the linked instructions and rows from the actual disk at offsets
derived from the ELF symbols, checks each pointer and calls both receivers.
In total the checks cover 22 × 8 × 256 = 45,056 state/input pairs.

C wires policy calls, translates device events, paints the desktop, manages
memory and mixing, implements lane geometry and hosts the game. Assembly
provides boot and interrupt paths. The program does not claim a majority of
Emperor by code size. Python orchestrates builds, the monitor and checks.
No host gameplay runs in the monitor. The executable has a single address
space and no dynamic guest program loader. Review the trusted binding in
desk/kernel.c and the score math in bowl/README.md.

### Findings that changed the build

* An early linker audit assumed a one-sector header. The actual loader
  occupies 8,192 bytes. Checking the final disk caught the offset mismatch.
* The initial VGA implementation narrowed the final image. The primary
  display now publishes RGBA16 directly to a dedicated 8 MiB PCI window.
  The legacy monitor remains separately selectable.
* An early scoring oracle confused zero followed by ten with a strike.
  The regression suite preserves the spare cases. During transfer of the
  scorer into Emperor a Linux shared-library test crashed. A dynamic-loader
  trace showed step resolved to glibc. The entry point now has an Emperor
  prefix, and the host harness binds local definitions.
* The first disk linked only the free IWAD's length. A fixed-capacity
  slot now has an explicit used-length field. The installer checks both
  hashes and changes only that field and the padded IWAD region. A one-bit
  altered shareware file failed installation. The two originals stay intact.
* QEMU's WAV backend reported unavailable microphone and line-in voices.
  The guest uses playback only. Those warnings remain in the log.

## 5 • Adjudication against the release

| Challenge | Recorded observation | Evidence |
|---|---|---|
| Independent state model | All 120 orderings × 3,125 window-state vectors × 23 commands passed, plus a seeded 50,000-command sequence. Mute and theme varied without a full Cartesian cross | [panel](evidence/panel.log) |
| Coordinated wrong specification | The original checker pair rejected a changed minimize transition. The revised pair accepted the changed target. The independent model caught closed in place of minimized on command one | [panel](evidence/panel.log) |
| Four-byte paired boot | Three Doom quota rows grant zero, and the 5 + 5 pinfall row returns a carry and 1. Under the same input sequence, the release gained 68 tics, had 49 rounds left and scored 10. The control gained zero, kept 50 and scored 9. The two targeted changes were combined in one alternative | [paired run](evidence/causal.log) |
| Actual input | Launch, fire, drag, minimize, restore at the new location, close, zoom, menus, mute and palette all passed from emulated PS/2 events | [pointer](evidence/pointer.log) |
| Original Doom | The optional local shareware disk reached E1M1, spent ammunition and moved the player | [shareware](evidence/original.log) |
| Live game pixels | Two free-content frames matched all 691,200 zoomed viewport pixels against live game memory. 48,693 of 64,000 engine pixels changed. The Esc menu saved 49 rounds, a shot left 48 and F10 restored 49 | [play](evidence/play.log) |
| Native graphics | 34,372 red, 27,419 green and 18,069 blue levels appeared on the opening desktop. Composited alpha was fully opaque. With no VGA device the PCI frame matched all 6,291,456 bytes of guest pixels and the PNG decoded exactly | [live](evidence/live.log) |
| Monitor | Four 16-bit texture widths. The actual image round-tripped exactly with 1,092,758 component values outside an expanded 8-bit grid. A separate ramp exercised every unsigned 16-bit value across the stream | [guest](evidence/monitor.log) and [ramp](evidence/ramp.log) |
| Background suspension | The game remained at tic 117 through twelve strikes and resumed to tic 187 without recurring fire. The same test checked keyboard-driven mode and channel changes and every fallback VGA pixel | [live](evidence/live.log) and [trace](evidence/guest.log) |
| Scoring | All 88,708 deliveries across eight fixtures and 5,000 seeded games matched. A separate PC test reached 300 with twelve quick rolls | [oracle](evidence/scoring.log) and [lane](evidence/lanes.log) |
| Audio | 41 scores started and produced samples. A separate playback trace showed silence on suspension and sound on resume. The actual desktop yielded stereo PCM | [mixer](evidence/mixer.log), [probe](evidence/sound.log) and [live](evidence/live.log) |
| Recovery | A fresh extraction rebuilt out/os.img and out/map.json byte for byte after removing the output directory. The rebuilt guest passed the texture and live game checks | [build](evidence/build.log) and [environment](evidence/environment.log) |

## 6 • Release boundary

Tested on x86-64 Linux under QEMU TCG with a software OpenGL renderer.
The released disk SHA-256 is
032b0e0c7fddfd27bc79e3e300023edcac99f4711ab96b93f4879a7280e004da.
The manifest permits integrity checks after extraction. It cannot authenticate
a replaced distribution. Native policy acceptance concerns the specific
binary and specification. An alternate policy can be checked and still
encode a bad rule. Neither receiver verifies the larger C/assembly program,
driver timing, the firmware, the C compiler or the emulator. No physical
PC, physical 16-bit-channel display, actual Windows launcher, full campaign,
fatigue test or hostile game data was qualified. Keep the system in QEMU.

The PNG files serialize the actual guest display. The film samples that
display at 24 fps with a 768 × 576 viewing copy and uses the virtual AC97 playback stream with approximate
synchronization, gain and ordinary H.264/AAC compression. It shows a short
gameplay session. The perfect game is recorded in separate evidence.
