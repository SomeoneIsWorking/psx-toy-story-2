---
id: 110
title: Textures inside Buzz's helmet look wrong in first-person view
status: open
symptom: some textures look wrong, for example inside the helmet in the first-person look
tags: render
state_items: S010
created: 2026-12-29
updated: 2026-12-29
---

# 0110 — Textures inside Buzz's helmet look wrong in first-person view

A player's report on RecompLauncher (242966, 2026-12-29): v0.3.10 on Windows 11 with a Radeon RX 6700 XT, 16:9, in-betweens on. A few
wrong textures, the helmet in the first-person look named as the example; the rest runs very well. Their log has no warning about drawing,
and shows straight textures off, which was v0.3.10's default. They played the opening and level 1.

## Read from the code, not yet seen

- v0.3.10 textures every surface as the console does, so a texture bends along each triangle's diagonal, most on the nearest surfaces. The
  helmet is nearer than anything else. v0.3.11 turns straight textures on by default (0068).
- Straight texturing takes only opaque polygons of the draws `installWorldDepth` marks. The helmet's rim (area object 0x2E) is opaque. The visor
  (0x2D, `VisorReflection`) is translucent, so it is still textured the console's way in v0.3.11 and on main.
- The game itself draws a reflection of Buzz's face on the visor. A player may take that for a fault; the option "No visor reflection" removes it.

## Done

The visor and the window panes read depth and are textured straight (`installWorldDepth`, psxport `DepthTest::testsGlass`).

## Seen

2026-12-29, the first-person look in Andy's House on main at 16:9: rim, arm and visor are whole and nothing bends. The picture with straight
textures off differs only slightly, so it is not shown that bending is what the player saw; the reflection of Buzz's face may be. v0.3.10 itself
was not run.

## Left

Asked on RecompLauncher on 2026-12-31 to look again in v0.4.0, with the option "No visor reflection" named. Close it on their answer.
