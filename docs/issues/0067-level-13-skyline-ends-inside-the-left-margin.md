---
id: 67
title: Level 13's skyline ends inside the left margin
status: open
symptom: at 16:9 on level index 13 the city skyline stops at a vertical edge inside the left margin and moves with the camera
tags: widescreen,render
state_items: S010
created: 2026-12-15
updated: 2026-12-15
---

# 0067 — Level 13's skyline ends inside the left margin

Found 2026-12-15 while closing 0042 (`scratch/margins/lv13_left.png`): with the floor wedges filled, level index 13's
city skyline still ends at a vertical edge in the left margin. Accepting every sprite-quad corner (`0x8001FB64`) does
not move it, so the drawer that stops at the retail columns is not traced. Next: find which draw writes the skyline
(the record's draw sites at that edge) and whether its own test or its data ends there.
