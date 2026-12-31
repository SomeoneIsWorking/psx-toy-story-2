# Toy Story 2 Revamped

Play *Toy Story 2: Buzz Lightyear to the Rescue!* on your PC, from your own PlayStation disc.

![Buzz in the Construction Yard beside the cement mixer at night](docs/media/construction-yard.png)

## What the port adds

- **Widescreen.** The view is wider and shows more of the level. Nothing is stretched, and
  lives, coins and gauges stand at the sides of the wide picture.
- **60 fps.** The original runs at 30; the frames in between are drawn from the game's own movement.
- **Mouse, controller and touch controls** made for the game: the mouse or the right stick turns the camera and aims in
  first person, and every key and button can be changed.
- **Aim over the shoulder.** Hold the right mouse button or the left trigger and the camera closes in behind Buzz's right
  shoulder: he strafes and backs away while facing ahead, and his laser goes to the crosshair.
- **One options menu**, from the title screen or the pause menu, with the picture, sound, camera and controls.
- **Sharper picture.** 3D is drawn at up to 8 times the original resolution.
- **Straight textures.** Floor boards and stripes no longer bend with the view.
- **Longer draw distance.** Enemies, toys and coins show from much further away, surfaces keep their detail and textures
  stay sharp. It can be turned off.
- **Autosave between levels**, an option in place of the original's save question.
- **Simpler saves.** Your saves are listed with their dates, with no memory card screens; only writing over a save asks
  first.
- **Keep what you collect**, if you like: a level's coins and the five lost things of its character stay collected when you
  leave and come back. Lives and other help still come back.
- **Quieter characters**, if you like: Hamm, Bo Peep and the others who want something can call to Buzz less often, only until
  you have talked to them, or never.
- **Updates itself.** When a newer version is out, the options menu says so and fetches it. The daily look can be turned off.
- **No waiting for the disc.** The game's own loading waits are cut short.
- **Steady 3D.** Textures stay straight and edges still; one switch in the menu brings the console's look back.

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

Play with keyboard and mouse, a controller, or a touch screen, which gets buttons of its own. Every key and button can be
changed under Controls in the options. F11 switches full screen.

| | Keyboard and mouse | Controller (Xbox names) |
|---|---|---|
| Run | W A S D or arrow keys | Left stick or D-pad |
| Turn the camera; aim in first person | Mouse; Q and E turn too | Right stick |
| Jump, twice in the air | Space | A |
| Fire laser, hold to charge | Left mouse button | Right trigger or X |
| Spin, hold to charge; stomp in the air | Left Shift | B |
| Aim over the shoulder | Hold the right mouse button | Hold the left trigger |
| First-person view, on and off | F | Left bumper |
| Lock on to the next target; show lives and coins | R or Tab | Right bumper |
| Pause | Esc, P | Start |
| Speed the game up, held | The key left of 1 | None until you set one |
| Quick save, quick load, in a level | F5, F9 | None until you set one |
| Options | OPTIONS in the pause menu | The same, or the guide button |
| Menus: confirm, back | Enter, Backspace | A, Y |

## Screenshots

Pictures at the original 4:3.

![Buzz running down an aisle of Al's Space Land with the planet mural behind](docs/media/als-space-land.png)
![Buzz on a refrigerator shelf in Al's Penthouse](docs/media/als-penthouse.png)

## Known problems

In v0.5.0, the current release:

- Nobody has confirmed a full playthrough of this version yet, so something later in the game may still break.
- The macOS version starts on an Apple silicon Mac, but has not been played there.

Something wrong? Press B in the game, or choose Report a problem in the menu. Write what is wrong and press Save. Then open the folder it
shows and attach `bug-report.zip` to a [new issue](https://github.com/SomeoneIsWorking/psx-toy-story-2/issues/new). After a crash, the port
packs such a report by itself at the next start, in the same `bug-reports` folder. Nothing is sent on its own. The zip holds
pictures of the game, the buttons pressed since the start and the memory card, and no copy of the game.

## Thanks

To [flamespeedy](https://github.com/flamespeedy), a big help to this port, for finding bugs and showing them on video:
music that ignored its volume, a quick save that was refused, a beaten level that started again, music from other levels,
the grey and green squares, flickering scenery in Andy's House and in the level select, the kitchen table's missing legs,
walls and furniture showing through what stands in front of them,
and Buzz's wings at 60 fps.

To the players who report problems through RecompLauncher, for theirs.

## For developers

The port is C++ on [psxport](https://github.com/SomeoneIsWorking/psxport). [docs/development.md](docs/development.md)
says how to build it, how it works and where everything is.

## Credits

Button pictures by Kenney (www.kenney.nl). Button Icons and Controls by Zacksly (CC BY 3.0, https://zacksly.itch.io), made into a font.

## Legal

The code's licence is in [LICENSE](LICENSE). The options menu's font is Archivo, under the [SIL Open Font
License](assets/menu/Archivo-OFL.txt).

This is a fan project, not affiliated with or endorsed by the owners of the game, who hold all rights to it.

Built with AI assistance (Claude and other LLMs).
