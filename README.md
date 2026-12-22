# Toy Story 2 Revamped

Play *Toy Story 2: Buzz Lightyear to the Rescue!* on your PC, from your own PlayStation disc.

![Buzz in the Construction Yard beside the cement mixer at night](docs/media/construction-yard.png)

## What the port adds

- **Widescreen.** The view is wider and shows more of the level. Nothing is stretched.
- **60 fps.** The original runs at 30; the frames in between are drawn from the game's own movement.
- **Right-stick camera.**
- **Sharper picture.** 3D is drawn at up to 8 times the original resolution.
- **Autosave between levels**, an option in place of the original's save question.
- **No waiting for the disc.** The game's own loading waits are cut short.

## What you need

A disc image of the game. No game files come with the download.

| Game | Version | Disc |
|---|---|---|
| Toy Story 2: Buzz Lightyear to the Rescue! | USA | `SLUS_008.93` |

Other regions and revisions are refused. The current release reads `.chd` images only. The next one also reads
`.bin`/`.cue`.

## Play

1. Download the file for your system from the [latest release](https://github.com/SomeoneIsWorking/psx-toy-story-2/releases/latest):

   | System | File |
   |---|---|
   | Windows 10 or 11, 64-bit | `-windows-x86_64.zip`: unpack it and open the `.exe` |
   | Linux, 64-bit, Steam Deck included | `.AppImage`: make it executable and open it |
   | macOS 13.3 or later | `-macos-x86_64.zip`: unpack it and open the app; macOS asks you to allow it the first time |

2. The first screen asks for your disc image. Choose it once; the program remembers it.

   It needs a graphics card with Vulkan support.

Play with a controller or the keyboard. Esc opens the port's own menu, with the picture settings and the options
above; F11 switches full screen.

| PlayStation button | Key |
|---|---|
| D-pad | Arrow keys or W A S D |
| Cross, Circle, Square, Triangle | K, L, J, I |
| L1, R1, L2, R2 | Q, E, 1, 3 |
| Start, Select | Enter, Right Shift or Tab |

## Screenshots

Pictures at the original 4:3.

![Buzz running down an aisle of Al's Space Land with the planet mural behind](docs/media/als-space-land.png)
![Buzz on a refrigerator shelf in Al's Penthouse](docs/media/als-penthouse.png)

## Known problems

In v0.2.1, the current release:

- Nobody has confirmed a full playthrough of this version yet, so something later in the game may still break.
- In widescreen, objects near the left and right edges can vanish or appear late, and the sides can go black for a
  moment when the bars of a cutscene open or close.
- Straight lines on large floors and walls can bend as the view moves.
- The level title card has grey bars at its sides.
- The macOS version has not been tried on a real Mac by us.

Press B in the game to save a report of what went wrong, or [open an
issue](https://github.com/SomeoneIsWorking/psx-toy-story-2/issues).

## For developers

The port is C++ on [psxport](https://github.com/SomeoneIsWorking/psxport). [docs/development.md](docs/development.md)
says how to build it, how it works and where everything is.

## Legal

The code's licence is in [LICENSE](LICENSE).

This is a fan project, not affiliated with or endorsed by the owners of the game, who hold all rights to it.

Built with AI assistance (Claude and other LLMs).
