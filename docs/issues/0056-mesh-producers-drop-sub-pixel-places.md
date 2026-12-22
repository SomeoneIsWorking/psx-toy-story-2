---
id: 56
title: Mesh producers drop the GTE's sub-pixel places
status: resolved
symptom: the world's surfaces wobble as the camera moves: every vertex the native mesh bodies draw snaps to a whole native pixel at high resolution
tags: render,fps60
state_items: S011
created: 2026-10-22
updated: 2026-12-22
---

## Observed
Code review, 2026-10-22 (psxport issue 0169): `quad_split.cpp`, `tri_split.cpp`, `static_mesh_drawer.cpp`,
`rigid_mesh_drawer.cpp` and `part_face_drawers.cpp` take `Gte::projected(i).word()` and carry the word through
locals and `MeshCpu::sw`, so the place the projection gave the vertex never reaches the packet. Above 1x their
in-betweens draw on whole native pixels.

`hierarchy_drawer.cpp:link` copied its four `kScreen` words into the packet with `mem_r32`/`mem_w32`, which dropped
the places `rotAverage4` stored. It now copies them with `loadVertex`/`storeVertex`.

## Cause
The drawers transcribe the guest's register flow word by word (`MeshCpu` locals and `sw`); a place travels only
through `EmitMemory::storeVertex`/`loadVertex`.

## Fix (not done)
Each drawer keeps its projected vertices as `gte::ProjectedVertex` from `Gte::projected` to the packet store, computes
split midpoints with a place (psxport `presentation.md`, Sub-pixel place) and stores them with `storeVertex`.

## Resolution (2026-11-11)

Moot: in-betweens are the guest's own draw section replayed with blended inputs (`DrawReplay`, `docs/plans/replay-interpolation.md`), so a drawer needs neither a native body nor per-face identity to move at t. The state producers, their recorders and keys are deleted.

## Reopened (2026-12-22, player report of 2026-12-19)

The moot verdict looked only at in-betweens. The bodies themselves still draw every real present, and at 8x their
vertices land only on every eighth pixel, so walls and floors shimmer whenever the camera moves; smooth geometry and
steady vertices, which need a place, cannot act on them either. In the report's own draw list 823 of the 1115
polygons (every one from the native static and rigid bodies) carry no sub-pixel part and no depth, while those from
drawers the guest runs itself do. Affine texturing is a second, separate cause of the same complaint (issue 0068).

## Resolution (2026-12-22)

The static and rigid bodies and the subdividers keep each vertex's place from the projection to the packet
(`MeshCpu::holdScreen`/`screen`, `linkPacket` over `gte::ProjectedVertex`), and a subdivider the guest calls takes the
places its registers carried. Shown on the report's state at 3840x2160, twelve presents in a row, old build against new:
the furniture stood still or jumped 8 sink pixels (one native pixel) between presents, and now moves 2 to 6 on every
one; a crack that opened in the side of the bedside table is gone. No in-between was refused. What still bends is the
texture inside a polygon (issue 0068).
