# Building the Time Pilot browser players

[Back to the README](../README.md#play-in-a-browser)

The build compiles the [16-bit C port](../TimePilot-16bit-C/README.md) to
WebAssembly and the [Commander X16 port](../TimePilot-CX16/README.md) to a
PRG. The other players use game images already in the repository or link to
external emulators.

## Build and preview

Run the commands below from the repository root. You'll need Git, Python 3,
Node.js (the GitHub Actions build uses Node 20), curl and tar. The first build
downloads Emscripten, llvm-mos and the X16 emulator.

Once the server starts, open [localhost:8000](http://localhost:8000/) in
your browser. The players need HTTP, so opening the HTML files directly
won't work.

### Linux and macOS

On Linux, the X16 script uses `sha256sum` and `tar` with xz support. On macOS,
set `LLVM_MOS_SDK` to the directory containing `bin/mos-cx16-clang` in your
macOS build of llvm-mos. The script downloads a Linux compiler by default.

```sh
bash TimePilot-web/build.sh
bash TimePilot-CX16/web/build.sh
node web/build-site.mjs
python3 -m http.server 8000 --directory web/_site
```

### Windows (PowerShell)

```powershell
.\TimePilot-web\build.ps1
.\TimePilot-CX16\web\build.ps1
node web/build-site.mjs
python -m http.server 8000 --directory web/_site
```

## Rebuilding after changes

If you changed game code, rerun the affected build script first. The WebAssembly
output goes to `TimePilot-web/dist/` and the X16 program to
`TimePilot-CX16/web/dist/time_pilot.prg`.

After any game or site change, run `node web/build-site.mjs` and refresh the
browser. Each run replaces `web/_site/`, so edit the source pages in [web/](../web/).

## Reusing tools

Set `TIMEPILOT_EMSDK` and `LLVM_MOS_SDK` to existing SDK directories or
`TIMEPILOT_TOOLS` to choose where the scripts cache downloaded SDKs.
The [X16 packaging script](../TimePilot-CX16/web/assemble.mjs) verifies the
emulator archive's SHA-256 and caches it in `TimePilot-CX16/web/.cache/`.

## Updating emulator images

The site build reuses these files. You only need to replace them when updating
the games that run in the emulators.

| Platform | File in the repository | Source or rebuild instructions |
| --- | --- | --- |
| Acorn Archimedes | `web/archie/TimePilot-RISCOS-HostFS.zip` | Use the HostFS archive from V1.9. The standard RISC OS zip lacks the file types Archimedes Live needs. |
| Macintosh 68K | `web/mac/Time.Pilot-m68k.dsk` | Use the floppy image from V1.9. |
| BeOS | `web/beos/TimePilot-BeOS.iso` | [Rebuild the ISO](../web/beos/README.md#rebuilding-the-iso) from the V1.9 binary with `pycdlib`. |
| NeXTSTEP | `web/next/TimePilot-NeXT.dsk` | [Rebuild the disk](../web/next/README.md#rebuilding-the-disk) from V1.91's `tpplay.tgz` with `makefs`. |

The landing page launches these emulators with files from
`raw.githubusercontent.com`. To test updated images, push them to a public
branch and set `GITHUB_REPOSITORY` and `GITHUB_REF_NAME` before running
`node web/build-site.mjs`. Local builds default to `anomixer/Time-Pilot` and
`master`. The Apple II + VERA player always uses anomixer's latest HDV release.

## Deploy to GitHub Pages

In **Settings → Pages → Build and deployment**, set **Source** to
**GitHub Actions**. The [deployment workflow](../.github/workflows/deploy-web.yml)
builds both ports and publishes `web/_site/` on each push to `master`. You can
also run it manually from the **Actions** tab. GitHub Actions supplies the
repository and branch names automatically.
