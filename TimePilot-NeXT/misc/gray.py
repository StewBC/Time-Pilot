"""Build the NeXT two-bit sheets from the local Mac originals."""

import argparse
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
PALETTE = bytes.fromhex("000000 555555 aaaaaa ffffff")

# Mac misc/convert.txt order. Each row gives the frame count, then the
# source RGBs for dark gray, light gray and white. Black is the skip color.
SHEETS = {
    "font":       (80, "",       "",       "ffffff"),
    "astro0":     (1,  "800000", "b0b000 808080", ""),
    "astro1":     (1,  "800000", "b0b000 808080", ""),
    "astro2":     (1,  "800000", "b0b000 808080", ""),
    "bomb":       (2,  "f00000", "f0f000", "f0f0f0"),
    "boomerang":  (8,  "",       "",       "f0f000"),
    "cloud0":     (1,  "808080", "f0f0f0", ""),
    "cloud1":     (1,  "808080", "f0f0f0", ""),
    "cloud2":     (1,  "808080", "f0f0f0", ""),
    "expl_bmrng": (4,  "f00000", "00c0f0", "f0f000"),
    "expl_large": (4,  "f00000", "f0f000", "f0f0f0"),
    "expl_sblt":  (4,  "f00000", "00c0f0", "f0f000"),
    "expl_small": (4,  "f00000", "f0f000", "f0f0f0"),
    "expl_wepns": (4,  "f00000", "f0f000", "f0f0f0"),
    "l0enemy":    (16, "800000", "608000", "b0b000"),
    "l1enemy":    (16, "608000", "00c000", "f00000"),
    "l2enemy":    (9,  "800000", "b0b000", "00c0f0"),
    "l3enemy":    (16, "0050f0", "00c0f0", "f0f000"),
    "l4enemy":    (4,  "0050f0", "00c0f0", "f0f0f0"),
    "l0boss":     (8,  "808080", "f08000", "f0f0f0"),
    "l1boss":     (8,  "800000", "808080", "f0f0f0"),
    "l2boss":     (8,  "0050f0", "f08000", "f0f0f0"),
    "l3boss":     (8,  "00c0f0", "608000", "f0f0f0"),
    "l4boss":     (2,  "0000a0", "0050f0", "123400"),
    "l1bomber":   (8,  "800000", "b0b000", "f0f0f0"),
    "number":     (6,  "",       "",       "f0f0f0"),
    "parachute":  (4,  "f00000", "f0f000", "f0f0f0"),
    "player":     (32, "0050f0", "c000c0", "f0f0f0"),
    "progress":   (1,  "0050f0", "00c0f0", "f08000"),
    "rocket":     (16, "f00000", "b0b000", "f0f0f0"),
    "sbullet":    (8,  "00c0f0", "f00000", "f0f000"),
    "stage":      (1,  "0050f0", "00c0f0", "f00000"),
    "timepilot":  (1,  "f00000", "f08000", "f0f000"),
    "tpsmall":    (1,  "f00000", "f08000", "f0f000"),
}
PROPS = {"l0enemy", "l1enemy", "l2enemy", "l1boss", "l2boss", "l1bomber"}

# The 320x200 splash has its own palette and no sprite ID.
SPLASH = ("000050 0010a0 400000 503000 606060",
          "0050f0 00c0f0 700000 800000 f00000 f08000",
          "f0f000 f0f0f0")


