#include "render/distant_detail.h"

#include "core.h"
#include "enhancement_gate.h"

#include <algorithm>
#include <array>
#include <lucent/log.h>

namespace ts2 {
namespace {

psx::config::Var<long> cvDistantDetail("PSXPORT_TS2_DISTANT_DETAIL", 1, psx::config::kSaved);
const psx::config::Registration kRegistration{cvDistantDetail};

const std::array<const char *, 2> kOffOn{"Off", "On"};
const psx::game::TitleIntSetting kSetting{.id = "distant_detail",
                                          .label = "Distant detail",
                                          .unit = "",
                                          .var = &cvDistantDetail,
                                          .range = {.min = 0, .max = 1, .step = 1},
                                          .labels = kOffOn};

// The free slots from the cursor to the list's end, which a zero marks (0x800239F4 fills the list).
constexpr std::uint32_t kFreeSlotCursor = 0x800A13C4u;
constexpr std::uint32_t kNearDistance = 0x800A14E8u;
constexpr std::uint32_t kFarDistance = 0x800A134Cu;
constexpr std::uint32_t kFreeSlotsEnd = 0x800BEDC0u + 2u * 0x73Bu;

// The depth limit 0x8002622C gives the coarse copies (kind bit 0x80).
constexpr std::int32_t kFarthest = 3000;
constexpr std::int32_t kStepOut = 96;
constexpr std::int32_t kStepIn = 192;
constexpr std::uint32_t kFewFree = 300;
constexpr std::uint32_t kManyFree = 600;

std::uint32_t freeSlots(Core &core) {
  std::uint32_t count = 0;
  for (std::uint32_t at = core.mem_r32(kFreeSlotCursor); at < kFreeSlotsEnd && core.mem_r16(at) != 0; at += 2u) {
    ++count;
  }
  return count;
}

} // namespace

const psx::game::TitleIntSetting &distantDetailSetting() {
  return kSetting;
}

bool DistantDetail::enabled() {
  return psx::config::enh_int(cvDistantDetail) != 0;
}

void DistantDetail::step(Core &core) {
  if (!enabled()) {
    reach_ = 0;
    return;
  }
  const std::uint32_t free = freeSlots(core);
  if (free < kFewFree) {
    reach_ -= kStepIn;
  } else if (free > kManyFree) {
    reach_ += kStepOut;
  }
  reach_ = std::clamp(reach_, 0, kFarthest);
  lucent::debug("ts2.detail",
                "reach {} over near {} far {}, free slots {}",
                reach_,
                core.mem_r32(kNearDistance),
                core.mem_r32(kFarDistance),
                free);
}

std::int32_t DistantDetail::reach(std::int32_t retail) const {
  return std::max(retail, reach_);
}

} // namespace ts2
