---
id: 91
title: Quick save and quick load in a level
status: in-progress
state_items: S003
created: 2026-12-24
---

# 0091 — Quick save and quick load in a level

Toy Story 2's part of psxport `docs/plans/0288-speed-up-and-save-states.md`: F5 and F9, and four rows on the menu's Saves page.
`Runtime::quickSaveReady` says yes in a level's loop (`FrameDriver::inLevel`) and no in the front end and on the level card, where a
state does not resume (issue 0076).

Seen in Andy's House: saved, walked on, loaded, walked on, undone from the menu; saved and loaded in the pause menu; refused with a
notice on the title menu.

## Open

A quick load from the title menu, the first thing after a start, is refused too, though a level's state loaded there by the debug channel
plays on and leaves to the title as it should. `quickSaveReady` cannot tell a load from a save, and the moment before such a load must not
be kept for Undo, since it is a front-end state.