def remap(source, name, alternate=False):
    groups = SPLASH if name == "splash" else SHEETS[name][1:]
    colors = {"000000": 0}
    for shade, group in enumerate(groups, 1):
        for rgb in group.split():
            colors[rgb] = shade
    if name == "font":
        colors["1bcad7"] = 0  # guides between cells
    if name in PROPS:
        colors["123400"], colors["432100"] = (0, 2) if alternate else (2, 0)

    # Keep shade numbers as bytes, like the frame proof's indexPix.
    lookup = {tuple(bytes.fromhex(rgb)): shade for rgb, shade in colors.items()}
    pixels = bytearray()
    for r, g, b, a in source.getdata():
        if a == 0:
            pixels.append(0)
        elif a == 255 and (r, g, b) in lookup:
            pixels.append(lookup[r, g, b])
        else:
            raise ValueError(f"{name}: unmapped pixel {r:02x}{g:02x}{b:02x}/{a}")

    # Keep a light rim on cloud tops without filling the sky with the
    # same shade as the aircraft. Work upwards so the sample is unmodified.
    if name.startswith("cloud"):
        above = 2 * source.width
        for i in reversed(range(above, len(pixels))):
            if pixels[i] == pixels[i - above] == 2:
                pixels[i] = 1
    return Image.frombytes("L", source.size, bytes(pixels))


def frame_boxes(source, name):
    """Match the Mac's common crop before either prop phase is hidden."""
    if name == "font":
        return [(x, y, x + 8, y + 8) for y in range(1, source.height, 9)
                for x in range(1, source.width, 9)]

    count = SHEETS[name][0]
    width, remainder = divmod(source.width, count)
    if remainder:
        raise ValueError(f"{name}: expected {count} equal frames")
    alpha = source.getchannel("A")
    offsets = range(0, source.width, width)
    union = Image.new("L", (width, source.height))
    for x in offsets:
        union.paste(255, (0, 0, width, source.height),
                    alpha.crop((x, 0, x + width, source.height)))
    left, top, right, bottom = union.getbbox()
    return [(x + left, top, x + right, bottom) for x in offsets]


def frames(sheet, boxes):
    for box in boxes:
        frame = sheet.crop(box)
        # Pad on the right to a whole number of 68040 longwords.
        yield frame.crop((0, 0, (frame.width + 3) & ~3, frame.height))


def output(path, pixels, check, sprite=False):
    image = pixels.copy()
    image.putpalette(PALETTE)
    if sprite:
        image.info["transparency"] = 0
    if check:
        with Image.open(path) as saved:
            if (saved.size != image.size or saved.getpalette() != image.getpalette()
                    or saved.info.get("transparency") != image.info.get("transparency")
                    or saved.tobytes() != image.tobytes()):
                raise ValueError(f"{path} differs from the remap")
    else:
        path.parent.mkdir(parents=True, exist_ok=True)
        image.save(path, bits=2)


def build(check=None):
    """Remap in memory. Only the standalone gray tool writes or checks PNGs."""
    sources = {p.stem: p for p in (ROOT / "png").glob("*.png")}
    missing = sources.keys() ^ (SHEETS.keys() | {"splash"})
    if missing:
        raise ValueError(f"Unexpected or missing source sheets: {sorted(missing)}")
    sprites = {}
    props = {}
    for name in SHEETS:
        source = Image.open(sources[name]).convert("RGBA")
        boxes = frame_boxes(source, name)
        for alternate in range(2 if name in PROPS else 1):
            key = name + ("_prop" if alternate else "")
            sheet = remap(source, name, alternate)
            if check is not None:
                output(ROOT / "gray" / f"{key}.png", sheet, check, sprite=True)
            group = props if alternate else sprites
            group[key] = list(frames(sheet, boxes))
    sprites.update(props)  # Mac SID order puts all alternate phases last.
    if sum(map(len, sprites.values())) != 354:
        raise ValueError("Frame count differs from the Mac SID_COUNT")
    if check is not None:
        splash = Image.open(sources["splash"]).convert("RGBA")
        output(ROOT / "gray/splash.png", remap(splash, "splash"), check)
    return sprites


