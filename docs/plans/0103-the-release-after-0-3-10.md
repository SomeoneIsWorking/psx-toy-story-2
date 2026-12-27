---
id: 0103
title: The release after 0.3.10
status: planned
created: 2026-12-27
updated: 2026-12-27
---

# 0103 - The release after 0.3.10

The user wants it out (2026-12-27). Nothing is built, tagged or installed yet.

## What it carries

- Straight textures by default (0068), which mends the attic (0102); near scenery cut where its corners are (0098); the bed in Andy's room whole at the
  sides of the wide picture (0101).
- The slow late levels faster (0099), a quick save that resumes on every screen (0076) and loads during the opening movie (0100), a new icon.
- Esc pauses with the game's own menu, whose OPTIONS opens the port's; Esc, Enter, Space and the pad's A and B skip a movie, and the corner names the key.
- Game speed on a page of its own under Gameplay.
- A bug report can be filed over the open menu.
- What psxport's main gained since 0.3.10's pin, bb177c41.

Nothing found in main speaks against it. The two open checks below come first because players' own keys depend on one.

## Steps

1. psxport plan 0310, Left: changed keys of 0.3.10 kept, and a report with typed text over the menu.
2. Pin one psxport commit for every package. Build Linux and Windows, and the Mac files from the same commit (`release` and `port-release` skills).
3. Run the Linux and Windows (Wine) packages: the five reports of 2026-12-26 from the state in each report's folder, Esc through all its steps, a
   movie skipped, saves and settings of 0.3.10 loading, changed keys kept. If one fails, no release.
4. Notes in plain words for players, then publish on GitHub.
5. The user's installs on the PC and the Ally, where the game is not running; saves and settings stay.
6. Mark the five reports with the version.
