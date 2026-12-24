// hud_sides.h — the HUD's side elements at the sides of the wide picture.
#pragma once

#include "hud_anchor_packets.h"

#include <array>
#include <cstddef>
#include <cstdint>

class Core;

namespace ts2 {

// 0x80074F80 draws the HUD's elements one after another into the packet pool, each after asking 0x80074DEC how far it
// has slid in. An element moves with the picture's edge as one piece; those of the centre stay.
class HudSides {
public:
  static void install(Core &core);
  // The world pass begins; `kept` when its writes stay (not an in-between). One with no HUD of its own before it, as on
  // the level select, has none to move: the last HUD's packets are its scenery's by now.
  void begin(bool kept);
  // Moves the last HUD's elements in the table at `root`. The world pass 0x8002A070 follows the HUD, starts the table's
  // host packets anew and is drawn again for an in-between, so its end does this.
  void place(Core &core, std::uint32_t root) const;

private:
  // The numbers 0x80074DEC is asked for.
  static constexpr std::size_t kElements = 10;

  static void draw(Core *core);
  static void slide(Core *core);
  void end(std::uint32_t cursor);

  std::array<psx::present::HudElementPackets, kElements> elements_{};
  std::size_t current_ = kElements;
  bool drawn_ = false; // since the last kept world pass
};

} // namespace ts2
