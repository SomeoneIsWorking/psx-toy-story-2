---
id: 114
title: The level select's scenery ends inside its wide frame
status: resolved
symptom: houses, fences and towers vanish piece by piece near the left and right of the viewfinder while still in view
tags: widescreen,render
state_items: S010
created: 2026-12-31
updated: 2026-12-31
---

# 0114 — The level select's scenery ends inside its wide frame

Reported 2026-12-31 on the Ally. 0085 was another fault of the same screen.

## Cause

The world pass `0x8002A070` publishes the box mesh records are kept in. For the level select (level id `0x10`) that is the opening of the viewfinder, columns
`0x18` to `0x1E8`, not the whole frame. `ResidentWidescreenCull::widened` moves only sides that lie at the frame's edge, so this box stayed as narrow
as the original's while `ViewfinderFrame` had moved the frame out to the picture's edges.

## Fix

The publisher's override moves the opening's sides by the picture's margin, as the frame itself is moved.

Seen 2026-12-31 at 16:9 from the reported state and on the way to the next level: the scenery reaches the frame on both sides.
