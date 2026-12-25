---
id: 94
title: Characters repeat their lines less
status: planned
created: 2026-12-25
---

# 0094 — Characters repeat their lines less

GitHub issue 8, 2026-12-25; the user likes the ideas. Characters who want something (Hamm with his coins, Bo Peep) call to Buzz again every
few seconds while he is near, and are heard from far off.

## Design

An option "Characters call you" in the game's options menu: As the original, Less often (about every 20 seconds, and only from close
by), Once (not again after he has spoken to them), Never. Talking to them, the story's speech and the enemies stay as they are.

First to read: the routine that starts such a line, its timer and its distance test, and where the game keeps that a character has been
spoken to. Each character may have its own code in its level's module.

## Done when

Hamm and Bo Peep were heard (the voice starts counted in a run, not by ear) with each choice, standing near and walking away, and after talking
to them.
