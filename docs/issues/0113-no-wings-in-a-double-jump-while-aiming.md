---
id: 113
title: Buzz's wings stay shut in a double jump while he aims over the shoulder
status: resolved
symptom: the second jump lifts him while the aim button is held, but the wings do not open
tags: shooter,animation
state_items: S024
created: 2026-12-31
updated: 2026-12-31
---

# 0113 — Buzz's wings stay shut in a double jump while he aims over the shoulder

Reported 2026-12-31 on the Ally.

## Cause

The wings are parts of the upper layer of the double jump's animation (8). A raised arm replaces that whole layer with the shot's animation `0x1A`, and
the aim keeps the arm raised all the time. The original has the same for the short time of a shot.

## Fix

`AimPose::openWings`: while animation 8 plays, its upper layer is posed once more, and the wings (parts 11, 12, 17 and 18) are carried over to the chest as
the aiming pose has it. The arm stays on the crosshair.

Seen 2026-12-31 from the aiming camera, standing and strafing with a shot in the air: the wings open and fold as in play without the aim, the
arm and the laser stay with the crosshair.
