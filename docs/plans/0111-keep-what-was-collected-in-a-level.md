---
id: "0111"
title: A level keeps its collected coins and lost things for the next visit
status: done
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

`save::KeptPickups` (`game/save/kept_pickups.*`), "Keep collected items" under Gameplay (`PSXPORT_TS2_KEEP_COLLECTED`), off by default; On in the Modern
preset once this title has presets.

- It follows the visit whatever the option says, so it can be turned on in the middle of a level: the coin entries the pickup test `0x8007678C`
  marks taken, the coin count, and the lost things, which are actors: the level counts one in `0x800A11F8` and removes it with `0x80069488`.
- After the level start `0x8007BEC4` the kept coins are marked taken and hidden the game's own way, the kept things' actors cleared, and both
  counts put back. What is taken is gone, so nothing counts twice, and the counts are what the tokens ask for.
- After a token its things stay gone: coins past 50 and a full five bring nothing more. A character found all five for says thanks once each visit.
- The timed challenges (kind 9, levels 4, 5, 11, 13), enemies, lives, batteries and powers come back as before. Demos keep nothing.
- `<memory card>.kept` beside the card holds it for the last 64 saves, found by the hash of the save's 0x50-byte state, and is written at each
  pickup, as the game saves nothing when a level is left without a token. A backup finds its own. A save without an entry starts with nothing kept,
  and saves stay the original's. A new game keeps nothing before its first save. Quick saves carry it.

The pause codes ask for exactly 5 or 7 coins, which a level with more kept cannot have again; another level, or the option off, can.

## Shown

Andy's House, 2026-12-30: ten coins and a sheep taken, the level completed and entered again: the ten and the sheep gone, counts 10 and 1, all
other pickups back. A coin and a sheep more, then the game closed in the middle of the level; CONTINUE goes on with 11 and 2. With the option off the
level is whole again and counts from 0; turned on in that visit it did not replace the 13 coins kept before. Buzz was moved to the things through the
control channel. Neither token was won across two visits: the characters' own code reads the two counts.

## Other titles

By how the games are known to play, not read from their code: Spyro 1 to 3 remember gems, Tomba! 1 and 2 are one world with a save, Spider-Man keeps its comics.
In Crash 1 to 3 a level's crates count only within one run and fruit pays in lives, so nothing to keep. Crash Bash, CTR, Tekken 3, Mega Man X4 and
Vagrant Story have nothing of the kind. C-12 is open: look at what a level forgets there.
