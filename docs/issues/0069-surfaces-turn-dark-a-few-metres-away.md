---
id: 69
title: Surfaces turn dark a few metres away
status: resolved
symptom: walls and floors a short way off are flat and dark, and brighten in patches as the player walks up
tags: render
state_items: S009
created: 2026-12-22
updated: 2026-12-22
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

## Resolution (2026-12-22)

`DistantDetail` (plan 0073) keeps the lit tiles over the coarse copy to the distance the console draws the copy. On the
report's state the coarse seam in the skirting board is gone. With the setting off the console's look remains.
