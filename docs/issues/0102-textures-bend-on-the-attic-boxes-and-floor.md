---
id: 102
title: Textures bend on the attic's boxes and floor
status: resolved
symptom: in the attic the floor boards' lines run in zigzags and the drawing on a cardboard box is distorted
tags: render
state_items: S010
created: 2026-12-26
updated: 2026-12-26
---

# 0102 — Textures bend on the attic's boxes and floor

The user, 2026-12-26, in-game bug report on the desktop PC (v0.3.10, build 240b04f): textures warp. The marked area is the lower
left of the near box.

## Cause

The console's own: its GPU maps a texture flat across each triangle, so it bends along the diagonals. The reported build, v0.3.10, had
psxport's correction ("Straight textures") off by default.

## Fix

On by default since c65c93c (0068), later than v0.3.10; the player's settings file holds no choice of its own, so the next version
corrects it there too. Shown on the report's state and two more views of the attic, at 16:10 and 4:3: the boards run straight.

What stays is the game's: the boxes are modelled with a dent at half height, which their stripes and outline follow, and the
drawing is a child's scrawl. A board line may step by one texel where a near tile is split, since the split rounds texture places to
whole texels.
