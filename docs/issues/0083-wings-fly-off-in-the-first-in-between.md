---
id: 83
title: Buzz's wings hang in the air away from him for one picture as they open
status: resolved
symptom: at 60 fps the outer wing pieces show apart from Buzz for one picture when a double jump opens them
tags: interpolation
state_items: S011
created: 2026-12-23
updated: 2026-12-23
---

# 0083 — Buzz's wings hang in the air away from him for one picture as they open

Player report on GitHub (issue 4) of 2026-12-23, v0.3.2.

## Cause

Buzz's model has four wing parts (11, 12, 17 and 18 of model 0). Closed, the animation keeps them folded away behind him
at a scale of 4 of 4096; opening, they stand at full scale and in another place in one update (part 11's x goes from 39 to
-270). `PartMotion` blended the place and the rotation and took the new scale, so the in-between showed the wings at full
size halfway between the folded place and the open one.

## Fix

A part folded away by its scale is not live (`PartLiveness`), so the part that opens or folds is not blended across that update.

Shown with every present of a double jump: v0.3.2 draws the open wings beside Buzz in the in-between before they unfold,
the fixed build does not.
