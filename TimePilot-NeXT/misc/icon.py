"""Compile the Workspace icon from the game's four-gray sprite indices."""

import argparse
import struct

from gray import ROOT, build


def icon(sprites):
    # Workspace reads a single uncompressed strip, four pixels per byte.
    strip = bytearray(48 * 12)

    def draw(frame, left, top, scale=1):
        for y in range(48):
            v = (y - top) // scale
            if not 0 <= v < frame.height:
                continue
            for x in range(48):
                u = (x - left) // scale
                if 0 <= u < frame.width:
                    shade = frame.getpixel((u, v))
                    if shade:
                        pos = y * 12 + x // 4
                        shift = 6 - 2 * (x % 4)
                        strip[pos] = (strip[pos] & ~(3 << shift)) | (shade << shift)

    draw(sprites["cloud0"][0], 2, 3)
    draw(sprites["cloud1"][0], 25, 35)
    draw(sprites["player"][29], -2, -1, 3)

    # Big-endian TIFF. Inline SHORT values occupy the high word.
    tags = [(256, 3, 48), (257, 3, 48), (258, 3, 2), (259, 3, 1),
            (262, 3, 1), (273, 4, 8), (277, 3, 1), (278, 3, 48),
            (279, 4, len(strip)), (284, 3, 1)]
    data = struct.pack(">2sHI", b"MM", 42, 8 + len(strip)) + strip
    data += struct.pack(">H", len(tags))
    for tag, kind, value in tags:
        data += struct.pack(">HHII", tag, kind, 1, value << 16 if kind == 3 else value)
    return data + struct.pack(">I", 0)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    path = ROOT / "src/pilot.tif"
    data = icon(build())
    if parser.parse_args().check:
        if path.read_bytes() != data:
            raise SystemExit(f"Rebuild {path}")
    else:
        path.write_bytes(data)
    print(f"{path.name}: 48 x 48, two bits per pixel")
