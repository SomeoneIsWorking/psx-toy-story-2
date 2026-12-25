---
id: 97
title: A piece of the sofa close to the camera covers Hamm
status: resolved
symptom: with the camera low over the sofa, a green patch with straight edges covers part of Hamm's body and a leg
tags: render
state_items: S009
created: 2026-12-25
updated: 2026-12-25
---

# 0097 — A piece of the sofa close to the camera covers Hamm

Part of the player report on GitHub (issue 3, comment of 2026-12-25): "Hamm missing from the side".

## Cause

The original's. The console's perspective division saturates for a corner nearer than half the projection distance (80 view
units here), and puts the corner too close to the middle of the picture. A near polygon is split into pieces, and a piece of the seat
just under the camera, which lies below the picture, lands in it. The original sorts it before most of Hamm and hides him only
in part; with depth (0096) its false nearness hid more.

At eye (549219, 211796, -141821), towards (538773, 205026, -141064), the piece has depths 80, 91, 80, 80 and Hamm about 270.

## Fix

`SplitEngine::offScreen`: a piece with a saturated corner is tested where its corners really lie, against the side planes of the
picture, and left out when all of it lies past one.
