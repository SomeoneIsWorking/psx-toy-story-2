// The first-person look's visor reflection, hidden when PSXPORT_TS2_NO_VISOR_REFLECTION is on.
#pragma once

#include "config_var.h"
#include "title_settings.h"

class Core;

namespace ts2 {

// LookCameraUpdate 0x80066328 shows AreaObjects entries 0x2D..0x2F while the look runs (0x8002DFFC scale 0x800,
// placed at Buzz's eye by 0x8002E920, turned by 0x8002E2A4) and hides them on leaving it with scale 0, which stores
// world-object kind 5: the kind the world objects pass 0x8002622C draws nothing for. With the setting on, the
// visor's entry 0x2D gets that same kind after each look update; the next update restores it from the type table.
class VisorReflection {
public:
  static void install(Core &core);

private:
  static void updateOverride(Core *core);
};

// PSXPORT_TS2_NO_VISOR_REFLECTION, off by default (the retail look).
const psx::game::TitleIntSetting &noVisorReflectionSetting();

} // namespace ts2
