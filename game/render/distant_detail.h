// PSXPORT_TS2_DISTANT_DETAIL: how far the world's detailed surfaces are drawn, and at which texture size.
#pragma once

#include "config_var.h"
#include "title_settings.h"

#include <cstdint>

class Core;

namespace ts2 {

// Retail draws a surface's lit, textured tiles only up to the near and far distances (gp+0x810, gp+0x674: average
// depths, a quarter of the view depth) and leaves its coarse dark copy beyond them. With the setting on they reach as
// far as the coarse copies do. Every polygon holds a slot of one pool for both buffers and an empty pool drops
// polygons, so the reach comes in while few slots are free and goes out again while many are.
class DistantDetail {
public:
  static bool enabled();
  // Once per drawn frame, before the visibility lists are built.
  void step(Core &core);
  // The average depth the detail is drawn to, never less than `retail`.
  [[nodiscard]] std::int32_t reach(std::int32_t retail) const;

private:
  std::int32_t reach_ = 0;
};

const psx::game::TitleIntSetting &distantDetailSetting();

} // namespace ts2
