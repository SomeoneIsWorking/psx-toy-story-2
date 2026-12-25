---
id: 0095
title: Music plays on when Music is set to 0 in the game's options
status: resolved
symptom: pause menu, Options, Music at 0; the level's music is as loud as before, and no other setting changes it either
state_items: []
tags: [audio, cd]
created: 2026-12-25
updated: 2026-12-25
---

# 0095 — Music plays on at volume 0

GitHub issue 9, reported from v0.3.8.

Cause: the game sets its music with the CD drive's own volume, not the SPU's, and psxport ignored the drive's volume
registers (psxport issue 0298). Every CD stream played at full, whatever the setting. A level's music at 8 was also about
2.7 times too loud, and the music's fades did nothing.

Fix: psxport 0298. Measured in a level with the same picture: at 8 the sound was about 3300 rms before and is 1100 now; at 0
only the effects are left, where it was 3300 before.
