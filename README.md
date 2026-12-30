# Time Pilot

Remake of the Time Pilot arcade game, released in 1982 by Konami.

## Play in a browser

**[Play Time Pilot](https://stewbc.github.io/Time-Pilot/wasm/)** · [All versions and downloads](https://stewbc.github.io/Time-Pilot/)

Press `1` or `2` for one or two players. Steer with the arrow keys, hold `Space` to fire and press `P` to pause.
You can also use a gamepad or select **Touch Control** for on-screen buttons.

## Versions

| Platform guide | Browser player |
| --- | --- |
| [Acorn Archimedes](TimePilot-Archie/README.md) | [Archimedes Live](https://stewbc.github.io/Time-Pilot/archie/) |
| [Apple IIe and IIgs + VERA](TimePilot-IIvera/README.md) by anomixer | [Play on a2vera](https://apple2ts.com/?theme=dark&slot2=vera&tab=vera#https://github.com/anomixer/Time-Pilot/releases/latest/download/TimePilot-IIvera.hdv) |
| [Apple IIgs](TimePilot-IIgs/README.md) | [Play on a2gsemu](https://a2gsemu-ia.pages.dev/?lang=en&core=gs2&game=https%3A%2F%2Fgithub.com%2FStewBC%2FTime-Pilot) |
| [BeOS](TimePilot-BeOS/README.md) | [Play](https://stewbc.github.io/Time-Pilot/beos/) |
| [Commander X16](TimePilot-CX16/README.md) | [Play](https://stewbc.github.io/Time-Pilot/x16/) (no sound) |
| [Macintosh 68K](TimePilot-Mac68k/README.md) | [Play](https://stewbc.github.io/Time-Pilot/mac/) |
| [NeXTSTEP 3.3 (68K)](TimePilot-NeXT/README.md) | [Boot NeXTSTEP](https://stewbc.github.io/Time-Pilot/next/), then click **Launch TimePilot**. |
| [Windows, Linux and macOS](TimePilot-16bit-C/README.md) | [Play](https://stewbc.github.io/Time-Pilot/wasm/) |

[Watch the desktop and Commander X16 versions on YouTube](https://youtu.be/EGAHTqTvGlY) · [Build the browser players](docs/webbuild.md)

## About Time Pilot from Wikipedia:
Time Pilot is a multidirectional shooter arcade video game designed by Yoshiki Okamoto and released by Konami in 1982. While engaging in aerial combat, the player-controlled jet flies across open airspace that scrolls indefinitely in all directions.

Players assume the role of a pilot of a futuristic fighter jet trying to rescue fellow pilots trapped in different time eras. In each level, players battle enemy aircraft and then a stronger aircraft. Players' fighter jet is in the center of the screen at all times. Players eventually battle a mothership of the time period they are in; once the mothership is defeated, they move onto the next time period. Parachuting pilots will occasionally appear, and award players points if collected.

There are five levels: 1910, 1940, 1970, 1982 and 2001. After the fifth level is finished, the game repeats thereafter.

## History of this implementation  
This repo contains versions and ports of Time Pilot that I made for modern and vintage computers.  In 2021 I started making a version for the Apple IIgs in 65816 assembly language.  I had the ui, high scores, game flow, shooting, parachute, bosses and core rendering all done.  It was at the point where I needed to make the enemy AI that I stopped.  At the end of 2023 I decided I wanted to get back to it.  I thought going through the 65816 code and writing it in C might be a good exercise to help me remember what I had done.  
  
After I finished that task, I wrote the AI all in C as well.  The C code is a little odd, since it is in many ways a direct translation of the 65816 to C so lots of global variables - everything I had in zero page, for example.  Also, the Apple IIgs has only one frame buffer, so the only way to make this game is to "race the beam" (erase and redraw the screen right after the vertical CRT beam has drawn that part of the screen, and before that beam comes round to update that part of the screen) and some remnants of this is left in the C code, either directly as something called scanLine but also through an erase and draw array system.  It doesn't hurt anything; it will just seem weird and out of place to anyone looking at the code.  Lastly, the game is 16-bit (almost exclusively uses int16_t or uint16_t).  
  
After making the Windows/Linux/macOS version, I decided to see if I could compile the code using llvm-mos.  I removed rendering, audio and input and saw that the game ticks over quite a bit faster than 60 FPS.  I then stripped a lot of it down to 8-Bit (everything that doesn't have to be in int 16 is now an int 8).  I added the VERA rendering and sprites.  This game is awesome on the Commander X16.  The CX16 audio is currently done as PCM audio (more or less the same audio as the Windows/Linux version).  This isn't a great solution as only 1 stream can play at a time, but is better than nothing.  

I then went back to the Apple IIgs version and finished it.  I really started over and brought in only the code I knew I wouldn't really change, but a fair bit was rewritten.  In the process I also improved the game a little, so the IIgs version is now actually the best version.  At some point I'll migrate the updates back if I can remember them all.  The audio implementation for Time Pilot was provided by Antoine Vignaue from Brutal Deluxe Software (as was Mr Sprite and Cadius, both of which I also use in the making of this game).  A very big thank you to Brutal Deluxe Software for their support and awesome tools to this community.  
  
Thank you  
Stefan Wessels  
24 February 2024 - Initial Revision  
