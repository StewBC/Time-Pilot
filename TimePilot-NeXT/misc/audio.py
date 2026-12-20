"""Convert wav/ to NeXT Sound Kit clips in src/sounds/ or verify the bank."""
import argparse
from pathlib import Path
import re
import struct
import subprocess

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "src"
BANK = SRC / "sounds"


def convert(path, gain):
    # Normalize before applying each clip's gain, as in the Mac port.
    pcm = subprocess.check_output([
        "ffmpeg", "-v", "error", "-nostdin", "-i", str(path),
        "-af", f"loudnorm,volume={gain / 100}", "-ar", "22050", "-ac", "1",
        "-f", "s16be", "pipe:1",
    ])
    if not pcm or len(pcm) % 2 or len(pcm) > 1024 * 1024 or not any(pcm):
        raise ValueError(f"Invalid PCM for {path}")
    return struct.pack(">4s5I8x", b".snd", 32, len(pcm), 3, 22050, 1) + pcm


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    ids = (SRC / "resids.h").read_text()
    clips = []
    for line in (ROOT / "misc/audio.txt").read_text().splitlines():
        fields = line.partition("#")[0].split()
        if not fields:
            continue
        filename, loop, gain = fields
        source = ROOT / "wav" / filename
        name = source.stem
        if not re.search(rf"^#define AUDIO_{name.upper()}\s+{len(clips)}$", ids, re.M):
            raise ValueError(f"Unexpected source ID for {name}")
        clips.append((source, loop, int(gain)))
    # Verify ordering and loop flags before writing any output.
    table = (SRC / "sound.m").read_text()
    if re.findall(r'\{\s*"([a-z0-9_]+)",\s*([01])\s*\}', table) != [
        (source.stem, loop) for source, loop, gain in clips
    ]:
        raise ValueError("Update the Sound Kit clip table")
    if not args.check:
        BANK.mkdir(exist_ok=True)
    for source, loop, gain in clips:
        clip = BANK / source.with_suffix(".snd").name
        data = convert(source, gain)
        if args.check:
            if clip.read_bytes() != data:
                raise ValueError(f"Rebuild {clip}")
        else:
            clip.write_bytes(data)
    print(f"{len(clips)} NeXT clips at 22050 Hz, mono, 16-bit PCM")


if __name__ == "__main__":
    main()
