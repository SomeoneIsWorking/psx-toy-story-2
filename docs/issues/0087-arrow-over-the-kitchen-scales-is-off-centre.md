---
id: 87
title: The green arrow over the kitchen scales stands left of their middle
status: wontfix
symptom: the green double arrow over the scales on the kitchen counter points left of the dial, at 16:9 and at 4:3
tags: render
state_items: S010
created: 2026-12-24
updated: 2026-12-24
---

# 0087 — The green arrow over the kitchen scales stands left of their middle

Player report on GitHub (issue 3, comment of 2026-12-24), v0.3.6, called a nitpick by the player.

The original places it there; it is left as it is.

The arrow is a billboard at a marker of the level's data (`0x800BB3B8`: a count, then x, y, z from `+4`; `0x8007C5F8` multiplies them
by 32 and nothing adds to them; `0x80074B0C` finds and ends a marker's billboard). The scales are the object Buzz pushes
off the cupboard: path 7 of the table at `0x800BB2D0` ends at (20685, 5262, -18876) on the counter. The marker over that place
is (20758, 4906, -18876), read from `LEVEL01/LEVEL.DAT` `+0x1EB4` on the disc: 73 units further along x, which is left for a
player who faces the window. The marker over the scales' first place on the cupboard, (21489, 2642, -18876), is right over
them (21488).
