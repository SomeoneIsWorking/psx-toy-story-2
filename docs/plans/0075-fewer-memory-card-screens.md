---
id: 75
title: Fewer memory card screens
status: in-progress
state_items: S016
created: 2026-12-22
---

# 0075 — Fewer memory card screens

Asked for by the user on 2026-12-22 for every port. The request and the rules are psxport
`docs/plans/0245-fewer-memory-card-screens.md`. Work starts after the player reports of 2026-12-19 (issues 0056,
0068 to 0072, plans 0073 and 0074) have landed.

## What the title can show

Listed from the text of the MEMORY overlay (`BITS/MEMORY.BIN`); the resident executable has no card text. The words are
read from the file. The screen's steps are in the decomp's `docs/notes/saving.md`.

| text | rule in 0245 | planned |
|---|---|---|
| title menu row `memory card` | words | names saved games |
| `SAVE GAME?` / `YES`, between levels | save | already replaced by the autosave (S016); shows only with the autosave off |
| `checking new Memory Card` | check | not shown |
| `please insert Memory Card`, `in Memory Card slot 1`, `no Memory Card detected` | check | not reached while the port always has a card; confirm |
| `Memory Card slot 1` | choice with one answer | removed |
| `Memory Card is unformatted`, `format Memory Card?`, `format`, `now formatting`, `formatting complete` | choice with one answer | formatted for the player, unseen |
| `load`, `save` | save, load | kept: this is the way to save and load by hand |
| `1 block used`, `00 blocks used`, `requires 1 block` | words | removed |
| `not a 'toy story 2' save game` | words | decide once seen: other titles' files should not be listed |
| `confirm load`, `confirm save` | choice with one answer | goes straight on |
| `confirm overwrite`, `to overwrite` | overwrite | kept: a manual save is never replaced unasked |
| `now loading`, `game loaded`, `game saved` | result | kept |
| `Memory Card is full` | real failure | kept, in words about the save: no room left |
| `failed to load`, `failed to save`, `failed to format` | real failure | kept; the last in words about the save |

The bar is a PC game, not a console game (user, 2026-12-22). That adds: the save and load screen is a list of saves the
player picks from, and console wording elsewhere in the executable goes too (`insert controller`, the pad-glyph `cancel`
line). Their texts are in `SLUS_008.93`; who draws them is unread.

The card file and its format do not change.

## Built and shown (2026-12-23)

`CardScreen` (`game/front_end/card_screen.*`) through the screen's own text drawer `0x800E1984` and its step word. One
hidden run from a cold boot with an empty card walked all of it: save, load, overwrite declined, overwrite confirmed,
load again.

- The title menu's row reads SAVED GAMES.
- Loading opens on the newest save, saving on a new one, and both go straight on when chosen. One "new save" stands for
  all free places.
- A save shows when it was made, in place of its blocks. The lettering has no colon, so the time has a dot.
- Only writing over a save asks first. Since the card waits were removed that question had been skipped, so one press
  overwrote a save; it waits for an answer again.
- "Memory Card slot 1", the block lines and "checking new Memory Card" are gone; a full card says "no room for a new
  save".
- The port formats a blank card itself and always reports one, so the format and insert texts are not reached. A full
  card and another game's save on the card were not shown.

## Left

- The autosave and its backups are not in the list (`CardAutosave::keptSaves()`); CONTINUE GAME loads the newest.
- The picture on the screen is Rex holding a memory card, and a save's name is its file title, `TOY STORY 2:TOK00:00`.
- `insert controller` (`0x80074F80`) names the console; whether it can appear in the port is unread.
