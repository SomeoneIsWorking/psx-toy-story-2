---
id: 67
title: Level 13's skyline ends inside the left margin
status: resolved
symptom: at 16:9 on level index 13 the city skyline stops at a vertical edge inside the left margin and moves with the camera
tags: widescreen,render
state_items: S010
created: 2026-12-15
updated: 2026-12-15
---

# 0067 — Level 13's skyline ends inside the left margin

Found 2026-12-15 while closing 0042 (`scratch/margins/lv13_left.png`): with the floor wedges filled, level index 13's
city skyline still ends at a vertical edge in the left margin. Accepting every sprite-quad corner (`0x8001FB64`) does
not move it, so the drawer that stops at the retail columns is not traced. Next: find which draw writes the skyline
(the record's draw sites at that edge) and whether its own test or its data ends there.

## Resolved (2026-12-15)
The skyline is not a sprite quad of `0x8001FB64` (that pass draws 64 billboard quads). The first packets of the frame's
OT on level index 13 at 16:9 are 64x32 SPRTs (`0x65`) at x -20, 44, 108, ... 492, every 64 columns, row by row: the
deferred display's effect mode 2, `0x8003EFD4` (RE in `external/toystory2-decomp/docs/notes/frame-loop.md`, "The
panorama backdrop"). Each strip column repeats every strip width (192 here) from `column - scroll` while `x < 0x200`
and is drawn when `x + 0x3F < 0x23F`, inside the console-frame region `0..0x200`, so retail covers columns -63..511:
the edge sat at -20 or wherever the scroll put the leftmost repeat.

`PanoramaBackdrop` (`game/render/panorama_backdrop.*`) is the native body: the same scroll, regions and packets, the
repeats extended in both directions across `ResidentWidescreenCull::drawnColumns` and the default region widened
to them. Evidence (`scratch/skyline/`): at 4:3 the override differential (`PSXPORT_OVERRIDE_DIFF=panorama-backdrop`,
every 4th call, level index 13) matched the guest on 162 of 182 sampled calls, every RAM and scratchpad byte, the rest
incomparable for interrupts, 0 mismatches (`d43b/run.log`). At 16:9 the first row's sprites start at x -130 and end at
574 (`w169/packets.txt`), and the skyline runs to the left edge (`lv13_left_before_after.png`, top before, bottom
after); 241 in-betweens replayed, 0 refused.
