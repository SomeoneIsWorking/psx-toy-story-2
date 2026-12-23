---
id: 82
title: Surfaces upstairs in Andy's House flicker in widescreen
status: resolved
symptom: thin lines and surface edges come and go upstairs in Andy's House at 16:9, not in the original
tags: render,widescreen
state_items: S009
created: 2026-12-23
updated: 2026-12-23
---

# 0082 — Surfaces upstairs in Andy's House flicker in widescreen

Player report on GitHub (issue 3) of 2026-12-23, v0.3.2, with a clip of the original beside it.

In the clip one wall tile behind the banister, seen through the door of Andy's room, is there for one logic frame and
gone for the next, for as long as the view is held.

**Cause.** The world pass draws its two wide lists first and then a nearer list (`0x80026D34`), all from one pool of
0x73A packet slots. When the nearer list starts with no free slot, the pass ends by taking the slot table of that list's
farthest object. The next frame's merge finds the object in both lists and gives it no table, so it is passed over; the
frame after that it counts as entering, is drawn and loses its table again. The 16:9 view and distant detail use up the
pool in views the console's 4:3 picture does not.

**Fix.** The lists drawn first leave the nearer one 400 free slots (`SlotTables::Reserve`): a polygon or a split that
would go into them is drawn from host memory, as it already was with an empty pool.

Camera held on the doorway from three places by the rug, 48 frames: v0.3.2 leaves an object out in 6 of them and falls to
0 free slots; now none is left out and at least 444 slots stay free. The door's pictures show the tile in every present.
`PSXPORT_DEBUG=ts2.detail` counts the nearer list's objects that are not drawn.
