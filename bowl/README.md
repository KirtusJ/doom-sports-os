# Barrel Bowl at Phobos Lanes

The crowned barrel is back on the approach. Ten pins never looked so nervous.

This is a new standalone sports application for the Phobos Club desktop.
Its rules and quick-roll controls draw on the archived Barrel Bowl play guide.
The art, pinfall model and implementation are original. The alley does not
require a WAD. All drawing passes through the desktop compositor.

## Play

* Left and right arrows or A / D change aim. Hold Alt with the arrows to
  slide across the approach. The dotted path shows the target.
* Ctrl sends a quick regulation roll at power 90. Twelve straight, centered
  quick rolls can win a perfect game.
* Tap Space to charge, then tap again to throw. A centered barrel in the
  gold zone, at power 88 or more, clears the rack. The peak is at 850 ms.
* With the pointer, aim on the lane, click to charge and click to launch.
  R restarts. Space also starts a new game after the final score.

Pinfall is deterministic arcade logic. It combines direct contact with a
power-dependent impact width and preserves standing pins across deliveries.
Shots beyond the painted lane are gutters. The headline score includes
all earned credit. A cumulative cell waits until required bonus rolls arrive.
A strike scores the next two balls as bonuses, a spare the next one. Frame
ten grants two extra deliveries for a strike or one for a spare.

## Emperor scoring

The guest calls the native tenpin program with the frame phase and a byte
packing the standing count and pins hit. The successor controls advancement
through a regulation frame and the distinct fill-ball cases in the tenth.
Its event resets the rack. An invalid transition goes to state 7.
The credits program decides whether a frame can count two or three throws.

For each eligible roll worth p pins, the binding feeds the pinfall program
two numbers, floor(p/2) and ceil(p/2). Each is at most five. The state is
the sum modulo eight, and each wrap emits one carry. Inductively a prefix
is worth eight times the emission count plus the final state. At most
10 × 3 × 2 = 60 bytes are needed. The C binding flattens the ledger,
locates eligible throws, and publishes completed cumulative cells. C also
models impacts and draws the lane. All three policies run on the host
in the differential test, and inside the kernel on the released PC.

## Tests and basis

[USBC scorekeeping](https://bowl.com/welcome/keeping-score-7c992ab8f438aa57fac9f9aef753ae44)
was used for the frame rules. Run `python3 bowl/test.py` from the project
root on Linux with GCC after the full build. The Python reference allocates each roll to any
outstanding bonus obligations. The guest looks forward through a flattened list. Tests compare the earned total, settled cells, frame, rack
and mark after each delivery. This includes 8 explicit examples, a mixed 167,
5,000 seeded games and 88,708 deliveries altogether. An early reference bug
misprinted a zero followed by ten as a fresh strike. The updated tests
exercise both zero-then-spare and a spare followed by another full rack.
Host calls to the compiled game also exercise the timed, legacy Ctrl,
keyboard and mouse paths, with stubbed graphics and audio. Hardware and
desktop-event delivery are separate from this test.

The optional `python3 bowl/probe.py` builds a separate single-purpose
x86-64 image using the same device binding and Barrel Bowl source. The
probe injects twelve Ctrl taps through QEMU and waits for actual elapsed
guest ticks after every throw. The final three earned totals were 270,
290 and 300. The probe omits desktop routing, drawing and audio so it
can isolate the device and gameplay paths.
