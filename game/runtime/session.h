#pragma once

#include "audio/character_calls.h"
#include "audio/sound_bank.h"
#include "boot/graphics_sync.h"
#include "boot/guest_main_boot.h"
#include "boot/level_start_presentation.h"
#include "camera/look_aim.h"
#include "camera/stick_camera.h"
#include "fmv/movie_player.h"
#include "frame/frame_cut.h"
#include "frame/particle_spawns.h"
#include "frame/segment_motion.h"
#include "front_end/card_screen.h"
#include "front_end/level_end_screen.h"
#include "front_end/memory_screen.h"
#include "front_end/title_menu.h"
#include "game_runtime.h"
#include "input/pad_owner.h"
#include "overlay/overlay_images.h"
#include "render/actor_incarnation.h"
#include "render/distant_actors.h"
#include "render/distant_detail.h"
#include "render/hud_sides.h"
#include "render/packet_room.h"
#include "render/prompt_icons.h"
#include "render/slot_tables.h"
#include "render/slotless_packets.h"
#include "runtime/title_state.h"
#include "save/autosave.h"
#include "save/kept_pickups.h"
#include "shooter/shoulder_aim.h"

class Core;

namespace ts2 {

// Everything one Core owns outside guest RAM, created with its Game.
class Session final : public psx::game::TitleSessionState {
public:
  explicit Session(Core &core) : titleState(core) {}

  GuestMainBoot guestMainBoot;
  GraphicsSync graphicsSync;
  LevelStartPresentation levelStartPresentation;
  OverlayImages overlays;
  audio::SoundBankProcessor soundBank;
  audio::CharacterCalls characterCalls;
  PadOwner pad;
  StickCamera stickCamera;
  LookAim lookAim;
  ShoulderAim shoulderAim;
  fmv::GuestMoviePlayer moviePlayer;
  CardScreen cardScreen;
  LevelEndScreen levelEndScreen;
  MemoryScreen memoryScreen;
  TitleMenu titleMenu;
  FrameCut frameCut;
  ActorIncarnations actorIncarnations;
  DistantDetail distantDetail;
  DistantActors distantActors;
  SlotlessPackets slotlessPackets;
  SlotTables slotTables;
  HudSides hudSides;
  PacketRoom packetRoom;
  PromptIcons promptIcons;
  SegmentEmitters segmentEmitters;
  ParticleSpawns particleSpawns;
  TitleState titleState;
  save::Autosave autosave;
  save::KeptPickups keptPickups;
  // True while a guest call suspended between display fields (the front-end poll) runs; its field
  // barrier then exits the executor at the field boundary so the host can present.
  bool yieldAtFieldBarrier = false;
  // The guest's own field barrier ended the last host step after running the field's deferred display 0x80021028.
  bool displayedAtBarrier = false;
};

// The session of the Game `core` belongs to; aborts when it has none.
Session &session(Core &core);

} // namespace ts2
