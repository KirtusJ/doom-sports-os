"""Verify a private shareware install and exercise the real desktop via QMP."""
import hashlib
from pathlib import Path
import re
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from checks.vm import PC
from install_wad import DEST, checked_image


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


def wait_for(pc, description, predicate):
    """Read only complete desktop status lines. Tolerate slow TCG and host load."""
    end = time.monotonic() + 45
    while time.monotonic() < end:
        require(pc.proc.poll() is None, "guest stopped during " + description)
        log = pc.log().partition("DESKTOP READY\n")[2]
        states = [dict((k, int(v)) for k, v in re.findall(r"(\w+)=(-?\d+)", line))
                  for line in log.split("\n")[:-1] if line.startswith("DSM ")]
        if predicate(states):
            return states
        time.sleep(0.03)
    raise RuntimeError(f"timeout waiting for {description}, last status {states[-1:]}")


def main():
    image = checked_image()
    print("Verified private disk SHA-256", hashlib.sha256(image).hexdigest(), flush=True)
    del image
    with PC(DEST, native=True) as pc:
        home = wait_for(pc, "desktop", bool)[0]
        wait_for(pc, "native 64-bit plane", lambda states: "DS64 PCI" in pc.log() and pc.rgba() is not None)
        require(home["focus"] != 2, "expected a desktop launch")
        pc.key("f2")
        loaded=wait_for(pc,"E1M1",lambda s:s[-1]["focus"]==2)[-1]
        require(loaded["level"]==1 and loaded["ammo"]==50,"unexpected starting map or ammo")
        print("E1M1",loaded)
        pc.key("ctrl", 300)
        fired = wait_for(pc, "shot", lambda s: s[-1]["tic"] >= loaded["tic"] + 18)[-1]
        require(fired["focus"] == 2 and fired["level"] == 1 and fired["hp"] > 0
                and 0 < fired["ammo"] < loaded["ammo"], f"no shot observed {fired}")
        require((fired["x"], fired["y"]) == (loaded["x"], loaded["y"]),
                "player moved before movement command")
        pc.key("w", 420)
        moved = wait_for(pc, "movement", lambda s: s[-1]["tic"] >= fired["tic"] + 18)[-1]
        dx, dy = moved["x"] - fired["x"], moved["y"] - fired["y"]
        require(moved["focus"] == 2 and moved["level"] == 1 and moved["hp"] > 0
                and dx * dx + dy * dy > 65536 ** 2, f"no movement observed {moved}")
        print(f"Ctrl ammo {loaded['ammo']} -> {fired['ammo']}, "
              f"W dx={dx} dy={dy} (16.16), tic={moved['tic']} PASS")


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError, ValueError, KeyError, TypeError) as error:
        raise SystemExit(f"original.py: {error}")
