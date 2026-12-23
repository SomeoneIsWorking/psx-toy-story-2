---
id: 80
title: Pieces of the level under the living room floor show through the rug
status: resolved
symptom: curved grey strips lie on the rug and the floor in Andy's living room
tags: render
state_items: S009
created: 2026-12-23
updated: 2026-12-23
---

# 0080 — Pieces of the level under the living room floor show through the rug

Player report on GitHub (issue 3) of 2026-12-23, v0.3.2, 16:9: grey strips with a dark edge stand still on the living room
floor and come and go as the camera moves. To reach the room, put the player (`0x800B2188`, three s32) at 614176, 236000,
-135136 in Andy's House.

## Cause

The game looks for rooms through the openings between them (`0x80027AF0`) and draws a room's objects only inside the box
of the opening it is seen through. At 16:9 the search was given a frame of 65536 columns, so an opening far to the side
let its room in, and an opening touching the edge of the 4:3 frame was dropped for the whole view. The room below the
living room then had all its objects in view tested against the whole picture and drawn over the floor.

## Fix

`ResidentWidescreenCull::widened` is the one rule: a side of a box at the edge of the 4:3 frame goes on to the edge of the
wide picture, any other side stays. The search, the mesh submitter's box and the object test (`WorldVisibility`) use it.

Shown with 24 camera angles over a quarter circle at the position above: v0.3.2 draws pieces of the strips at 17 of them, the fixed build
at none, and the room itself is complete in both (16 angles around).
