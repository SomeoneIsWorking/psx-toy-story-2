---
id: 89
title: OPTIONS opens one menu with the PC options and the game's settings
status: done
state_items: S021
created: 2026-12-24
---

# 0089 — One options menu

Toy Story 2's part of psxport `docs/plans/0281-the-games-options-hold-the-pc-options.md`.

## Decision

One menu, the port's, drawn as the toy the game's own OPTIONS and level select are shown in: a red plastic frame with two white dials round
a grey screen, with the menus' wide yellow capitals in blue. It opens over the screen it was asked for on, and closing it goes back there:

- the title menu's OPTIONS (`TitleMenu`); the attract demo waits while it is open;
- OPTIONS in the pause menu (`front_end/pause_menu.*`);
- Esc, the pad's guide button and the touch screen's gear, anywhere.

The pause menu is CONTINUE, OPTIONS, EXIT LEVEL, EXIT GAME. CAMERA MODE and VOLUME CONTROL are rows of the menu. EXIT GAME, the way back to the
title, was behind Select, which no key has.

The settings file holds the volumes and the camera mode, and the game follows it (`options/game_options.*`). Until the player has
set one, a loaded save's value is taken up.

## Left out

- CENTER SCREEN: there is no television to centre on.
- VIBRATION: the port drives no motor.
- CONFIGURE CONTROLLER: the Controls page changes every key and button by name (plan 0088).

## The pictures

`tools/art/menu_art.py` draws the frame and the arrows and cuts the font, Archivo at its widest and heaviest (SIL OFL 1.1,
`assets/menu/Archivo-OFL.txt`). Nothing is taken from the disc.
