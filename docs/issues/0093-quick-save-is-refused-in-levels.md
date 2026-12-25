---
id: 93
title: Quick save is refused in levels
status: resolved
symptom: "F5 says \"Can't quick save here\" in a level, v0.3.7"
state_items: S003
tags: state,save
created: 2026-12-25
updated: 2026-12-25
---

# 0093 — Quick save is refused in levels

GitHub issue 7, a player's comment on v0.3.7, 2026-12-25: quick save says "Can't quick save here" wherever it is tried.

## Cause, by the code

`FrameDriver::inLevel` asked `OverlayImages::levelLoaded`, which says no while the front end's MEMORY module is in the shared overlay
slot. A new game's movie replaces that module. Continue, Load game and an autosave leave it there, and the level that follows
runs with it. The check in plan 0091 went to its level by a warp, which never had it.

`PromptIcons` asked the same question for the title menu's button pictures.

## Fix

The driver's own phase says whether a level runs. A state now keeps that answer (`ts2` section version 2), as the guest's memory
does not hold it; a file of version 1 is still judged by its overlays.

Quick save asks more than that (`FrameDriver::playersLevel`): the attract demo, where it would write over the player's save, and the
fade after a level's ending are refused.

## Shown

A new game at real speed: refused on the level selection and in the movie, saved in level 1, and F9 took Buzz back after a walk.
After the level's end and its autosave, saved again in the next level with MEMORY.BIN still in the slot, where v0.3.7 refused.
