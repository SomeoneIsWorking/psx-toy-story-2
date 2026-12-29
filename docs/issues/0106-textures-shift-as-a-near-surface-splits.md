---
id: 106
title: Textures shift as a near surface splits
status: resolved
symptom: the door's panel at the foot of the stairs in Andy's House wobbles while the camera moves
tags: render
state_items: S009
created: 2026-12-29
updated: 2026-12-29
---

# 0106 — Textures shift as a near surface splits

The user, 2026-12-29, in-game bug report (v0.3.10): the marked door panel wobbles.

## Cause

Two things. The reported build drew textures flat across each triangle, so they bend as the triangles change; straight textures are always on since.
What was left is the console's split of a near polygon: a new corner takes the middle of the texture places rounded to a whole texel, so the
picture on the surface moves by up to half a texel when a polygon comes near enough to split. The corners' places on the screen are the true middles
and stay.

## Fix

The split carries unrounded texture places (`SplitEngine`, `PlacedTexel`), and a textured polygon near enough to split is drawn from host memory.
