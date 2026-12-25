---
id: 68
title: World textures bend with the view
status: open
symptom: straight texture lines (floor boards, stripes) turn into waves on large surfaces near the camera
tags: render
state_items: S010
created: 2026-12-22
updated: 2026-12-25
---

# 0068 — World textures bend with the view

Player report of 2026-12-19 (level index 1). The GPU's texture mapping is affine, so a texture bends along each
triangle's diagonal; retail hides some of it by splitting near polygons. psxport can texture perspective-correct, but
only polygons whose draw site is marked for depth.

## Since 0096
The scenery and the characters are marked, so "Straight textures" works on them. It is off by default.

## Needed
A look at the levels with it on, then the choice of the default.
