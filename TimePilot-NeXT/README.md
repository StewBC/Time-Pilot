# Time Pilot for NeXTSTEP 3.3

This is a NeXTSTEP port of my [Mac 68k version](https://github.com/StewBC/Time-Pilot/tree/master/TimePilot-Mac68k) of *Time Pilot*, a tribute to Konami's 1982 arcade game.

The game uses all four shades of gray on a monochrome NeXTstation. It opens in a 640 × 480 window by default. You can also build a 320 × 240 version.

## Choose a download

Choose one archive from **Releases** for a Motorola 68k NeXT running NeXTSTEP 3.3.

| Archive | Use it to | Contents |
| --- | --- | --- |
| `tpplay.tgz` | Play without installing developer tools | The 640 × 480 **TimePilot.app** with its jet icon and all 20 sounds |
| `tpsrc.tgz` | Build either window size on your NeXT | The complete [src/](src/) directory, including the makefile, artwork, icon and sounds |

Each archive fits on one blank 1.44 MB MS-DOS floppy. Copy the archive to a writable folder on the NeXT hard disk. If DOS uppercases the name, use the spelling shown by `ls`. Unpack it on the NeXT to preserve long filenames, capitalization and executable permissions.

## Run the compiled game

Open Terminal in the NeXT Workspace and change to the folder where you copied `tpplay.tgz`. Both archives use `gzip` and `tar`.

```sh
gzip -dc tpplay.tgz | tar xf -
```

Double-click the **TimePilot.app** jet icon in File Viewer. The game opens directly in Workspace. Move the app as one item to keep the sounds with it, or drag its icon to the Dock.

## Build from source

Install the NeXTSTEP 3.3 developer tools and headers, including `cc`, `make`, Application Kit and Sound Kit. In a Workspace Terminal, start in the folder containing `tpsrc.tgz`. If you already have a clone, start at `cd src` from the repository root.

```sh
gzip -dc tpsrc.tgz | tar xf -
cd src
make
```

Double-click **TimePilot.app** in the `src/` folder. For the smaller window, run `make timepilot1x` in the same directory. The two apps can sit side by side.

| Build | Window | Open in File Viewer |
| --- | --- | --- |
| `make` | 640 × 480 (cached 2×) | `src/TimePilot.app` |
| `make timepilot1x` | 320 × 240 (1×) | `src/1x/TimePilot.app` |

For a fresh build, run `make clean` in `src/` and then repeat the build command you want.

## Rebuild the artwork and sounds

Both the source floppy and the repository include NeXT-ready artwork and sounds in `src/`. To edit the originals, use a clone of the repository. It includes the [PNG artwork](png/), [WAV recordings](wav/) and [conversion tools](misc/). See [Rebuilding the assets](docs/compiling.md#rebuilding-the-assets) for the host tools and commands.

## Controls

Press **1** or **Space** at the title screen to start. Press **2** for two players taking turns on the keyboard. During the flying demo, press a game key to return to the title screen.

| Key | Action |
| --- | --- |
| **Arrow keys** or **W A S D** | Steer toward a direction |
| **[** / **]** | Turn left / right |
| **Space** | Hold to fire |
| **P** | Pause or resume |
| **Escape** | Return to the title screen, then press again to quit |

For a high score, type three initials or use **Left** and **Right** to choose each letter and **Space** to confirm it. Scores last until you quit.

## About the port

I developed and tested the port in Previous 4.5 emulating a monochrome NeXTstation N1100 with a 25 MHz 68040 and 32 MB of RAM. See the [build notes](docs/compiling.md) for the NeXTSTEP toolchain, building in Previous and troubleshooting.

I compiled and tested the game on my real N1100 NeXT system.

Stefan Wessels  
Dec 19, 2026  
swessels@email.com
