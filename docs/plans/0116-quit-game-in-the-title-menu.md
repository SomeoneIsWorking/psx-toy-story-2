---
id: "0116"
title: QUIT GAME is the last row of the title menu
status: done
created: 2026-12-31
---

# 0116 — QUIT GAME is the last row of the title menu

Asked for 2026-12-31: a PC game is closed from its main menu. psxport records the same for every title.

A row of the game's own menu, in its letters, reached like the others with pad, keys and touch. It closes the program the way the port menu's Quit
does (`HostInput::requestQuit`). Autosaves are written before the game's turn ends, so none is cut short.

The overlay has no such text; it is drawn from the guest stack. The six rows share the height the original's four had down to the hint, 15 lines each.

EXIT GAME in the pause menu still goes back to the title.

Seen 2026-12-31 at 16:9: five rows on a first start, six with a game to go on from, clear of the logo and of the hint; the row closes the program.
