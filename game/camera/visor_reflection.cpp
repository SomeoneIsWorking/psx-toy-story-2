#include "camera/visor_reflection.h"

#include "core.h"
#include "enhancement_gate.h"
#include "frame/area_objects.h"
#include "native_dispatch.h"

#include <array>

namespace ts2 {
namespace {

psx::config::Var<long> cvNoVisorReflection("PSXPORT_TS2_NO_VISOR_REFLECTION", 0, psx::config::kSaved);
const psx::config::Registration kRegistration{cvNoVisorReflection};

const std::array<const char *, 2> kOffOn{"Off", "On"};
const psx::game::TitleIntSetting kSetting{.id = "no_visor_reflection",
                                          .label = "No visor reflection",
                                          .unit = "",
                                          .var = &cvNoVisorReflection,
                                          .range = {.min = 0, .max = 1, .step = 1},
                                          .labels = kOffOn};

constexpr std::uint32_t kLookCameraUpdate = 0x80066328u;
constexpr std::uint32_t kLookState = 0x800A11F4u; // gp+0x51C: 3 entering, 4 looking, 5 leaving
constexpr std::uint32_t kLooking = 4u;
constexpr std::uint32_t kEntryKind = 0x0Eu;
constexpr std::uint8_t kKindHidden = 5u;
// 0x2D turns with Buzz's yaw and the look pitch: the translucent visor; 0x2E is the helmet rim, 0x2F the arm.
constexpr std::uint32_t kVisorEntry = 0x2Du;

} // namespace

const psx::game::TitleIntSetting &noVisorReflectionSetting() {
  return kSetting;
}

void VisorReflection::install(Core &core) {
  psx::cpu::installNativeOverride(core, kLookCameraUpdate, "look-camera-visor", updateOverride);
}

void VisorReflection::updateOverride(Core *core) {
  psx::cpu::callOriginalToReturn(
      *core, kLookCameraUpdate, psx::cpu::ExecutionBudget::currentTurn(*core), "look camera update");
  if (psx::config::enh_int(cvNoVisorReflection) == 0 || core->mem_r32(kLookState) != kLooking) {
    return;
  }
  const std::uint32_t table = area_objects::table(*core);
  if (table == 0 || area_objects::count(*core, table) < kVisorEntry) {
    return;
  }
  const std::uint32_t entry = area_objects::entry(*core, table, kVisorEntry);
  if (entry != 0) {
    core->mem_w8(entry + kEntryKind, kKindHidden);
  }
}

} // namespace ts2
