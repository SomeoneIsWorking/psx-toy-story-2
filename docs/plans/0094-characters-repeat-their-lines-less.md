---
id: 94
title: Characters repeat their lines less
status: done
created: 2026-12-25
---

# 0094 — Characters repeat their lines less

GitHub issue 8, 2026-12-25; the user likes the ideas. Characters who want something (Hamm with his coins, Bo Peep) call to Buzz again every
few seconds while he is near, and are heard from far off.

## Design

An option "Characters call you" in the game's options menu: As the original, Less often (about every 20 seconds, and only from close
by), Once (not again after he has spoken to them), Never. Talking to them, the story's speech and the enemies stay as they are.

## Built (2026-12-29)

`CharacterCalls` (`game/audio/character_calls.*`, `PSXPORT_TS2_CHARACTER_CALLS`, "Characters call you" under Gameplay, As the original by
default). Every level calls the same four resident routines: Hamm, Potato Head, the gadget's owner and the level's own character
(the decomp's `docs/notes/characters.md`). The option holds the wait word each one counts down, so nothing else they do changes. A character counts as
spoken to from its message until the level starts again.

Voice starts counted at Potato Head in Andy's House, 60 seconds each:

| choice | near | farther off |
|---|---|---|
| As the original | 5 | 6 |
| Less often | 3 | 0 |
| Once | 7, and 0 after talking to him | |
| Never | 0 | |

Hamm was heard to call with the original's choice only; Bo Peep was not reached. Both go through the same code.
