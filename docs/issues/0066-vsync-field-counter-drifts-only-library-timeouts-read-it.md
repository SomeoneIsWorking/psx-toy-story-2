---
id: 0066
title: The libetc field counter 0x8009FD54 drifts a few fields per movie; only library timeouts read it
status: resolved
symptom: Across a movie the counter VSync(-1) returns ends up to six fields off the port's field count
tags: [frame-loop, vsync]
created: 2026-12-09
updated: 2026-12-09
---

`CoreFrameBoundary::tickDisplayField` stores `Timing::vblank` into the counter once per field, and during a movie
`present` advances the fields through `Timing::advanceDisplayFields`, which raises VBlank, so the guest's VBlank handler
0x80088FA4 also adds one per field; the two writers leave it a few fields above or below the port's count, and a store
can move it back.

## Readers (static refs on SLUS_008.93, raw scan of MEMORY.BIN, FMV.BIN and every LEVEL*.BIN)

The counter is touched only by `VSync` 0x80088628 and its wait helper 0x80088770 (reads), libetc init 0x80088F4C
(zero) and the VBlank handler 0x80088FA4 (+1). No overlay touches it; MEMORY.BIN and FMV.BIN call only `VSync(0)`.
Every `VSync(-1)` caller in SLUS_008.93 is a library timeout:

| caller | use | in the port |
|---|---|---|
| libgpu 0x80088380 / 0x800883B4 | DMA deadline, now + 240 fields | native (`StockLibgpu`) |
| libcd `CdSync` 0x80091898, `CdControl` 0x80091DE4 | command deadline, now + 960 fields | native (`StockLibcd`) |
| libcd `CdReady` 0x80091B18, `CdDataSync` 0x80092698 | same 960-field deadline | guest code |
| `CdRead` 0x80093AF0, `CdReadSync` 0x80093BF4 | 1200-field read and 60-field sector timeouts | native (`StockLibcd`) |
| CdRead sector callback 0x80093474, retry 0x80093840 | same timeouts; `(VSync(-1) & 0x3F) == 0` gates the "Shell open" print | reached only through the native CdRead |

## Verdict

No timer, animation, random seed or cadence reads the counter. The only guest-run readers compare it against
deadlines 960 fields away, so an error of six fields, or a store that moves it back, at most delays a timeout that
the instant drive never reaches. Nothing changed. Should a reader ever need the exact count, the fix is one writer:
drop the per-field store and let the VBlank handler's increment stand, or stop raising VBlank on the movie path.

Evidence: psx-tomba `scratch/vsynccount/scan_counter.py` and `toystory2_scan.txt`.
