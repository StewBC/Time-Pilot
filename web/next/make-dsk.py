#!/usr/bin/env python3
"""Build web/next/TimePilot-NeXT.dsk from the TimePilot-NeXT play archive.

The disk is a 4 MiB raw image with a NeXTSTEP dlV3 disk label at sector 0
and a big-endian 4.3BSD UFS1 partition mounted at /timepilot.  The release
archive supplies the compiled TimePilot.app; this script adds it to the
filesystem under the lowercase path timepilot.app/timepilot (so the page's
one-click launcher can type it without Shift modifiers), fixes the directory
entries for NeXT's UFS, and writes the disk label checksum needed by NeXTSTEP.

Requires Python 3 and NetBSD/MirBSD makefs (the Ubuntu/Debian package is
`makefs`).  For example:

    sudo apt install makefs
    python3 web/next/make-dsk.py

Pass --makefs if makefs is not on PATH, or --archive to use an already
downloaded copy of tpplay.tgz from the V1.91 release.
"""

import argparse
import hashlib
import os
import shutil
import struct
import subprocess
import sys
import tarfile
import tempfile
import urllib.request
from pathlib import Path

# The volume mounts at /timepilot (lowercase) so the page's one-click launcher
# can type the path without Shift modifiers (Infinite Mac's embed control
# messages carry physical key codes but no Shift state).
VOLUME_LABEL = b"timepilot"
APP_BUNDLE = "timepilot.app"
APP_BINARY = "timepilot"

HERE = Path(__file__).resolve().parent
REPO = HERE.parent.parent
DEFAULT_OUTPUT = HERE / "TimePilot-NeXT.dsk"
REPO_README = REPO / "TimePilot-NeXT" / "src" / "readme"

ARCHIVE_URL = "https://github.com/StewBC/Time-Pilot/releases/download/V1.91/tpplay.tgz"
ARCHIVE_SHA256 = "ef0e411d609b13d352aae1db2e0f4770d5f630fcf44f991d7ae091832ab52191"

# Sector geometry used by the NeXT STEP 3.3/Previous disk images.
SECTOR_BYTES = 1024
TOTAL_SECTORS = 4096            # 4 MiB
FRONT_SECTORS = 160            # area before the filesystem, as on NeXT disks
PART_SECTORS = TOTAL_SECTORS - FRONT_SECTORS
FS_BYTES = PART_SECTORS * SECTOR_BYTES
BASE_OFFSET = FRONT_SECTORS * SECTOR_BYTES

# UFS1 layout produced by makefs below.
BLOCK_BYTES = 8192
FRAGMENT_BYTES = 1024
INODE_BYTES = 128
INODES_PER_BLOCK = BLOCK_BYTES // INODE_BYTES


def die(message):
    print("make-dsk.py: " + message, file=sys.stderr)
    raise SystemExit(1)


def find_makefs(explicit):
    if explicit:
        path = Path(explicit)
        if not path.is_file():
            die(f"makefs is not at {path}")
        return str(path)
    on_path = shutil.which("makefs")
    if on_path:
        return on_path
    for candidate in (
        "/usr/sbin/makefs",
        "/usr/local/sbin/makefs",
        "/usr/pkg/sbin/makefs",
        "/opt/homebrew/sbin/makefs",
    ):
        if Path(candidate).is_file():
            return candidate
    die("makefs not found; install it (Ubuntu/Debian: sudo apt install makefs) "
        "or pass --makefs /path/to/makefs")


def download_archive(destination):
    print("Downloading", ARCHIVE_URL)
    with urllib.request.urlopen(ARCHIVE_URL) as response, destination.open("wb") as out:
        shutil.copyfileobj(response, out)


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def extract_app(archive, destination):
    """Extract only the TimePilot.app members of tpplay.tgz safely.

    The archive's TimePilot.app/TimePilot names become timepilot.app/timepilot
    in the destination tree; file data and permissions are unchanged.
    """
    with tarfile.open(archive, "r:gz") as tar:
        for member in tar.getmembers():
            relative = Path(member.name)
            if relative.is_absolute() or ".." in relative.parts:
                die(f"unexpected archive member {member.name}")
            if not relative.parts or relative.parts[0] != "TimePilot.app":
                continue
            parts = list(relative.parts)
            parts[0] = APP_BUNDLE
            if len(parts) == 2 and parts[1] == "TimePilot":
                parts[1] = APP_BINARY
            target = destination.joinpath(*parts)
            if member.isdir():
                target.mkdir(parents=True, exist_ok=True)
                os.chmod(target, member.mode & 0o777)
            elif member.isreg():
                target.parent.mkdir(parents=True, exist_ok=True)
                source = tar.extractfile(member)
                if source is None:
                    die(f"cannot read {member.name}")
                with target.open("wb") as out:
                    shutil.copyfileobj(source, out)
                os.chmod(target, member.mode & 0o777)
            else:
                die(f"unexpected archive member type for {member.name}")
    shutil.copyfile(REPO_README, destination / "ReadMe.txt")
    os.chmod(destination / "ReadMe.txt", 0o444)


