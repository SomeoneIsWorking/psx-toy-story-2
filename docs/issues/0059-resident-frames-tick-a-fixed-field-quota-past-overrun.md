---
id: 59
title: Resident frames tick a fixed field quota when the update overruns it
status: resolved
symptom: none observed; found reading the field barrier while reviewing psxport Timing::vsyncFields
tags: pacing,frame
created: 2026-10-28
updated: 2026-12-15
---

## What the code does
`game/frame/resident_frame.cpp:stepResidentFrame` ticks `displayFieldQuota()` fields (2 in the resident update and
the selection screen, 1 elsewhere), publishes that count as the elapsed fields `0x800A1174` and commits it, whatever
guest time the previous update took.

## What retail does
The barrier `0x8003FA68(n)`, read whole from its disassembly (`tools/disasm.py` over a RAM image built from the
EXE; Ghidra's decompile lacks the tail). Inside EnterCriticalSection/ExitCriticalSection
(`0x80089414`/`0x80089424`, syscalls 1 and 2) it waits while the VBlank accumulator `gp+0x7FC` (`0x800A14D4`) is
below n, publishes the accumulator to `0x800A1174` and clears it, clamps the published count to 4, sets the deferred
display request `0x800A10F8` to 1 and spins until the next VBlank's `0x80021028` clears it. That VBlank also counts
toward the next frame, so a steady loop still releases every n fields. Callers: the resident loop `0x8007AEAC`
(`li a0,2`; in attract playback `0x800A120C` the loop then overwrites the count with 2) and `0x8007C2D4`/`0x8007C3D8`
(n = 1).

## Not resolved by owning the loop
Committing only the requested count does not shorten an overrunning frame: the pacer ends an interval at the guest's
time, and Crash Bash showed the fixed count leaving the VBlank callbacks and SPU advances behind the guest clock with
every later field off the grid (psx-crash-bash issue 0045). Retail publishes the fields that elapsed, clamped to 4.
Whether the resident loop's overrunning frames leave the field grid here has not been measured.

## Transcripts (2026-12-05)
Marked resolved in `1d15acd` (owned resident loop), then reopened in `086b1a3` because a fixed count does not shorten an overrunning frame; the transcripts show no measurement or fix since and no user report. Stays open.

## Fix (2026-12-15)

`CoreFrameBoundary::displayFieldQuota` (`game/frame/frame_boundary.cpp`) answers the resident and selection barriers
with psxport `Timing::vsyncFields(2)`: two fields, or every field the guest clock reached past the last release plus
the next VBlank when the update overran, as retail's wait on the accumulator does. Those fields are ticked, advance
the SPU and are committed; the count published to `0x800A1174` is clamped to 4 as `0x8003FA68` clamps it.

## Measured (2026-12-15)

Boot, the four intro movies and the attract demo, unpaced (`scratch/reports-1215/e_dump.log`, `PSXPORT_DEBUG=presentseq`):
every resident present (fences 3,500-4,530) delivered `fields=2/2`; the 3- to 6-field presents are all inside the
movies (fences 1,500-2,600). The demo's updates fit their two fields, so its cadence is unchanged
(`0.50x2032 1.00x1118` before and after); an overrunning update now ends on the guest clock's field.
