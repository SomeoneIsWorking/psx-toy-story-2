---
id: 78
title: Pieces of the floor close to the camera are missing
status: resolved
symptom: flat green and grey patches in the floor and the rug in front of the player, in Andy's House, more often in widescreen
tags: render
state_items: S009
created: 2026-12-23
updated: 2026-12-23
---

# 0078 — Pieces of the floor close to the camera are missing

Player report on GitHub (issue 2) of 2026-12-23, v0.3.1: green and grey squares in the first room, near where the level
starts. The patches are the cleared screen showing through.

Seen in the v0.3.1 build at 16:9 with `warp 0`, then Up 25 frames, Right 8, Up 10, Up 10: holes in the floor before the
rug, then in the rug.

## Cause

A tile close to the camera is split into quarters, or into a fan along the edges its neighbours split, up to three levels
deep. Each piece takes a packet slot of the console's one pool of 1850 (issue 0069).

- `SplitEngine::settleChildren` finds fewer than four free slots and draws nothing: neither the pieces nor the tile. The
  console does the same; a wide view holds more polygons, so the pool is empty sooner.
- A near tile without a slot of its own was drawn whole as a host packet (0069), though it reaches past what the GTE and
  the GPU can hold.

## Fix (2026-12-23)

`HostSplit` lends the splitters 85 slots in the title window when the pool has fewer than four, and splits a near tile without a
slot the same way. The same code cuts the tile, so the pieces meet their neighbours' edges; each goes to `SlotlessPackets`
as a host packet instead of being linked. The console's pool and packets are left as they were.

Shown with the input above, v0.3.1 against the fixed build: the holes at the third and fourth stop are gone at 16:9, and 4:3
is whole at every stop. Everything else in the pictures stands in the same place.
