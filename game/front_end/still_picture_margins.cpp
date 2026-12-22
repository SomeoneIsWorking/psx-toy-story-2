#include "front_end/still_picture_margins.h"

#include "core.h"
#include "execution_exit.h"
#include "native_dispatch.h"
#include "widescreen/resident_widescreen.h"

#include <cstdint>

namespace ts2 {
namespace {

constexpr std::uint32_t kScreenBars = 0x8003DEC4u;
constexpr std::uint32_t kEffectMode = 0x800A1260u; // s16, 1: the picture 0x8003E498 copies
constexpr std::uint32_t kEnvironmentColour = 0x19u;

void screenBars(Core *core) {
  const std::uint32_t environment = core->r[4];
  psx::cpu::callOriginalToReturn(*core, kScreenBars, psx::cpu::ExecutionBudget::currentTurn(*core), "screen bars");
  if (!ResidentWidescreenCull::active(*core) || core->mem_r16s(kEffectMode) != 1) {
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
