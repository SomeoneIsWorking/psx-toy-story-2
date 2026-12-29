// PSXPORT_TS2_DISTANT_DETAIL: how far the world's detailed surfaces, its actors and its pickups are drawn, and at which
// texture size.
#pragma once

#include "config_var.h"
#include "title_settings.h"

#include <cstdint>

class Core;

namespace ts2 {

// Retail draws a surface's lit, textured tiles only up to the near and far distances (gp+0x810, gp+0x674: average
// depths, a quarter of the view depth) and leaves its coarse dark copy beyond them. With the setting on they reach as
// far as the coarse copies do. What lies past the console's distance takes none of its packet slots (SlotlessPackets).
class DistantDetail {
public:
  static bool enabled();
  // The average depth the detail is drawn to, never less than `retail`.
  [[nodiscard]] static std::int32_t reach(std::int32_t retail);

  // What the reach ends thins out before it.
  static void fade(Core &core);

  // The average depth from which a polygon of the object being drawn takes no slot.
  [[nodiscard]] std::int32_t farthestSlotted() const {
    return farthestSlotted_;
  }
  // The console's own distance for the object about to be drawn.
  void drawTo(std::int32_t retail) {
    farthestSlotted_ = retail;
  }

private:
  std::int32_t farthestSlotted_ = 0x7FFFFFFF / 4;
};

const psx::game::TitleIntSetting &distantDetailSetting();

} // namespace ts2
