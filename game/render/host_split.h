// host_split.h — splits a near polygon when the console's pool has no packet slots for its pieces.
#pragma once

#include "render/mesh_cpu.h"

#include <cstdint>

class Core;

namespace ts2 {

// The console leaves such a polygon out, and one drawn whole reaches past what the GTE and the GPU can hold. While
// this lives, the splitters take their slots from the title window and each piece is drawn as a host packet
// (SlotlessPackets) instead of being linked.
class HostSplit {
public:
  // Writes the window's free list; the window is mapped.
  static void install(Core &core);
  // Inside the world pass, in a real run, and not already splitting this way.
  [[nodiscard]] static bool available(const MeshCpu &c);

  explicit HostSplit(MeshCpu &c);
  ~HostSplit();
  HostSplit(const HostSplit &) = delete;
  HostSplit &operator=(const HostSplit &) = delete;
  HostSplit(HostSplit &&) = delete;
  HostSplit &operator=(HostSplit &&) = delete;

  // The slot of the polygon itself, by the id a slot table would hold and by its packet.
  static constexpr std::uint32_t kPolygonSlot = 16u;
  static std::uint32_t polygonPacket();
  // The polygon already has a packet at `packet`: its attributes, without the pieces of a past split.
  void adopt(std::uint32_t packet);

private:
  MeshCpu &c_;
  std::uint32_t packets_;
  std::uint32_t alt_;
  std::uint32_t free_;
  std::uint32_t packet_;
};

} // namespace ts2
