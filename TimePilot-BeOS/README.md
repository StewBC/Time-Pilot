# Time Pilot for BeOS

A BeOS port of the Time Pilot remake. It runs on BeOS 5, in a window or full screen. The playfield is 320×240, drawn at 2x, so the picture on screen is 640×480. Full screen switches the display to a 640×480 mode and paints each pixel as a 2×2 block. The game runs at 60 Hz.

Compile it with Metrowerks on a BeBox, or in an emulator. At this time (Dec 2, 2026) I don't think there is a suitable cross-compiler.

## Controls

- Space or 1 starts a one player game. 2 starts a two player game.
- F11 toggles between the window and full screen.
- Arrow keys or WASD steers the ship. Square brackets rotate the ship. Space fires (you can just hold it).
- P pauses. Escape leaves a game for the menu, and quits the game from the menu.
- Type letters or a period for initials, or use the direction keys and fire.

## What is here

- `src/` is the game source, and the BeOS rendering, keys, and sound.
- `png/` and `audio/` are the sprites and samples that get converted for the game.
- `misc/` is the converter tool and data files used to build the sprites and audio.
