// near_clip.h — draws a scenery piece with a corner too close to the eye for the console's perspective division.
#pragma once

#include "projected_vertex.h"
#include "render/mesh_cpu.h"
#include "render/split_format.h"

#include <cstdint>
#include <span>

namespace ts2 {

// The console's division saturates for a corner nearer than half the projection distance and puts it too far in, so a
// piece beside or below the picture covers it, and one in the picture leaves its outer part empty. Such a piece is cut
// at the picture's sides and at the eye where its corners really are, and drawn as host packets.
class NearClip {
public:
  struct Corner {
    std::uint32_t vertex = 0; // model position, three halfwords
    std::uint32_t depth = 0;
    psx::gte::ProjectedVertex screen;
  };

  NearClip(const MeshCpu &c, const SplitFormat &format) : c_(c), f_(format) {}

  [[nodiscard]] bool saturated(std::uint32_t depth) const;
  // The piece whose attributes `packet` holds, its three or four corners in the packet's order, at the head of the
  // bucket `head`. Inside the world pass only.
  void draw(std::uint32_t packet, std::uint32_t head, std::span<const Corner> corners) const;

private:
  const MeshCpu &c_;
  const SplitFormat &f_;
};

} // namespace ts2
