#include "camera/stick_camera.h"

#include "camera/camera_facts.h"
#include "camera_stick.h"
#include "core.h"
#include "enhancement_gate.h"
#include "frame/draw_replay.h"
#include "frame/frame_cut.h"
#include "game.h"
#include "input/pad_owner.h"
#include "native_dispatch.h"
#include "runtime/session.h"

#include <array>
#include <cstdlib>

namespace ts2 {
namespace {

psx::config::Var<long> cvRightStickCamera("PSXPORT_TS2_RIGHT_STICK_CAMERA", 1, psx::config::kSaved);
const psx::config::Registration kRegistration{cvRightStickCamera};

const std::array<const char *, 2> kOffOn{"Off", "On"};
const psx::game::TitleIntSetting kSetting{.id = "right_stick_camera",
                                          .label = "Right-stick camera",
                                          .unit = "",
                                          .var = &cvRightStickCamera,
                                          .range = {.min = 0, .max = 1, .step = 1},
                                          .labels = kOffOn};

constexpr std::uint32_t kTargetUpdate = 0x80067440u;
constexpr std::uint32_t kOrbitYaw = 0x800BA070u;   // follow camera 0x800BA048 + 0x28
constexpr std::uint32_t kCameraMode = 0x800C160Cu; // byte; bit 0x40 Active, clear Passive
constexpr std::uint8_t kCameraModeActive = 0x40u;
constexpr std::uint32_t kGameButtons = 0x800A15BCu; // active high
constexpr std::uint16_t kButtonL2 = 0x0100u;
constexpr std::uint16_t kButtonR2 = 0x0200u;
constexpr std::uint16_t kButtonsL2R2 = kButtonL2 | kButtonR2;
constexpr std::uint32_t kFieldsPerFrame = 0x800A1174u;
constexpr std::uint32_t kIdleFields = 0x800A132Cu; // gp+0x654: past 0xEF Passive recentres
constexpr std::int32_t kIdleAfterTurn = 0x42;      // what an L2/R2 turn stores
constexpr std::uint32_t kTurnBlocks = 0x800A13D0u; // gp+0x6F8: bits 9 block L2, bits 10 block R2 while moving
constexpr std::uint32_t kDemoPlayback = 0x800A120Cu;
// The L2/R2 turn per field, in 4096ths of a turn.
constexpr std::int32_t kTurnPerField = 16;
// 0x80066328's stick strength: x*x >> 22 (0x100 at full tilt), under 9 none.
constexpr int kStrengthShift = 22;
constexpr std::int32_t kStrengthMin = 9;
constexpr std::int32_t kStrengthFull = 0x100;

// Active turns left with L2 and Passive turns right with it. The port's Turn Camera Left and Right are L2 and R2, so
// Passive gets them the other way round.
std::uint16_t turnedAsNamed(std::uint16_t buttons, std::uint8_t mode) {
  if ((mode & kCameraModeActive) != 0) {
    return buttons;
  }
  return static_cast<std::uint16_t>((buttons & ~kButtonsL2R2) | ((buttons & kButtonL2) != 0 ? kButtonR2 : 0u) |
                                    ((buttons & kButtonR2) != 0 ? kButtonL2 : 0u));
}

// 0x80067440's moving branch, the one that honours kTurnBlocks: Buzz not standing still on the ground.
bool moving(Core &core) {
  const auto still = [&core](std::uint32_t word) {
    return std::abs(static_cast<std::int32_t>(core.mem_r32(word))) < 4;
  };
  const bool standing =
      still(0x800B21F0u) && still(0x800B21F8u) && core.mem_r32(0x800A10A0u) == 0 && core.mem_r16(0x800B2224u) != 0;
  const bool hanging = static_cast<std::int32_t>(core.mem_r32(0x800A1244u)) > 0 && core.mem_r16s(0x800B2218u) == 0xF;
  return !standing && !hanging;
}

} // namespace

const psx::game::TitleIntSetting &rightStickCameraSetting() {
  return kSetting;
}

void StickCamera::install(Core &core) {
  psx::cpu::installNativeOverride(core, kTargetUpdate, "stick-camera-follow-target", updateOverride);
}

void StickCamera::updateOverride(Core *core) {
  session(*core).stickCamera.update(*core);
}

bool StickCamera::take(Core &core) {
  const std::uint32_t level = core.mem_r32(FrameCut::kLevelId);
  const bool handedBack = (core.mem_r16(FrameCut::kCameraSource) & 1u) != 0 || core.mem_r32(kDemoPlayback) == 1u ||
                          (core.mem_r16(kGameButtons) & kButtonsL2R2) != 0;
  if (handedBack || level != level_) {
    held_ = false;
    carry_ = 0;
  }
  const auto x = static_cast<std::int32_t>(
      psx::input::cameraLookFrom({.x = static_cast<double>(PadOwner::rightStickX(core)), .y = 0.0}).x);
  std::int32_t strength = psx::config::enh_int(cvRightStickCamera) != 0 ? (x * x) >> kStrengthShift : 0;
  strength = strength < kStrengthMin ? 0 : strength;
  const std::int32_t mouse = mouse_.take(core.game->pad.mouseLook(), camera::kMouseStepsPerCount).x;
  if (handedBack || (strength == 0 && mouse == 0)) {
    return held_;
  }
  held_ = true;
  level_ = level;
  // The rising yaw looks right.
  const std::int32_t sign = (strength != 0 ? x : mouse) > 0 ? 1 : -1;
  if ((core.mem_r32(kTurnBlocks) & (sign > 0 ? 9u : 10u)) != 0 && moving(core)) {
    return true;
  }
  const auto fields = static_cast<std::int32_t>(core.mem_r32(kFieldsPerFrame));
  carry_ += sign * kTurnPerField * fields * strength;
  const std::int32_t whole = carry_ / kStrengthFull;
  carry_ -= whole * kStrengthFull;
  const std::int32_t units = whole + mouse;
  core.mem_w16(kOrbitYaw, static_cast<std::uint16_t>((core.mem_r16(kOrbitYaw) + units) & 0xFFFu));
  core.mem_w32(kIdleFields, static_cast<std::uint32_t>(kIdleAfterTurn));
  return true;
}

void StickCamera::update(Core &core) {
  const auto original = [&core] {
    psx::cpu::callOriginalToReturn(
        core, kTargetUpdate, psx::cpu::ExecutionBudget::currentTurn(core), "follow camera target");
  };
  if (replaying(core)) {
    original();
    return;
  }
  const std::uint8_t mode = core.mem_r8(kCameraMode);
  if (session(core).shoulderAim.owns()) {
    // It has the stick and the mouse, and set the orbit behind Buzz.
    held_ = true;
    level_ = core.mem_r32(FrameCut::kLevelId);
    core.mem_w8(kCameraMode, static_cast<std::uint8_t>(mode & ~kCameraModeActive));
    core.mem_w32(kIdleFields, static_cast<std::uint32_t>(kIdleAfterTurn));
    original();
    core.mem_w8(kCameraMode, static_cast<std::uint8_t>(core.mem_r8(kCameraMode) | (mode & kCameraModeActive)));
    return;
  }
  if (ShoulderAim &aim = session(core).shoulderAim; aim.restsAside()) {
    if (moving(core)) {
      aim.leavesAside();
    } else {
      core.mem_w32(kIdleFields, static_cast<std::uint32_t>(kIdleAfterTurn)); // or it swings behind him, into the wall
    }
  }
  if (!take(core)) {
    const std::uint16_t buttons = core.mem_r16(kGameButtons);
    core.mem_w16(kGameButtons, turnedAsNamed(buttons, mode));
    original();
    core.mem_w16(kGameButtons, buttons);
    return;
  }
  core.mem_w8(kCameraMode, static_cast<std::uint8_t>(mode & ~kCameraModeActive));
  original();
  core.mem_w8(kCameraMode, static_cast<std::uint8_t>(core.mem_r8(kCameraMode) | (mode & kCameraModeActive)));
}

} // namespace ts2
