# TimePilot-BeOS browser player

This directory holds the BeOS player page and its game CD image. The page is a
static wrapper around [Infinite Mac](https://infinitemac.org/), which boots
BeOS 5 Pro on an emulated Power Macintosh 7300 (DingusPPC). The ISO is passed
through Infinite Mac's `cdrom_url` parameter, so `TimePilot` appears on the
BeOS desktop as a mounted CD rather than requiring an install or a local
emulator.

## Machine profile

| | |
| --- | --- |
| Emulator | Infinite Mac, BeOS 5 Pro (PowerPC) |
| Machine | Power Macintosh 7300, PowerPC 604 |
| RAM | 64 MB |
| Screen | 640×480 |
| Recommended host | Apple Silicon Mac, Safari or Chrome |
| Game media | `TimePilot-BeOS.iso`, mounted as a read-only CD-ROM |

The iframe is 640×480; the page scales it to fit the window while keeping the
whole BeOS desktop visible.

## What is on the disc

`TimePilot-BeOS.iso` is built from the extracted `TimePilot` binary in the
TimePilot-BeOS **V1.9** release:

- Release: <https://github.com/StewBC/Time-Pilot/releases/tag/V1.9>
- Archive: `TimePilot-BeOS.zip`
- Binary: PEF PowerPC, 359,600 bytes
- Binary SHA-256: `37ED11BFA62EB6E1323FCC695AB2CA058E1212BF36DB8376B6CDFB3CF9F26CAD`
- Committed ISO SHA-256: `60bbf43b8c6550f18e0c6ae75f95f3a9b102b157d47dada3f97dbe23ffe6fc2f`

The disc contains:

- `/TimePilot` (Rock Ridge name; ISO name `TIMEPILOT.;1`) with mode `0100755`
- `/ReadMe.txt` (ISO name `README.TXT;1`) with mode `0100444`

The game has no external data files. High-score and demo recording writes are
compile-time options in the BeOS port, so the read-only disc does not prevent
normal play.

## Why the ISO looks the way it does

BeOS's ISO-9660 filesystem gives regular files on a read-only disc a read-only
mode by default. It only honours an executable mode when the disc carries Rock
Ridge `PX` entries. The `PX` mode is the **complete** POSIX `st_mode`, so it
must include the regular-file type bits as well as the permission bits.
`pycdlib` stores the supplied mode verbatim rather than filling in `S_IFREG`,
so a plain `0755` makes the game look like an unknown file type and BeOS
reports “Not an executable”. The image therefore uses Rock Ridge 1.09 with
`0100755` for the game (`0100444` for the read-me), and deliberately omits
Joliet since its directory tree has no POSIX mode.

Infinite Mac guesses that images in the 380–420 KiB, 780–820 KiB and
1380–1460 KiB ranges are floppies. This ISO would otherwise be inserted as a
floppy by that heuristic, so `make-iso.py` appends a zero-filled postgap that
brings the file to 1.5 MiB. The primary volume descriptor still declares the
real filesystem size, so readers ignore the postgap.

## Rebuilding the ISO

Requires Python 3 and `pycdlib`:

```sh
pip install pycdlib
python web/beos/make-iso.py
```

By default the script downloads `TimePilot-BeOS.zip` from the V1.9 release.
Pass `--binary path/to/TimePilot` to use an already extracted binary (for
example from the release zip) instead.

## Running the game

1. Wait for the BeOS desktop to finish booting. The page watches Infinite Mac's
   screen messages and, once the desktop is painted, opens the **TimePilot** CD
   window and launches **TimePilot** automatically.
2. Click the game screen once to give it focus, capture the pointer for the BeOS
   cursor and allow the browser to start audio. Move the mouse to control the
   cursor; press **Esc** to release it.
3. Press **1** or **2** to start a one- or two-player game. The title screen is
   silent; game audio starts when the game begins.
4. If auto-launch does not happen, open the **TimePilot** CD icon and double-click
   **TimePilot**. Use **Open full tab** to rule out an embedding issue if the
   cursor does not respond or the picture is cut off.

The auto-launch sequence uses relative mouse deltas because DingusPPC supports
only relative pointer input. It first homes the cursor in the top-left corner and
waits for BeOS's pointer acceleration to settle, then drives Tracker to the
mounted CD and the application. The page still keeps the manual fallback
available.

Controls: arrow keys or WASD steer, `[` and `]` rotate, Space fires (hold to
keep firing), `P` pauses, Escape returns to the menu, and F11 toggles full
screen. Initials can be typed or entered with the direction keys and fire.

The first boot is the slowest part because the browser downloads the BeOS
runtime and disk chunks. Later reloads may reuse the browser cache.

## Speed and audio

BeOS is a complete PowerPC operating system running under DingusPPC, not a
native port, so host CPU performance matters. **Use Safari or Chrome on an
Apple Silicon Mac for the best experience.** Boot time and play speed vary with
the host; gameplay is still slower than the native WASM player and the console
platforms. Intel/AMD (x86) browsers and low-power machines can run much more
slowly, with choppy gameplay and stuttering audio. Infinite Mac's
`BEOS_R5` disk opts into real-time emulation (`--realtime`), and the embed does
not expose a faster CPU setting, so a backgrounded tab will also feel sluggish.

Audio comes from the emulated BeOS audio device, which the game's
`BSoundPlayer` code initializes at startup. The title screen is silent, so the
first audible cue normally arrives when a one- or two-player game starts.
The browser also keeps its `AudioContext` suspended until a user gesture; a
click on the game screen resumes it. The iframe therefore allows autoplay, and
the page tells the user to click the screen once. If audio is still missing,
check for a muted tab or system volume, or use **Open full tab** to rule out an
embedding issue.

The page registers the site's root `sw.js` service worker, which adds COOP/COEP
headers to the `/beos/` navigation and reloads once after the worker is ready.
That gives the embedded Infinite Mac iframe SharedArrayBuffer, its shared-memory
input path and its bounded audio queue instead of fallback mode. If service
workers or cross-origin isolation are unavailable, Infinite Mac falls back.
