---
id: 91
title: Quick save and quick load in a level
status: done
state_items: S003
created: 2026-12-24
---

# 0091 — Quick save and quick load in a level

Toy Story 2's part of psxport `docs/plans/0288-speed-up-and-save-states.md`: F5 and F9, and four rows on the menu's Saves page.
`Runtime::quickSaveReady` says yes in a level's loop (`FrameDriver::inLevel`) and no in the front end and on the level card, where a
state does not resume (issue 0076).

Seen in Andy's House: saved, walked on, loaded, walked on, undone from the menu; saved and loaded in the pause menu; a save is refused with a
notice on the title menu.

A quick load from the title menu works too (`Runtime::quickLoadReady`), the first thing after a start. There is nothing to undo then, since the
title does not resume from a state.
