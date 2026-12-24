#include "front_end/title_menu.h"

#include "boot/graphics_sync.h"
#include "core.h"
#include "execution/guest_execution.h"
#include "execution_control.h"
#include "execution_exit.h"
#include "game.h"
#include "native_dispatch.h"
#include "options/game_options.h"
#include "runtime/session.h"
#include "save/autosave.h"

#include <array>
#include <cstdlib>
#include <lucent/log.h>
#include <optional>

namespace ts2 {
namespace {

constexpr std::uint32_t kMenu = 0x800D7D78u;
constexpr std::uint32_t kScreenReset = 0x800D6614u;
constexpr std::uint32_t kShowGraphic = 0x8003D084u;
constexpr std::uint32_t kSetMusic = 0x80082CF8u;
constexpr std::uint32_t kAdvanceFrame = 0x800775CCu;
constexpr std::uint32_t kPlaySound = 0x8007F4F8u;
constexpr std::uint32_t kFade = 0x80077598u;
constexpr std::uint32_t kDrawCursor = 0x80046078u;
constexpr std::uint32_t kDrawText = 0x800D68E4u;
constexpr std::uint32_t kFlushDraw = 0x80046A88u;
constexpr std::uint32_t kReleaseMenu = 0x8008214Cu;

constexpr std::uint32_t kElapsedFields = 0x800A1174u;
constexpr std::uint32_t kPadPressed = 0x800A1480u;
constexpr std::uint32_t kPadPrevious = 0x800A11E4u;
constexpr std::uint32_t kIdleTimeout = 0x800C166Cu; // negative: the menu never times out
constexpr std::uint32_t kEvent = 0x800E543Cu;       // 0 while choosing, then the event the menu returns
constexpr std::uint32_t kExitFields = 0x800E5468u;  // fade countdown once an event is chosen

constexpr std::uint16_t kSelect = 0x0001u;
constexpr std::uint16_t kUp = 0x0010u;
constexpr std::uint16_t kDown = 0x0040u;
constexpr std::uint16_t kConfirm = 0x4000u;

constexpr std::uint32_t kRetailFirstRowY = 0x78;
constexpr std::uint32_t kRowStep = 0x14;
constexpr std::uint32_t kHintY = 0xD2;
constexpr std::int32_t kConfirmGraceFields = 0x1F;
constexpr std::int32_t kExitCountdown = 0x17;

constexpr std::uint32_t kStartLabel = 0x800E2648u;
constexpr std::uint32_t kOptionsLabel = 0x800E2654u;
constexpr std::uint32_t kMemoryCardLabel = 0x800E265Cu;
constexpr std::uint32_t kContinueLabel = 0x800E2668u;
constexpr std::uint32_t kMovieViewerLabel = 0x800E2678u;
constexpr std::uint32_t kHintLabel = 0x800E2688u;

constexpr std::uint32_t kStartingGameFlag = 0x800A1420u; // a load already made the first row CONTINUE GAME

struct Row {
  std::uint32_t label;
  std::uint32_t event;
};

constexpr std::uint32_t kOptionsEvent = 3;

// The retail rows, top to bottom; the Continue row goes in front of them.
constexpr std::array kRetailRows{
    Row{kStartLabel, 2}, Row{kOptionsLabel, kOptionsEvent}, Row{kMemoryCardLabel, 4}, Row{kMovieViewerLabel, 5}};
constexpr Row kContinueRow{kContinueLabel, 2};

void call(Core &core, std::uint32_t address, const std::array<std::uint32_t, 4> &arguments = {}) {
  callGuestToReturn(core, {address, kMenu, arguments, std::nullopt, "title menu"});
}

void menuOverride(Core *core) {
  session(*core).titleMenu.enter(*core);
}

} // namespace

void TitleMenu::install(Core &core) {
  phase_ = Phase::idle;
  psx::cpu::installNativeOverride(core, kMenu, "title-menu", menuOverride);
}

// With the Continue row the five rows share the span from the retail first row down to the hint evenly, so they stay
// under the logo's tagline and clear of the hint.
std::uint32_t TitleMenu::rowStep() const {
  return leadsWithContinue_ ? (kHintY - kRetailFirstRowY) / (kRetailRows.size() + 1) : kRowStep;
}

std::uint32_t TitleMenu::firstRowY() const {
  return kRetailFirstRowY;
}

std::uint32_t TitleMenu::lastRowY() const {
  return kRetailFirstRowY + rowStep() * (kRetailRows.size() - (leadsWithContinue_ ? 0 : 1));
}

void TitleMenu::enter(Core &core) {
  if (!session(core).yieldAtFieldBarrier) {
    lucent::error("ts2-frame", "title menu 0x{:08X} entered outside a field-spanning call", kMenu);
    std::abort();
  }
  std::optional<std::uint32_t> returned;
  {
    const GuestRegisters registers(core);
    if (phase_ != Phase::idle) {
      returned = field(core);
    } else {
      begin(core);
    }
  }
  if (returned) {
    core.r[2] = *returned;
  }
}

void TitleMenu::begin(Core &core) {
  leadsWithContinue_ = session(core).autosave.hasContinue(core);
  call(core, kScreenReset);
  call(core, kShowGraphic, {4});
  call(core, kSetMusic, {0x13});
  fields_ = 0;
  row_ = 0;
  cursorY_ = static_cast<std::int32_t>(firstRowY());
  targetY_ = cursorY_;
  yieldField(core);
}

// One pass of the retail loop after its barrier 0x8003FA68(1).
std::optional<std::uint32_t> TitleMenu::field(Core &core) {
  call(core, kAdvanceFrame);
  const auto elapsed = static_cast<std::int32_t>(core.mem_r32(kElapsedFields));
  auto exitFields = static_cast<std::int32_t>(core.mem_r32(kExitFields));
  if (exitFields > 0) {
    exitFields -= elapsed;
    if (exitFields < 1) {
      exitFields = 0;
    }
    core.mem_w32(kExitFields, static_cast<std::uint32_t>(exitFields));
  }
  if (!core.game->rml_overlay.visible()) { // the demo waits while the port's menu is open
    fields_ += elapsed;
  }

  const std::uint16_t pad = core.mem_r16(kPadPressed);
  const std::uint16_t previous = core.mem_r16(kPadPrevious);
  const auto sound = [&](std::uint32_t id) {
    call(core, kPlaySound, {id, 0x1200, 0x50, 0x50});
  };
  if (core.mem_r32(kEvent) == 0 && cursorY_ == targetY_) {
    const bool confirmed = (pad & kConfirm) != 0 && (previous & kConfirm) == 0 && fields_ >= kConfirmGraceFields;
    if (confirmed) {
      const Row &row =
          leadsWithContinue_ && row_ == 0 ? kContinueRow : kRetailRows[row_ - (leadsWithContinue_ ? 1 : 0)];
      if (leadsWithContinue_ && row_ == 0 && !session(core).autosave.continueNewest(core)) {
        lucent::warn("ts2-autosave", "CONTINUE GAME chosen but the newest copy could not be loaded");
      }
      sound(0);
      if (row.event == kOptionsEvent) {
        fields_ = kConfirmGraceFields;
        game_options::open(core);
      } else {
        core.mem_w32(kEvent, row.event);
        core.mem_w32(kExitFields, kExitCountdown);
        call(core, kFade, {0, 0, 0, 0xC});
      }
    }
    if (!confirmed && (pad & kDown) != 0 && (previous & kDown) == 0 &&
        targetY_ < static_cast<std::int32_t>(lastRowY())) {
      targetY_ += rowStep();
      ++row_;
      sound(1);
    }
    if (!confirmed && (pad & kUp) != 0 && (previous & kUp) == 0 && targetY_ > static_cast<std::int32_t>(firstRowY())) {
      targetY_ -= rowStep();
      --row_;
      sound(1);
    }
  }

  if (cursorY_ < targetY_) {
    cursorY_ += elapsed * 2;
    if (cursorY_ >= targetY_) {
      cursorY_ = targetY_;
    }
  } else if (targetY_ < cursorY_) {
    cursorY_ -= elapsed * 2;
    if (cursorY_ <= targetY_) {
      cursorY_ = targetY_;
    }
  }

  std::uint32_t pulse = static_cast<std::uint32_t>(fields_) & 0x3F;
  if (pulse > 0x1F) {
    pulse = 0x3F - pulse;
  }
  drawRows(core, (pulse & 0x3F) << 2);
  call(core, kFlushDraw);

  const auto idleTimeout = static_cast<std::int32_t>(core.mem_r32(kIdleTimeout));
  const bool keepGoing = idleTimeout < 0 || ((pad & kSelect) == 0 && fields_ < idleTimeout);
  if (!keepGoing && core.mem_r32(kEvent) == 0) {
    core.mem_w32(kEvent, 1);
    core.mem_w32(kExitFields, kExitCountdown);
    call(core, kFade, {0, 0, 0, 0xC});
  }
  if (core.mem_r32(kEvent) != 0 && core.mem_r32(kExitFields) == 0) {
    call(core, kReleaseMenu);
    phase_ = Phase::idle;
    return core.mem_r32(kEvent);
  }
  yieldField(core);
  return std::nullopt;
}

void TitleMenu::drawRows(Core &core, std::uint32_t pulse) {
  // 0x80046078 takes seven arguments; the last three are on the stack.
  const std::uint32_t frame = core.r[29] - 32;
  core.r[29] = frame;
  core.mem_w32(frame + 20, pulse);
  core.mem_w32(frame + 24, 0x80);
  for (const std::uint32_t x : {0x40u, 0xF0u}) {
    const std::array arguments{
        x, static_cast<std::uint32_t>(static_cast<std::int16_t>(cursorY_)), 0x3Eu, x == 0xF0u ? 1u : 0u};
    callGuestToReturn(core, {kDrawCursor, kMenu, arguments, pulse, "title menu"});
  }
  core.r[29] = frame + 32;
  std::uint32_t y = firstRowY();
  if (leadsWithContinue_) {
    call(core, kDrawText, {y, kContinueLabel, 0x80});
    y += rowStep();
  }
  for (const Row &row : kRetailRows) {
    const bool first = &row == &kRetailRows.front();
    const std::uint32_t label = first && core.mem_r32(kStartingGameFlag) != 0 ? kContinueLabel : row.label;
    call(core, kDrawText, {y, label, 0x80});
    y += rowStep();
  }
  call(core, kDrawText, {kHintY, kHintLabel, 0x80});
}

// The loop's barrier 0x8003FA68(1): publish the field, then end the host turn; the next turn re-enters here.
void TitleMenu::yieldField(Core &core) {
  publishFieldBarrier(core, 1);
  session(core).displayedAtBarrier = true;
  phase_ = Phase::atBarrier;
  psx::cpu::requestExecutionExit(
      core, psx::cpu::ExecutionResult{psx::cpu::ExecutionExitReason::FrameBoundary, kMenu, 0, "title menu field"});
}

} // namespace ts2
