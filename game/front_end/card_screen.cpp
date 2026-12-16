#include "front_end/card_screen.h"

#include "core.h"
#include "execution_exit.h"
#include "native_dispatch.h"

#include <cstdint>

namespace ts2 {
namespace {

// The screen's per-field text flush; the card screen calls it at the end of each loop iteration.
constexpr std::uint32_t kFlushText = 0x800E21A4u;

// The opening loop shows "please wait" until $s4, the fields it has run, reaches 0x18; the card is listed after it.
constexpr std::uint32_t kPleaseWaitReturn = 0x800DF04Cu;
constexpr unsigned kS4 = 20;
constexpr std::int32_t kPleaseWaitFields = 0x18;

// The main loop's step counter: a confirmed load or save counts it up a field at a time and reads or writes the
// card at step 10 ("now loading/saving" before it); after a format it writes the save at step 0x6E ("now saving"
// from 0x66).
constexpr std::uint32_t kLoopReturn = 0x800E1050u;
constexpr std::uint32_t kStep = 0x800E5450u;
constexpr std::int32_t kCardStep = 10;
constexpr std::int32_t kSavingShown = 0x66;
constexpr std::int32_t kFormattedSaveStep = 0x6E;

void flushText(Core *core) {
  const std::uint32_t returnAddress = core->r[31];
  psx::cpu::callOriginalToReturn(*core, kFlushText, psx::cpu::ExecutionBudget::currentTurn(*core), "card screen text");
  if (returnAddress == kPleaseWaitReturn) {
    if (static_cast<std::int32_t>(core->r[kS4]) < kPleaseWaitFields) {
      core->r[kS4] = kPleaseWaitFields;
    }
    return;
  }
  if (returnAddress != kLoopReturn) {
    return;
  }
  // The next iteration's count reaches the card step.
  const auto step = static_cast<std::int32_t>(core->mem_r32(kStep));
  if (step >= 1 && step < kCardStep - 1) {
    core->mem_w32(kStep, kCardStep - 1);
  } else if (step >= kSavingShown && step < kFormattedSaveStep - 1) {
    core->mem_w32(kStep, kFormattedSaveStep - 1);
  }
}

} // namespace

void CardScreen::install(Core &core) {
  psx::cpu::installNativeOverride(core, kFlushText, "card-screen-text", &flushText);
}

} // namespace ts2
