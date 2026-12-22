---
id: 69
title: Surfaces turn dark a few metres away
status: resolved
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

## Fix (2026-12-23)

Two pools of the executable ran out, and what found them empty was not drawn: the 1850 packet slots at `0x800BEDC0`, one
per polygon, and the slot tables at `0x800A4410`, one per object. Neither can grow where it is. A split packet names its
children in 15 bits, which ends at 2520 slots; Andy's House leaves 8 KB of main memory free; and the packets are linked
by 24-bit main memory addresses, so they cannot live in the expansion window.

What the pools cannot hold is now drawn from host memory: a polygon without a slot is a host packet in its own bucket
(`SlotlessPackets`), and an object without a table borrows a table of zeros for the pass (`SlotTables`). Everything past
the console's own distances is drawn that way, so the pools serve what the console draws. `DistantDetail` no longer
counts free slots; its reach is always the coarse copies' 3000. A mesh the native drawer does not take still needs a
table of its own and keeps it.

Shown hidden and unpaced, old build against new, with the same input:

- this report's state (105925): the first frame drawn after the load has the reported dark strip in the corner beside the
  bed in the old build and lit wall in the new one, two runs identical; over 60 frames 10.1 against 7.5 thousand
  triangles a present. Nearer the bed both builds draw the same wall;
- report 110130's state: the same picture as before, everything in place, two runs identical;
- levels 3, 7, 10 and 13, where the reach used to be 0: the digger's ladder and the far lifts, the hotel's wallpaper and
  picture, the plane's panel lines and hub are there now. 570 to 770 polygons a frame are without a slot.

No in-between was refused. Level 10 used to compact the full table pool once per object left out, each pass; it is now
asked first whether it has room.
