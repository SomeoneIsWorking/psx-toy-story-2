---
id: 54
title: A display-width switch shows a buffer no record drew
status: resolved
symptom: Four presents without an in-between at each level start, two per display-width switch
tags: presentation,interpolation
state_items: S011
created: 2026-10-16
updated: 2026-12-15
---

## Observed
Real-window play check (2026-10-16, after issue 52): after `warp 0`, `without_in_between` grows by 4 at the level
start: fence 2345 (display `320,256 320x240`, no shown record), 2346 (no `from`), 2440 (`0,256 512x240`, no shown
record), 2441 (no `from`). The attract level start adds the same four.

## Traced
The level start displays 320-wide buffers at `0,256`/`320,256` and the play loop 512-wide ones at `0,256`/`512,256`.
With one deferred display per field the display shows the buffer the previous field drew, so the first field after a
width switch shows a rect no held record drew at that geometry. `FramePresenter::shownRecord` finds no record,
the present is the device's VRAM, and the next present has no `from` to blend.

## Gap
Whether the retail level start draws the newly displayed buffer before the switch is not established; if it does
not, the stale field is faithful and these presents are cuts the counter cannot tell from a dropped in-between.

## Transcripts (2026-12-05)
The transcripts repeat the open question (whether retail shows the undrawn buffer too) and show no fix or user report. Stays open.

## Resolved (2026-12-15): retail shows it too
Both width switches go through a graphics init that clears VRAM before it sets the new buffers (decompiled from
`SLUS_008.93`): the level start's `0x8003A218` ClearImages `0,256 640x255` and the line at 511, the play loop's
`0x80039D9C` all of `0,256 1023x255` plus the edge lines. Each buffer's DISPENV shows the other buffer's draw area, and
the deferred display `0x8003A888` does PutDrawEnv(buffer), PutDispEnv(buffer + 0x270), then DrawOTag; so the first
field after a switch shows the area the next update draws, still the cleared VRAM. On hardware that field is black,
and the switches fall inside the guest's own fades to and from black.

The port runs the same inits through the same libgpu leaves (`game/boot/graphics_sync.cpp`, without the VSync waits).
Shown 2026-12-15 (hidden, fps60, `warp level 0` through the level card, `scratch/widthswitch/present_means.txt`, 400
presents): both switches (presents 47-48, 512 to 320 columns, and 324-325, 320 to 512) are all black (maximum 0),
inside runs of 13 and 8 black presents. The presents without an in-between are these black fields; nothing to fix.
