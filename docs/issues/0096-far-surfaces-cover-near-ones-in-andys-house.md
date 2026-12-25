---
id: 96
title: Surfaces cover what stands in front of them in Andy's House
status: resolved
symptom: a table top hides the feet on it, the hall's wall shows on the kitchen's, books show through a bookcase's side, chairs have notches, a toy shows through a sofa
tags: render
state_items: S009
created: 2026-12-25
updated: 2026-12-25
---

# 0096 — Surfaces cover what stands in front of them in Andy's House

Player report on GitHub (issue 3, comment of 2026-12-25), v0.3.7 or a little older, 4:3 and 16:9 alike, with twelve
pictures and three clips.

## Cause

The original game's own way of sorting. It has no depth per pixel: a polygon goes into one bucket of the ordering table by its
average depth plus a bias of its object, and a polygon with the nearer average covers the other whole
(`external/toystory2-decomp/docs/notes/frame-loop.md`, "How polygons are sorted"). A long polygon beside a short one is sorted
wrong in many views.

It is not psxport's drawing. The same saved frame and camera were drawn twice: once in plain guest order on the console device
at native resolution, with none of the port's mesh, visibility, packet or HUD overrides, and once as the port drew it. Both show
the same surfaces in the wrong order. psxport has a depth test for this (`runtime/psx/present/depth_test.h`), and the menu's
"True depth" row turned nothing on here because the title named no draws for it.

## Fix

`installWorldDepth` names the scenery's and the characters' draws, so psxport compares their depth per pixel. They project in one
unit (32 world units); surfaces within 8 units of each other keep the table's order. The second list's drawer (`0x80017FF8`,
coarse walls and far furniture) works in a unit four times as coarse and opens a `DepthUnit` of 4. Its surfaces give way to
nearer ones and hide none drawn after them (`DepthOrder::Tested`), because a coarse curtain or wall sticks out past the lit
one. Sprites, effects, shadows and 2D are as before. "True depth" is on by default; off gives the original's picture.

A toy whose feet are modelled a little into the surface it stands on (Hamm on the sofa) now sinks in by that much.

## The pictures

"Same" means the original draws the same fault at native resolution with none of the port's overrides.

| reported | what covers what | the original | now |
|---|---|---|---|
| chair by the fridge, chair by the sheep | cupboards over the chair's back, the chair's parts over each other | same | right |
| walls right and left in the kitchen, the clip by the door | the hall's wall over the yellow one beside the door frame | same | right |
| cabinet beside the scales | the wall and the scales' base over the blue door's edge | same | right |
| Buzz's and Bo Peep's feet, the clip on the table | the table top over the feet | same | right |
| living room cupboards at a distance, the clip | the back panel over the books, red wood over the television | same | right |
| books through a side | the last book over the bookcase's side | same | right |
| Hamm through the sofa | parts of him over the sofa's back | not reproduced (100 views from that side) | not reproduced; depth decides between the two |
| Hamm missing from the side | a sofa piece close to the camera over him | same | 0097 |
| curtains | the pelmet, curtain and window frame over each other | not reproduced (40 views) | not reproduced; depth decides between them |
| the last picture, a grey strip on the rug | a part of the room below | does not draw it | gone since v0.3.3 (0080); with that search put back, depth hides it too |

Seen, setting off against on: with the final build, 40 random camera places in the living room, 32 chosen ones in both rooms and
six sides of Buzz in each of the 15 levels at 16:9; before the second list's rule and 0097, about 500 more random places in both
rooms, and in-betweens at 60 fps on the kitchen table. No view of the final build is worse with the setting on.
