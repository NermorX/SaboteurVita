# Progress

Frame rates measured on a real PS Vita, processor at 500 MHz.

| Version | Main menu | Playing | What changed |
|---|---|---|---|
| 0.1.30 | about 2 fps | | More memory, shorter view distance |
| 0.1.32 | 2.5 to 3 fps | | The game's own jobs run on all processor cores |
| 0.1.33 | 3 to 4.6 fps | | Lower internal resolution (640x384), less waiting between threads |
| 0.1.35 | 4 to 6 fps | about 3 fps | Opaque objects are drawn before see-through ones, fewer reflections |
| 0.1.37 | 6 to 7 fps | about 3 fps | 10 second freezes fixed, very small objects left out |
| 0.1.39 | 6 to 8 fps | 3 to 4 fps | Detailed city blocks within 60 m instead of 120 m, no work for shadows that are never drawn, a native visibility test |
| 0.1.40 | 4 to 7 fps | **3 to 5.8 fps** | People are updated while the rest of the game runs |

## What the last two versions did

**0.1.39: finding out what is visible.** This took about 165 ms per frame in Paris and now takes about 45 ms. The native version of the test gave the same result as the original code in 1,500 random scenes with 45,000 visible objects. The frame rate hardly changed at first, because other work was still waiting in line.

**0.1.40: people beside the game.** The port switched between the old and the new way every 20 seconds during normal play and measured both:

| | Average time per frame | Frames |
|---|---|---|
| People wait for their turn | 350 ms | 87 |
| People run beside the game | 286 ms | 162 |

That is 18% less time per frame. The two were not measured in exactly the same spots, so take it as an indication. In a quiet room of the Belle de Nuit it now holds 5.3 to 5.8 fps.

## Next

**0.1.42, not tested on a Vita yet** (it includes 0.1.41, which was never tested by itself)

- **Game logic first.** It needs about 50 ms of processor time per frame, but took up to 145 ms to finish: every 3 ms another thread had its turn, and everything after it had to wait. Now short jobs go first, then the game logic, then the rest. The port switches this on and off during play and measures both.
- **The translated game code is compiled with `-O2`** instead of `-O1`.

- **No more stops for new shaders.** Compiling one takes about a second, and the whole game waited: 32 times in the last session. Now they compile in the background, and what needs them appears a moment later.
- **Cheaper physics for people far away.** The collision step runs every second time beyond 25 m and every third beyond 50 m, with the left out time added. The time per person is measured too.
- **From the measurements of [OpenSK-Vita](https://github.com/j-w-i/OpenSK-Vita):**
  - The shortest sleep on a Vita takes about 0.4 ms, so threads that wait for a job are now woken when it is done.
  - Blending between two sizes of a texture doubles the texture work, so it is off.

**After that**

- Checking if the 16 MB buffer for triangles overflows on busy streets. OpenSK-Vita saw that at about 600,000 triangles, and Paris reaches 590,000.
- Finding the graphics effects that cost the most in Paris. A frame has about 90 separate scenes, and starting one costs about 0.5 ms.

## Lessons

- **Measure first.** Several "obvious" improvements did nothing. The biggest wins came from work whose result was never used.
- **A thread that waits should look again by itself.** The game stood still for exactly 10 seconds, 26 times in 20 minutes, because a wake-up was missed.
- **A stronger compiler setting can break waiting loops.** With `-O2` the compiler read a value once and then waited forever for it to change. A compiler barrier in every loop of the translated code prevents that.
- **Log what a change does.** One cut did nothing for three versions because it read the size of an object from the wrong place.
