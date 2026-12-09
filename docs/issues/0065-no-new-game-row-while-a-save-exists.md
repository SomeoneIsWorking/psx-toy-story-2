---
id: 0065
title: With the autosave on the title menu has no way to a new game while a save exists
status: open
symptom: The first row reads CONTINUE GAME whenever a copy exists, and the front end re-applies it after every return to the title
state_items: [S016]
tags: [save]
created: 2026-12-09
updated: 2026-12-09
---

# With the autosave on the title menu has no way to a new game while a save exists

`Autosave::continueNewest` sets `0x800A1420` at each front-end set-up, which is the retail load's own result, so the retail menu offers START GAME only while nothing is loaded. A new game then needs the copies deleted. Design open: a row or a pad hold for a new game.
