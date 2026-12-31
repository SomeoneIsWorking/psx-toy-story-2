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
#include <string_view>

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

constexpr std::uint32_t kFirstRowY = 0x78;
constexpr std::uint32_t kHintY = 0xD2;
constexpr std::int32_t kConfirmGraceFields = 0x1F;
constexpr std::int32_t kExitCountdown = 0x17;

constexpr std::uint32_t kStartLabel = 0x800E2648u;
constexpr std::uint32_t kOptionsLabel = 0x800E2654u;
constexpr std::uint32_t kMemoryCardLabel = 0x800E265Cu;
constexpr std::uint32_t kContinueLabel = 0x800E2668u;
constexpr std::uint32_t kMovieViewerLabel = 0x800E2678u;
constexpr std::uint32_t kHintLabel = 0x800E2688u;

constexpr std::uint32_t kGameInMemory = 0x800A1420u; // the console's first row reads CONTINUE GAME while set

// Drawn from the stack: the overlay has no such text.
constexpr std::string_view kQuitLabel = "quit game";
constexpr std::uint32_t kQuitLabelRoom = 16;
static_assert(kQuitLabel.size() < kQuitLabelRoom);

constexpr std::uint32_t kStartEvent = 2;
constexpr std::uint32_t kSavesEvent = 4;
constexpr std::uint32_t kMoviesEvent = 5;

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

TitleMenu::Row TitleMenu::firstRow() const {
  return leadsWithContinue_ ? Row::resume : Row::start;
}

std::int32_t TitleMenu::rowCount() const {
  return static_cast<std::int32_t>(Row::quit) - static_cast<std::int32_t>(firstRow()) + 1;
}

// The rows share the span down to the hint, so they stay under the logo's tagline and clear of the hint.
std::uint32_t TitleMenu::rowStep() const {
  return (kHintY - kFirstRowY) / static_cast<std::uint32_t>(rowCount());
}

std::uint32_t TitleMenu::lastRowY() const {
  return kFirstRowY + rowStep() * static_cast<std::uint32_t>(rowCount() - 1);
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
  leadsWithContinue_ = core.mem_r32(kGameInMemory) != 0 || session(core).autosave.hasContinue(core);
  call(core, kScreenReset);
  call(core, kShowGraphic, {4});
  call(core, kSetMusic, {0x13});
  fields_ = 0;
  row_ = 0;
  cursorY_ = static_cast<std::int32_t>(kFirstRowY);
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
      sound(0);
      choose(core, static_cast<Row>(static_cast<std::int32_t>(firstRow()) + row_));
    }
    if (!confirmed && (pad & kDown) != 0 && (previous & kDown) == 0 &&
        targetY_ < static_cast<std::int32_t>(lastRowY())) {
      targetY_ += rowStep();
      ++row_;
      sound(1);
    }
    if (!confirmed && (pad & kUp) != 0 && (previous & kUp) == 0 && targetY_ > static_cast<std::int32_t>(kFirstRowY)) {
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

void TitleMenu::choose(Core &core, Row row) {
  const auto leave = [&core](std::uint32_t event) {
    core.mem_w32(kEvent, event);
    core.mem_w32(kExitFields, kExitCountdown);
    call(core, kFade, {0, 0, 0, 0xC});
  };
  switch (row) {
  case Row::resume:
    if (core.mem_r32(kGameInMemory) == 0 && !session(core).autosave.continueNewest(core)) {
      lucent::warn("ts2-autosave", "CONTINUE GAME chosen but the newest copy could not be loaded");
    }
    leave(kStartEvent);
    return;
  case Row::start:
    session(core).autosave.newGame(core);
    leave(kStartEvent);
    return;
  case Row::options:
    fields_ = kConfirmGraceFields;
    game_options::open(core);
    return;
  case Row::saves:
    leave(kSavesEvent);
    return;
  case Row::movies:
    leave(kMoviesEvent);
    return;
  case Row::quit:
    core.game->hostInput.requestQuit();
    return;
  }
}

void TitleMenu::drawQuit(Core &core, std::uint32_t y) {
  const std::uint32_t text = core.r[29] - kQuitLabelRoom;
  core.r[29] = text;
  for (std::uint32_t i = 0; i != kQuitLabelRoom; ++i) {
    core.mem_w8(text + i, i < kQuitLabel.size() ? static_cast<std::uint8_t>(kQuitLabel[i]) : 0u);
  }
  call(core, kDrawText, {y, text, 0x80});
  core.r[29] = text + kQuitLabelRoom;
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
  std::uint32_t y = kFirstRowY;
  for (std::int32_t row = 0; row != rowCount(); ++row) {
    switch (static_cast<Row>(static_cast<std::int32_t>(firstRow()) + row)) {
    case Row::resume:
      call(core, kDrawText, {y, kContinueLabel, 0x80});
      break;
    case Row::start:
      call(core, kDrawText, {y, kStartLabel, 0x80});
      break;
    case Row::options:
      call(core, kDrawText, {y, kOptionsLabel, 0x80});
      break;
    case Row::saves:
      call(core, kDrawText, {y, kMemoryCardLabel, 0x80});
      break;
    case Row::movies:
      call(core, kDrawText, {y, kMovieViewerLabel, 0x80});
      break;
    case Row::quit:
      drawQuit(core, y);
      break;
    }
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
