---
id: 84
title: A beaten level starts again instead of opening the level select, and a death restarts the level
status: resolved
symptom: after beating or leaving a level the same level loads again; after losing a life the level starts over, coins gone
tags: progress, frame-loop
state_items: S003
created: 2026-12-24
updated: 2026-12-24
---

# 0084 — A beaten level starts again, and a death restarts the level

Player report on GitHub (issue 5) of 2026-12-24, no version given: a level chosen in the debug menu repeats when it is
beaten, until the next one is chosen there too.

## Cause

Not the debug menu. `CoreFrameBoundary::finishResident` and `stepLevelScreens` sent every finished or left level to the
level start. Retail's loop goes back to the level select: `bltz` at `0x8007B228` to `0x8007AD80`, whose next call is
`0x80041240`. In v0.3.4 a level entered from the title repeats in the same way, so no save could go past Andy's House.

The same transition served a lost life (exit reason 2). Retail calls the respawn `0x8007BCE4` and jumps to `0x8007AE24`,
the play loop's entry state, without the level start `0x8007BEC4`; the port ran the level start, which put Buzz at the
level's beginning and cleared the coins.

## Fix

`PostResidentTransition::nextLevel` opens the level select for a player. `respawn` keeps the loaded level and only enters
the play loop (`ResidentPreparation::keepLevelLoaded`).

## Shown (v0.3.4 against the fix, a level entered from the title)

- Andy's House completed with one token: v0.3.4 loads Andy's House; the fix opens the level select, and Andy's
  Neighborhood is chosen there and loads.
- A level reached by `warp 1`, completed: v0.3.4 loads it again; the fix opens the level select, on the levels the save
  has opened.
- A life lost away from the start with 7 coins: v0.3.4 starts at the beginning with 0; the fix returns to the spot with
  7. The death was made by writing the exit reason, the level's end by `levelclear`.
