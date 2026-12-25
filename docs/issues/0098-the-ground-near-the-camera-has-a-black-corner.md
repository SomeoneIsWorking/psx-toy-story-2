---
id: 98
title: The ground near the camera has a black corner
status: resolved
symptom: a black triangle in the ground at the bottom corner of the picture, seen in Construction Yard
tags: render
state_items: S009
created: 2026-12-26
updated: 2026-12-26
---

# 0098 — The ground near the camera has a black corner

## Cause
The console's perspective division saturates for a corner nearer than half the projection distance and puts it too far in.
A ground piece with such a corner ends short of the picture's edge, and the piece past it was left out (0097).

## Fix
`NearClip` (`game/render/near_clip.*`): a split piece with a saturated corner is cut at the picture's sides and at the eye
where its corners really are, and drawn as host packets. It replaces the test 0097 added, so a piece beside or below the
picture still draws nothing.

A wall whose average depth is under the game's near limit is still left out whole, as on the console: that is how the view
stays open when the camera backs into a wall.
