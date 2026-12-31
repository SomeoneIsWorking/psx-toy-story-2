---
id: 0103
title: The release after 0.3.10
status: done
created: 2026-12-27
updated: 2026-12-31
---

# 0103 - The release after 0.3.10

The user wants it out (2026-12-27). Released as v0.3.11 (2026-12-29) and v0.4.0 (2026-12-31), installed on the PC and the Ally; GitHub issue 8 is
answered. The Windows package was built, not started, as nothing of the packaging changed. RecompLauncher 242966 (0110) is answered once v0.4.0
is live there.

## What it carries

- Straight textures by default (0068), which mends the attic (0102); near scenery cut where its corners are (0098); the bed in Andy's room whole at the
  sides of the wide picture (0101).
- The slow late levels faster (0099), a quick save that resumes on every screen (0076) and loads during the opening movie (0100), a new icon.
- Esc pauses with the game's own menu, whose OPTIONS opens the port's; Esc, Enter, Space and the pad's A and B skip a movie, and the corner names the key.
- Game speed on a page of its own under Gameplay.
- A bug report can be filed over the open menu.
- An option for how often characters call to Buzz (0094); ground and walls beside the camera that were missing (0105); a dark backing for the letters
  of the pad's buttons (psxport 0318).
- Enemies, toys and coins shown from further away, fading in and out (0104); steady textures on near surfaces (0106); shelves that no longer
  flicker (0107); the skyline whole at the sides of the wide picture (0109);
  Buzz's visor textured straight (0110).
- What psxport's main gained since 0.3.10's pin, bb177c41.

Nothing found in main speaks against it.

## Steps

1. Done 2026-12-29: changed keys of 0.3.10 are kept, a report with typed text can be filed over the menu (psxport plan 0310), and every level was
   scanned at the player's settings.
2. Pin one psxport commit for every package. Build Linux and Windows, and the Mac files from the same commit (`release` and `port-release` skills).
3. Run the Linux and Windows (Wine) packages: the five reports of 2026-12-26 from the state in each report's folder, Esc through all its steps, a
   movie skipped, saves and settings of 0.3.10 loading, changed keys kept. If one fails, no release.
4. Notes in plain words for players, then publish on GitHub.
5. The user's installs on the PC and the Ally, where the game is not running; saves and settings stay.
6. Mark the five reports with the version.
