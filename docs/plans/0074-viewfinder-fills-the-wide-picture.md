---
id: 74
title: The viewfinder fills the wide picture
status: done
created: 2026-12-22
---

# 0074 — The viewfinder fills the wide picture

Asked for by the user (2026-12-19): on the level select the red toy viewfinder should span the wide picture. Its frame
is 512 columns wide, so at 16:9 the scenery shows past it on both sides.

The frame is two images of 256x256 (`0x3B` left, `0x46` right), drawn by the level select `0x800D9F30` as eight
128x128 sprites through `0x80046550`. The outer sprites move out to the picture's edges and a plain stretch of the
frame between the lettering is repeated to fill the space they leave. At 4:3 nothing changes.

Done 2026-12-22 (`ViewfinderFrame`): on the boot route the frame spans the 16:9 picture, lettering and dials whole, with
no visible seam where the stretches repeat.
