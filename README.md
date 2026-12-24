# Toy Story 2 Revamped

Play *Toy Story 2: Buzz Lightyear to the Rescue!* on your PC, from your own PlayStation disc.

![Buzz in the Construction Yard beside the cement mixer at night](docs/media/construction-yard.png)

## What the port adds

- **Widescreen.** The view is wider and shows more of the level. Nothing is stretched, and
  lives, coins and gauges stand at the sides of the wide picture.
- **60 fps.** The original runs at 30; the frames in between are drawn from the game's own movement.
- **Right-stick camera**, which can be inverted.
- **Sharper picture.** 3D is drawn at up to 8 times the original resolution.
- **Distant detail.** Textures stay sharp at any distance, and surfaces keep their detail further out. It can be turned
  off.
- **Autosave between levels**, an option in place of the original's save question.
- **Simpler saves.** Your saves are listed with their dates, with no memory card screens; only writing over a save asks
  first.
- **No waiting for the disc.** The game's own loading waits are cut short.

## What you need

A disc image of the game. No game files come with the download.

| Game | Version | Disc | CRC32 |
|---|---|---|---|
| Toy Story 2: Buzz Lightyear to the Rescue! | USA | `SLUS_008.93` | `5942DB1F` |

Other regions and revisions are refused. The image can be a `.chd` or a `.bin`/`.cue`; v0.2.1 and older read `.chd`
only. The CRC32 is that of the disc's raw data track, the `.bin` file; a `.chd` file has a different one.

## Play

1. Download the file for your system from the [latest release](https://github.com/SomeoneIsWorking/psx-toy-story-2/releases/latest):

   | System | File |
   |---|---|
   | Windows 10 or 11, 64-bit | `-windows-x86_64.zip`: unpack it and open the `.exe` |
   | Linux, 64-bit, Steam Deck included | `.AppImage`: make it executable and open it |
   | macOS 13.3 or later | `-macos-arm64.zip` for Apple silicon, `-macos-x86_64.zip` for Intel: unpack it and open the app; macOS asks you to allow it the first time |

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

In v0.3.7, the current release:

- Nobody has confirmed a full playthrough of this version yet, so something later in the game may still break.
- Straight lines on large floors and walls can bend as the view moves.
- The macOS version starts on an Apple silicon Mac, but has not been played there.

Press B in the game to save a report of what went wrong, or [open an
issue](https://github.com/SomeoneIsWorking/psx-toy-story-2/issues).

## Thanks

To [flamespeedy](https://github.com/flamespeedy), a big help to this port, for finding bugs and showing them on video:
a beaten level that started again, music from other levels, the grey and green squares, flickering scenery in Andy's
House and in the level select, the kitchen table's missing legs, and Buzz's wings at 60 fps.

To the players who report problems through RecompLauncher, for theirs.

## For developers

The port is C++ on [psxport](https://github.com/SomeoneIsWorking/psxport). [docs/development.md](docs/development.md)
says how to build it, how it works and where everything is.

## Legal

The code's licence is in [LICENSE](LICENSE).

This is a fan project, not affiliated with or endorsed by the owners of the game, who hold all rights to it.

Built with AI assistance (Claude and other LLMs).
