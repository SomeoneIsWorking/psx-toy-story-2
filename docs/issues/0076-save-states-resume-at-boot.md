---
id: 76
title: A save state resumes in the boot sequence
status: resolved
symptom: a loaded state or bug report shows the legal screens instead of the moment it was saved
tags: state
state_items: S003
created: 2026-12-22
updated: 2026-12-25
---

# 0076 — A save state resumes in the boot sequence

Cause: the `ts2` section of a state held nothing of the native frame driver, which keeps the phase of the outer loop and the
guest call it has suspended between two fields. After a load the driver went on with its own phase over the restored game.
The MEMORY module's native screens were also missing after a load that brought the module back.

Fix: section version 3 holds the driver's whole state with the suspended call (`FrameCallState::save`) and the native
screens; `OverlayImages::adopt` installs a restored module's owners. States of version 1 and 2 load as before: one saved in a
level resumes in the level loop, and one saved elsewhere cannot, because it does not hold the screen.

Seen: states saved on the legal screens, the title, the level select, the level card, the token and boss screens, the bonus
movie screen and in levels, each loaded in a fresh run, show the same screen and go on from it with a press.
