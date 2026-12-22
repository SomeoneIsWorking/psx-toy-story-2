---
id: 68
title: World textures bend with the view
status: open
symptom: straight texture lines (floor boards, stripes) turn into waves on large surfaces near the camera
tags: render
state_items: S010
created: 2026-12-22
updated: 2026-12-22
---

# 0068 — World textures bend with the view

Player report of 2026-12-19 (level index 1). The GPU's texture mapping is affine, so a texture bends along each
triangle's diagonal; retail hides some of it by splitting near polygons. psxport can texture perspective-correct, but
only polygons whose draw site is marked for depth, and Toy Story 2 marks none, so the setting is not even offered.

## Needed
The mesh drawers' vertices with their depth (issue 0056) and a depth mark for them that keeps the ordering table's
order where the title relies on it: detail layers laid flat on a coarser copy of the same surface (issue 0069) and
the per-page bias the static drawer adds.
