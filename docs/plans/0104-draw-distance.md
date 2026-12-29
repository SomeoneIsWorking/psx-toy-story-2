---
id: 0104
title: Draw distance
status: in-progress
created: 2026-12-29
updated: 2026-12-29
---

# 0104: Draw distance

The user, 2026-12-29, asked for a longer draw distance in Toy Story 2, and in an in-game bug report of that day for enemies and objects that show from
further away and fade in and out.

## What is asked

- The world is drawn as far as a level reaches, with no edge and no part appearing on the way.
- Toys, enemies, coins and platforms show from further away. Only the drawing changes: an enemy wakes up and moves where it always did.
- One choice in the options, in the words C-12 uses: Vanilla, Far and Farthest.

## Built

- "Distant detail" (plan 0073) is now "Draw distance", Vanilla or Far, Far by default. Far draws the world's surfaces, the actors (`DistantActors`,
  over 0x80025E44) and the pickups (0x80044C18) to average depth 3000, where the console ends the coarse copies.
- The console wakes an actor in 0x8006CE84 and lists only awake ones for drawing, each with its own depth limit (+0x42). The override adds the
  sleeping ones in view for that one call, and takes them out again, so none wakes earlier.
- Over the last tenth of the distance surfaces, actors and pickups thin out in a dither pattern (psxport `DepthTest::fadeOut`). Seen 2026-12-29 on an
  enemy put at those distances: whole at view depth 8000, thinner from 10800, gone at 12000.

## Left

- Farthest: past average depth 3000. How large the ordering table's bucket table is has to be read first.
- Level 13 fades its colours with distance: the fade does not move out yet.
- Cost on the Ally at each choice.
