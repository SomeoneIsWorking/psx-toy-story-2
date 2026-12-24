---
id: 86
title: Table legs, door frames and floor tiles in Andy's kitchen lose pieces
status: resolved
symptom: under the kitchen table its legs end in mid-air; walking in through the door, legs, table top, door frame and floor tiles have pieces missing
tags: render,widescreen
state_items: S009
created: 2026-12-24
updated: 2026-12-24
---

# 0086 — Table legs, door frames and floor tiles in Andy's kitchen lose pieces

Player report on GitHub (issue 3, comment of 2026-12-24), v0.3.6, with a picture at 4:3 under the table and one at 16:9 in the
doorway.

## Cause

Came with the fix of 0082 (v0.3.3). The lists drawn first leave the last 400 of the console's packet slots to the nearer list, and
a polygon close to the camera that has to be split then takes its pieces' slots from the port's own memory (`HostSplit`).
`SplitEngine::settleChildren` asked `SlotTables::reserved` about that memory too. Its address lies past the end of the console's
list, so the answer was always "reserved": nothing was drawn, neither the pieces nor the polygon.

At the reported spots 392 to 400 slots are free, so every near polygon that is not split yet goes missing. The lower half of a
table leg is one such polygon: it has its slot, is in view, and is in neither the ordering table nor the host packets.

## Fix

The reserve is asked for only while the console's slots are used. The port's own slots are always free to take.

Shown at 16:9 and 60 fps with Buzz put at 24 places from the doorway to under the table: v0.3.6 has pieces missing in eight of
them, the doorway view among them (legs torn at the top or ending in mid-air, half the table top, door frame cut off
with a thin pink line left of it, half a chair); in the fixed build every piece stands. The same at 4:3 under the table, where the free slots
fall to 395 as the view turns a little: v0.3.6 cuts the table legs short, the fixed build does not. A recorded route through Andy's House
gives the same six pictures as v0.3.6, one of them in play.

The zigzag in the checkered floor at the lower left of the player's second picture is not a missing piece: it is there at 4:3
with every option of the port off too. It is the console's flat texture mapping on the fan a near tile is split into (0068).
