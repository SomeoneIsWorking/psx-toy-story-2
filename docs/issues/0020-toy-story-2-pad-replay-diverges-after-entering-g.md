---
id: 20
title: Toy Story 2 pad replay diverges after entering gameplay
status: resolved
symptom: A recorded forced-input run unpauses and moves through Andy's Room, but replaying the unchanged uint16 pad recording reaches gameplay then remains paused at the same late captures
tags: input,replay,determinism,re17,runtime
state_items: S005
created: 2026-08-26
updated: 2026-12-16
---

Recorded run: PSXPORT_FORCE_BUTTONS=BFF7, PSXPORT_FORCE_HOLD=FFDF, PSXPORT_FORCE_HOLD_AT=4968, explicit PAD_RECORD. It reaches Andy's Room, shows pause at present 4700, returns to gameplay at 5000, and the camera moves materially by 5400/6000. Replay run loads all 14,276 samples from the unchanged file and reaches Andy's Room, but is unpaused at 4700 and paused at 5000/5400/6000. Both bounded runs show no watchdog or fatal execution boundary. This falsifies full replay determinism; RE-17 remains in progress even though real guest input response and visible movement are proven. Compare the actual per-pad-frame masks delivered, guest pause-state transition timing, and any unpaced asynchronous CD/FMV scheduling before changing the replay format.

## Transcripts (2026-12-05)
The session transcripts show no work on the pad replay after this was filed and no user report on it; it stays open.

## Resolution (2026-12-16)
The recording behind this report (forced-button run, absolute pad frames) predates the phase-keyed pad path
(`game/input/recording_phase.h`), which keys each press to the screen that owns it. Replays through gameplay
have since repeated exactly: `replays/andys_house_area_transition_v1.pad` pauses, takes EXIT LEVEL and reaches
room 2 (S004), and the right-stick camera route (`scratch/rscam/rec/route.pad`, S017) gave two runs equal in RAM and
picture at all nine dumps across camera turns in Andy's House. No defect remains to trace.
