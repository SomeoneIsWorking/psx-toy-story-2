#include "front_end/card_screen.h"

#include "core.h"
#include "execution_exit.h"
#include "game.h"
#include "memcard.h"
#include "native_dispatch.h"
#include "runtime/session.h"

#include <array>
#include <cstdint>
#include <ctime>
#include <optional>
#include <string>
#include <string_view>

namespace ts2 {
namespace {

// The screen's per-field text flush; the card screen calls it at the end of each loop iteration.
constexpr std::uint32_t kFlushText = 0x800E21A4u;
constexpr std::uint32_t kDrawText = 0x800E1984u; // (text, y, centre x), read as it is drawn

// The opening loop shows "please wait" until $s4, the fields it has run, reaches 0x18; the card is listed after it.
constexpr std::uint32_t kPleaseWaitReturn = 0x800DF04Cu;
constexpr unsigned kS4 = 20;
constexpr std::int32_t kPleaseWaitFields = 0x18;

// The main loop's step counter: 0 chooses a save, 1 asks to confirm it, and a confirmed load or save counts it up a
// field at a time and reads or writes the card at step 10 ("now loading/saving" before it); after a format it writes
// the save at step 0x6E ("now saving" from 0x66).
constexpr std::uint32_t kLoopReturn = 0x800E1050u;
constexpr std::uint32_t kStep = 0x800E5450u;
constexpr std::int32_t kConfirmStep = 1;
constexpr std::int32_t kCardStep = 10;
constexpr std::int32_t kSavingShown = 0x66;
constexpr std::int32_t kFormattedSaveStep = 0x6E;

constexpr std::uint32_t kMode = 0x800E544Cu;
constexpr std::int32_t kLoad = 1;
constexpr std::int32_t kSave = 2;
constexpr std::uint32_t kSelected = 0x800E5448u;

// The card's listing: how many files, how many free places after them, and for each its BIOS directory entry (the name
// first), whether it is this game's, and its header, 'E' for a free place.
constexpr std::uint32_t kListing = 0x800A1490u;
constexpr std::uint32_t kFiles = 8u;
constexpr std::uint32_t kFree = 0x10u;
constexpr std::uint32_t kIsOurs = 100u;
constexpr std::uint32_t kHeaders = 0x4224u;
constexpr std::uint32_t kHeaderBytes = 0x200u;
constexpr std::uint32_t kEntries = 0x8224u;
constexpr std::uint32_t kEntryBytes = 0x28u;
constexpr std::uint32_t kNameBytes = 20u;
constexpr std::uint8_t kFreePlace = 'E';

// Texts of the screen (BITS/MEMORY.BIN).
constexpr std::uint32_t kSlotLine = 0x800E2AFCu;          // Memory Card slot 1
constexpr std::uint32_t kOneBlock = 0x800E28B8u;          // 1 block used
constexpr std::uint32_t kBlocks = 0x800E28C8u;            // 00 blocks used, from its second digit below ten
constexpr std::uint32_t kEmpty = 0x800E28D8u;             // empty
constexpr std::uint32_t kNeedsBlock = 0x800E2938u;        // requires 1 block
constexpr std::uint32_t kFull = 0x800E294Cu;              // Memory Card is full
constexpr std::uint32_t kChecking = 0x800E2AB8u;          // checking new Memory Card
constexpr std::uint32_t kTitleRow = 0x800E265Cu;          // memory card, the title menu's row
constexpr std::string_view kTitleRowText = "saved games"; // as long as the row's own
// "please insert Memory Card" is never drawn, the port's card being always in; its bytes hold the port's texts.
constexpr std::uint32_t kPortText = 0x800E2A84u;
constexpr std::size_t kPortTextBytes = 28;

std::int32_t signedWord(Core &core, std::uint32_t at) {
  return static_cast<std::int32_t>(core.mem_r32(at));
}

bool freePlace(Core &core, std::uint32_t entry) {
  return core.mem_r8(core.mem_r32(kListing) + kHeaders + entry * kHeaderBytes) == kFreePlace;
}

std::optional<std::uint64_t> madeAt(Core &core, std::uint32_t entry) {
  const std::uint32_t at = core.mem_r32(kListing) + kEntries + entry * kEntryBytes;
  std::array<char, kNameBytes + 1> name{};
  core.readCString(at, name.data(), name.size());
  const int block = core.game->memcard.dirFind(name.data());
  return block > 0 ? core.game->memcard.writtenAt(block) : std::nullopt;
}

// The lettering has no colon.
std::string madeText(Core &core, std::uint32_t entry) {
  const std::optional<std::uint64_t> made = madeAt(core, entry);
  if (!made) {
    return {};
  }
  const auto seconds = static_cast<std::time_t>(*made);
  std::array<char, kPortTextBytes> text{};
  if (const std::tm *when = std::localtime(&seconds)) {
    std::strftime(text.data(), text.size(), "%d %b %Y  %H.%M", when);
  }
  return text.data();
}

// What stands for one of the screen's texts; empty draws nothing.
std::optional<std::string> wording(Core &core, std::uint32_t text) {
  switch (text) {
  case kSlotLine:
  case kNeedsBlock:
  case kChecking:
    return std::string{};
  case kOneBlock:
  case kBlocks:
  case kBlocks + 1u:
    return madeText(core, core.mem_r32(kSelected));
  case kEmpty:
    return "new save";
  case kFull:
    return "no room for a new save";
  default:
    return std::nullopt;
  }
}

void writeText(Core &core, std::uint32_t at, std::string_view text) {
  for (const char letter : text) {
    core.mem_w8(at++, static_cast<std::uint8_t>(letter));
  }
  core.mem_w8(at, 0);
}

// The save made last, and the first place for a new one.
std::uint32_t openingEntry(Core &core, std::int32_t mode) {
  const std::uint32_t listing = core.mem_r32(kListing);
  const std::uint32_t files = core.mem_r32(listing + kFiles);
  if (mode == kSave) {
    return core.mem_r32(listing + kFree) != 0u ? files : 0u;
  }
  std::uint32_t newest = 0;
  std::optional<std::uint64_t> latest;
  for (std::uint32_t entry = 0; entry != files; ++entry) {
    if (core.mem_r8(listing + kIsOurs + entry) != 1u) {
      continue;
    }
    const std::uint64_t made = madeAt(core, entry).value_or(0);
    if (!latest || made > *latest) {
      latest = made;
      newest = entry;
    }
  }
  return newest;
}

} // namespace

void CardScreen::drawText(Core *core) {
  if (const std::optional<std::string> words = wording(*core, core->r[4])) {
    if (words->empty()) {
      return;
    }
    writeText(*core, kPortText, *words);
    core->r[4] = kPortText;
  }
  psx::cpu::callOriginalToReturn(*core, kDrawText, psx::cpu::ExecutionBudget::currentTurn(*core), "card screen words");
}

void CardScreen::flushText(Core *core) {
  const std::uint32_t returnAddress = core->r[31];
  psx::cpu::callOriginalToReturn(*core, kFlushText, psx::cpu::ExecutionBudget::currentTurn(*core), "card screen text");
  CardScreen &self = session(*core).cardScreen;
  if (returnAddress == kPleaseWaitReturn) {
    self.shownMode_ = 0;
    if (static_cast<std::int32_t>(core->r[kS4]) < kPleaseWaitFields) {
      core->r[kS4] = kPleaseWaitFields;
    }
  } else if (returnAddress == kLoopReturn) {
    self.advance(*core);
  }
}

void CardScreen::advance(Core &core) {
  const std::int32_t mode = signedWord(core, kMode);
  const std::int32_t step = signedWord(core, kStep);
  // One new save stands for every free place.
  const std::uint32_t free = core.mem_r32(kListing) + kFree;
  if (signedWord(core, free) > 1) {
    core.mem_w32(free, 1);
  }
  if (mode != shownMode_ && step == 0 && (mode == kLoad || mode == kSave)) {
    core.mem_w32(kSelected, openingEntry(core, mode));
  }
  shownMode_ = mode;
  // Only writing over a save is asked about.
  const bool asks = step == kConfirmStep && mode == kSave && !freePlace(core, core.mem_r32(kSelected));
  // The next iteration's count reaches the card step.
  if (step >= kConfirmStep && step < kCardStep - 1 && !asks) {
    core.mem_w32(kStep, kCardStep - 1);
  } else if (step >= kSavingShown && step < kFormattedSaveStep - 1) {
    core.mem_w32(kStep, kFormattedSaveStep - 1);
  }
}

void CardScreen::install(Core &core) {
  writeText(core, kTitleRow, kTitleRowText);
  psx::cpu::installNativeOverride(core, kDrawText, "card-screen-words", &drawText);
  psx::cpu::installNativeOverride(core, kFlushText, "card-screen-text", &flushText);
}

} // namespace ts2
