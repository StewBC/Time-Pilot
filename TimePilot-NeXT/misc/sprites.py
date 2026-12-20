"""Encode the original PNGs as four-gray NeXT sprite runs in src/sprites.c."""

import argparse
from itertools import groupby
from pathlib import Path
import re

from gray import ROOT, build, previews

SRC = ROOT / "src"


def token(op, count):
    return bytes([op]) + count.to_bytes(3, "big")


def encode(frame):
    pixels = frame.tobytes()
    result = bytearray()
    for start in range(0, len(pixels), frame.width):
        line = bytearray()
        for visible, group in groupby(pixels[start:start + frame.width], bool):
            run = bytes(group)
            if visible:
                line += token(2, len(run)) + run + bytes(-len(run) % 4)
            else:
                line += token(3, len(run))
        result += token(1, len(line)) + line
    return result + token(0, 0)


def frames(groups):
    header = (SRC / "resids.h").read_text()
    ids = dict(re.findall(r"^#define SID_(\w+)\s+(\d+)", header, re.M))
    index = 0
    for name, group in groups.items():
        for i, frame in enumerate(group):
            if name == "font":
                char = chr(32 + i)
                key = "LETTER_" + (char if char.isdigit() or char.isupper() or char == "_" else str(ord(char)))
            else:
                base, suffix, _ = name.upper().partition("_PROP")
                key = base + (str(i) if len(group) > 1 else "") + ("_PROP" if suffix else "")
            if ids.get(key) != str(index):
                raise ValueError(f"SID_{key} expected at {index}")
            yield key, frame
            index += 1
    if index != int(ids["COUNT"]):
        raise ValueError("Missing sprites")


def source(items):
    lines = ['''//-----------------------------------------------------------------------------
// sprites.c
// Part of Time Pilot, the 1982 arcade game remake
//
// Stefan Wessels, 2024
// This is free and unencumbered software released into the public domain.

/* Four-gray game sprites, stored as big-endian runs. */
#include "sprite.h"
''']
    table = []
    for key, frame in items:
        data = encode(frame)
        lines.append(f"static const unsigned char runs_{key}[] =")
        # Octal strings keep the old compiler's initializer lists small.
        for start in range(0, len(data), 32):
            row = "".join(f"\\{byte:o}" for byte in data[start:start + 32])
            lines.append(f'    "{row}"')
        lines[-1] += ";"
        table.append(f"    {{{{0, 0, {frame.height}, {frame.width}}}, runs_{key}}},")
    lines += ["", "const tSpriteInfo sprites[SID_COUNT] = {", *table, "};", ""]
    return "\n".join(lines)


def check_pixels(path, items, groups):
    # Output order of the headless C build's --pixels option.
    with path.open("rb") as stream:
        for key, frame in items + [next(previews(groups))]:
            expected = frame.tobytes()
            if stream.read(len(expected)) != expected:
                raise ValueError(f"C rendering differs at {key}")
        if stream.read(1):
            raise ValueError("Extra pixels after title")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="compare without writing")
    parser.add_argument("--pixels", type=Path, help="check output of timepilot --pixels")
    args = parser.parse_args()
    groups = build()
    items = list(frames(groups))
    path = SRC / "sprites.c"
    code = source(items)
    if args.check or args.pixels:
        if path.read_text() != code:
            raise ValueError(f"Regenerate {path} with misc/sprites.py")
        if args.pixels:
            check_pixels(args.pixels, items, groups)
            print("All sprite and title pixels match")
        print("Checked", len(items), "sprites")
    else:
        path.write_text(code)
        print("Wrote", len(items), "sprites to", path)
