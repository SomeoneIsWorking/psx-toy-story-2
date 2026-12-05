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
