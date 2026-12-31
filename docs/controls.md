# Toy Story 2's controls

What the player does, and why each action sits where it does on keyboard and mouse, controller and touch screen. The keys are
`game/runtime/controls.cpp`; every one can be changed in the port's menu (Esc, Controls). Sources: the published button list
([psxdatacenter, SLUS-00893](https://psxdatacenter.com/games/U/D/SLUS-00893.html)) and the executable, read with Ghidra
(`external/toystory2-decomp/docs/notes/camera.md`, Controls).

## From moment to moment

A 3D platformer. Buzz runs through a house or a street, seen from behind, and climbs: ledges, poles, ropes, narrow shelves. Toys
shoot at him or run into him, and he looks around for coins, tokens and the way up.

- **All the time:** run, jump, jump again in the air, and turn the camera to see the next ledge.
- **In every fight:** the laser, tapped or held to charge; the spin, tapped or held to charge.
- **Often:** the first-person view, to look for the way and to aim the laser at something high or far.
- **Now and then:** lock on, the status display, pause.

| action | button | held or tapped | with what |
|---|---|---|---|
| Jump | Cross | tapped; again in the air for the second jump | running |
| Fire Laser | Square | tapped, or held to charge and let go | running, the first-person view |
| Spin, Stomp | Circle | tapped, or held to charge; in the air it stomps | running, a jump before it |
| First-Person Aim | L1 | tapped: on, and off again | Fire, looking, Lock On |
| Lock On, Status | R1 | in the first-person view a press takes the next target; elsewhere it shows lives, health and coins | the first-person view |
| Turn the camera | L2, R2 | held | running |
| Pause | Start | tapped | nothing |
| Confirm, Back | Cross, Triangle | tapped | menus; Triangle does nothing in play |

**The camera** turns sideways only: L2 and R2 are all the original has, and the right stick is the port's. Up and down belong to the
game, which lifts the camera over what is in the way. **The first-person view** turns both ways, and the laser goes to its crosshair.

## The mouse

It drives both, through what the port had: `StickCamera` adds the mouse to the follow camera's yaw as it adds the stick, and
`LookAim` adds it to the first-person view's yaw and pitch, within the game's own limits. Moving the mouse sideways turns the camera; up and
down do something only in the first-person view. There the view follows the mouse at once, without the easing it has with the stick.

## Keyboard and mouse

| action | keys | why there |
|---|---|---|
| Move | W A S D, arrows | |
| Look | mouse | |
| Jump | Space | the thumb, free while W A S D run |
| Fire Laser | left button, J | under the finger that also aims; J for play without the mouse |
| Spin, Stomp | Left Shift | held to charge with the little finger while running and jumping |
| Aim over the Shoulder | right button, held | aiming is on the right button in every game with a mouse |
| First-Person Aim | F | beside the hand that runs |
| Lock On, Status | R, Tab | R beside F, for the next target; Tab is where a PC game shows a status |
| Turn Camera Left, Right | Q, E | for play without the mouse |
| Confirm | Enter | Space confirms too: it is the same button. On the pause menu Start closes the menu whatever row is chosen, so Enter is not Pause |
| Back | Esc, Backspace | |
| Pause | Esc, P | Esc also closes the pause menu, and goes back one step in every menu |
| Skip a movie or a still | Esc, Enter, Space | what players try; the corner names Enter while one begins |
| Speed Up | the key left of 1 | held, or switched (Gameplay, Game speed); Tab, which other games have for it, is the status here |
| Quick Save, Quick Load | F5, F9 | where PC games have them; in a level only (plan 0091) |

No key is there because of where its button sits on the pad. Esc opens the game's own pause menu, whose OPTIONS lead to the port's menu
with the saves and Quit game; on the title it opens the port's menu (`FrameDriver::escapeStep`, psxport plan 0310).

## Controller

Left stick runs, right stick turns the camera and, in the first-person view, aims as the left one does (`PadOwner`). A jumps, X fires, B spins, Y goes back in menus, the left bumper is the
first-person view, the left trigger held aims over the shoulder, the right bumper Lock On and Status, all as on the original. The triggers turned the camera there, which the right
stick does now, so they do what triggers do today: **the left one aims, the right one fires.** Someone who switches the right-stick
camera off can put Turn Camera Left and Right on any button on the Controls page.

The original's L2 turns left while its camera mode is Active and right while it is Passive. Turn Camera Left turns left in both
(`StickCamera`). In the first-person view the left stick and W A S D keep the original's up and down (up looks down); the mouse and the right
stick look up when pushed up.

## Touch screen

A stick stands where the left thumb lands; a drag anywhere else turns the camera, and aims in the first-person view. Around the
right thumb: Jump, the largest, in the corner; Fire above it; Spin beside it; the first-person view, Lock On and Aim over the Shoulder on the outer arc; the last stays down until it is tapped again, as the thumb is needed to look and to fire. Pause is
small, in the top right corner; its Options row leads to the port's menu. The finger on Fire also turns the camera. Left out: the camera keys (the
drag) and Back, which only menus use.

## The game's own controller setup

The original's CONFIGURE CONTROLLER swaps Fire, Jump and Spin between buttons. With it changed, "Jump" on the Controls page would spin. So the
game stays on its first setup, which is the published list above (`PadOwner::decode`), and OPTIONS leads to the port's menu, whose Controls
page is where buttons are changed (plan 0089). A setup saved before goes back to the first.

## Aim over the shoulder

Held, the right mouse button or the left trigger puts the camera behind his right shoulder with a crosshair in the middle (plan 0079,
`ShoulderAim`). It is an action of the port's own, not a button of the original, so it can be put on any key.

## The button pictures

The pictures beside "select" and "back", on the level card, in the pause menu and under a sign show the key or button really set for Confirm
and Back, on the device last used (`PromptIcons`, plan 0090). On a PlayStation controller they stay the game's own.