def mtree_spec(root, destination):
    """Describe the tree with root ownership so NeXT can read every file."""
    lines = ["#mtree", ". type=dir uid=0 gid=0 mode=755"]
    for directory, dirnames, filenames in os.walk(root):
        dirnames.sort()
        filenames.sort()
        for name in dirnames + filenames:
            path = Path(directory) / name
            relative = path.relative_to(root).as_posix()
            if relative == ".":
                continue
            stat = path.stat()
            if path.is_dir():
                lines.append(f"./{relative} type=dir uid=0 gid=0 mode={stat.st_mode & 0o777:o}")
            else:
                lines.append(f"./{relative} type=file uid=0 gid=0 mode={stat.st_mode & 0o777:o}")
    destination.write_text("\n".join(lines) + "\n")


def build_filesystem(makefs, source, filesystem, mtree):
    command = [
        makefs,
        "-t", "ffs",
        "-B", "be",
        "-S", str(SECTOR_BYTES),
        "-s", str(FS_BYTES),
        "-F", str(mtree),
        "-o", "bsize=8192,fsize=1024,version=1,density=4096,minfree=10,optimization=time",
        str(filesystem),
        str(source),
    ]
    subprocess.run(command, check=True)


def make_label():
    label = bytearray(1024)

    def put(offset, compact, *values):
        struct.pack_into(compact, label, offset, *values)

    # NeXT disklabel (dlV3).  The field offsets match Previous/NeXTSTEP's
    # struct disk_label and disktab for 1024-byte sectors.
    put(0, ">4sii24sII", b"dlV3", 0, 0, VOLUME_LABEL, 0, 0x031291BC)
    put(44, ">24s24s", VOLUME_LABEL, b"fixed_rw_scsi")
    put(92, ">iiiiihhhhhh", SECTOR_BYTES, 4, 16, TOTAL_SECTORS // 64, 3600,
        FRONT_SECTORS, 0, 0, 0, 0, 0)
    put(124, ">ii", 32, 96)
    put(132, ">24s", b"sdmach")
    put(156, ">32s", b"localhost")
    put(188, ">2s", b"ab")

    # Partition a spans the sectors after the front porch and is auto-mounted.
    partition = 190
    put(partition, ">iihhHhhBB", 0, PART_SECTORS, 8192, 1024, 0x7400, 16, 4096, 10, 1)
    put(partition + 20, ">16s", b"")
    put(partition + 36, ">10s", b"\x014.3BSD")
    for index in range(1, 8):
        offset = partition + index * 46
        put(offset, ">iihhHhhBB", -1, -1, -1, -1, 0, -1, -1, 255, 0)
        put(offset + 20, ">16s", b"")
        put(offset + 36, ">10s", b"")

    # NeXT expects the one's-complement sum of the first 558 bytes, stored
    # big-endian at offset 558.  Without it NeXTSTEP reports "Label checksum
    # error" and refuses to mount the disk.
    checksum = 0
    for index in range(0, 558, 2):
        checksum += (label[index] << 8) | label[index + 1]
        checksum = (checksum & 0xFFFF) + (checksum >> 16)
    checksum &= 0xFFFF
    put(558, ">H", checksum)
    return label


