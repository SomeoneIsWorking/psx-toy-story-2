---
id: 70
title: Objects at the wide edges come and go
status: resolved
symptom: at 16:9 objects near the left and right edges vanish while still in view, or appear late
tags: widescreen,render
state_items: S010
created: 2026-12-22
updated: 2026-12-22
---

# 0070 — Objects at the wide edges come and go

Player report of 2026-12-19 (level index 1).

`ResidentWidescreenCull` widens the area rectangles (`0x80027AF0`) and the mesh's own rectangle (`0x80010000`), but
the two walks that list the world objects in between, `0x80020074` and `0x8001ECD4`, test each object's sphere against
the console's 4:3 view: `|x| <= z + radius`. An object wholly inside a margin is dropped there. Second, an object that
drew nothing is skipped for the next one to three frames (a counter in its group, `+0x26` per buffer), so one that
turns into view shows up late; at 4:3 that happens off screen.

## Resolution (2026-12-22)

`WorldVisibility` builds both lists with the shown picture's side planes, and clears a listed object's skip counters. On
report 110130's state the globe and the block at the left edge, missing in the old build, are drawn.
