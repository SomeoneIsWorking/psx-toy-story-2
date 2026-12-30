---
id: "0111"
title: A level keeps its collected coins and lost things for the next visit
status: planned
created: 2026-12-30
---

# 0111 — A level keeps its collected coins and lost things for the next visit

The user on 2026-12-30: leaving a level throws away what was collected there, so it has to be gathered again. An option should keep it for each
level, so that coming back goes on where the last visit stopped. Only for things that bring nothing when collected again; what pays on every visit, such
as lives, keeps coming back. The original behaviour stays available. No hurry: after the work already begun.

## What a level forgets (decomp `docs/notes/pickups.md`)

| thing | on leaving | collecting it again | this option |
|---|---|---|---|
| Coins lying in the level | forgotten | only counts toward Hamm's 50, one token | **kept**, with the count |
| Five lost things of a character | forgotten | only counts toward that character's token | **kept**, with the count |
| Tokens, Mr. Potato Head's parts and powers | the game saves them | | as they are |
| Lives, batteries, weapon charges, timed powers | come back | help on every visit | come back |
| Coins dropped by enemies | their share of the count is forgotten | as coins | the count is kept, enemies drop again |

## Design

- One owner, `KeptPickups`: per level a set of taken entries of the pickup table, the coin count and the lost things' count (or "not begun").
- After the level's start routine has set its counters, it puts the counts back and marks the taken entries the way the game does (`y = 0x80000000`, the object's size 0).
- An entry is noted when `0x8007678C` takes it. A taken one is out of the table, so it cannot be taken twice, and its share is in the count, so
  no token is blocked.
- Once Hamm's token or the character's token is won, the kept things stay gone and block nothing. To decide while building: whether coins should come back
  once Hamm's token is won, because the two pause codes ask for exactly 5 or 7 coins.
- The count of lost things belongs to the level's own code. A restored count must not skip the talk with the character or show the counter before the level
  begins it, so it is put back when the level stores its first value and not before.
- The time trial and any challenge that resets things itself keep their own rules.
- Saving: a file of the port beside each save, matched to it, as the state inside the game's own 0x50 bytes has no room. Autosaves and their backups carry it; an
  older save without the file starts with nothing kept, and a save made with it still loads in the original game. It is also written when a level is left without
  a token, which the game itself does not save.
- Quick saves hold it like the rest of the state. Demos, and a new game, start empty.
- An option under Gameplay, "Keep collected items", Off by default in Vanilla and On in the Modern preset once this title has presets.

## Still to find out

- Which levels have the five lost things, in the level files after `LEVEL10`, and what each level's code stores at its start.
- Whether the levels' second areas load a pickup table of their own (`LEVEL.BIN` and `LEVEL1.BIN`), which then needs a set per area.

Done when: a level is left with some coins and lost things, the game is closed and opened again, and the level goes on with them; both tokens
can be won across two visits; and with the option off nothing differs from today.

## Other titles

By how the games are known to play, not read from their code: Spyro 1 to 3 remember gems, Tomba! 1 and 2 are one world with a save, Spider-Man keeps its comics.
In Crash 1 to 3 a level's crates count only within one run and fruit pays in lives, so nothing to keep. Crash Bash, CTR, Tekken 3, Mega Man X4 and
Vagrant Story have nothing of the kind. C-12 is open: look at what a level forgets there.
