# What we found so far

Notes on how The Saboteur (2009, PC) works, collected while porting it to the PS Vita.

- Everything here comes from the **retail GOG version** and from measurements on a real Vita. Nothing comes from leaked builds.
- Addresses are for the GOG `Saboteur.exe` with this SHA-256:
  `628cdbb64a5317fef66d3c2fe87ab063b0c659dfc92f5882b85828f90568e4ef`
- **Checked** means read in the code of the executable or counted in the game files. **Assumed** is said where it applies.

## The city has two layers

Paris is a grid of blocks. Two tables in the executable control it, one entry per kind of block:

| Kind of block | Size (`0x0104b038`) | Loaded within (`0x00fc445c`) |
|---|---|---|
| 0: large blocks, merged and simple buildings | 500 m | 500 m |
| 1: detailed blocks, every building and prop | 60 m | **120 m** |
| 2: small blocks | 25 m | 25 m |

The merged buildings are the meshes named `France_Streamblock_<block>_baked_<n>`, more than 5,000 of them in `France/Mega0.megapack`. So the game ships a complete simple version of its city, and one number decides how close it is used: the `120.0f` at `0x00fc4460`.

The port sets it to 60. It works, without a crash so far. Not checked in detail yet: how the change from one layer to the other looks close up.

## Simple models (LOD)

A mesh can hold more than one level of detail. Counted with [`count_simple_models.py`](../tools/count_simple_models.py) in `France/Mega1.megapack`, which holds the detailed city blocks:

- 33,983 models, 23,011 of them understood by the script
- **31** have a simple version inside

Vehicles and weapons have one (a car goes from about 28,000 to 8,000 triangles). People use separate models with `_LOD` in the name. Buildings and street props almost never have one, which is what the merged blocks are for.

A model with a simple version uses it (`0x0048c580`) when one of these is true:

- it is outside the first three distance slices
- it is farther away than its own LOD distance, if that is below 100 m
- it is more than 150 m away

## ModelInfo.txt

A plain text file in the game folder with one model per line: its name, then flags. The description comes from a member of the Saboteur Discord and was checked against the executable here (`0x00638e10` reads the file, `0x006394d0` applies it).

The view is divided into five slices by distance, 0 is the closest. One of the sets in the executable is 0-10, 10-30, 30-80, 80-100 and 90-500 m.

| Flag | Meaning |
|---|---|
| `RENDERSLICEn` | Drawn only in the first n slices |
| `SHADOWSLICEn` | The same for its shadow, 0 is no shadow |
| `ZPASSSLICEn` | The same for the depth pass |
| `LODDISTn` | Use the simple version from n metres on, works below 100 |
| `FOLIAGE` | `SHADOWSLICE2`, `RENDERSLICE3` and `ZPASSSLICE2` |
| `ALWAYSRENDER` | 4 for all three |

Models that are **not** in the file are limited by their radius:

| Radius | Drawn in | Shadow in |
|---|---|---|
| up to 0.3 m | 2 slices | 2 slices |
| up to 0.6 m | 3 slices | 2 slices |
| up to 4 m | 4 slices | 3 slices |
| larger | all | all |

Two more limits apply to every model:

- radius below 1.5 m: not drawn beyond `20 + radius / 1.5 * 90` m
- radius below 5 m: no shadow beyond `15 + radius / 5 * 100` m

Adding a model to the file switches off its limits from the table. A line that only sets `LODDIST` can therefore make the game slower.

## Shadows cost time even when they are off

`0x0063ce70` walks through the scene and finds what is in view. For every object that can cast a shadow it also works out whether that shadow could be seen, including two look-ups of the height of the ground. It does this for objects behind the camera too, and it keeps them in its lists.

At the low graphics settings the port uses, no shadow maps are drawn, so all of that work is for nothing. Without it, with a native version of the walk and with the shorter distance for detailed blocks, finding what is visible went from about 165 to about 45 ms per frame in Paris.

## How people are updated

The names below are the game's own. Class names come from the type information inside the retail executable, `DoUpdatePhysics` from a text in it.

- People are collected in batches of up to 30. The jobs `SlowHumans` and `FastHumans` run them (`0x004f8840`), and `HumansAfterWorld` finishes them.
- **This is their physics:** the class of the job is `WSHumanPhysicsJob`. An earlier version of this page called it moving and animating.
- `WSHumanPhysics::DoUpdatePhysics` (`0x00586fe0`) updates one person. It takes 16 steps, and nearly all calls into the Havok physics library are in the last one (`0x005890f0`). The game already leaves out most of that step in some states.
- **All these jobs are tied to one worker thread.** A table at `0x011c4708` gives each kind of job its worker, and people, the camera collision, some physics commands and the synchronisation with the game all get the same one. So people never run beside each other, not even on a fast PC.
- The code looks partly prepared for more: each person stores which worker is updating them (`0x00582c00`).
- The update is mostly private to each person. Falling, jumping and dying are not: they reach into sound, missions and the world.
- **There is an unused way to put people to sleep.** Each person has a counter (offset `0xc10`). While it is below zero, their update (`0x005074e0`) stops right at the start. Nothing was found in the finished game that switches this on, so it is probably left over from development.

Read in the code, not all of it tested: many calls in this part depend on the kind of person and are only known while the game runs.

## How a frame is made

- The game uses a job system. The main thread helps with the jobs too.
- The renderer is a light pre-pass renderer: surfaces first, then lights, then the scene again with the light applied, then a long chain of effects.
- In the main menu a frame has about 2,100 draw calls and 370,000 triangles, in Paris up to 4,700 draw calls and 620,000 triangles.
- On the Vita the processor is the limit, not the graphics chip. In Paris the graphics chip needs 100 to 130 ms per frame, inside the Belle de Nuit 65 to 80 ms. A frame takes 175 to 350 ms.
