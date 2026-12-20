# Building Time Pilot on NeXTSTEP 3.3

The complete game builds from [src/](../src/) on a Motorola 68k NeXT running NeXTSTEP 3.3. The [makefile](../src/makefile) uses the NeXT C and Objective-C compiler, `make`, Application Kit and Sound Kit. Install the NeXTSTEP 3.3 developer tools and headers for 68k before building.

## Transferring by floppy

Choose the [game or source archive](../README.md#choose-a-download). Each fits on a separate blank 1.44 MB DOS floppy. Transfer the compressed file in binary mode to a writable folder on the NeXT hard disk. Use the filename shown by `ls` if DOS changes it to uppercase. Some sound filenames exceed the DOS 8.3 limit, so unpack on the NeXT.

To [play the compiled game](../README.md#run-the-compiled-game), run `gzip -dc tpplay.tgz | tar xf -` and open **TimePilot.app** in File Viewer. To build the game, run `gzip -dc tpsrc.tgz | tar xf -` and follow the steps below.

## Build and run

In a Workspace Terminal, start in the repository root or the folder where you unpacked `tpsrc.tgz`.

```sh
cd src
make
```

Double-click the **TimePilot.app** jet icon in File Viewer. Press **1** or **Space** to start a one-player game. See [Controls](../README.md#controls) for the other keys. To launch from a Workspace Terminal in `src/`, run `./TimePilot.app/TimePilot`.

The default game caches the sprites and draws into a buffered 640 × 480 window. To build the original 320 × 240 size as a second app, run this command in `src/`.

```sh
make timepilot1x
```

Open **1x/TimePilot.app** in File Viewer. You can build either size first and keep both.

## What's in the app

The [sprite table](../src/sprites.c) contains the four-gray artwork for both sizes. The linker embeds the 48 × 48 jet icon from [pilot.tif](../src/pilot.tif) and the Workspace header from [icon.hdr](../src/icon.hdr) in the executable's `__ICON` segment. The build copies all 20 [sound files](../src/sounds/) into the package.

Move or copy **TimePilot.app** as one item. Keep the names `TimePilot.app/TimePilot` and `TimePilot.app/sounds/` intact. The game loads its sounds from the package at startup. It keeps high scores in memory until you quit.

Run the same make command after editing. For a full rebuild, run `make clean` in `src/` first. Cleaning removes the object files and both built copies of the game, including their packaged sounds. 

## Rebuilding the assets

This optional step uses a full clone on a modern host. The source floppy contains everything needed by NeXT `make`. The originals and conversion tools are available in the repository.

Install Python 3 with Pillow and put `ffmpeg` on your path. The supplied assets were verified with Pillow 11.3.0 and FFmpeg 9.0.2. Other FFmpeg versions may produce slightly different samples.

From the repository root, run the following commands to regenerate the game assets.

```sh
python3 misc/sprites.py
python3 misc/icon.py
python3 misc/audio.py
```

| Tool | Inputs | Output |
| --- | --- | --- |
| [sprites.py](../misc/sprites.py) | [Original PNGs](../png/) and [sprite IDs](../src/resids.h) | All 354 sprites in `src/sprites.c` |
| [icon.py](../misc/icon.py) | Player and cloud sprites | Workspace icon in `src/pilot.tif` |
| [audio.py](../misc/audio.py) | [Original WAVs](../wav/) and [loop and gain settings](../misc/audio.txt) | 20 mono 22,050 Hz Sound Kit clips in `src/sounds/` |

Add `--check` to any of these commands to compare the regenerated data with the files in `src/` without overwriting them. Both graphics tools convert the PNGs to four grays in memory. To inspect the intermediate sheets and screen previews, run `python3 misc/gray.py`. It writes to `gray/` and `docs/art/`.

Copy the updated `src/` to the NeXT and run the usual build command.

## Building in Previous

Copy the complete `src/` directory into the host's shared folder. Preserve filename case and copy the TIFF and sound files in binary mode. If the guest mounts the share at `/Net/nfs`, run these commands in a guest Terminal.

```sh
cd /Net/nfs/src
make
```

Open `/Net/nfs/src/TimePilot.app` in File Viewer. Press Command-U to refresh the listing if needed. If the share is read-only, copy `src/` to a writable directory on the guest first.

## Troubleshooting

- **Missing headers or libraries.** Check that `/NextDeveloper/Headers` is available. Keep the developer CD mounted if the headers point there. The tested system used `/NextDeveloper/Headers/ansi/stdio.h`, `/usr/lib/libNeXT_s.a` and `/lib/libsys_s.a`.
- **Make cannot find a source file.** Check filename case and modification times. NeXT make treats a timestamp of zero as a missing file.
- **DPS client library error.** A remote shell may lack a Window Server connection. Launch from File Viewer or a Terminal in the NeXT Workspace.
- **Missing sounds.** Check for 20 lowercase `.snd` files in the app's `sounds/` directory. Run the build command again to restore the copies. The startup log records the directory, any skipped clips and whether Sound Kit opened the audio device. Look in `/tmp/timepilot-cache.log` for 2× or `/tmp/timepilot.log` for 1×.
