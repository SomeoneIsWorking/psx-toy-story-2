# Project goals

Toy Story 2 is a PC-native port of the USA `SLUS_008.93` release. These goals record durable product
outcomes. Factual delivery coverage lives in `docs/project-state.md`, atomic work in `docs/issues/`,
and ownership and placement in `docs/codemap.md`.

## G001 — Faithful playable PC product

Deliver the retail game as a portable desktop product built from user-supplied disc data, with its
gameplay, timing, input, audio, saves, movies, menus, and transitions intact.

Success means `./run.sh` provisions and starts the intended product from a fresh clone, representative
front-end and gameplay sessions are inspected as well as tested, and supported player choices reflect
capabilities the title actually implements.

Contributing state: S001, S002, S003, S004, S005, S006, S007, S012, S013.

## G002 — True widescreen

Extend the game's own projection, visibility, edge coverage, and 2D layout to wide aspect ratios while
retaining a faithful 4:3 path.

Success requires additional correctly composed world content rather than host stretching or cropping.
Matched title and gameplay captures must preserve central scale, culling, and authored UI placement.

Contributing state: S008, S009, S010.

## G003 — Native and interpolated 60fps presentation

Present interpolated frames between simulation ticks at the player-facing 60fps cadence by replaying the
game's own draw section with its moving inputs blended between two ticks (`docs/plans/replay-interpolation.md`).

Success requires every visible layer to be drawn by the game's own draw code in the in-between, stable
previous/current camera and object state with identity from the game's own records, and in-betweens judged
halfway between their neighbours in real-game captures. Interpolation does not decorate final GP0 primitives.

Contributing state: S008, S009, S011.

## G004 — Loading removal

Remove storage latency and loading-only waits from every load the game performs, without changing
unrelated scripted timing or faking completion. Loading runs asynchronously and the product goes
straight to the next real presentation.

Success requires each measured load operation to deliver the same payload and terminal state as
retail while omitting its loading-only presentation. Logo screens accept Start/Cross through the
title's recovered cancellation route (or a purpose-built skip establishing the same lifecycle,
resource, and state invariants). Authored transition cutscenes are presentation, not loading, and
remain.

Faster simulation, bypassed lifecycle callbacks, written phase/timer/scene words, and presentation
tricks that hide a wait are not implementations of this goal. Loading removal is suppressed under
oracle comparison.

Contributing state: S015.

## G005 — Autosave and Continue

Retail stops between levels to ask whether to save. Remove that prompt: at the same point the game
saves on its own through its own save routine to the memory card, and a small autosave icon shows while
the write runs. When a save exists, the title menu's first option is "Continue", selected by default, and
it loads the newest save through the game's own load path; without a save the menu is unchanged.

Success requires every between-level save prompt found by RE and replaced, the autosave writing the same
data a confirmed retail save writes, the icon on screen for each autosave, and "Continue" restoring that
save's terminal state as the retail load would.

Contributing state: S016.

## G006 — Right-stick camera

The user asked (2026-12-15) for the camera to be turned with the right stick, as in C-12 and Spyro. Retail turns it
only with L2/R2. Pushing the right stick left or right swings the camera around Buzz, faster the further it is
pushed; letting go leaves the camera where it is until the game's own logic brings it back behind Buzz. A setting,
on by default, turns it off.

Success requires the turn to go through the game's own camera logic (collision, look-at and camera-relative
movement stay the game's), both directions, the release behaviour above, and the setting off to play as retail.

Contributing state: S017.

## G007 — No visor reflection

The user asked (2026-12-16) for a mod that turns off the visor reflection drawn over Buzz's first-person look. A
setting, off by default (the retail look), hides only the reflection; the rest of the look view, the helmet rim,
the arm, the HUD and the crosshair stay, and third-person play is unchanged.

Contributing state: S018.

## G008 — Draw distance

The user asked (2026-12-19) for a mod that stops distant surfaces dropping to low quality. A setting, on by default,
keeps the detailed surfaces and full-size textures the console gives up a few metres from the camera
(`docs/plans/0073-distant-detail.md`); off is the console's look. On 2026-12-29 the user asked for enemies and objects to show from
further away too, and to fade in and out (`docs/plans/0104-draw-distance.md`).

Success requires the detail to hold across a level without polygons going missing, and the frame rate kept.

Contributing state: S019.

## G009 — Aim over the shoulder

The user asked (2026-12-23, again 2026-12-31) for a third-person shooter mode while a button is held: the camera close
behind Buzz's right shoulder, a crosshair, strafing, and the laser on what is under the crosshair
(`docs/plans/0079-a-third-person-shooter-mode-while-a-button-is-held.md`).

Success requires the game unchanged while the button is up, no camera in a wall, and shots that land on the crosshair.

Contributing state: S024.

## Constraints and non-goals

- Guest instructions not deliberately owned by verified native subsystems execute from the
  user-supplied image through psxport's runtime dynarec; only classified bounded fallback is permitted, and no interpreter-only gameplay or static emitted
  guest corpus is permitted.
- An independent emulator or separately built diagnostic oracle remains available for differential
  verification while native ownership grows.
- There is no decompilation or matching symbol map for this release. Guest addresses and behavior must
  remain grounded in reproducible evidence from the verified executable and modules.
- Missing native producers, widescreen policy, or interpolation state remain explicit. Presentation
  workarounds and guessed guest constants are not substitutes.
