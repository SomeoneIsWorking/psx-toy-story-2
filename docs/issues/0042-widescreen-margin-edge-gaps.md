---
id: 42
title: 16:9 margins show gaps at the outer edges
status: resolved
symptom: Black or dark wedges where floor or wall should continue at the far left and right of the 684-wide canvas
tags: widescreen,render
state_items: S010
created: 2026-10-07
updated: 2026-12-15
---

Seen from boot in every attract level at 16:9 (`scratch/readme-media/survey2.jpg`): the guest's `rgb(33,33,33)`
backdrop shows through ragged, polygon-shaped gaps in both margins, worst at the right (the construction yard, Al's
Toy Barn and the kitchen level; Andy's House too). Every 16:9 gameplay still for the README is held back by it.

## Fixed
The native subdividers (`SplitEngine::storeScreenMask` and the quad/triangle centre test) culled children against
the retail columns 0..511. They now cull against `ResidentWidescreenCull::drawnColumns`, the retail columns plus the
record canvas's margins. Shown on presents 5500 and 6250 of an idle boot at 16:9: the left margin's backdrop share
fell from 22.5% and 13.6% to 0% and 0.1%. 4:3 is the same window as before.

## Remaining cause
An unbounded subdivider window leaves the right-margin gaps unchanged, so they are not the native split. The
remaining tests against the retail columns are guest code the port still runs:
- the static submitter's guest path (`submitOnGuest`, the meshes with no native body, issue 41) calls the guest
  subdividers `0x80014D3C`, `0x80016690`, `0x8001A4D4`, `0x8001B8AC`, each with `sltiu ...,0x200`
  (`0x80014F84`, `0x8001688C`, `0x8001A71C`, `0x8001BAA8`);
- the sprite quads `0x8001FB64` (`sltiu ...,0x200` at `0x8001FF78..0x8001FF9C`, any corner left of 512);
- the actor part drawers' vertex tests (`slti ...,0x201`, `0x80031D80` onwards, issues 43-49).

**Proper fix**: give those calls native bodies (issue 41 for the static meshes, the part-drawer issues, a native
sprite drawer) so each tests `drawnColumns`; then re-measure the margins on the same presents.

The guest's near-camera split paths test retail columns: `sltiu ...,0x200` on the centre (`0x80014F84`,
`0x8001688C`, `0x8001A71C`, `0x8001BAA8`) and `lui 0x200` / `bltz` per point (`0x80015B68`, `0x80017248`,
`0x8001B280`). `MeshSubmitters` keeps the native mesh bodies for this alone: `SplitEngine` tests the widened
columns, and with the guest bodies the floor pieces past column 512 are dropped (Construction Yard, 2026-11-11).
Calls the native plan refuses still run the guest's retail split.

## Re-measured 2026-11-15 (HEAD 3ef77b6)
Idle boot at 16:9 (`tools/headless_run.py --aspect 16x9 --frames 12000 --shot-at 5500,6250`), share of each 86-column
margin in the backdrop colour: present 5500 (the Construction Yard demo) left 0%, right 1.78%; present 6250 left
0.07%, right 0.11%. The right-margin patch at 5500 (x 853..925, y 91..229 of 960) continues a backdrop region of the
same size inside the 4:3 centre, the scene's own background, not a cull. Al's Toy Barn and the kitchen are not
re-measured; the guest tests listed above still run.

## Level index 14 (2026-11-17)
A `warp` survey of ten more levels at 16:9 (`scratch/fpv/survey_a.png`, `survey_b.png`) fills the margins on all but
level index 14 (id `0xF`): black wedges at the floor in both margins, the right one from about column 534
(`scratch/fpv/s14_big.png`). Which guest test drops them is not traced.

## Transcripts (2026-12-05)
The last transcript work is the 2026-11-17 level survey (level index 14 wedges, not traced); no user report on the margins and no fix since. Stays open.

## Resolved (2026-12-15)
The level index 14 wedges were the guest subdividers. Patching each candidate test live on that level (guest code
words through the debug server, one group at a time: the guest subdividers' `sltiu ...,0x200`, the part drawers'
`slti ...,0x201`, the world and effect passes, the sprite quads, the cull leaf) filled the right wedge with the
subdividers' group alone (right margin dark share 20.7% to 6.2%); the other groups changed nothing. Every static
submitter call refused there was a negative-header mesh (`hasAuxiliaryVertexRecords`, 5244 refusals over six
meshes), so `0x800100E4` ran on the guest and called the guest subdividers `0x80014D3C`, `0x80016690`,
`0x8001A4D4`, `0x8001B8AC`, whose centre test is `sltiu x,0x200` (negative x fails too).

`MeshSubmitters` now overrides those four entries with their native ports (`mesh_subdividers.*`, `SplitEngine`
against `drawnColumns`) on the guest's registers, so a guest submitter's split keeps margin pieces as the native
body's does. At 4:3 the override differential (`PSXPORT_OVERRIDE_DIFF`, every 8th call, level index 14) matched
the guest on 796, 42 and 173 sampled calls of the first three (the fourth was not called there). Level index 14 at
16:9 (`scratch/margins/lv14_ba.png`, `lv14_left.png`): both floor wedges are filled, right margin 20.7% to 6.3%,
left 6.0% to 4.0% (what remains is the scene's own dark walls). The `warp` survey of all 15 levels before and after
is `scratch/margins/before/`, `after/` (`before_a.png`, `before_b.png`, `after_a.png`, `after_b.png`). The other 14 levels' margin shares are unchanged
to within 0.4 points; none of them showed a wedge before. One edge is left untraced: on level index 13 the city
skyline behind the runway ends in a vertical edge inside the left margin that moves with the camera
(`scratch/margins/lv13_left.png`); accepting every sprite quad corner (`0x8001FB64`) does not move it.
