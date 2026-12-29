---
id: 92
title: Takes for a trailer
status: done
created: 2026-12-25
updated: 2026-12-25
---

# 0092 — Takes for a trailer

The Toy Story 2 part of psxport plan 0294: the takes only. Music, cut, captions and upload are psxport's.

`tools/trailer.py` films every take again with one command (its docstring has the use), through psxport's `tools/port/film.py`. A take starts
from a moment: a new game, a warp, and the state saved. Two takes that are compared load the same moment, get the same input at the same
picture, and must end with Buzz in the same place, else they are filmed again. They show what v0.3.8 has.

## The takes (2026-12-25)

All 20, at 1920x1080 and 60 pictures a second, from a build of main with psxport of the day. Each was looked at as a contact sheet
(`scratch/film/takes/sheets/`), and both takes of every pair ended with Buzz in the same place. Music and voices are at 0; the sound was
measured, not listened to.

| take | useful pictures | shows |
|---|---|---|
| `wide_43`, `wide_169` | 10-335 | the garden at dusk: run, jump, wings, laser; the lives and coins (there until about 150) move to the sides |
| `wide2_43`, `wide2_169` | 60-180, 200-335 | the airport in the rain, planes; lightning turns the picture white at about 51 and 187 |
| `fps_30`, `fps_60` | 6-335 | a run with turns down the space aisle; near the end one toy helicopter differs between the two |
| `sharp_native`, `sharp` | 60-335 | the building site, up to the big yellow digger; the ground and the tyres show it best |
| `detail_off`, `detail_on` | 50-230 | the toy shop: the far shelves are blocks, or boxes that can be read ("Monster Hockey") |
| `camera` | 10-415 | Andy's room, the right stick turns the camera |
| `aim` | 17-300 | first-person view, the target frame on a blue bird, laser |
| `options` | 20-440 | pause menu, Options, Controls, Fire Laser put on T |
| `touch` | 20-330 | stick, jump, wings, laser, a drag that turns the camera, spin |
| `quick` | 1-460 | saved at 10, runs to the desk, loaded at 300 |
| `speed` | 1-240 | the space aisle at three times the speed, round into the Buzz Lightyear aisle; darker at 120-190 |
| `end_andy`, `end_garden`, `end_space` | 1-420 | he stands still: Andy's room, the garden, the space aisle |
| `end_airport` | 60-200, 230-420 | he stands in the rain, a plane behind; white lightning at about 42 and 210 |

In the 60 fps takes that were measured (`fps_60`, `wide_169`, `camera`, `quick`, `sharp`, `detail_on`) the level moves in equal steps.

A new game is begun by pressing Cross and Start blindly until Andy's House's film is loaded. One run did not get there in five minutes and
made no take; the same command worked the next time. Why is not known.

`tools/trailer.py` steered the player by scripted button presses and was removed on 2026-12-30: nothing simulates a press (psxport issue
0326). The next takes come from the title's own demos and from commands. What follows is how the first ones were made.
