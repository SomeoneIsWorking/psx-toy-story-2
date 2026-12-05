---
id: 0062
title: No widescreen or interpolation when the user played it
status: open
symptom: the user saw neither widening nor 60 fps interpolation in the player build
state_items: [S010, S011]
tags: [widescreen, interpolation, user-report]
created: 2026-12-05
updated: 2026-12-05
---

# No widescreen or interpolation when the user played it

User, 2026-12-05, Fedora session (device of the play not stated): as with CTR, c-12 and Toy Story 2 had no widening or interpolation work when last checked.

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
