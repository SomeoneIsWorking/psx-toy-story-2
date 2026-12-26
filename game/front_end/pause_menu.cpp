#include "front_end/pause_menu.h"

#include "core.h"
#include "execution/guest_execution.h"
#include "frame/draw_replay.h"
#include "input_binding.h"
#include "native_dispatch.h"
#include "options/game_options.h"

#include <array>
#include <cstdint>
#include <string_view>

namespace ts2::pause_menu {
namespace {

constexpr std::uint32_t kUpdate = 0x800742C4u;
constexpr std::uint32_t kPlaySound = 0x80072C7Cu;
constexpr std::uint32_t kChooseSound = 0x3Du;

constexpr std::uint32_t kPaused = 0x800A10F4u; // the update is the orbit one, with the menu
constexpr std::uint32_t kPage = 0x800A1624u;   // s16
constexpr std::uint32_t kRow = 0x800A1564u;    // s16
constexpr std::uint16_t kMainPage = 0;
constexpr std::uint16_t kSecondPage = 4; // CONTINUE, EXIT GAME
constexpr std::uint16_t kExitGameRow = 1;
constexpr std::uint16_t kRetailExitLevelRow = 3;

constexpr std::uint32_t kPadPressed = 0x800A1480u;
constexpr std::uint32_t kPadPrevious = 0x800A11E4u;
constexpr std::uint16_t kConfirm = 0x4000u;

enum class Row : std::uint16_t { Continue, Options, ExitLevel, ExitGame };

struct Name {
  std::uint32_t at;
  std::string_view text;
};
// "camera mode", "volume control" and "exit level" in the program; each new name is no longer than the one it covers.
constexpr std::array kNames{
    Name{0x8009C4D0u, "options"}, Name{0x8009C4FCu, "exit level"}, Name{0x8009C4B4u, "exit game"}};

void choose(Core &core, std::uint16_t page, std::uint16_t row) {
  core.mem_w16(kPage, page);
  core.mem_w16(kRow, row);
}

void update(Core *core) {
  Core &c = *core;
  if (replaying(c)) {
    return; // an in-between draws the page as it stands
  }
  const bool confirmed = (c.mem_r16(kPadPressed) & ~c.mem_r16(kPadPrevious) & kConfirm) != 0;
  if (confirmed && c.mem_r16(kPage) == kMainPage) {
    switch (static_cast<Row>(c.mem_r16(kRow))) {
    case Row::Continue:
      break;
    case Row::Options: {
      const GuestRegisters registers(c);
      const std::array<std::uint32_t, 2> sound{kChooseSound, 0};
      callGuestToReturn(c, {kPlaySound, kUpdate, sound, std::nullopt, "pause menu"});
      game_options::open(c);
      return;
    }
    case Row::ExitLevel:
      choose(c, kMainPage, kRetailExitLevelRow);
      break;
    case Row::ExitGame:
      choose(c, kSecondPage, kExitGameRow);
      break;
    }
  }
  psx::cpu::callOriginalToReturn(c, kUpdate, psx::cpu::ExecutionBudget::currentTurn(c), "pause menu");
}

} // namespace

void install(Core &core) {
  psx::cpu::installNativeOverride(core, kUpdate, "pause-menu", update);
}

bool isOpen(Core &core) {
  return core.mem_r32(kPaused) != 0;
}

psx::input::EscapeStep escapeStep(Core &core) {
  return psx::input::EscapeStep::back(core.mem_r16(kPage) == kMainPage ? psx::input::kButtonStart
                                                                       : psx::input::kButtonTriangle);
}

void nameRows(Core &core) {
  if (core.mem_r8(kNames.front().at) == static_cast<std::uint8_t>(kNames.front().text.front())) {
    return;
  }
  for (const Name &name : kNames) {
    std::uint32_t at = name.at;
    for (const char letter : name.text) {
      core.mem_w8(at++, static_cast<std::uint8_t>(letter));
    }
    core.mem_w8(at, 0);
  }
}

} // namespace ts2::pause_menu
