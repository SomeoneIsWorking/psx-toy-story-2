---
id: 71
title: Side margins turn black while the bars open
status: open
symptom: the picture beside the 4:3 area is black for about half a second when a cutscene letterbox opens or closes
tags: widescreen,render
state_items: S010
created: 2026-12-22
updated: 2026-12-22
---

# 0071 — Side margins turn black while the bars open

Player report of 2026-12-19 (level index 1). In the recorded presents the shown height goes from 240 to 192 lines, a
few lines a frame, and the margins are black for exactly those presents and return with the first one of a steady
height. The bars themselves are the title's.

The cause is in psxport: the canvas that holds the margins is keyed by the exact displayed rectangle, so every new
height starts an empty one after the frame was already drawn (psxport issue 0243).

## Fix (2026-12-22), not landed

Resolved once psxport 0243 is pushed. With it a margin canvas has the rows the title draws, and a present shows the
displayed ones. On the report's state, with the message closed so the bars open, the margins of the old build are black
on all twelve presents of the change and hold the picture on each of them now.
