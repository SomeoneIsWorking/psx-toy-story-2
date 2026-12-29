---
id: 73
title: Distant detail
status: done
created: 2026-12-22
---

# 0073 — Distant detail

The setting is called "Draw distance" since 2026-12-29 (plan 0104).

Asked for by the user (2026-12-19): a mod that keeps distant surfaces at full quality. A setting, on by default:

- the lit, textured tiles of a surface stay drawn as far as the console draws anything, instead of giving way to the
  dark coarse copy at the near distance (issue 0069);
- a texture keeps its full size at any distance. The static drawer halves and quarters a quad's texture coordinates
  past bucket offsets 3072 and 4224, which picks the smaller copies of the texture.

Off is the console's look.

What the console's pools of packet slots and slot tables cannot hold is drawn from host memory (issue 0069), so the reach
is the same in every room. The lists still hold at most 250 objects each; past that the farthest are left out.

Built 2026-12-22 (`game/render/distant_detail.*`, "Distant detail" in the settings menu). On report 110130's state the
wall stars, the bedspread and the book spine keep their detail. A walk in nine other levels (1, 3, 4, 6, 7, 9, 10, 12, 13)
lost no polygon against the old build.

Cost (`PSXPORT_DEBUG=perf`, 2026-12-23): report 110130, 197.1 million instructions a logic frame over all threads (p50)
against 172.0 with it off. `PSXPORT_DEBUG=ts2.detail` prints each frame's polygons without a slot and each list's objects
without a table.
