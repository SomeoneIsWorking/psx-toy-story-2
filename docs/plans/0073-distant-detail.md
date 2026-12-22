---
id: 73
title: Distant detail
status: in-progress
created: 2026-12-22
---

# 0073 — Distant detail

Asked for by the user (2026-12-19): a mod that keeps distant surfaces at full quality. A setting, on by default:

- the lit, textured tiles of a surface stay drawn as far as the console draws anything, instead of giving way to the
  dark coarse copy at the near distance (issue 0069);
- a texture keeps its full size at any distance. The static drawer halves and quarters a quad's texture coordinates
  past bucket offsets 3072 and 4224, which picks the smaller copies of the texture.

Off is the console's look.

The tiles draw from a pool of 1850 packet slots shared by both buffers (`0x800BEDC0`), and lists of at most 618 near
and 496 far objects, with 256 entering or leaving at a time. An empty pool drops polygons, so the reach is not a
constant: it shrinks while few slots are free and grows back while many are.

Built 2026-12-22 (`game/render/distant_detail.*`, "Distant detail" in the settings menu). On report 110130's state the
wall stars, the bedspread and the book spine keep their detail. A walk in nine other levels (1, 3, 4, 6, 7, 9, 10, 12, 13)
lost no polygon against the old build.

Cost, on against off, with the same input (`PSXPORT_DEBUG=perf`, 2026-12-23): report 110130, where the reach is full,
192.9 against 172.0 million instructions a logic frame over all threads (p50). Whole level walks 0 to 13 % more, level 1
the most. `PSXPORT_DEBUG=ts2.detail` prints the reach and the free slots each frame.

Still to do: the reach is 0 in crowded rooms, where the pool has no slots to spare (issue 0069).
