---
id: 101
title: Parts of the bed are missing in Andy's room
status: resolved
symptom: from the desk, spindles of the bed's rail near the picture's right edge are not drawn
tags: render,widescreen
state_items: S009,S010
created: 2026-12-26
updated: 2026-12-26
---

# 0101 — Parts of the bed are missing in Andy's room

The user, 2026-12-26, in-game bug report on the desktop PC (v0.3.10, build 240b04f): with Buzz on the desk and the bed at the
right, some of the bed is culled. The marked area is at the right edge, x 88-96%, y 51-77%.

## Cause

The bed's rails are two copies of one mesh of nine spindles, drawn by the guest's hierarchical drawer `0x8002B6F0`. It links far quads
itself, inside the area's rectangle, which the port widens. A near quad goes to libgte's `DivideGT4` (`0x80084154`), which has a width
of its own, `0x200` in its work structure, and drops every piece past it. So a spindle vanished as soon as it was both near
enough to be split and in a side margin: here the back rail's fifth, at column 543.

## Fix

`ResidentWidescreenCull` (`game/widescreen/resident_widescreen.cpp`, `dividedQuadOverride`) gives the divider the width of the shown
picture. At 4:3 that is the console's `0x200`.

Shown on the report's state at 16:10 (both rails whole) and at 4:3 (as before). `0x8002B6F0` is the divider's only caller in
use, so every object of that kind gains it.
