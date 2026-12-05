#!/usr/bin/env python3
"""Build TimePilot-BeOS.iso from the V1.9 BeOS release binary.

The browser player mounts this ISO as a CD-ROM in Infinite Mac's BeOS 5
machine.  BeOS only grants the execute bit to a file on a read-only ISO when
the disc carries Rock Ridge permissions, so the binary is added with the
regular-file mode 0100755 and the ISO is written with Rock Ridge extensions.
Joliet is deliberately not used: some BeOS ISO-9660 implementations prefer the
Joliet tree, which has no POSIX mode and would make the game non-executable.

Infinite Mac also guesses whether an image is a floppy from its byte size
(380-420 KiB, 780-820 KiB and 1380-1460 KiB).  A small ISO like this one would
otherwise be inserted as a floppy, so the image is padded with zero sectors to
1.5 MiB, past every floppy-sized band.  ISO readers use the volume size from
the primary volume descriptor, so the postgap is ignored.

Usage:
    pip install pycdlib
    python web/beos/make-iso.py

The release zip is downloaded when no --binary is supplied.  Pass --binary to
build from a local copy of the extracted "TimePilot" file.
"""

import argparse
import hashlib
import io
import tempfile
import urllib.request
import zipfile
from pathlib import Path

from pycdlib import pycdlib

RELEASE_URL = (
    "https://github.com/StewBC/Time-Pilot/releases/download/V1.9/"
    "TimePilot-BeOS.zip"
)
HERE = Path(__file__).resolve().parent
DEFAULT_OUTPUT = HERE / "TimePilot-BeOS.iso"
PAD_TO_BYTES = 1536 * 1024

README_TEXT = """\
Time Pilot for BeOS
===================

Double-click TimePilot to start.  Space or 1 starts a one player game,
2 starts a two player game.  F11 toggles window/full screen.  Arrow keys or
WASD steer, square brackets rotate, Space fires, P pauses, Escape returns to
the menu.

This CD was built from the TimePilot-BeOS V1.9 release.
"""


def release_binary() -> bytes:
    with tempfile.TemporaryDirectory() as tmp:
        archive_path = Path(tmp) / "TimePilot-BeOS.zip"
        urllib.request.urlretrieve(RELEASE_URL, archive_path)
        with zipfile.ZipFile(archive_path) as archive:
            return archive.read("TimePilot")


def build_iso(binary: bytes, output: Path) -> None:
    iso = pycdlib.PyCdlib()
    iso.new(interchange_level=3, vol_ident="TimePilot", rock_ridge="1.09")
    iso.add_fp(
        io.BytesIO(binary),
        len(binary),
        iso_path="/TIMEPILOT.;1",
        rr_name="TimePilot",
        file_mode=0o100755,
    )
    readme = README_TEXT.encode("utf-8")
    iso.add_fp(
        io.BytesIO(readme),
        len(readme),
        iso_path="/README.TXT;1",
        rr_name="ReadMe.txt",
        file_mode=0o100444,
    )
    iso.write(str(output))
    iso.close()

    # Append a zero-filled postgap so Infinite Mac does not mistake the small
    # ISO for a floppy.  Filesystem metadata still ends at the volume size.
    size = output.stat().st_size
    if size < PAD_TO_BYTES:
        with output.open("ab") as image:
            image.write(b"\0" * (PAD_TO_BYTES - size))


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--binary",
        type=Path,
        help="local extracted TimePilot binary (skips the release download)",
    )
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    args = parser.parse_args()

    binary = args.binary.read_bytes() if args.binary else release_binary()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    build_iso(binary, args.output)

    digest = hashlib.sha256(args.output.read_bytes()).hexdigest()
    print(f"Wrote {args.output} ({args.output.stat().st_size} bytes)")
    print(f"sha256 {digest}")


if __name__ == "__main__":
    main()
