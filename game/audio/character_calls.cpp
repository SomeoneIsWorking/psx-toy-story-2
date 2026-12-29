#include "audio/character_calls.h"

#include "core.h"
#include "enhancement_gate.h"
#include "native_dispatch.h"
#include "runtime/session.h"

#include <lucent/log.h>

#include <algorithm>

namespace ts2::audio {
namespace {

enum Choice : long { kOriginal, kLessOften, kOnce, kNever };

psx::config::Var<long> cvCharacterCalls("PSXPORT_TS2_CHARACTER_CALLS", kOriginal, psx::config::kSaved);
const psx::config::Registration kRegistration{cvCharacterCalls};

const std::array<const char *, 4> kChoices{"As the original", "Less often", "Once", "Never"};
const psx::game::TitleIntSetting kSetting{.id = "character_calls",
                                          .label = "Characters call you",
                                          .unit = "",
                                          .var = &cvCharacterCalls,
                                          .range = {.min = kOriginal, .max = kNever, .step = 1},
                                          .labels = kChoices};

constexpr std::uint32_t kElapsedFields = 0x800A1174u;
constexpr std::uint32_t kPlayer = 0x800B2188u;
constexpr std::uint32_t kActorPool = 0x800C2EA0u;
constexpr std::uint32_t kActorStride = 0x98u;
// Opens an actor's message: actor, camera path, text, two angles, what follows.
constexpr std::uint32_t kOpenMessage = 0x80064B6Cu;

constexpr std::int32_t kLongWait = 20 * 60; // fields
// A call fades to nothing at 0x4B000 from the camera (0x800813A8); "close by" is about a quarter of that.
constexpr std::int64_t kCloseBy = 0x14000;

bool closeBy(Core &core, std::uint32_t actor) {
  std::int64_t squared = 0;
  for (std::uint32_t axis = 0; axis < 12u; axis += 4u) {
    const std::int64_t apart = static_cast<std::int64_t>(static_cast<std::int32_t>(core.mem_r32(kPlayer + axis))) -
                               static_cast<std::int32_t>(core.mem_r32(actor + axis));
    squared += apart * apart;
  }
  return squared < kCloseBy * kCloseBy;
}

} // namespace

const std::array<CharacterCalls::Caller, 4> CharacterCalls::kCallers{{{.routine = 0x800779C0u, .wait = 0x800A12A4u},
                                                                      {.routine = 0x8007776Cu, .wait = 0x800A1394u},
                                                                      {.routine = 0x80077FF8u, .wait = 0x800A1598u},
                                                                      {.routine = 0x8007833Cu, .wait = 0x800A13DCu}}};

const psx::game::TitleIntSetting &characterCallsSetting() {
  return kSetting;
}

void CharacterCalls::install(Core &core) {
  psx::cpu::installNativeOverride(core, kCallers[0].routine, "hamm-calls", routineOverride<0>);
  psx::cpu::installNativeOverride(core, kCallers[1].routine, "potato-head-calls", routineOverride<1>);
  psx::cpu::installNativeOverride(core, kCallers[2].routine, "gadget-owner-calls", routineOverride<2>);
  psx::cpu::installNativeOverride(core, kCallers[3].routine, "level-character-calls", routineOverride<3>);
  psx::cpu::installNativeOverride(core, kOpenMessage, "character-message", messageOverride);
}

template <std::size_t kIndex> void CharacterCalls::routineOverride(Core *core) {
  session(*core).characterCalls.run(*core, kCallers.at(kIndex));
}

void CharacterCalls::messageOverride(Core *core) {
  auto &spokenTo = session(*core).characterCalls.spokenTo_;
  if (const std::uint32_t actor = core->r[4]; actor < spokenTo.size()) {
    spokenTo.set(actor);
  }
  psx::cpu::callOriginalToReturn(
      *core, kOpenMessage, psx::cpu::ExecutionBudget::currentTurn(*core), "character message");
}

void CharacterCalls::run(Core &core, const Caller &caller) {
  const std::uint32_t index = core.r[4];
  const std::uint32_t actor = kActorPool + index * kActorStride;
  const long choice = psx::config::enh_int(cvCharacterCalls);
  const auto wait = [&] {
    return static_cast<std::int32_t>(core.mem_r32(caller.wait));
  };
  const bool held = choice == kNever || (choice == kOnce && index < spokenTo_.size() && spokenTo_.test(index)) ||
                    (choice == kLessOften && !closeBy(core, actor));
  if (held) {
    // The routine takes the frame's fields off and calls below zero.
    const auto fields = static_cast<std::int32_t>(core.mem_r32(kElapsedFields));
    core.mem_w32(caller.wait, static_cast<std::uint32_t>(std::max(wait(), fields)));
  }
  const std::int32_t before = wait();
  psx::cpu::callOriginalToReturn(
      core, caller.routine, psx::cpu::ExecutionBudget::currentTurn(core), "character call routine");
  if (wait() <= before) {
    return;
  }
  lucent::debug("ts2-calls", "routine 0x{:08X} called; its next call waits {} fields", caller.routine, wait());
  if (choice == kLessOften) {
    core.mem_w32(caller.wait, static_cast<std::uint32_t>(kLongWait));
  }
}

} // namespace ts2::audio
