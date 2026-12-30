# Time Pilot  
Remake of the Time Pilot arcade game, released in 1982 by Konami.  

Video of Windows/Linux/macOS and Commander X16 versions on YouTube: https://youtu.be/EGAHTqTvGlY  

## Versions  
[Acorn Archimedes Readme](TimePilot-Archie/README.md)  
[Apple //e & IIgs Vera Readme - port by anomixer](TimePilot-IIvera/README.md)  
[Apple IIgs Readme](TimePilot-IIgs/README.md)  
[BeOS Readme](TimePilot-BeOS/README.md)  
[Commander X16 Readme](TimePilot-CX16/README.md)  
[Mac 68K Readme](TimePilot-Mac68k/README.md)  
[NeXTSTEP 3.3 (68K) Readme](TimePilot-NeXT/README.md)  
[Windows/Linux/macOS Readme](TimePilot-16bit-C/README.md)  
  
## About Time Pilot from Wikipedia:  
Time Pilot is a multidirectional shooter arcade video game designed by Yoshiki Okamoto and released by Konami in 1982. While engaging in aerial combat, the player-controlled jet flies across open airspace that scrolls indefinitely in all directions.  
  
Players assume the role of a pilot of a futuristic fighter jet trying to rescue fellow pilots trapped in different time eras. In each level, players battle enemy aircraft and then a stronger aircraft. Players' fighter jet is in the center of the screen at all times. Players eventually battle a mothership of the time period they are in; once the mothership is defeated, they move onto the next time period. Parachuting pilots will occasionally appear, and award players points if collected.  
  
There are five levels: 1910, 1940, 1970, 1982 and 2001. After the fifth level is finished, the game repeats thereafter.  
  
## Play in a browser

The repository now builds a static GitHub Pages site that presents the ports,
with direct in-browser players for several of them and links to the emulated
Apple II versions:

**https://stewbc.github.io/Time-Pilot/**

| Version | Link | What runs |
| --- | --- | --- |
| Native WebAssembly (`TimePilot-16bit-C`) | [Play](https://stewbc.github.io/Time-Pilot/wasm/) | The 16-bit C port compiled with Emscripten, custom `tigr` canvas backend, WebAudio, keyboard/touch/gamepad controls including a toggled controller-style Touch Control panel |
| Commander X16 (`TimePilot-CX16`) | [Play](https://stewbc.github.io/Time-Pilot/x16/) | The real llvm-mos PRG loaded into the official X16Community WebAssembly emulator r49 |
| Apple II + VERA (`TimePilot-IIvera`) | [a2vera](https://apple2ts.com/?theme=dark&slot2=vera&tab=vera#https://github.com/anomixer/Time-Pilot/releases/latest/download/TimePilot-IIvera.hdv) | External emulator, loads the latest `TimePilot-IIvera.hdv` release asset |
| Apple IIgs (`TimePilot-IIgs`) | [a2gsemu](https://a2gsemu-ia.pages.dev/?lang=en&core=gs2&game=https%3A%2F%2Fgithub.com%2FStewBC%2FTime-Pilot) | External emulator with the supplied TimePilot IIgs game URL |
| Macintosh 68k (`TimePilot-Mac68k`) | [Play](https://stewbc.github.io/Time-Pilot/mac/) | Infinite Mac boots System 7.5 at 640×480 with 8 MB RAM, mounts the hosted `Time.Pilot-m68k.dsk` as a second disk, opens its Finder window and launches TimePilot automatically once the desktop is up |
| Acorn Archimedes (`TimePilot-Archie`) | [Play](https://stewbc.github.io/Time-Pilot/archie/) | Archimedes Live boots an A3020 (ARM250 @ 12 MHz, 4 MB RAM) with RISC OS 3.11, unpacks the hosted `TimePilot-RISCOS-HostFS.zip` onto HostFS, and autoboots `!TimePilot` |
| BeOS (`TimePilot-BeOS`) | [Play](https://stewbc.github.io/Time-Pilot/beos/) | Infinite Mac boots BeOS 5 Pro (PowerPC) at 640×480 with 64 MB RAM, mounts the hosted `TimePilot-BeOS.iso` as a second CD-ROM and launches TimePilot from the mounted disc automatically once the desktop is up |
| NeXTSTEP 3.3 (`TimePilot-NeXT`) | [Play](https://stewbc.github.io/Time-Pilot/next/) | Infinite Mac boots NeXTSTEP 3.3 on a NeXTstation Turbo Color at 1120×832 with 64 MB RAM and mounts the hosted `TimePilot-NeXT.dsk` at `/timepilot`; the **Launch TimePilot** button opens Terminal and runs `/timepilot/timepilot.app/timepilot` |

The WebAssembly page's **Touch Control** button replaces the info panel with a
controller-style panel: movement D-pad on the left, side-by-side `↶` and `↷`
rotate buttons in the middle, `1P`/`2P`/Pause to their right, and a large Fire
button on the far right. The landing cards also link `▼ Download` buttons for
the matching release assets (CX16 zip, IIvera HDV, IIgs PO, Macintosh DSK/BIN,
Archimedes RISC OS/HostFS zips, BeOS zip and NeXTSTEP `tpplay.tgz`). A physical
gamepad is supported through the browser Gamepad API: D-pad or left stick moves,
A/B fires, X/Y starts two-player, and Start pauses.

The a2vera link uses the `TimePilot-IIvera.hdv` release from `anomixer/Time-Pilot`
releases.  Anomixer made the Vera version.

The Mac player is the `web/mac/` page around Infinite Mac. Its
`Time.Pilot-m68k.dsk` comes from the TimePilot-Mac68k V1.9 release. Infinite Mac
needs a HEAD with `Content-Length` plus byte-range GETs, which cross-origin
GitHub Pages responses do not expose, so the player reads the disk from
`raw.githubusercontent.com` for the repository that builds the site.
`GITHUB_REPOSITORY` and `GITHUB_REF_NAME` are stamped into the deployed page,
so a fork fetches its own copy. Once System 7.5 reaches the desktop, the page
watches Infinite Mac's `emulator_screen` messages and drives its `postMessage`
control API to open the disk's Finder window and launch TimePilot automatically;
the desktop detection and control sequence match Defender's Mac 68K player.

The Archimedes player page (`web/archie/`) opens Archimedes Live in its own
top-level tab. Its `TimePilot-RISCOS-HostFS.zip` is the emulator-friendly release
archive (the plain `TimePilot-RISCOS.zip` lacks the comma file-type metadata
HostFS needs). The page passes the zip through the `disc` hash parameter and an
`autoboot` command for `HostFS:$.!TimePilot`. Archimedes Live fetches the zip
over CORS, unpacks it, and starts the app. Archimedes Live requires cross-origin
isolation, so it cannot run embedded in an iframe on GitHub Pages; the page's
button and top-bar link open the share URL top-level, where Archimedes Live
provides its own COOP/COEP headers. The landing page's Archimedes card links
directly to that top-level share URL, so players skip the intermediate page;
`web/archie/` remains for the Game and Machine profiles.

The BeOS player is the `web/beos/` page around Infinite Mac. Its
`TimePilot-BeOS.iso` is built from the TimePilot-BeOS V1.9 release binary and
contains `TimePilot` with Rock Ridge mode 0755, because BeOS will not execute a
file from a read-only ISO otherwise. The page passes the ISO through
`cdrom_url`, so the CD appears on the BeOS desktop already mounted. Once the
desktop is painted, the page watches Infinite Mac's `emulator_screen` messages
and uses relative mouse input to open the TimePilot CD window and launch the
application automatically; there is still a manual fallback. `web/beos/make-iso.py`
rebuilds the image (it needs `pip install pycdlib`). The emulator's CD-ROM proxy
fetches the ISO, so unlike the Macintosh floppy it does not need cross-origin
byte-range headers.

The Macintosh, BeOS and NeXTSTEP players register the root `web/sw.js`, which
adds COOP/COEP headers to those navigations because GitHub Pages cannot set
response headers. This lets their embedded Infinite Mac iframes use
SharedArrayBuffer, the bounded audio queue and shared-memory input instead of
fallback mode. Each page reloads once after the worker is ready, guarded by its
own sessionStorage key.

The NeXTSTEP player is the `web/next/` page around Infinite Mac. Its
`TimePilot-NeXT.dsk` is built from the V1.91 `tpplay.tgz` archive and contains
`timepilot.app` with all 20 Sound Kit clips in a 4 MiB NeXT `dlV3` disk with an
auto-mounted 4.3BSD UFS partition. The label includes the one's-complement
checksum at offset 558 that NeXTSTEP requires; the filesystem mounts at
`/timepilot`. The page passes the disk through `disk_url`, so the emulated
NeXTstation sees it as a SCSI disk. A **Launch TimePilot** button watches for
the desktop and drives Infinite Mac's `postMessage` control API to open
NextApps, launch Terminal and run the game; the archive's mixed-case
`TimePilot.app`/`TimePilot` names are stored lowercase so the automated typing
cannot lose Shift modifiers. `web/next/make-dsk.py` rebuilds the image (it needs
NetBSD/MirBSD `makefs`).
Like the Macintosh floppy, the disk is fetched from `raw.githubusercontent.com`
with range requests, and the build stamps the repository slug for forks.

The Commander X16 player uses the official X16Community wasm build; that build
does not currently enable VERA PCM audio, so it is silent. The native
WebAssembly port has audio.

### Building the browser versions

Both browser ports self-fetch their toolchains and are independent of any
toolchain installed in this repository. A fresh clone needs only `git`,
Python 3, Node.js, `curl` and `tar`; the Emscripten, llvm-mos and X16 emulator
downloads go into caches outside the repository. All source art and the shared
favicon are tracked, so no generated `dist/` or `_site/` directory is required:

```sh
# Native WebAssembly port -> TimePilot-web/dist
bash TimePilot-web/build.sh

# Commander X16 PRG -> TimePilot-CX16/web/dist/time_pilot.prg
bash TimePilot-CX16/web/build.sh

# Assemble the static site -> web/_site
node web/build-site.mjs
```

The three committed binary assets are the Macintosh floppy, the BeOS CD image
and the NeXTSTEP disk image. The Macintosh and BeOS images come from their
ports' V1.9 releases; the BeOS image can be regenerated with
`python web/beos/make-iso.py` after installing `pycdlib`. The NeXTSTEP disk is
built from the V1.91 `tpplay.tgz` archive and can be regenerated with
`python web/next/make-dsk.py` after installing `makefs`
(Ubuntu/Debian: `sudo apt install makefs`).

To preview the result locally, serve the assembled directory over HTTP (the
WebAssembly and emulator players need HTTP, not `file://`):

```sh
python -m http.server 8000 --directory web/_site
```

Then open `http://localhost:8000/`.

On Windows use `TimePilot-web/build.ps1` and
`TimePilot-CX16/web/build.ps1`. Set `TIMEPILOT_EMSDK` / `LLVM_MOS_SDK` to use an
existing SDK, or `TIMEPILOT_TOOLS` to choose the cache directory. The x16
emulator archive is pinned and SHA-256 checked by
`TimePilot-CX16/web/assemble.mjs`.

GitHub Actions rebuilds all of the above on every push to `master` and deploys
`web/_site` to Pages using `.github/workflows/deploy-web.yml`. In the repository
settings, set **Pages → Build and deployment → Source** to **GitHub Actions**
once - the workflow does the rest.

## History of this implementation  
This repo contains versions and ports of Time Pilot that I made for modern and vintage computers.  In 2021 I started making a version for the Apple IIgs in 65816 assembly language.  I had the ui, high scores, game flow, shooting, parachute, bosses and core rendering all done.  It was at the point where I needed to make the enemy AI that I stopped.  At the end of 2023 I decided I wanted to get back to it.  I thought going through the 65816 code and writing it in C might be a good exercise to help me remember what I had done.  
  
After I finished that task, I wrote the AI all in C as well.  The C code is a little odd, since it is in many ways a direct translation of the 65816 to C so lots of global variables - everything I had in zero page, for example.  Also, the Apple IIgs has only one frame buffer, so the only way to make this game is to "race the beam" (erase and redraw the screen right after the vertical CRT beam has drawn that part of the screen, and before that beam comes round to update that part of the screen) and some remnants of this is left in the C code, either directly as something called scanLine but also through an erase and draw array system.  It doesn't hurt anything; it will just seem weird and out of place to anyone looking at the code.  Lastly, the game is 16-bit (almost exclusively uses int16_t or uint16_t).  
  
After making the Windows/Linux/macOS version, I decided to see if I could compile the code using llvm-mos.  I removed rendering, audio and input and saw that the game ticks over quite a bit faster than 60 FPS.  I then stripped a lot of it down to 8-Bit (everything that doesn't have to be in int 16 is now an int 8).  I added the VERA rendering and sprites.  This game is awesome on the Commander X16.  The CX16 audio is currently done as PCM audio (more or less the same audio as the Windows/Linux version).  This isn't a great solution as only 1 stream can play at a time, but is better than nothing.  

I then went back to the Apple IIgs version and finished it.  I really started over and brought in only the code I knew I wouldn't really change, but a fair bit was rewritten.  In the process I also improved the game a little, so the IIgs version is now actually the best version.  At some point I'll migrate the updates back if I can remember them all.  The audio implementation for Time Pilot was provided by Antoine Vignaue from Brutal Deluxe Software (as was Mr Sprite and Cadius, both of which I also use in the making of this game).  A very big thank you to Brutal Deluxe Software for their support and awesome tools to this community.  
  
Thank you  
Stefan Wessels  
24 February 2024 - Initial Revision  
