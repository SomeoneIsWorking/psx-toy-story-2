#include "debug/dev_warp.h"

#include "core.h"
#include "execution/guest_execution.h"
#include "facts/guest_facts.h"

#include <lucent/log.h>

#include <array>
#include <utility>

namespace ts2 {
namespace {

constexpr uint32_t kMainLoopEntry = 0x8007A9E8u;

} // namespace

bool DevWarp::warpAllowed() const {
  return outerLoop_.phase == OuterLoopPhase::resident && !outerLoop_.warpLevel &&
         core_.mem_r16(facts::kLoopExitReason) == 0;
}

std::string DevWarp::arm(std::uint32_t level) {
  armed_ = static_cast<uint16_t>(level);
  return lucent::format("ok: warp armed for level {}", level);
}

std::string DevWarp::armClear(std::optional<uint32_t> coins) {
  clearArmed_ = true;
  clearCoins_ = coins;
  return "ok: level completion armed";
}

void DevWarp::applyArmed(uint32_t frame) {
  if (clearArmed_) {
    clearArmed_ = false;
    if (!warpAllowed()) {
      lucent::error("warp", "level completion dropped at f{}: no level is running", frame);
      return;
    }
    if (clearCoins_) {
      core_.mem_w32(kCoinCounter, *clearCoins_);
    }
    core_.mem_w16(facts::kLoopExitReason, kLevelComplete);
    core_.mem_w16(facts::kExitCountdown, kExitFadeFields);
    const std::array fadeToBlack{0u, 0u, 0u, kFadeSteps};
    callGuestToReturn(core_, {kFadeTo, kMainLoopEntry, fadeToBlack, std::nullopt, "level completion fade"});
    lucent::info("warp", "level completion requested at f{}", frame);
    return;
  }
  const std::optional<uint16_t> level = std::exchange(armed_, std::nullopt);
  if (!level) {
    return;
  }
  if (!warpAllowed()) {
    lucent::error("warp", "level {} dropped at f{}: no level is running", *level, frame);
    return;
  }
  core_.mem_w16(facts::kLoopExitReason, kLeaveToFrontEnd);
  core_.mem_w16(facts::kExitCountdown, kExitFadeFields);
  const std::array fadeToBlack{0u, 0u, 0u, kFadeSteps};
  callGuestToReturn(core_, {kFadeTo, kMainLoopEntry, fadeToBlack, std::nullopt, "warp exit fade"});
  outerLoop_.warpLevel = level;
  lucent::info("warp", "level {} requested at f{}", *level, frame);
}

} // namespace ts2
