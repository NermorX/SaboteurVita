# Progress

Frame rates measured on a real PS Vita, processor at 500 MHz.

| Version | Main menu | What changed |
|---|---|---|
| 0.1.30 | about 2 fps | More memory, shorter view distance |
| 0.1.32 | 2.5 to 3 fps | The game's own jobs run on all processor cores |
| 0.1.33 | 3 to 4.6 fps | Lower internal resolution (640x384), less waiting between threads |
| 0.1.35 | 4 to 6 fps | Opaque objects are drawn before see-through ones, fewer reflections |
| 0.1.37 | 6 to 7 fps | 10 second freezes fixed, very small objects left out |

Paris runs at about 3 fps in 0.1.37.

## Being tested

- Detailed city blocks within 60 m instead of 120 m
- No more work for shadows that are never drawn
- A native version of the visibility test. It gave the same result as the original code in 1,500 random scenes with 45,000 visible objects.

## Lessons

- **Measure first.** Several "obvious" improvements did nothing. The biggest wins came from work whose result was never used.
- **A thread that waits should look again by itself.** The game stood still for exactly 10 seconds, 26 times in 20 minutes, because a wake-up was missed.
- **Log what a change does.** One cut did nothing for three versions because it read the size of an object from the wrong place.
