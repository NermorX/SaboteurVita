# Saboteur Vita

**The Saboteur** (2009, Pandemic Studios) running natively on a PlayStation Vita. No streaming and no remote play: the PC version of the game itself, on the console.

> **Status: early, in development.** It runs, but slowly. This page shows the progress and what we learn about the game. There is no download, and no release is planned right now.

| Inside the Belle de Nuit (0.1.40) | Walking through Paris (0.1.40) |
|---|---|
| ![Inside the Belle de Nuit on a PS Vita](screenshots/belle.gif) | ![Walking through Paris on a PS Vita](screenshots/walking.gif) |

| | |
|---|---|
| ![Inside the Belle de Nuit](screenshots/belle.png) | ![On the street in Paris](screenshots/street.png) |
| ![Paris at night](screenshots/paris.png) | ![Driving through Paris](screenshots/driving.png) |

*Everything here was recorded on a real PS Vita, at real speed.*

## What works

- Starts, loads and reaches the main menu
- Walking around inside the Belle de Nuit and outside in Paris
- Getting into a car and driving
- People and traffic on the streets
- The black and white look of occupied Paris, with colour where it belongs
- Sound
- Saving the game

## What does not work well yet

- **Speed:** 3 to 5 fps in most places, just under 6 fps in a quiet room, and lower at busy crossings
- Short stops when something appears for the first time
- Some graphics glitches

## How it works

There is no source code of the game, and this project does not use any leaked material. It works from a legally bought PC copy:

1. **Static recompilation.** A tool translates the x86 machine code of the game's executable to C++, which is then compiled for the Vita's ARM processor.
2. **A replacement for Windows.** The game still thinks it runs on a PC. Files, threads, input, sound and Direct3D 9 calls end up in a layer written for the Vita.
3. **Shader translation.** The game's Direct3D 9 shaders are translated for the Vita's graphics chip.
4. **Native rewrites.** The slowest parts are replaced one by one with versions made for the Vita, and compared with the original code.

The current work is all about speed: drawing less, using all of the Vita's processor cores and leaving out work whose result is never seen.

## What we found

- [How the game works inside](docs/findings.md): the two layers of the city, simple models, `ModelInfo.txt`, shadows, the physics of people
- [Progress and frame rates](docs/progress.md)
- [Code excerpts](code) from the port
- [A script](tools/count_simple_models.py) that counts which models have a simple version

Corrections and additions are welcome, as long as they come from the retail game.

## Questions

**Can I download it?**
No. A build contains code translated from the game's executable, so it will not be shared.

**Will it ever be playable?**
Maybe. That is what this project tries to find out.

**Is AI used?**
Yes, a lot.

## Credits

- **Nermor**: the Saboteur port
- NFSCVita and [UG1VITA](https://github.com/NDRWhun/UG1VITA) (NDRWhun): the recompiler and runtime this port is built on (MIT)
- [NFSUG2_VITA](https://github.com/danos-x5/NFSUG2_VITA) (danos-x5): on-console shader compiling and the profiler (MIT)
- austinkregel and the Mercenaries Fan Build project: [research on the retail game's file formats](https://github.com/Mercenaries-Fan-Build/notes-on-reversing-the-saboteur) (MIT)
- [rr9889](https://github.com/rr9889/Saboteur-Knowledge-Base): knowledge base for the GOG version (MIT). Only names that are in the retail executable are used here.
- [OpenSK-Vita](https://github.com/j-w-i/OpenSK-Vita) (j-w-i): careful measurements on a real Vita that several speed changes here are based on (MIT)

## Legal

Unofficial fan project, not affiliated with or endorsed by Electronic Arts or Pandemic Studios. The Saboteur and its artwork belong to their owners. This repository contains no game files and no builds. The text and code are under the MIT license, the pictures are not.
