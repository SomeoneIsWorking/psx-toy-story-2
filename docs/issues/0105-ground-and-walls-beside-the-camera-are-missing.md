---
id: 105
title: Ground and walls beside the camera are missing
status: resolved
symptom: a black triangle in the ground at a lower corner in Andy's Neighborhood, and a plain grey area where the vent's wall should be in Elevator Hop
tags: render
state_items: S009
created: 2026-12-29
updated: 2026-12-29
---

# 0105 — Ground and walls beside the camera are missing

What 0098 left. A scan of every level at the player's settings found both places.

## Cause

The console's division misplaces a corner nearer than half the projection distance, and the drawer then judges the misplaced corners: it takes
the polygon, or a piece of a split one, for off screen or facing away. A polygon whose average depth is under the near limit is left out
whole besides, though its far end lies in the picture.

## Fix

`NearClip::shown` judges such a polygon where its corners really are. One that is in the picture and faces the eye is cut and drawn from
host memory (`static_mesh_drawer.cpp`, `split_engine.cpp`). A wall whose plane passes between the camera and Buzz stays out
(`NearClip::blocksView`), as on the console: that keeps the view open when the camera backs into it.
