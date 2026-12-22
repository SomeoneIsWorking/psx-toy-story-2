---
id: 77
title: The level card's sides are grey
status: resolved
symptom: at 16:9 the "LEVEL 1: ANDY'S HOUSE" loading card stands between two dark grey bars
tags: widescreen,front-end
state_items: S010
created: 2026-12-22
updated: 2026-12-23
---

# 0077 — The level card's sides are grey

Seen on the boot route while proving issue 0072. The margins show the same clear colour (33,33,33), but the card is not
an effect-mode-1 picture, so `StillPictureMargins` does not see it. It is loaded by `0x8003FB0C` inside `LevelStartFadeIn`
(`0x8007C278`).

How it is drawn (read 2026-12-22): `0x8003FB0C` picks the level's `gfx/level*.raw` and loads it (`0x8003B544`), and
`0x8007C278` then writes 0 to `0x800A0CE0` and `0x800A0CE4`. `0x8003DEC4` and `0x8003E498` take those as the column and
row the background picture is pinned to; `-0x8000` means a sky that follows the camera. So the card is the same
background picture, and the test for a still one is: a picture is drawn (`0x800A1260 + 0x800A12E8 != 0`) and its row is
pinned.

## Resolution (2026-12-23)

`StillPictureMargins` uses that test. Read on a cold boot at 16:9: the legal screen, title and menu have mode 1 and row
-8, the card override 1 and row 0, the level row `-0x8000`. The card's sides are black while it loads and while it waits
for Cross, and play keeps its margins.
