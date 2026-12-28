# Procedural placement

Places trees, rocks, items or spawn points on a map from one number, the seed. Players share the seed instead of the map, and everyone gets the same layout. Points keep a minimum distance, and what stands on them is picked by weight.

- Version 0.2.1, engine 0.9, no required modules
- No state of its own: functions take a seed or your `Pcg32`
- Simulation: `sim/Placement.h`

## In the editor

[Modules] > procgen > **Demo**, once the project's game code is built. The map one seed gives, drawn again with every slider: spacing, jitter, share of cells, weights and layers. The window ends with the code a game needs for it.

![The procgen demo](images/demo.png)

## Designer surface

Registers no system: it runs once when the match starts and has nothing to step. A designer gets its numbers when the game keeps a `procgen::Scatter` in its `Tuning` ("Usage" below).

| | |
|---|---|
| Attaches to | nothing by itself (`game.compose` can't `use` it) |
| Numbers | `procgen::Scatter` in `assets/game.tuning`: `spacing`, `jitter`, `keep`. Try them in [Modules] > procgen > **Demo** first |
| Rows | none |
| Scene objects | the area to fill, if the game reads one from its scene |
| Events | none |
| Actions | none |
| UI bindings | none |
| Rule conditions and effects | none |

## Adding

```
tools\module.ps1 add -Project <your project> procgen
```

## Usage

Generate at match start, from the match seed, into a fixed array of your world state:

```cpp
#include "procgen/sim/Placement.h"

procgen::Area area;                  // from a scene area object: center and size / 2
area.center = obj.position;
area.halfSize = obj.size * 0.5f;
procgen::Scatter s;                  // keep it in your Tuning so designers can change it
s.spacing = 3.0f; s.jitter = 0.6f; s.keep = 0.7f;
const u32 n = procgen::scatter(area, s, procgen::subSeed(matchSeed, 1), points, kMaxPoints);

mealkit::Pcg32 rng(procgen::subSeed(matchSeed, 2));
for (u32 i = 0; i < n; ++i) kinds[i] = procgen::pickWeighted(rng, weights, kindCount);
```

- `scatter` walks a grid of `spacing` cells row by row and moves each point inside its cell. Any two points are at least `minDistance(s)` = `spacing * (1 - jitter)` apart.
- `keep` drops a share of cells without moving the others, so lowering it thins a layout instead of reshuffling it.
- `subSeed(seed, part)` gives each layer its own seed, so adding a layer later leaves the others where they were.
- `pickWeighted` uses integer weights (0 never picked); `shuffle` is Fisher-Yates.

Points lie at `area.center.y`; drop them onto terrain with your own height lookup or a physics ray in the game.

## How it works

Only `Pcg32` and float `+ - * /` in a fixed order, no `sqrt` or CRT trig, so results are the same on every platform the engine's determinism checks cover. Each cell always draws three numbers whether or not it is kept, which is why `keep` and `maxCount` never move other points.

Baking a layout into a `.scene` in the editor for hand-tweaking is planned as a window of this module.

## Version history

- 0.2.1: short summary, features, Korean text, cover and demo clip for the registry site
- 0.2.0: demo in the editor (`editor/`)
- 0.1.0: first version
