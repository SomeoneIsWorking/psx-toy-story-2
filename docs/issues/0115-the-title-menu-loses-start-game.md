---
id: 115
title: The title menu has no START GAME after a level was played
status: resolved
symptom: back on the title screen from a level the first row is CONTINUE GAME and there is no way to begin a new game
tags: menu,saves
state_items: S021
created: 2026-12-31
updated: 2026-12-31
---

# 0115 — The title menu has no START GAME after a level was played

Reported 2026-12-31.

## Cause

The original has one row for both: `0x800D7D78` draws CONTINUE GAME in START GAME's place while `0x800A1420` is set, which is so once a game is in memory. The port
added its own CONTINUE GAME only where that word is clear, so a fresh start had both rows and a return to the title one.

## Fix

`TitleMenu` has the same rows every time: CONTINUE GAME, START GAME, OPTIONS, SAVED GAMES, MOVIE VIEWER, QUIT GAME (0116).

- CONTINUE GAME goes on with the game in memory, or loads the newest save when there is none. Only with neither is the row left out.
- START GAME is always a new game: `Autosave::newGame` prepares and commits the state as the title does at a fresh start. It writes no save.

Seen 2026-12-31: from a level by EXIT LEVEL and BACK the menu has all six rows; CONTINUE GAME goes to the level select with the five tokens, START GAME to one
with none and only the first level.
