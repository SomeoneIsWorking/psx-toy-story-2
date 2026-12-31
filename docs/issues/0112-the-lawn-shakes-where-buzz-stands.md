---
id: 112
title: The lawn shakes while Buzz stands on some spots
status: resolved
symptom: the grass texture jumps by up to a texel on every logic frame while nothing moves, only from some places
tags: render,textures
state_items: S009
created: 2026-12-31
updated: 2026-12-31
---

# 0112 — The lawn shakes while Buzz stands on some spots

Reported 2026-12-31 on the Ally in Andy's Neighborhood, with a saved state.

## Cause

`StaticMeshDrawer` first tried each mesh on host copies, and handed it to the guest's own drawer when the trial ran out of polygon slots. The guest drawer
rounds the texture places of split pieces down to whole texels. Near the limit the two took turns: the guest's draw left the slots taken, so the
next trial passed; the native draw freed them, so the one after failed. The camera stood still; 81 pieces of the lawn came from the other drawer
in every second frame.

## Fix

The trial is gone. A mesh is drawn by the native body whenever that body has all its commands (`handlesMesh`); it splits in host memory and needs no slots.

The second drawer had no other reason to run, so `static_mesh_plan.cpp` and `memory_range.*` are deleted.

Seen 2026-12-31 from the reported state: ten presents in a row differ evenly by about 0.1 of 255 (the scene's own small motions); before, every
second logic frame differed by about 3.
