// packet_room.h — the world pass's packets, moved to the host before they run out of guest memory.
#pragma once

#include <cstdint>

class Core;

namespace ts2 {

// Retail's drawers never test the end of their packet memory, and the polygon slots begin where it ends. Between two
// drawers its packets move into the host once little is left, so no view fills it.
class PacketRoom {
public:
  static void install(Core &core);
  // The world pass begins: what lies below the cursor (the HUD, which HudSides moves by address) stays.
  void begin(Core &core);
  // Between two drawers.
  void make(Core &core) const;

private:
  static void actor(Core *core);

  std::uint32_t begin_ = 0;
};

} // namespace ts2
