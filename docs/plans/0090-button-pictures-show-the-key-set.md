---
id: 90
title: The game's button pictures show the key or button set
status: done
state_items: S020
created: 2026-12-24
---

# 0090 — The game's button pictures show the key or button set

Part of psxport `docs/plans/0282-keyboard-and-mouse-play.md`. `game/render/prompt_icons.*` finds the pictures by their texture place and CLUT
(the decomp's `docs/notes/prompts.md`) and names them to psxport's outline glyphs.

Seen at 1920x1080 on the title menu, the level select, the level card, the pause menu and a sign: with the keyboard, with an Xbox
controller, and after Confirm was set to G. The sign was opened by writing its text and state into memory, not by walking to one.

The level's pictures and the level select's are stretched to 512 columns; `OutlineFont::texelColumns` says so, and an Xbox button is round
on all five.
