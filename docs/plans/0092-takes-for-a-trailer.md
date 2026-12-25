---
id: 92
title: Takes for a trailer
status: in-progress
created: 2026-12-25
---

# 0092 — Takes for a trailer

The Toy Story 2 part of psxport plan 0294: the takes only. Music, cut, captions and upload are psxport's.

`tools/trailer.py` films every take again with one command (its docstring has the use), through psxport's `tools/port/film.py`. A take starts
from a moment: a warp, the level card left with Cross, and the state saved. Two takes that are compared load the same moment, get the same
input at the same picture, and must end with Buzz in the same place, else they are filmed again.

## Where it stands (2026-12-25)

No take is finished: all 19 of `tools/trailer.py --list` are missing. The first run made none, because the arrival gave up during the logo
films (they last about a minute in real time and their pictures are not counted). The arrival now asks for the warp once a second for up to
five minutes; that change has not been run yet, the trial was stopped in the Ally's queue before it began.

Known: a build of 5af4998 (v0.3.7 and documents) works on the Ally. A survey of all levels at 480x270 chose the garden (1), yard (3), shop (6),
space aisle (7), lift (9) and airport (13). The gauges show only after R1.

Next:

1. Try `camera aim options touch quick speed` at `--size 960x540` and look at each. Guesses to check: that OPTIONS is one row down in the
   pause menu and the action ten rows down in Controls (`controls(1, 10)`), the places of the touch buttons, and that something goes wrong
   in `quick` before the load.
2. Film all takes at 1920x1080 and look at a contact sheet of each.
3. Write their useful picture ranges here, set the status, and delete the trials and the Ally tree.

