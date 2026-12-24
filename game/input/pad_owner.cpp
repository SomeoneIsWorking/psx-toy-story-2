#include "input/pad_owner.h"

#include "camera/camera_facts.h"
#include "camera_stick.h"
#include "core.h"
#include "execution/guest_execution.h"
#include "game.h"
#include "host_input.h"
#include "native_dispatch.h"
#include "runtime/session.h"

#include <cstdlib>
#include <lucent/log.h>

namespace ts2 {
namespace {

// libpad (VBlank-driven) is neither initialized nor polled.
constexpr uint32_t kPadSlot0 = PadOwner::kSlot0Buffer;
constexpr uint32_t kDeferredDisplayRequest = 0x800A10F8u;
constexpr uint32_t kControllerSetup = 0x800C160Cu; // MemoryFlags: bits 0-5 pick a row of 0x8009D61C
constexpr uint8_t kSetupBits = 0x3Fu;
constexpr uint32_t kPadEnabled = 0x800A109Cu;         // gp+0x3c4
constexpr uint32_t kPadKind = 0x800A0CF4u;            // gp+0x1c
constexpr uint32_t kAnalogPacket = 0x800A10B0u;       // gp+0x3d8
constexpr uint32_t kActuatorCount = 0x800A14A8u;      // gp+0x7d0
constexpr uint32_t kDisconnectedFields = 0x800A1580u; // gp+0x8a8
constexpr uint32_t kStickSelect = 0x800A0CF8u;        // gp+0x20: bits 0-1 the x stick, 2-3 the y stick
constexpr uint32_t kStickX = 0x800A1314u;             // gp+0x63c
constexpr uint32_t kStickY = 0x800A1318u;             // gp+0x640
constexpr uint32_t kStickXThreshold = 0x800A1610u;    // gp+0x938
constexpr uint32_t kStickYThreshold = 0x800A1620u;    // gp+0x948
// The analog packet after the buttons: right x, right y, left x, left y.
constexpr uint32_t kRightX = kPadSlot0 + 4u;
constexpr uint32_t kRightY = kPadSlot0 + 5u;
constexpr uint32_t kLeftX = kPadSlot0 + 6u;
constexpr uint32_t kLeftY = kPadSlot0 + 7u;
// The 0x7x arm of 0x8003AC58: a stick past this reads as its direction.
constexpr int32_t kAnalogThreshold = 0x2BC0;
constexpr int32_t kStickFullNegative = -0x7FFF;
constexpr int32_t kStickFullPositive = 0x7FFF;

int32_t stickAxis(Core &core, uint32_t byte) {
  return (static_cast<int32_t>(core.mem_r8(byte)) - 0x80) * 0x100;
}

// x from the stick its select bits name; select 2 takes whichever stick is pushed past the threshold.
void selectX(Core &core) {
  const uint16_t select = core.mem_r16(kStickSelect);
  const uint16_t which = select & 3u;
  if (which != 2u) {
    core.mem_w32(kStickX, static_cast<uint32_t>(stickAxis(core, which == 1u ? kRightX : kLeftX)));
    return;
  }
  const int32_t left = stickAxis(core, kLeftX);
  core.mem_w32(kStickX, static_cast<uint32_t>(left));
  if (left <= -kAnalogThreshold || left >= kAnalogThreshold) {
    core.mem_w16(kStickSelect, select & 0xCu);
    return;
  }
  const int32_t right = stickAxis(core, kRightX);
  core.mem_w32(kStickX, static_cast<uint32_t>(right));
  if (right > -kAnalogThreshold && right < kAnalogThreshold) {
    return;
  }
  core.mem_w16(kStickSelect, (select & 0xCu) | 1u);
}

// y, up positive, the same way through bits 2-3 and the y threshold.
void selectY(Core &core) {
  const uint16_t select = core.mem_r16(kStickSelect);
  const uint16_t which = select & 0xCu;
  const auto axis = [&core](uint32_t byte) {
    return (0x80 - static_cast<int32_t>(core.mem_r8(byte))) * 0x100;
  };
  if (which != 8u) {
    core.mem_w32(kStickY, static_cast<uint32_t>(axis(which == 4u ? kRightY : kLeftY)));
    return;
  }
  const auto threshold = static_cast<int32_t>(core.mem_r32(kStickYThreshold));
  const int32_t left = axis(kLeftY);
  core.mem_w32(kStickY, static_cast<uint32_t>(left));
  if (left <= -threshold || left >= threshold) {
    core.mem_w16(kStickSelect, select & 3u);
    return;
  }
  const int32_t right = axis(kRightY);
  core.mem_w32(kStickY, static_cast<uint32_t>(right));
  if (right > -threshold && right < threshold) {
    return;
  }
  core.mem_w16(kStickSelect, (select & 3u) | 4u);
}

// In the first-person view the right stick aims too, where retail reads only the left one, and pushing it up looks up;
// the left one's up looks down, as in the original.
void aimWithRightStick(Core &core) {
  const auto pushed = [&core](uint32_t axis) {
    return std::abs(static_cast<int32_t>(core.mem_r32(axis))) > kAnalogThreshold;
  };
  if (core.mem_r32(camera::kLookState) != camera::kLooking || pushed(kStickX) || pushed(kStickY)) {
    return;
  }
  const psx::input::CameraLook look =
      psx::input::cameraLookFrom({.x = static_cast<double>(stickAxis(core, kRightX)), .y = 0.0});
  core.mem_w32(kStickX, static_cast<uint32_t>(static_cast<int32_t>(look.x)));
  core.mem_w32(kStickY, static_cast<uint32_t>(stickAxis(core, kRightY)));
}

// The DualShock arm of 0x8003AC58: the stick values, their directions, and the buttons but L3 and R3, active high.
uint16_t decodeAnalog(Core &core) {
  core.mem_w16(kAnalogPacket, 1);
  core.mem_w32(kPadKind, 1);
  core.mem_w32(kStickXThreshold, static_cast<uint32_t>(kAnalogThreshold));
  core.mem_w32(kStickYThreshold, static_cast<uint32_t>(kAnalogThreshold));
  selectX(core);
  selectY(core);
  aimWithRightStick(core);
  const auto x = static_cast<int32_t>(core.mem_r32(kStickX));
  const auto y = static_cast<int32_t>(core.mem_r32(kStickY));
  uint16_t held = 0;
  held |= x < -kAnalogThreshold ? psx::input::kButtonLeft : 0u;
  held |= x > kAnalogThreshold ? psx::input::kButtonRight : 0u;
  held |= y < -kAnalogThreshold ? psx::input::kButtonDown : 0u;
  held |= y > kAnalogThreshold ? psx::input::kButtonUp : 0u;
  // A d-pad press is the stick at full tilt that way.
  const auto pressed = static_cast<uint16_t>(~core.mem_r16(kPadSlot0 + 2));
  const struct {
    uint16_t bit;
    uint32_t axis;
    int32_t value;
  } kDirections[] = {{psx::input::kButtonLeft, kStickX, kStickFullNegative},
                     {psx::input::kButtonRight, kStickX, kStickFullPositive},
                     {psx::input::kButtonUp, kStickY, kStickFullPositive},
                     {psx::input::kButtonDown, kStickY, kStickFullNegative}};
  for (const auto &direction : kDirections) {
    if ((pressed & direction.bit) != 0) {
      held |= direction.bit;
      core.mem_w32(direction.axis, static_cast<uint32_t>(direction.value));
    }
  }
  constexpr uint16_t kStickButtons = psx::input::kButtonL3 | psx::input::kButtonR3;
  return static_cast<uint16_t>(held | (pressed & ~kStickButtons & ~psx::input::kButtonDirections));
}

void initializeOverride(Core *core) {
  session(*core).pad.initialize(*core);
}

void shutdownOverride(Core *core) {
  session(*core).pad.shutdown(*core);
}

void decodeOverride(Core *core) {
  core->r[2] = session(*core).pad.decode(*core);
}

} // namespace

void PadOwner::initialize(Core &core) {
  // Retail waits fields and negotiates vibration/analog mode; the native producer exposes one digital pad.
  core.mem_w32(kDeferredDisplayRequest, 0);
  core.mem_w32(kPadKind, 0);
  core.mem_w16(kAnalogPacket, 0);
  core.mem_w32(kActuatorCount, 0);
  core.mem_w16(kDisconnectedFields, 0);
  core.mem_w16(kPadEnabled, 1);
}

void PadOwner::shutdown(Core &core) {
  // 0x8003EF78 brackets PadStopCom with four VSync calls. The host Pad outlives title display resets.
  core.mem_w32(kDeferredDisplayRequest, 0);
  core.mem_w16(kPadEnabled, 0);
}

uint16_t PadOwner::decode(Core &core) {
  const uint16_t held = decodeHeld(core);
  // What closed the port's menu is still down when the game gets its buttons back.
  if (core.game->rml_overlay.visible()) {
    spent_ = 0xFFFFu;
  }
  spent_ &= held;
  return static_cast<uint16_t>(held & ~spent_);
}

uint16_t PadOwner::decodeHeld(Core &core) {
  // CONFIGURE CONTROLLER swaps Fire, Jump and Spin (GameButtons' maker 0x800734DC). The port's Controls page is what
  // changes them, by name, so the game stays on the first setup.
  const uint8_t flags = core.mem_r8(kControllerSetup);
  if ((flags & kSetupBits) != 0) {
    core.mem_w8(kControllerSetup, static_cast<uint8_t>(flags & ~kSetupBits));
  }
  if (core.mem_r16(kPadEnabled) == 0) {
    return 0;
  }

  if (core.mem_r8(kPadSlot0) == 0xFFu) {
    const int32_t missing = core.mem_r16s(kDisconnectedFields);
    if (missing > 5) {
      core.mem_w32(kPadKind, 3);
      core.mem_w32(kActuatorCount, 0);
      return 0;
    }
    core.mem_w16(kDisconnectedFields, static_cast<uint16_t>(missing + 1));
    return 0;
  }

  core.mem_w16(kDisconnectedFields, 0);
  const uint8_t packetKind = core.mem_r8(kPadSlot0 + 1) & 0xF0u;
  if (packetKind == 0x70u) {
    return decodeAnalog(core);
  }
  if (packetKind != 0x40u) {
    lucent::error("ts2-pad",
                  "native pad producer emitted unsupported packet kind 0x{:02X} at 0x{:08X}",
                  packetKind,
                  kPadSlot0 + 1);
    std::abort();
  }

  core.mem_w32(kPadKind, 0);
  core.mem_w16(kAnalogPacket, 0);
  return static_cast<uint16_t>(~core.mem_r16(kPadSlot0 + 2));
}

int32_t PadOwner::rightStickX(Core &core) {
  if (core.mem_r8(kPadSlot0) == 0xFFu || (core.mem_r8(kPadSlot0 + 1) & 0xF0u) != 0x70u) {
    return 0;
  }
  return stickAxis(core, kRightX);
}

void PadOwner::install(Core &core) {
  psx::cpu::installNativeOverride(core, 0x8003EEF0u, "pad-init", initializeOverride);
  psx::cpu::installNativeOverride(core, 0x8003EF78u, "pad-shutdown", shutdownOverride);
  psx::cpu::installNativeOverride(core, 0x8003AC58u, "digital-pad-decode", decodeOverride);
}

} // namespace ts2
