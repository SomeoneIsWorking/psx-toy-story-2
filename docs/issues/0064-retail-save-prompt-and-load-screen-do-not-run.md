---
id: 0064
title: With the autosave off the retail SAVE GAME? prompt aborts and the card screen's load hangs or faults
status: resolved
symptom: `callGuest(SavePrompt)` must return in one field but the prompt waits for Cross; the title's MEMORY CARD load of an existing save stalls scanning, then faults on BIOS B0:0x51
state_items: [S016]
tags: [save]
created: 2026-12-09
updated: 2026-12-09
---

# With the autosave off the retail SAVE GAME? prompt aborts and the card screen's load hangs or faults

`offerSave` calls the original `0x80041818` through one-field `callGuest`; the prompt is a blocking UI. The title's card screen (`0x800415E4`) with a save on the card: after psxport's directory scan returned 19-character names (fixed in psxport `memcard.cpp`: `dirScanNext`, `mc_strip_dev`) the screen now reaches the list and faults `unimplemented BIOS B0:0x51` (`scratch/autosave/rl1.log`). The retail save through the card screen's SAVE works (`scratch/autosave/r1.mcr`).

## Resolution

The load screen faulted on `B0:0x51` Krom2RawAdd, which draws each entry's Shift-JIS title (it did not run before the card-name fix only because the scan never reached the list: exposed, not caused). psxport now answers it (`runtime/psx/hle/bios_kanji_font.*`, a built-in 5x7 face for full-width Latin, digits and the colon). The retail SAVE GAME? prompt runs as a field-spanning call; its save equals the autosave byte for byte outside the header padding (`card_compare_l3.txt`, two runs).
