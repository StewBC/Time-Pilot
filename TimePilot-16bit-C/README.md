# Time Pilot in C using (mostly) 16 Bit variables/structures  
This version was derived from the Apple IIgs 65816 code but uses the tigr library for rendering.  
  
These notes are for me because in a few days I won't remember what I did.  In fact, I have already forgotten some things.  

## Prerequisites
1. CMake 3.16 or newer and a C compiler
2. [TIGR 3.2.2](https://github.com/erkkah/tigr/releases/tag/v3.2.2), included in `src/` with a declaration for the browser port
3. OpenAL Soft and FreeALUT
  
## Switches  
Uncomment `#define SHOW_FPS` in `src/game.c` and rebuild to see the frame rate during play. The game expects 60 frames per second.

To record a replay, enable `RECORD_REPLAY` in `src/globals.h`. The game starts at Stage 2 and records your inputs. When you die or kill the boss, it saves the replay to `replayXXX.bin` and plays it back. The next game starts a new recording. The highest numbered file is the most recent. I use this to capture the attract mode demo.
  
## Windows  
I don't think there's anything special to build this for Windows.  I use Visual Studio 2022.  I did have to install openal and freealut but I can't now remember where I got them or how I installed them.  
  
## Linux  
On linux, I installed vcpkg using this guide: https://lindevs.com/install-vcpkg-on-ubuntu/  
I then used vcpkg to install OpenAL-soft and freealut.  I had to export these variables so that cmake could find freealut and openal.  
```
export FreeALUT_DIR=/usr/local/vcpkg/installed/x64-linux/share/freealut/  
export OpenAL_DIR=/usr/local/vcpkg/installed/x64-linux/share/openal-soft/  
```  
  
## macOS
TIGR 3.2.2 fixes the [runaway frame rate I reported on macOS](https://github.com/erkkah/tigr/issues/60). It uses VSync and a display link when available, with a 1/60-second fallback. A test with the game's 320×200 window measured about 60 FPS on this Mac. The actual rate can depend on the display.

With the Xcode command line tools and Homebrew installed, run these commands from `TimePilot-16bit-C` so the game can find `sprites/` and `audio/`.

```sh
brew install cmake openal-soft freealut
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/time_pilot
```

Sound is enabled by default. CMake looks for OpenAL Soft in the Apple Silicon and Intel Homebrew prefixes. It finds FreeALUT directly, so there's no need to create `FreeALUTConfig.cmake`. When using Homebrew's FreeALUT, CMake prefers `libalut.a` so both the game and FreeALUT use OpenAL Soft.

At startup, expect 20 sounds to load. The game also looks for `booomerang.wav`, `bossl4.wav`, `enemy_shoot_space.wav` and `stage_clear.wav`. These four files aren't included in `audio/`, so their load warnings are expected.

If you have a separate FreeALUT installation in `/usr/local`, make sure it also uses OpenAL Soft. You can check a dynamic build with `otool -L /usr/local/lib/libalut.dylib`. If it links to Apple's OpenAL framework, select the Homebrew archive explicitly and rebuild.

```sh
cmake -S . -B build -DALUT_INCLUDE_DIR="$(brew --prefix freealut)/include" \
    -DALUT_LIBRARY="$(brew --prefix freealut)/lib/libalut.a"
cmake --build build --parallel
```
  
## Input and Keyboard
```
Hold space to fire (I didn't like tapping the key)  
Rotate left right with the [ and ] keys - or steer with cursor keys
P pauses
1 or Space starts a 1P game
2 starts a 2P game
ESC quits the game or app if in the ui  
```  
In Windows, I tested the game using an XBox controller and that worked well.  Pressing the J key will scan for the next usable joystick.  
  
Thank you  
Stefan Wessels  
24 February 2024
