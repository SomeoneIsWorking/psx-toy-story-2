---
id: 85
title: Scenery of the level select flickers in widescreen
status: resolved
symptom: in the level select at 16:9 trees, the bench and planets jump left and back in every other picture
tags: render,widescreen
state_items: S009,S010
created: 2026-12-24
updated: 2026-12-24
---

# 0085 — Scenery of the level select flickers in widescreen

Player report on GitHub (issue 6) of 2026-12-24, v0.3.6, with a video: "only happens mostly in widescreen", with 60 fps on or
off.

## Cause

No pool runs out there: every object is drawn, no polygon is without a slot and 1213 slots stay free.

`HudSides` (v0.3.3) moves the packets of the HUD's side elements out by the picture's side margin, 86 units at 16:9. It kept
their address ranges until the next HUD. The level select runs the world pass with no HUD before it, so its own scenery
stood in the ranges the last level's HUD had left, and was moved in their place. The ranges lie in one of the two draw buffers,
so it happened in every other logic frame. At 4:3 the margin is 0. With no HUD element on screen as the level ended the
ranges are empty and nothing moves, so it did not happen every time.

## Fix

`HudSides::begin`: a world pass that no HUD came before has no HUD elements to move. In a level the HUD always comes right
before the world pass (`0x8007B254`, `0x8007B850`), so nothing changes there.

Shown on all 15 views of the level select, reached from a level left with its HUD on screen, 60 presents each at 16:9 and
60 fps: v0.3.6 blinks in nine of them, the fixed build in none, neither at rest nor moving between the first two.
