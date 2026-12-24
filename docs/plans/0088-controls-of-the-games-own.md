---
id: 88
title: Controls for keyboard and mouse, controller and touch
status: done
state_items: S020
created: 2026-12-24
---

# 0088 — Controls for keyboard and mouse, controller and touch

Toy Story 2's part of psxport `docs/plans/0282-keyboard-and-mouse-play.md`, where the user's decisions are. The page with the reasons:
`docs/controls.md`.

## Built

- `game/runtime/controls.*`: the actions, their keys and buttons, and the touch layout.
- The mouse and the touch drag turn the follow camera (`StickCamera`) and aim the first-person view (`LookAim`).
- The game's own CONFIGURE CONTROLLER stays on its first setup (`PadOwner::decode`), so the action names are true.
