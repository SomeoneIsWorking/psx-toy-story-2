---
id: 99
title: The frame rate drops in levels 12 to 14
status: resolved
symptom: frame drops in the later levels, most of all in level 13
tags: performance
created: 2026-12-26
updated: 2026-12-26
---

# 0099 — The frame rate drops in levels 12 to 14

## Cause
Level 13 fogs its palettes by drawing them darker into VRAM, several times a frame. Each palette read after that waited for
the GPU and drew the frame so far again: about 26 times a frame.
Shiny faces are drawn twice, opaque and then blended, so each one also cost a GPU target sync.

## Fix
Both in psxport (0219): the fogged palettes are computed beside the GPU, and blends share a sync. At the level start, per
present (median) and per logic frame:

| level | target syncs | draws | CPU instructions |
|---|---|---|---|
| 12 | 48 to 17 | 395 to 298 | 109 M, unchanged |
| 13 | 22 to 12 | 529 to 504 | 337 M to 100 M |
| 14 | 111 to 26 | 710 to 444 | 91 M, unchanged |

The 414 syncs of the 2026-12-25 scan were in a view not reached again. The Deck was not measured.
