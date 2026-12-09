---
id: 0063
title: The level-end screen of every third level never returns from one guest call
status: open
symptom: `levelclear` on a level whose number is a multiple of 3 does not finish: guest call 0x800412F0 never returns inside one call
state_items: [S016]
tags: [save]
created: 2026-12-09
updated: 2026-12-09
---

# The level-end screen of every third level never returns from one guest call

`finishSequenceScreen` (`game/frame/frame_boundary.cpp`) runs `SetSequenceMode` `0x800412F0(4)` as one call. Its disassembly is a screen loop that waits for the deferred display (`0x800A10F8 == 1`, set by the field service the host runs between turns) and a Cross edge, then fades; inside one call the service never runs and the loop stops at `0x800413E4`. Retail leaves the level through this screen and then `SavePrompt`, so the %3 route needs an outer-loop phase with one field per step like the memory-card overlay; until then the autosave (S016) is shown on the other route (`0x8007BC74(4,0x40)` results screen). Repro: `levelclear` after `warp level 5`.
