---
id: 79
title: A third-person shooter mode while a button is held
status: in-progress
state_items: []
tags: [camera, input, user-request]
created: 2026-12-23
---

# A third-person shooter mode while a button is held

Asked for 2026-12-23: the third-person shooter mode recorded for C-12 (psx-c12 plan 0009), here only while an aim button is
held. Asked for again 2026-12-31, and started that day.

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

## Decided

- **The button.** Held: the right mouse button, the left trigger, and on a touch screen a button of its own that stays down
  until it is tapped again. First-Person Aim keeps F and the left bumper. No button of the original is used
  (`docs/controls.md`).
- **The laser.** The game's shot is a ray along a yaw and a pitch, which it turns to the nearest enemy by itself. While the
  button is held it goes to the crosshair's point instead: a ray from the camera, starting past Buzz, through the level and
  its enemies. A second ray from his chest tells whether something stands between him and that point; the crosshair is grey
  then, and red on an enemy. The shot reaches seven of the game's lengths instead of four.
- **His body.** He has no strafing animations. His run plays with the legs turned to where he moves, backwards when he backs
  away, under the raised arm of his shot. Chest and arm tilt with the view about the waist and the shoulder.
- **Shared.** Camera placement, stick and mouse as one look and the crosshair are psxport's `runtime/psx/shoulder/`, and
  C-12's mode uses them too. How he walks, poses and shoots stays here (`game/shooter/`).
- **Whose camera.** The game's own follow camera runs on underneath, turned behind him, so letting go leads back to it.
  Climbing, hanging, slides, the first-person view, scripted cameras and the demos keep the game's.
- **Let go before a wall.** The game's camera goes to the side that shows him, and stays there until he moves; its own idle
  turn behind him would put it into the wall.

## Where it stands (2026-12-31, paused)

Everything is on the branch `shoulder-aim`, not on `main`, and not installed. 13ce973 was built and played hidden on the Mac:
aiming, strafing, shooting enemies, controller, letting go while running and pausing looked right. d75cfdd is neither built nor
seen: it corrects his arm (it hung down when aiming up), keeps the camera aside after letting go before a wall, and hides the
crosshair under the pause menu. Next: build it, look at aiming up and down and at letting go before a wall, try a slope and the
touch button, then write state row S024 (goal G009 names it), move to `main`, install on the PC, and make the film and stills.
