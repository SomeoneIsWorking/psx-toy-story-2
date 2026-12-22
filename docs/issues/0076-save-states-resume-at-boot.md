---
id: 76
title: A save state resumes in the boot sequence
status: open
symptom: a loaded state or bug report shows the legal screens instead of the moment it was saved
tags: state
state_items: S003
created: 2026-12-22
updated: 2026-12-22
---

# 0076 — A save state resumes in the boot sequence

The `ts2` section of a state holds nothing, and the native frame driver keeps its own phase (`OuterLoopPhase`) and the
guest call it has suspended between fields (`FieldCall`). After a load the driver still ran its boot phases over the
restored game, so no bug report could be replayed.

A state saved in a level now resumes: the overlay slots take the restored images, and a loaded level without the
front end's MEMORY module puts the driver in the level loop (`FrameDriver::resumeLevel`).

Still open: a state saved in the front end (legal screens, title, level select, the memory card screen). The guest call
suspended there is not in the file. `psx::cpu::ResumableGuestCall::save` can carry it, with the phase and the screens'
own native state, for states saved from then on; the reports of 2026-12-19 do not have it.
