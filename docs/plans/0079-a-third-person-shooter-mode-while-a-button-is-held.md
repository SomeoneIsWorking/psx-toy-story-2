---
id: 79
title: A third-person shooter mode while a button is held
status: planned
state_items: []
tags: [camera, input, user-request]
created: 2026-12-23
---

# A third-person shooter mode while a button is held

Asked for 2026-12-23: the third-person shooter mode recorded for C-12 (psx-c12 plan 0009), here only while an aim button is
held. Recorded only; not started.

The model is the Gears of War camera, as in C-12's plan: close behind the right shoulder, the character to the left of the
picture, a crosshair in the middle. No cover system.

## What changes for the player

| | Button up | Button held |
|---|---|---|
| Camera | the game's, as now | close behind Buzz's right shoulder, as in Gears of War, where the player points it, with a crosshair in the middle |
| Right stick, mouse | as now | looks |
| Left stick, WASD | turns Buzz and runs that way | moves him relative to the view; sideways and back are strafes |
| Buzz | faces where he runs | faces where the view points |
| Shooting | the game's own aim | the laser goes to what is under the crosshair |

The camera moves in and out smoothly as the button is pressed and let go.

## To settle when it starts

- The button. It must not take one the game uses, on a pad or on the keyboard and mouse.
- How the game picks what the laser hits, and how its own first-person view aims: that view may already lead from a free
  direction to a shot.
- Whether Buzz has strafing animations. If not, which of his own fit.
- What it shares with C-12's mode (camera, crosshair, movement relative to the view) belongs in psxport once both exist.
