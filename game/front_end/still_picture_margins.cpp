#include "front_end/still_picture_margins.h"

#include "core.h"
#include "execution_exit.h"
#include "native_dispatch.h"
#include "widescreen/resident_widescreen.h"

#include <cstdint>

namespace ts2 {
namespace {

constexpr std::uint32_t kScreenBars = 0x8003DEC4u;
// 0x8003E498 copies the background picture while either is set (both s16).
constexpr std::uint32_t kEffectMode = 0x800A1260u;
constexpr std::uint32_t kEffectOverride = 0x800A12E8u;
// The row that picture is pinned to; kFollowsCamera for a level's sky, which the camera moves.
constexpr std::uint32_t kPinnedRow = 0x800A0CE4u;
constexpr std::uint32_t kFollowsCamera = 0xFFFF8000u;
constexpr std::uint32_t kEnvironmentColour = 0x19u;

bool stillPictureShows(Core &core) {
  const bool drawn = core.mem_r16s(kEffectMode) + core.mem_r16s(kEffectOverride) != 0;
  return drawn && core.mem_r32(kPinnedRow) != kFollowsCamera;
}

void screenBars(Core *core) {
  const std::uint32_t environment = core->r[4];
  psx::cpu::callOriginalToReturn(*core, kScreenBars, psx::cpu::ExecutionBudget::currentTurn(*core), "screen bars");
  if (!ResidentWidescreenCull::active(*core) || !stillPictureShows(*core)) {
    return;
  }
  for (std::uint32_t i = 0; i != 3u; ++i) {
    core->mem_w8(environment + kEnvironmentColour + i, 0);
  }
}

} // namespace

void StillPictureMargins::install(Core &core) {
  psx::cpu::installNativeOverride(core, kScreenBars, "still-picture-margins", screenBars);
}

} // namespace ts2