class UfsEditor:
    """Small UFS1 reader/writer used to adjust the directory entries."""

    def __init__(self, image):
        self.data = bytearray(image)
        sectors = struct.unpack_from(">512i", self.data, BASE_OFFSET + 8 * 1024)
        self.fs_size = sectors[9]
        self.bsize = sectors[12]
        self.fsize = sectors[13]
        self.frag = sectors[14]
        self.fragshift = sectors[24]
        self.bshift = sectors[20]
        self.iblkno = sectors[4]
        self.inopb = sectors[30]
        self.ipg = sectors[46]
        self.fpg = sectors[47]
        self.cgoffset = sectors[6]
        self.cgmask = sectors[7]
        if (self.bsize, self.fsize, self.frag, self.inopb) != (
            BLOCK_BYTES, FRAGMENT_BYTES, BLOCK_BYTES // FRAGMENT_BYTES, INODES_PER_BLOCK
        ) or struct.unpack_from(">I", self.data, BASE_OFFSET + 8 * 1024 + 1372)[0] != 0x011954:
            die("makefs did not produce the expected big-endian UFS1 filesystem")

    def inode_offset(self, number):
        group = number // self.ipg
        group_start = group * self.fpg + self.cgoffset * (group & ~self.cgmask)
        block = ((number % self.ipg) // self.inopb) << self.fragshift
        return BASE_OFFSET + (group_start + self.iblkno + block) * FRAGMENT_BYTES + (
            number % self.inopb
        ) * INODE_BYTES

    def inode(self, number):
        offset = self.inode_offset(number)
        return self.data[offset:offset + INODE_BYTES]

    def block_address(self, inode, logical):
        if logical < 12:
            return struct.unpack_from(">I", inode, 40 + 4 * logical)[0]
        indirect = struct.unpack_from(">I", inode, 88)[0]
        if indirect == 0:
            die("unexpected gap in a UFS file")
        entry = BASE_OFFSET + indirect * FRAGMENT_BYTES + 4 * (logical - 12)
        return struct.unpack_from(">I", self.data, entry)[0]

    def read_file(self, inode, size, start=0, length=None):
        if length is None:
            length = size
        end = min(size, start + length)
        result = bytearray()
        position = start
        while position < end:
            block = position // BLOCK_BYTES
            within = position % BLOCK_BYTES
            take = min(BLOCK_BYTES - within, end - position)
            fragment = self.block_address(inode, block)
            offset = BASE_OFFSET + fragment * FRAGMENT_BYTES + within
            result += self.data[offset:offset + take]
            position += take
        return bytes(result)

    def write_file(self, inode, offset, data):
        written = 0
        while written < len(data):
            position = offset + written
            block = position // BLOCK_BYTES
            within = position % BLOCK_BYTES
            take = min(BLOCK_BYTES - within, len(data) - written)
            fragment = self.block_address(inode, block)
            start = BASE_OFFSET + fragment * FRAGMENT_BYTES + within
            self.data[start:start + take] = data[written:written + take]
            written += take

    def fix_directory(self, number):
        inode = self.inode(number)
        size = struct.unpack_from(">I", inode, 12)[0]
        contents = bytearray(self.read_file(inode, size))
        entries = []
        offset = 0
        while offset < len(contents):
            inode_number, record_length = struct.unpack_from(">IH", contents, offset)
            if inode_number == 0 or record_length == 0:
                break
            # makefs writes a FreeBSD-style directory entry: byte 6 is d_type
            # and byte 7 is d_namlen.  NeXT's struct direct has a 16-bit
            # d_namlen at bytes 6-7, so clear the stray d_type byte.
            contents[offset + 6] = 0
            name_length = contents[offset + 7]
            name = contents[offset + 8:offset + 8 + name_length].decode("latin1")
            entries.append((inode_number, name))
            offset += record_length
        self.write_file(inode, 0, bytes(contents))
        return entries

    def walk(self, number, path, source):
        checked = 0
        for child, name in self.fix_directory(number):
            if name in (".", ".."):
                continue
            inode = self.inode(child)
            mode, _, uid, gid = struct.unpack_from(">HHHH", inode, 0)
            size = struct.unpack_from(">I", inode, 12)[0]
            kind = mode & 0o170000
            full = path.rstrip("/") + "/" + name
            if kind == 0o040000:
                checked += self.walk(child, full, source)
            elif kind == 0o100000:
                data = self.read_file(inode, size)
                local = source / full.lstrip("/")
                with local.open("rb") as stream:
                    if data != stream.read():
                        die(f"filesystem contents differ from source at {full}")
                expected_mode = 0o100000 | (local.stat().st_mode & 0o777)
                if mode != expected_mode or uid != 0 or gid != 0:
                    die(f"metadata mismatch for {full}: mode={mode:o} uid={uid} gid={gid}")
                print(f"  verified {full} ({size} bytes)")
                checked += 1
            else:
                die(f"unexpected file type in {full}")
        return checked

    def correct_directories(self, source):
        print("Fixing directory entries and verifying file contents")
        checked = self.walk(2, "/", source)
        return checked


def assemble_disk(label, filesystem):
    filesystem_data = filesystem.read_bytes()
    if len(filesystem_data) != FS_BYTES:
        die("makefs produced an unexpected filesystem size")
    disk = bytearray(TOTAL_SECTORS * SECTOR_BYTES)
    disk[:len(label)] = label
    disk[BASE_OFFSET:BASE_OFFSET + len(filesystem_data)] = filesystem_data
    return disk


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--archive", type=Path, help="local tpplay.tgz (defaults to the V1.91 release)")
    parser.add_argument("--makefs", help="path to makefs (defaults to searching PATH and common sbin directories)")
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT, help="disk image to write")
    args = parser.parse_args()

    makefs = find_makefs(args.makefs)
    with tempfile.TemporaryDirectory() as temporary:
        temporary = Path(temporary)
        archive = args.archive
        if archive is None:
            archive = temporary / "tpplay.tgz"
            download_archive(archive)
        if not archive.is_file():
            die(f"archive not found: {archive}")
        digest = sha256(archive)
        if digest != ARCHIVE_SHA256:
            die(f"{archive} SHA-256 is {digest}, expected {ARCHIVE_SHA256}")
        source = temporary / "source"
        source.mkdir()
        extract_app(archive, source)
        mtree = temporary / "mtree"
        mtree_spec(source, mtree)
        filesystem = temporary / "filesystem.img"
        build_filesystem(makefs, source, filesystem, mtree)
        disk = assemble_disk(make_label(), filesystem)
        editor = UfsEditor(disk)
        checked = editor.correct_directories(source)
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_bytes(editor.data)
    print(f"Wrote {args.output}")
    print(f"Verified {checked} files on the filesystem")
    print("SHA-256:", sha256(args.output))


if __name__ == "__main__":
    main()
