"""Prepare a local DOOM 1.9 shareware disk from an intact Doom Sports build."""
import argparse
import hashlib
import json
from pathlib import Path
import struct


OUT = Path(__file__).resolve().parent / "out"
DEST = OUT / "shareware.img"
SIZE = 4196020
SHA256 = "1d7d43be501e67d927e415e0b8f3e29c3bf33075e859721816f652a526cac771"


def checked_image(wad=None):
    """Build in memory. With no input, verify an existing disk byte for byte."""
    disk = bytearray((OUT / "os.img").read_bytes())
    layout = json.loads((OUT / "map.json").read_text(encoding="utf-8"))
    if hashlib.sha256(disk).hexdigest() != layout["disk_sha256"]:
        raise ValueError("os.img and map.json do not match. Use files from the same build.")

    def region(name):
        address, offset, size = layout[name][:3]
        if (any(type(v) is not int for v in (address, offset, size))
                or offset < 8192 or address != offset - 8192 + 0x200000
                or size <= 0 or offset + size > len(disk)):
            raise ValueError(f"Invalid {name} range in map.json.")
        return offset, size

    field, width = region("doom_wad_bytes")
    offset, capacity = region("doom_wad")
    if (width != 4 or field + width > offset or capacity < SIZE
            or struct.unpack_from("<I", disk, field)[0] != capacity
            or disk[offset:offset + 4] != b"IWAD"):
        raise ValueError("The disk does not have a compatible IWAD slot.")
    installed = None
    if wad is None:
        installed = DEST.read_bytes()
        wad = installed[offset:offset + SIZE]
    if len(wad) != SIZE or hashlib.sha256(wad).hexdigest() != SHA256:
        raise ValueError(f"Expected unmodified DOOM1.WAD from DOOM shareware 1.9 "
                         f"({SIZE:,} bytes, SHA-256 {SHA256}).")
    struct.pack_into("<I", disk, field, SIZE)
    disk[offset:offset + capacity] = wad + bytes(capacity - SIZE)
    if installed is not None and disk != installed:
        raise ValueError("The installed disk differs from this build. Reinstall with --replace.")
    return disk


def main():
    parser = argparse.ArgumentParser(
        description="Use your DOOM 1.9 shareware IWAD to make out/shareware.img. "
                    "The original out/os.img is preserved.",
        epilog='Windows: py install_wad.py "C:\\Games\\DOOM1.WAD"  |  '
               'Linux: python3 install_wad.py ~/games/doom1.wad')
    parser.add_argument("wad", type=Path, metavar="DOOM1.WAD", help="path to your extracted IWAD")
    parser.add_argument("--replace", action="store_true", help="replace an existing out/shareware.img")
    args = parser.parse_args()
    try:
        with args.wad.expanduser().open("rb") as source:
            image = checked_image(source.read(SIZE + 1))
        if args.replace and DEST.exists():
            if DEST.is_symlink() or not DEST.is_file() or DEST.stat().st_nlink != 1:
                raise ValueError("Refusing to replace a linked or non-regular file.")
            DEST.unlink()
        with DEST.open("xb") as target:
            target.write(image)
    except FileExistsError:
        parser.error("out/shareware.img already exists. Use --replace to rebuild it.")
    except (OSError, ValueError, KeyError, TypeError) as exc:
        parser.error(str(exc))
    print(f"Created {DEST}\nSHA-256 {hashlib.sha256(image).hexdigest()}")
    print("Boot this disk locally and press F2 to play.")


if __name__ == "__main__":
    main()
