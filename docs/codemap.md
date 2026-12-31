# Codemap — Toy Story 2

Where Toy Story 2's code lives and what each owner owns. Feature chains are in `docs/features.md`; the
framework side is `external/psxport/docs/codemap.md`.

Frame loop: owned. `stepResidentFrame` runs the resident loop `0x8007A9E8`'s update and replaces its barrier `0x8003FA68(2)`; front-end screens' barriers publish their requested count (`completeOwnedFieldBarrier`).

## Owners

| owner | path | owns |
|---|---|---|
| `createCatalog` | `game/entry/catalog.*` | The one-title catalog: `SLUS_008.93` identity, `PSXPORT_TS2_DISC`, provisioning under `scratch/bin`, one `ts2::Runtime` |
| `ts2::Runtime` | `game/runtime/runtime.*` | The `GameRuntime`: crt0 (`Crt0Boot`), stock libgte/VSync/libgpu/DMA-callback/libcd/pad objects bound in `registerOverrides`, the title overrides, session, frame driver, packet pool, cut, widescreen policy, input phase, host identity |
| `ts2::Session`, `session` | `game/runtime/session.*` | Per-Core title state: boot owners, overlays, sound banks, pad, movie player, frame cut, actor incarnations, save-state section |
| `ts2::TitleState` | `game/runtime/title_state.*` | The machine save state's `ts2` section: the frame driver's place in the outer loop with its suspended guest call (`FrameCallState`) and the native screens; a restore hands the overlay slots their images and owners and makes the replay forget its samples. A file older than version 3 resumes only in a level (`FrameDriver::resumeLevel`, issue 0076) |
| `GuestMainBoot` | `game/boot/guest_main_boot.*` | The measured prefix of guest main `0x8007A9E8`, then overlay initialization, stopping before the outer loop |
| `GraphicsSync`, `publishFieldBarrier` | `game/boot/graphics_sync.*` | Graphics init, resident init, shutdown and field barrier (`0x8003A218`, `0x80039D9C`, `0x8003A838`, `0x8003FA68`) with no guest-owned VSync |
| `LevelStartPresentation` | `game/boot/level_start_presentation.*` | The `0x8007C278` override per level start; suppresses only the demo-forced LOADING card |
| `createFrameDriver`, `ts2::FrameDriver` | `game/frame/frame_driver.*` | The `FrameDriver`: an armed dev warp, then one `stepResidentFrame` per step, metered for `PSXPORT_DEBUG=perf` |
| `Autosave` | `game/save/autosave.*` | `PSXPORT_TS2_AUTOSAVE` (on by default): the between-level save prompt `0x80041818` answered by the retail `WriteSave` into psxport `CardAutosave` host copies (`stepLevelScreens`' prompt stage in `frame_boundary.cpp`), `hasContinue` / `continueNewest` for the title's leading CONTINUE GAME row, the player's own saves kept as copies (`WriteCardFile` `0x800DE678` hook, installed with the MEMORY overlay, which also installs `TitleMenu`) |
| `KeptPickups` | `game/save/kept_pickups.*` | `PSXPORT_TS2_KEEP_COLLECTED` (off by default): what a visit took from a level, put back after the next level start, held in `<card>.kept` per save (plan 0111) |
| `TitleMenu` | `game/front_end/title_menu.*` | MEMORY `0x800D7D78`, one field per turn, CONTINUE GAME (the game in memory, else the newest save), START GAME (always a new game), OPTIONS, MEMORY CARD, MOVIE VIEWER and QUIT GAME (0115, 0116); OPTIONS opens the port's menu |
| `pause_menu` | `game/front_end/pause_menu.*` | The pause menu `0x800742C4`: CONTINUE, OPTIONS (the port's menu), EXIT LEVEL, EXIT GAME, by renaming the program's strings and choosing the retail page behind each row |
| `game_options` | `game/options/game_options.*` | The volumes and the camera mode held by the settings file, the saved state `0x800C160C`..`E` following them; `open`, the port's menu from the game's OPTIONS (plan 0089) |
| the menu | `assets/menu/`, `tools/art/menu_art.py` | The port's menu as the game's: pages, styles, font, and the script that draws its pictures |
| `LevelEndScreen` | `game/front_end/level_end_screen.*` | Resident `0x800412F0` (`SetSequenceMode`), the end screen of levels 3, 6, ...: fade in, prompt until Cross, fade out, one field per turn (retail inlines the field barrier and spins on the deferred display) |
| `DevWarp` | `game/debug/dev_warp.*` | `levelclear` (exit reason 1: the retail level-complete route) and the level arrival of the warp catalogue (`level N`): legal while a level runs; ends it with the attract demo's exit (reason 4, 46-field fade) and the outer loop starts level cursor `<level>` on the player leg |
| `stepResidentFrame`, `ResidentFrameBoundary` | `game/frame/resident_frame.*` | The per-frame order: quota, logic frame, input, fields, deferred display, present, update, audio |
| `CoreFrameBoundary`, `FrameCallState` | `game/frame/frame_boundary.*` | Both boundaries over one Core; the state a turn carries to the next. One deferred display `0x80021028` per field: the host runs it unless the guest's own barrier did or a guest call is suspended; the SPU advances one field per delivered field |
| `stepOuterLoop`, `OuterLoopState` | `game/frame/outer_loop.*` | One finite outer-loop operation per call: front-end poll field, selection, resident update, transition field; a taken warp replaces the post-level route; a finished or left level goes to the level select, a lost life back into the loaded level |
| `ResidentPreparation` | `game/frame/resident_preparation.*` | Level start `0x8007BEC4` and the play-loop entry as two resumable calls; a respawn skips the first |
| `FieldCall` | `game/frame/field_call.*` | A guest call driven across display fields over `psx::cpu::ResumableGuestCall` |
| `DrawReplay` | `game/frame/draw_replay.*` | The 60 fps in-betweens (`docs/plans/replay-interpolation.md`): samples at the draw-mode packet `0x80046A88` of a resident update, owns the `ReplayFrame`; `replaying` gates the host notes of overrides a replay could reach |
| `DrawSection` | `game/frame/draw_section.*` | The replayed section: `0x80046A88`, the world pass `0x8002A070` (and the orbit update's pause menu), then the display's links before DrawOTag |
| `DrawMotion`, `ActorMotion`, `PartMotion`, `ParticleMotion` | `game/frame/draw_motion.*` | The section's motion tracks: scratchpad camera, published angles, player, actor pool, part records the update posed, the effect pass's sprite frame counter, the sway matrices, the particle pool, the rain |
| `SpinnerMotion` | `game/frame/spinner_motion.*` | The instance angles of the world objects the effect pass `0x80044C18` turns in the draw |
| `SegmentMotion`, `SegmentEmitters` | `game/frame/segment_motion.*` | The segment list `0x800C5DB0` the pass `0x80046E50` draws: each append `0x80046D54` keyed by its call site's emitter, the shot pool's fills `0x8007E6F0` counted |
| `ParticleSpawns` | `game/frame/particle_spawns.*` | The particle pool `0x800CE1B8`: how many times the spawner `0x8006D69C` filled each record, the life the particle track pairs within |
| `WorldObjectMotion` | `game/frame/world_object_motion.*` | Each `AreaObjects` instance's position and its group's rotation, which update code moves between draws (`game/frame/area_objects.h` names the table's layout) |
| `FrameCut` | `game/frame/frame_cut.*` | Whether a sealed record is a cut: level or area change, camera placed afresh (`0x80065CD0`), camera source switch (`0x80068E2C`) |
| `GuestCall`, `callGuestToReturn`, `callFiniteGuestToReturn`, `GuestRegisters`, `guestString` | `game/execution/guest_execution.*` | Typed bounded guest calls, their slice caps, and the guest string reader |
| guest facts | `game/facts/guest_facts.h` | Graphics buffers, OT and packet pool offsets, the VSync(-1) counter, the play loop's exit reason and countdown; evidence in `external/toystory2-decomp/docs/re-frontier.md` |
| `PadOwner` | `game/input/pad_owner.*` | The guest's pad decode `0x8003AC58`, pad init and shutdown; the slot buffers `0x800CF8A0`/`0x800CF8C8`; keeps the game's button setup on its first row, and a button that closed the port's menu from the game until it is let go |
| `keyLayout`, `touchLayout` | `game/runtime/controls.*` | The actions with their keys, controller buttons and touch buttons (`docs/controls.md`) |
| `PromptIcons` | `game/render/prompt_icons.*` | The button pictures of the menus, the level card and the signs, handed to psxport's `OutlineGlyphs` as the key or button set (plan 0090) |
| `LookAim` | `game/camera/look_aim.*`, `camera_facts.h` | The mouse and the touch drag on the first-person view's yaw and pitch, before `0x80066328` |
| `StickCamera` | `game/camera/stick_camera.*` | `0x80067440`, the follow camera's target: with `PSXPORT_TS2_RIGHT_STICK_CAMERA` (on by default) the right stick turns the orbit yaw by the L2/R2 step under the look camera's stick curve, the mouse and the touch drag turn it by their own way, and the update runs Camera Mode Passive until L2/R2, a scripted camera, the demo or another level |
| `ShoulderAim` | `game/shooter/shoulder_aim.*`, `shooter_facts.h` | The third-person shooter mode while its button is held (plan 0079), on psxport's `shoulder/`: who has the camera, Buzz's heading and walk, the crosshair's point, the laser and the disc sent there |
| `AimPose` | `game/shooter/aim_pose.*` | His body in that mode, around `PlayerPose` `0x80079DD4`: raised arm, legs turned to where he moves, the run backwards, the wings of a double jump behind the arm (0113) |
| - | `game/shooter/world_ray.*` | The game's own rays through the level and its enemies |
| `VisorReflection` | `game/camera/visor_reflection.*` | `0x80066328`, the first-person look: with `PSXPORT_TS2_NO_VISOR_REFLECTION` (off by default) the visor reflection, `AreaObjects` entry `0x2D`, gets the world-object kind 5 the look itself hides it with, after each look update |
| `InputPhase` | `game/input/recording_phase.*` | The replay key from four guest words that hold still per screen |
| `RawDecompressor` | `game/asset/raw_decompressor.*` | DecompressRAW `0x80021190`, the `.RAW` chunk decoder, native over guest RAM in the guest's byte order |
| `FileTransfer` | `game/cd/file_transfer.*` | The whole-file read `0x80082608` from the authenticated disc, and its caller's bounded retry |
| `OverlayImages`, `OverlaySlot` | `game/overlay/overlay_images.*`, `overlay_slot.*` | The LEVEL (`0x800D12C0`) and MEMORY/FMV (`0x800D5D20`) slots: authenticate, publish, retire with invalidation |
| `LevelSlotImage`, `SharedSlotImage` | `game/overlay/{level,shared}_slot_image.*` | The retail module tables of the two slots |
| `SoundBankProcessor` | `game/audio/sound_bank.*` | The VAB bank routine `0x8007F108` under the bounded resume loop |
| `CharacterCalls` | `game/audio/character_calls.*` | `PSXPORT_TS2_CHARACTER_CALLS`: how often Hamm, Mr. Potato Head, the gadget's owner and the level's own character call to Buzz, by the wait word of each of the four guest routines (plan 0094) |
| `GuestMoviePlayer` | `game/fmv/movie_player.*` | The FMV overlay's player `0x800D7088`: one movie frame per turn, the retail return value |
| `CardScreen` | `game/front_end/card_screen.*` | The MEMORY overlay's screen of saves `0x800DEF6C` (plan 0075): its wording and the date of a save through the text drawer `0x800E1984`; the opening choice, the confirmations left out and the card waits through the per-iteration flush `0x800E21A4` |
| `MemoryScreen` | `game/front_end/memory_screen.*` | The MEMORY overlay's still screen `0x800D9704`: one field per turn, Start ends it through its own fade |
| `ViewfinderFrame` | `game/front_end/viewfinder_frame.*` | The level select's viewfinder tiles (`0x80046550` for its eight callers) spread to the wide picture, plain stretches repeated in the gaps |
| `StillPictureMargins` | `game/front_end/still_picture_margins.*` | Black clear colour beside a still picture (`0x8003DEC4`, effect mode 1) |
| `guestWidescreenPolicy` | `game/widescreen/guest_widescreen.*` | 16:9 from the configured aspect |
| `ResidentWidescreenCull` | `game/widescreen/resident_widescreen.*` | Widened visibility window `0x80027AF0` and screen rectangle `0x80010000`, the level select's opening too (0114) |
| `OrderingTables` | `game/render/ordering_tables.*` | Names both OTs so entries carry their bucket |
| `MeshSubmitters` | `game/render/mesh_submitters.*` | Overrides `0x800100E4` and `0x80017FF8`: the native body when it covers the call, else the guest original; and the four guest subdividers `0x80014D3C`, `0x80016690`, `0x8001A4D4`, `0x8001B8AC` that original calls, on their native ports |
| `PanoramaBackdrop` | `game/render/panorama_backdrop.*` | `0x8003EFD4`, the deferred display's effect mode 2: the level's panorama strip as 64x32 sprites, scrolled by the camera yaw and repeated across `drawnColumns` (retail: -63..511) |
| `GlowProbe` | `game/render/glow_probe.*` | `0x80040160`: the world pass's light probe readback and glows; a replay reads the strip from VRAM |
| `WorldVisibility` | `game/render/world_visibility.*` | The world's two visibility lists `0x80020074` (by area) and `0x8001ECD4` (by flag), built with the shown picture's side planes and `DistantDetail`'s reach, and the depth limit `0x8002622C` draws to; at 4:3 with the detail off the guest's own bodies run |
| `installWorldDepth` | `game/render/world_depth.*` | Which draws psxport tests by depth: scenery, the second list, character parts (issue 0096); "Straight textures" on by default (0068) |
| `NearClip` | `game/render/near_clip.*` | Scenery with a corner too near for the console's division, judged and cut where its corners really are (issues 0098, 0105) |
| `DistantActors` | `game/render/distant_actors.*` | Draws sleeping actors and far pickups as far as the world, without waking them (plan 0104) |
| `DistantDetail` | `game/render/distant_detail.*` | `PSXPORT_TS2_DISTANT_DETAIL`: how far the lit tiles, actors and pickups are drawn, where they fade, and from which depth a polygon takes no packet slot |
| `SlotlessPackets` | `game/render/slotless_packets.*` | Overrides the world pass `0x8002A070`: polygons without a packet slot, gathered and linked as host packets in their bucket |
| `HostSplit` | `game/render/host_split.*` | A near polygon split with slots in the title window when the pool has none; its pieces are host packets (issue 0078) |
| `title_window` | `game/render/title_window.h` | What lies where in the expansion data window: the zero table, `HostSplit`'s free list and packets |
| `SlotTables` | `game/render/slot_tables.*` | `0x80023C14` and the list merge `0x80027724`: which objects take a slot table from the pool, the table of zeros the others borrow, and the free slots kept for the nearer list |
| `PacketRoom` | `game/render/packet_room.*` | The world pass's packet pool, emptied into the host between two drawers before it reaches the polygon slots (psxport `HostPackets::makeRoom`) |
| `HudSides` | `game/render/hud_sides.*` | The HUD `0x80074F80`: its side elements moved to the wide picture's sides |
| `MeshDrawers` | `game/render/mesh_drawers.*` | The one entry to the ported mesh bodies: whether one draws a mesh, and the draw |
| `StaticMeshDrawer` | `game/render/static_mesh_drawer.*`, `static_mesh_layout.h` | `0x800100E4`, positive-header meshes |
| `RigidMeshDrawer` | `game/render/rigid_mesh_drawer.*` | `0x80017FF8` |
| subdividers | `game/render/mesh_subdividers.*`, `quad_split*`, `tri_split*`, `split_*` | `0x80017B6C` and the clip subdividers over `SplitEngine`, which tests the widened screen columns |
| slot packets | `game/render/slot_packets.*`, `slot_release.*` | Slot fill, link, child release; the packet words both kinds of polygon share |
| `MeshCpu`, culling | `game/render/mesh_cpu.h`, `mesh_culling.*`, `mesh_scratch.h` | The register-level body over `EmitMemory` and `core.gte()`, scratchpad `0x1F800000`; `t4..t7` keep their vertices' places (`holdScreen`, `screen`) |
| mesh format | `game/render/mesh_format.*`, `mesh_draw_call.h` | Resident mesh layout and command walk; a call's registers |
| `ActorIncarnations` | `game/render/actor_incarnation.*` | Actor reset `0x8006A9FC` bumps the object generation |
| launcher | `tools/run.py`, `tools/resolve_disc.py`, `tools/extract_exe.py`, `tools/discdump.py` | Disc resolution and extraction for the zero-argument launch |
| run control | `tools/headless_run.py`, `tools/execution_ledger.py`, `tools/route.py` | Hidden-window runs, replays, the run-end ledger |
| RE evidence | `tools/ram_image.py`, `tools/ghidra_xref.py`, `tools/re_xref.py` | The RAM image Ghidra imports and address xrefs |
| framework fetch | `bootstrap.py` | The `external/psxport` fetch (psxport `tools/psxport_fetch.py`) |
| replays | `replays/` | Player route through Andy's House, pause, area transition, level exit, intro skip, movie viewer, memory card |

## Where new work goes

- A guest function Toy Story 2 replaces → `game/<subsystem>/`, installed from `Runtime::registerOverrides`.
- A stock library body → a psxport stock class bound in `ts2::Runtime`, never a title copy.
- Per-Core title state → `ts2::Session`.
- A native drawer body → `game/render/`, installed as a plain override; interpolation stays the draw section replay.
- A measured guest address → the decomp's symbol map (`external/toystory2-decomp/config/symbols/`) first, evidence in
  its `docs/re-frontier.md`; the owner that reads it holds the constant until plan 0062 generates it.
- Anything every title shares → psxport, not here.
