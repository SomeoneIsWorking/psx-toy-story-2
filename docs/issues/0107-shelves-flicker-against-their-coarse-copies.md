---
id: 107
title: Shelves and stool legs flicker
status: resolved
symptom: the bookcase's lower shelf and the stool's upper legs in Andy's House flicker while the camera moves
tags: render
state_items: S009
created: 2026-12-29
updated: 2026-12-29
---

# 0107 — Shelves and stool legs flicker

The user, 2026-12-29, two in-game bug reports (v0.3.10).

## Cause

Both places are drawn twice: as lit tiles (0x800100E4) and as the coarse dark copy meant for far away (0x80017FF8), in the same plane. Within 8 view units
the depth test leaves the order to the console's sort, and the sort swaps the two as the camera moves.

## Fix

The coarse copy's depth lies 20 view units further back (`mesh_submitters.cpp`), so the lit tiles win wherever both are drawn.
