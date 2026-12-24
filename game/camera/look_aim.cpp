#include "camera/look_aim.h"

#include "camera/camera_facts.h"
#include "core.h"
#include "game.h"

#include <algorithm>
#include <cstdlib>

namespace ts2 {
namespace {

constexpr std::uint32_t kBuzzYaw = 0x800B2196u;
// The follow camera 0x800BA048 while it looks: the pitch aimed at, then the pitch and yaw shown.
constexpr std::uint32_t kPitch = 0x800BA054u;
constexpr std::uint32_t kShownPitch = 0x800BA068u;
constexpr std::uint32_t kShownYaw = 0x800BA06Au;
constexpr std::uint32_t kLocked = 0x800A10CCu; // gp+0x3F4: the view holds the target R1 picked
constexpr std::int32_t kUnlockSteps = 8;       // a hand resting on the mouse does not let the target go
// The guest's own limits, on the pitch a quarter turn on.
constexpr std::int32_t kLowest = 200;
constexpr std::int32_t kHighest = 0x720;
constexpr std::int32_t kQuarter = 0x400;
constexpr std::int32_t kMask = 0xFFF;

void add(Core &core, std::uint32_t angle, std::int32_t steps) {
  core.mem_w16(angle, static_cast<std::uint16_t>((core.mem_r16(angle) + steps) & kMask));
}

} // namespace

void LookAim::turn(Core &core) {
  const psx::input::MouseSteps steps = turn_.take(core.game->pad.mouseLook(), camera::kMouseStepsPerCount);
  if (core.mem_r32(camera::kLookState) != camera::kLooking || (steps.x == 0 && steps.y == 0)) {
    return;
  }
  if (core.mem_r32(kLocked) != 0) {
    if (std::abs(steps.x) + std::abs(steps.y) < kUnlockSteps) {
      return;
    }
    core.mem_w32(kLocked, 0);
  }
  // A rising yaw looks right and a rising pitch looks down.
  add(core, kBuzzYaw, steps.x);
  add(core, kShownYaw, steps.x);
  const std::int32_t before = (static_cast<std::int32_t>(core.mem_r32(kPitch)) + kQuarter) & kMask;
  const std::int32_t after = std::clamp(before + steps.y, kLowest, kHighest);
  core.mem_w32(kPitch, static_cast<std::uint32_t>((after - kQuarter) & kMask));
  add(core, kShownPitch, after - before);
}

} // namespace ts2
