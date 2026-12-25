// slotless_packets.h — world polygons drawn without a packet slot, as host packets in their bucket.
#pragma once

#include "gp0_primitive_decode.h"
#include "projected_vertex.h"
#include "render/slot_packets.h"

#include <array>
#include <cstdint>
#include <vector>

class Core;

namespace ts2 {

// The console keeps a slot of one pool for every polygon in view and leaves out those that find it empty, which a
// crowded room at a wide or far view does. Such a polygon, and one past the console's own distance, is drawn from host
// memory instead. The world pass gathers them and links them at its end.
class SlotlessPackets {
public:
  using Packet = psx::gpu::PacketBuffer<12>;

  // The world pass 0x8002A070.
  static void install(Core &core);

  struct Polygon {
    PacketShape shape;
    std::uint32_t descriptor = 0;
    std::array<std::uint32_t, 4> corners{}; // vertex addresses in descriptor order
    std::uint32_t level = 0;                // texture size: full, half, quarter
    std::uint32_t head = 0;                 // the bucket it goes at the head of
    std::array<psx::gte::ProjectedVertex, 4> xy{};
    std::uint32_t site = 0;
  };
  // Inside the world pass, whose end links what it was given.
  [[nodiscard]] bool open() const {
    return open_;
  }
  // False outside the world pass, where nothing links it.
  bool add(const psx::present::EmitMemory &memory, const Polygon &polygon);
  // The first `words` of `packet` at the head of the bucket `head`; inside the world pass only.
  void put(Core &core, const Packet &packet, std::uint32_t words, std::uint32_t head, std::uint32_t site);
  // Links what was gathered so far, before the packets it stands beside leave guest memory (PacketRoom).
  void linkGathered(Core &core);

private:
  struct Gathered {
    Packet packet;
    std::uint32_t words = 0;
    std::uint32_t node = 0;
    bool after = false; // the bucket was the table's last and empty
    std::uint32_t site = 0;
  };
  static void worldPass(Core *core);

  std::vector<Gathered> gathered_;
  bool open_ = false;
};

} // namespace ts2
