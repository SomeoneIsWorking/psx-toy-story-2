---
id: 72
title: The legal screen sides are grey
status: resolved
symptom: at 16:9 the picture of the opening legal text stands between two dark grey bars instead of black ones
tags: widescreen,front-end
state_items: S010
created: 2026-12-22
updated: 2026-12-22
---

# 0072 — The legal screen sides are grey

Player report of 2026-12-19. The still picture is copied into the 4:3 area; the margins show the draw environment's
clear colour, 33,33,33 from `0x800C1558`..`0x800C1560`, which nobody sees on the console because the picture covers it.
The margins of a still picture should be black.

## Resolution (2026-12-22)

`StillPictureMargins` gives an effect-mode-1 picture a black clear colour in wide pictures. On the boot route the legal
screen, the title and its menu have black sides (33,33,33 before). The level card is drawn another way: issue 0077.
