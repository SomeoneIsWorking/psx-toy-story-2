---
id: 100
title: A quick save loaded during an opening movie goes wrong
status: open
symptom: the movie plays on after the load, or the program ends in a guest divide by zero (0x8004CFC4)
tags: state
created: 2026-12-26
updated: 2026-12-26
---

# 0100 — A quick save loaded during an opening movie goes wrong

Seen twice in debug runs that loaded a level's state a few seconds after the start: once the movie played on, once the run
ended at 0x8004CFC4, which divides by the time step 0x800A1174. Most such loads worked. Not looked into: likely the movie's
host call (0x8007BC74), which outlives the load.
