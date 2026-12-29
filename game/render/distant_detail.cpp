#include "render/distant_detail.h"

#include "core.h"
#include "enhancement_gate.h"

#include <algorithm>
#include <array>

namespace ts2 {
namespace {

psx::config::Var<long> cvDistantDetail("PSXPORT_TS2_DISTANT_DETAIL", 1, psx::config::kSaved);
const psx::config::Registration kRegistration{cvDistantDetail};

const std::array<const char *, 2> kChoices{"Vanilla", "Far"};
const psx::game::TitleIntSetting kSetting{.id = "distant_detail",
                                          .label = "Draw distance",
                                          .unit = "",
                                          .var = &cvDistantDetail,
                                          .range = {.min = 0, .max = 1, .step = 1},
                                          .labels = kChoices};

// The depth limit 0x8002622C gives the coarse copies (kind bit 0x80).
constexpr std::int32_t kFarthest = 3000;

} // namespace

const psx::game::TitleIntSetting &distantDetailSetting() {
  return kSetting;
}

bool DistantDetail::enabled() {
  return psx::config::enh_int(cvDistantDetail) != 0;
}

void DistantDetail::fade(Core &core) {
  constexpr float kDepth = kFarthest * 4.0f; // an average depth is a quarter of the view depth
  const bool on = enabled();
  core.depthTest.fadeOut(on ? kDepth * 0.9f : 0.0f, on ? kDepth : 0.0f);
}

std::int32_t DistantDetail::reach(std::int32_t retail) {
  return enabled() ? std::max(retail, kFarthest) : retail;
}

} // namespace ts2
