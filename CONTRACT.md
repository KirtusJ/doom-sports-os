# DOSP-01 • Phobos Club
Kirtus Justus requested a new Doom Sports OS, built in Emperor, running Doom,
with its own modern Mac-like desktop and 64-bit graphics. ACR Core 1.0 by
Kirtus Justus. Constructive review with Astra Strategy v1.0.0. Local
construction and testing only. No upload to external repositories.

## Initial grounding and criteria
* Preserve the user's previous ten-frame Barrel Bowl and Phobos identity
  as design references. Challenge with twelve strikes, spares and tenth-frame
  scoring. Save and reload using volatile storage.
* Boot a standalone PC disk under QEMU TCG, enter x86-64 and drive real
  keyboard and pointer events. Test by observing logged guest transitions
  and the display. A hosted desktop simulation would fail.
* Make Emperor authoritative for process visibility, priority, dispatch,
  shortcut and sound policy. Run the actual pinned Emperor and Splendida
  receivers on the linked policies and compare with an independent model.
  Try a semantic substitution. Ordinary devices, pixels and application
  engines are distinct from the checked decision kernel.
* A 64-bit CPU alone fails. Require a 64-bit RGBA working and output plane,
  precision below 8-bit channel steps that survives composition, and lossless
  export from the guest. Separately report physical adapter precision.
* Require a real port of the Doom engine in long mode, game tics, visible
  changes and player input. Test original shareware privately as well as
  the freely distributable replacement content. No proprietary IWAD in the kit.
* Require a top menu, Dock, movable and overlapping windows, traffic-light
  controls, minimization and switching. Challenge pause, resume, input
  leakage and complete release reconstruction.
