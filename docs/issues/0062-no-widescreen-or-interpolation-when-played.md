---
id: 0062
title: No widescreen or interpolation when the user played it
status: resolved
symptom: the user saw neither widening nor 60 fps interpolation in the player build
state_items: [S010, S011]
tags: [widescreen, interpolation, user-report]
created: 2026-12-05
updated: 2026-12-15
---

# No widescreen or interpolation when the user played it

User, 2026-12-05, Fedora session (device of the play not stated): CTR, C-12 and Toy Story 2 showed no widening or interpolation when last played.

`docs/project-state.md` rows S010 and S011 claim partial widescreen and interpolation. The user's play outranks those
measurements: find why the player's build (the launcher's `build/player`, the installed shortcut, the player's own
settings) shows neither, reproduce it as the player starts the game, and fix it; then correct the state rows.

## Transcripts (2026-12-05)
The only transcript evidence is the user report quoted above (2026-12-05); no fix or reproduction yet. Stays open.

## Findings (2026-12-05)

The launcher already runs `build/player/bin/toystory2_port`. The player's settings carry `aspect = 3`, `ires = 0`,
`fps60 = true`. A source build opens a 960x720 window and does not start fullscreen, and `aspect = 3` follows the
window, so the picture stays 4:3 and the log warns the wide picture did not happen (`scratch/ws62/p1.log`); at
3840x2160 Andy's House fills 16:9 (`scratch/ws62/p3_0.png`). Hidden and unpaced, 459 in-betweens were made and 456
shown (`p3.log`); why the player saw none is not established (candidate: in-betweens dropped when the GPU falls
behind, psxport `624a0f9c`; needs a paced run on the user's display). An unproven change of the framework's
default window to 1280x720 was discarded (`scratch/ws62/psxport-ts2-window-defaults.diff`).

## Cause (2026-12-15)

The player's window opened at psxport's 960x720 creation size (2400x1800 pixels here) and not fullscreen: the
`fullscreen` default was off outside a package, and this title's settings file has no `fullscreen` line (every title
the user reports as wide has `fullscreen = true`). `aspect = 3` resolves to that 4:3 sink, so the picture stayed 4:3:
a hidden run with the player's settings at the window's size logs `a wide picture was REQUESTED and did not happen
... aspect=3 is ASPECT_AUTO ... no wide sink` (`scratch/reports-1215/a_player_window.log`). With no settings file at
all the defaults were `aspect = 0` and `fps60` off, so a fresh player got neither (`b_default_window.log`).

## Fix

psxport `a63af5a1`: `fullscreen` defaults on (only a shown window reads it), and a shown window's run defaults to `aspect = 3`
and `fps60` on below the settings file (`Mods::init`); hidden runs keep 4:3 and fps60 off unless their settings name
them. The settings file and `PSXPORT_*` overrides still outrank both.

## Shown (2026-12-15)

The player's settings at the fullscreen sink of this display (3840x2160), hidden, unpaced, idle into the attract
demo (`scratch/reports-1215/c_player_fullscreen.log`): `fullscreen = true [default]`, `native_width=512
render_width=684`, 1016 intervals replayed, 1015 in-betweens shown. Gameplay logic is 30 fps: `[playcheck]
cadence: ... 0.50x2032 1.00x1118` (the 1.00 are the one-field front-end screens), so interpolation applies. Presents
4002 real, 4003 in-between, 4003 real (`strip_real_interp_real.png`): both margins filled, the in-between's
difference to each neighbour 12.3 and 12.0 against 19.7 between them; the dumps of two runs are identical
(`f1.log`, `f2.log`). The shortcut runs `build/player` unbuilt (`PSXPORT_RUN_BUILT=1`), so `build/player` was
rebuilt from this commit.
