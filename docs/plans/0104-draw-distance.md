---
id: 0104
title: Draw distance
status: planned
created: 2026-12-29
---

# 0104: Draw distance

The user, 2026-12-29, asked for a longer draw distance in Toy Story 2. Recorded; not started.

## What the port has

"Distant detail" (plan 0073, on by default) draws the world's lit, textured surfaces as far as the game drew their coarse dark copies.
Nothing is drawn beyond that yet, and objects keep the console's distances.

## What is asked

- The world is drawn as far as a level reaches, with no edge and no part appearing on the way.
- Toys, enemies, coins and platforms show from further away. Only the drawing changes: an enemy wakes up and moves where it always did.
- One choice in the options, in the words C-12 uses: Vanilla, Far and Farthest. "Distant detail" becomes a part of it, not a
  second row beside it.

## To read first

- Where the far end of the view depth comes from (the depths at gp+0x810 and gp+0x674 are quarters of it), and what the ordering table
  allows past it.
- The distance at which each object is drawn, and whether the same test also decides that it thinks. If it does, the two have to be split.
- Level 13 fades its colours with distance: the fade moves out with the distance, as C-12's `FogTable` does.
- The room in the packet lists: what lies past the console's distance takes no slot of the console (`SlotlessPackets`).
- Cost on the Ally, at each of the three choices.
