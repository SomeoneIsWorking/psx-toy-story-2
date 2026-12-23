---
id: 81
title: Music of other levels plays in Andy's House after a while
status: resolved
symptom: after some minutes in Andy's House the music of level 8, or of a race, plays
tags: audio
state_items: S003
created: 2026-12-23
updated: 2026-12-23
---

# 0081 — Music of other levels plays in Andy's House after a while

Player report on GitHub (issue 3) of 2026-12-23, v0.3.2.

## Cause

A music file holds eight tracks as interleaved XA channels, three files one after the other. Each track ends with eight
marker sectors (`0x160`, the channel in the word at `+0xE`), and the game's CD callback `0x80082A80` reads the announced
sector's header with CdGetSector and starts the track again when it sees its own. CdGetSector was replaced by the
framework's, which reads on from the last Setloc and not from the sector the drive holds, so the marker was never seen.
No track looped: Andy's House's ended after 3 min 9 s and the drive read on into the same channel of the next file,
another level's music.

## Fix

CdGetSector stays the guest's own code. Shown with the track's start moved to just before its marker: the old build reads
past it for good, the fixed one starts the track again each time.