def previews(sprites):
    """Static 1x checks. Text and panel positions follow the Mac ui.c."""
    def draw(name, x, y, index=0, ink=None):
        frame = sprites[name][index]
        mask = frame.point(lambda v: 255 if v else 0)
        screen.paste(frame if ink is None else ink, (x, y), mask)

    def label(x, y, text, ink=3):
        for col, char in enumerate(text, x):
            draw("font", col * 8, y * 8, ord(char) - 32, ink)

    screen = Image.new("L", (320, 240))
    label(29, 3, "HIGH SCORE", 2)
    label(31, 4, "   65816")
    label(35, 6, "1-UP", 2)
    label(37, 7, "00")
    label(35, 9, "2-UP", 2)
    label(37, 10, "00")
    panel = screen.copy()

    label(12, 0, "PLAY")
    draw("timepilot", 32, 16)
    label(5, 6, "PLEASE PRESS 1 OR 2")
    label(6, 8, "AND TRY THIS GAME", 2)
    label(5, 10, "KEYBOARD OR JOYSTICK")
    label(6, 12, "JOYSTICK NOT FOUND", 2)
    label(5, 14, "1ST BONUS 10000 PTS.")
    label(5, 16, "AND EVERY 50000 PTS.")
    label(8, 19, "^ KONAMI 1982")
    label(7, 22, "THIS VERSION BY", 2)
    label(5, 24, "STEFAN WESSELS 2024", 2)
    label(5, 26, "NEXT VERSION - 2026", 2)
    yield "title", screen

    for year, stage, scenery in [(1910, 1, "cloud"), (2001, 5, "astro")]:
        screen = panel.copy()
        draw("tpsmall", 224, 0)
        for i in range(stage):
            draw("stage", 312 - i * 8, 128)
        for x in (288, 304):
            draw("player", x, 152, 24)
        for x in range(224, 320, 16):
            draw("progress" if stage == 1 else "l4enemy", x, 232)

        # Initial positions from spawnMinX/Y in the Mac data.c.
        for kind, x, y in [(0, 128, 188), (1, -8, 184), (2, 160, 168),
                           (1, 32, 120), (0, 0, 60), (1, 112, 56),
                           (2, 32, 40), (1, 160, -8)]:
            draw(f"{scenery}{kind}", x, y)
        background = screen.copy()
        draw("player", 104, 112, 24)
        label(10, 12, "PLAYER 1")
        label(10, 17, f"A.D. {year}")
        label(10, 20, f"STAGE {stage}")
        yield f"{year}-intro", screen

        # Put the boss, weapons and smaller targets together for contrast.
        screen = background
        label(34, 7, "12400" if stage == 1 else "52100")
        draw("player", 104, 112, 28)
        for x, y in [(126, 105), (138, 93), (150, 81)]:
            screen.paste(3, (x, y, x + 2, y + 2))
        draw("expl_small", 163, 62, 3)
        if stage == 1:
            draw("l0boss", 146, 20, 4)
            draw("parachute", 13, 91, 1)
            draw("boomerang", 78, 87, 3)
            for x, y, angle in [(16, 18, 1), (40, 65, 2), (70, 45, 3),
                                (192, 95, 7), (159, 131, 9), (75, 191, 14),
                                (32, 209, 15), (189, 208, 10)]:
                draw("l0enemy", x, y, angle)
            for x, y in [(87, 74), (146, 134), (166, 109), (93, 167)]:
                screen.paste(2, (x, y, x + 2, y + 2))
        else:
            draw("l4boss", 64, 17, 1)
            for x, y, phase in [(17, 87, 0), (49, 73, 1), (79, 59, 2),
                                (187, 39, 3), (185, 104, 1), (136, 156, 2),
                                (45, 183, 3), (171, 212, 0)]:
                draw("l4enemy", x, y, phase)
            for x, y, phase in [(72, 93, 0), (155, 112, 3), (131, 142, 4),
                                (78, 153, 1), (107, 82, 2)]:
                draw("sbullet", x, y, phase)
        yield str(year), screen


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="compare without writing")
    args = parser.parse_args()
    for name, screen in previews(build(args.check)):
        output(ROOT / "docs/art" / f"{name}.png", screen, args.check)
    print("Checked" if args.check else "Wrote", "354 sprites, splash and five screens")
