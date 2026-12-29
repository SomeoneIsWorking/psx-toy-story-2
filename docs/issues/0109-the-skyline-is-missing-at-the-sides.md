---
id: 109
title: The skyline is missing at the sides of the wide picture
status: resolved
symptom: on the girders of Construction Yard a plain grey block stands in the night sky at the left or right edge
tags: widescreen,render
state_items: S010
created: 2026-12-29
updated: 2026-12-29
---

# 0109 — The skyline is missing at the sides of the wide picture

Found in a scan at 16:9, on level index 3.

## Cause

Where the backdrop shows only through listed openings (gp region mode 1), `PanoramaBackdrop` took their boxes as the console stores them, and those end at the
console's frame. 0067 had widened only the default box.

## Fix

Every opening is widened as the areas' boxes are (`ResidentWidescreenCull::widened`): a side at the frame's edge goes on to the picture's edge.

Seen 2026-12-29 all the way round from a girder: the skyline reaches both edges where the grey block stood.
