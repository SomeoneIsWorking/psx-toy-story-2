#include "front_end/level_end_screen.h"

#include "boot/graphics_sync.h"
#include "core.h"
#include "execution/guest_execution.h"
#include "execution_control.h"
#include "execution_exit.h"
#include "native_dispatch.h"
#include "runtime/session.h"

#include <array>
#include <cstdlib>
#include <lucent/log.h>

namespace ts2 {
namespace {

constexpr std::uint32_t kScreen = 0x800412F0u;
constexpr std::uint32_t kGraphicsReset = 0x8003A218u;
constexpr std::uint32_t kLoadAssetSet = 0x8003FB0Cu;
constexpr std::uint32_t kFade = 0x80077598u;
constexpr std::uint32_t kSetMusic = 0x80082CF8u;
constexpr std::uint32_t kAdvanceFrame = 0x800775CCu;
constexpr std::uint32_t kFlushDraw = 0x80046A88u;
constexpr std::uint32_t kDrawPrompt = 0x80045C2Cu;
constexpr std::uint32_t kPlaySound = 0x80072C7Cu;
constexpr std::uint32_t kReleaseScreen = 0x8008214Cu;
constexpr std::uint32_t kGraphicsInit = 0x80039D9Cu;

constexpr std::uint32_t kLevelId = 0x800A16A8u;
constexpr std::uint32_t kElapsedFields = 0x800A1174u;
constexpr std::uint32_t kPadPressed = 0x800A1480u;
constexpr std::uint32_t kPadPrevious = 0x800A11E4u;
// gp-relative words.
constexpr std::uint32_t kFadeColourA = 8;
constexpr std::uint32_t kFadeColourB = 0xC;
constexpr std::uint32_t kSaveOffered = 0x744;

constexpr std::uint32_t kScreenAssetOffset = 0x20;
constexpr std::int32_t kFadeFields = 0x1C;
constexpr std::uint32_t kMusic = 0x15;
constexpr std::uint16_t kConfirm = 0x4000u;
constexpr std::uint32_t kPromptX = 0x20;
constexpr std::uint32_t kPromptY = 0xC0;
constexpr std::uint32_t kPromptShade = 0x80;
constexpr std::uint32_t kBlinkMask = 0x3F;
constexpr std::uint32_t kBlinkOn = 0x1F;
constexpr std::uint32_t kLeftBlack = 0xFFFF8000u;

void call(Core &core, std::uint32_t address, const std::array<std::uint32_t, 4> &arguments = {}) {
  callGuestToReturn(core, {address, kScreen, arguments, std::nullopt, "level end screen"});
}

// The screen's asset set decodes over many guest turns.
void callFinite(Core &core, std::uint32_t address, std::uint32_t a0 = 0) {
  const std::array arguments{a0};
  callFiniteGuestToReturn(
      core, {address, kScreen, arguments, std::nullopt, "level end screen"}, kFiniteInitializationSliceLimit);
}

void screenOverride(Core *core) {
  session(*core).levelEndScreen.enter(*core);
}

} // namespace

void LevelEndScreen::install(Core &core) {
  phase_ = Phase::idle;
  psx::cpu::installNativeOverride(core, kScreen, "level-end-screen", screenOverride);
}

void LevelEndScreen::enter(Core &core) {
  if (!session(core).yieldAtFieldBarrier) {
    lucent::error("ts2-frame", "level end screen 0x{:08X} entered outside a field-spanning call", kScreen);
    std::abort();
  }
  const GuestRegisters registers(core);
  const std::uint32_t gp = core.r[28];
  if (phase_ == Phase::idle) {
    levelId_ = core.mem_r32(kLevelId);
    core.mem_w32(kLevelId, levelId_ + kScreenAssetOffset);
    callFinite(core, kGraphicsReset);
    callFinite(core, kLoadAssetSet, core.mem_r32(kLevelId));
    core.mem_w32(gp + kFadeColourA, 0);
    core.mem_w32(gp + kFadeColourB, 0);
    call(core, kFade, {0x80, 0x80, 0x80, 0xC});
    call(core, kSetMusic, {kMusic});
    fields_ = kFadeFields;
    yieldField(core, Phase::fadingIn);
    return;
  }
  const auto elapsed = static_cast<std::int32_t>(core.mem_r32(kElapsedFields));
  if (phase_ == Phase::fadingIn) {
    fields_ -= elapsed;
    if (fields_ <= 0) {
      fields_ = 0;
    }
    call(core, kAdvanceFrame);
    call(core, kFlushDraw);
    if (fields_ != 0) {
      yieldField(core, Phase::fadingIn);
      return;
    }
    leaving_ = false;
    blink_ = 0;
    fields_ = kFadeFields;
    core.mem_w32(gp + kFadeColourA, 0);
    core.mem_w32(gp + kFadeColourB, 0);
    yieldField(core, Phase::waiting);
    return;
  }
  call(core, kAdvanceFrame);
  if (leaving_) {
    fields_ -= elapsed;
    if (fields_ <= 0) {
      fields_ = 0;
    }
  }
  const bool confirmed = (core.mem_r16(kPadPressed) & kConfirm) != 0 && (core.mem_r16(kPadPrevious) & kConfirm) == 0;
  if (confirmed && !leaving_) {
    call(core, kFade, {0, 0, 0, 0xC});
    leaving_ = true;
    call(core, kPlaySound, {7, 0});
  }
  blink_ = (blink_ + static_cast<std::uint32_t>(elapsed)) & kBlinkMask;
  if (blink_ >= kBlinkOn) {
    call(core, kDrawPrompt, {kPromptX, kPromptY, kPromptShade, 0});
  }
  call(core, kFlushDraw);
  if (fields_ != 0) {
    yieldField(core, Phase::waiting);
    return;
  }
  call(core, kReleaseScreen);
  call(core, kGraphicsInit);
  core.mem_w32(gp + kFadeColourA, kLeftBlack);
  core.mem_w32(gp + kFadeColourB, kLeftBlack);
  core.mem_w32(gp + kSaveOffered, 1);
  core.mem_w32(kLevelId, levelId_);
  phase_ = Phase::idle;
}

// The inlined barrier: publish the field, then end the host turn; the next turn re-enters here.
void LevelEndScreen::yieldField(Core &core, Phase next) {
  publishFieldBarrier(core, 1);
  session(core).displayedAtBarrier = true;
  phase_ = next;
  psx::cpu::requestExecutionExit(
      core,
      psx::cpu::ExecutionResult{psx::cpu::ExecutionExitReason::FrameBoundary, kScreen, 0, "level end screen field"});
}

} // namespace ts2
