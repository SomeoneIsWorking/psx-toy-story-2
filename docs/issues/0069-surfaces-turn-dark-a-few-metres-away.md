---
id: 69
title: Surfaces turn dark a few metres away
status: open
symptom: walls and floors a short way off are flat and dark, and brighten in patches as the player walks up
tags: render
state_items: S009
created: 2026-12-22
updated: 2026-12-23
---

# 0069 — Surfaces turn dark a few metres away

Player report of 2026-12-19 (level index 1), and the console does the same: it is how the title saves drawing time.

A surface is stored as a coarse, dark copy and, over it, tiles with the real texture and light. The tiles are world
objects of the near kind: `0x80020074` / `0x8001ECD4` list them only within the near distance (word `0x800A14E8`,
0x500 on most levels), and the static drawer drops each of their polygons whose average depth passes the depth limit
`0x800A135C` (the far distance `0x800A134C`, 0x680). Past that only the dark copy is left. In the report the strip of
wall that is dark is the coarse copy (colours 72,56,48) and the lit tiles beside it are object `0x8014636C`, kind 0x49,
cut off polygon by polygon at the limit.

The feature that removes it is plan 0073.

## State (2026-12-23)

`DistantDetail` (plan 0073) keeps the lit tiles over the coarse copy past the console's distances wherever the packet
pool has room. On report 110130's state it reaches the full 3000, and walks in levels 1, 4, 6, 9 and 12 end between 2208
and 3000, against the console's 1280 near and 1664 far.

On this report's own state (20261219-105925) it does nothing: 48 of the pool's 1850 slots are free, so the reach stays at
0 and the picture has the same polygons with the setting on and off. Levels 3, 7, 10 and 13 end at 0 too. An earlier
entry here said the seam in the skirting board was gone because of it; that is withdrawn, as the seam is absent with the
setting off as well.

What is left: a pool with more slots, so crowded rooms get the reach. The pool is `0x800BEDC0`; its size is fixed in
the executable.
