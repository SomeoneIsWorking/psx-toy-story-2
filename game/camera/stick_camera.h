// The right stick, the mouse or a touch drag turns the follow camera through the game's own manual orbit (0x80067440's
// L2/R2 turn).
#pragma once

#include "config_var.h"
#include "mouse_look.h"
#include "title_settings.h"

#include <cstdint>

class Core;

namespace ts2 {

// The follow camera's target update 0x80067440 (a0 = 0x800BA048) turns its orbit yaw +0x28 by 16 units a field
// for L2 (+) or R2 (-) while the pause menu's Camera Mode (0x800C160C bit 0x40) is Passive; Active swings it behind
// Buzz instead. Once the right stick is pushed, the update runs with Camera Mode Passive and the stick adds that
// turn scaled by the look camera's own stick curve (0x80066328: x*x >> 22, under 9 is none), until L2/R2, a
// scripted camera, the attract demo or another level hand it back. Passive's own recentre after standing still
// stays. Retail has no player tilt: the orbit elevation +0x2E is the obstacle avoidance's, so the stick's y is unused.
// The mouse and the drag are a distance: they add their own turn the same way, whatever the stick's setting.
class StickCamera {
public:
  void install(Core &core);

private:
  static void updateOverride(Core *core);
  void update(Core &core);
  // Whether the player holds the camera this update, and the turn it adds.
  bool take(Core &core);

  bool held_ = false;
  std::uint32_t level_ = 0;
  psx::input::MouseTurn mouse_;
  // The turn below one yaw unit, in 1/256 units.
  std::int32_t carry_ = 0;
};

// PSXPORT_TS2_RIGHT_STICK_CAMERA, on by default; off in a comparison run.
const psx::game::TitleIntSetting &rightStickCameraSetting();

} // namespace ts2
