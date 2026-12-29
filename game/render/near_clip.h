// near_clip.h — draws a scenery polygon with a corner too close to the eye for the console's perspective division.
#pragma once

#include "projected_vertex.h"
#include "render/mesh_cpu.h"
#include "render/slot_packets.h"

#include <array>
#include <cstdint>
#include <span>

namespace ts2 {

// A texture place as a host packet carries it: whole texels in its word, the rest beside its vertex.
class PlacedTexel {
public:
  explicit PlacedTexel(const MeshCpu::Texel &at);

  // v << 8 | u.
  [[nodiscard]] std::uint32_t word() const {
    return word_;
  }
  [[nodiscard]] psx::gte::ProjectedVertex carriedBy(const psx::gte::ProjectedVertex &vertex) const;

private:
  std::uint32_t word_ = 0;
  float u_ = 0;
  float v_ = 0;
};

// The console's division saturates for a corner nearer than half the projection distance and puts it too far in, so a
// piece beside or below the picture covers it, and one in the picture leaves its outer part empty. Such a piece is cut
// at the picture's sides and at the eye where its corners really are, and drawn as host packets.
class NearClip {
public:
  using Position = std::array<double, 3>; // from the camera, in the depths' unit

  struct Corner {
    std::uint32_t vertex = 0; // model position, three halfwords
    std::uint32_t depth = 0;
    psx::gte::ProjectedVertex screen;
  };

  // Three or four corners in the packet's order, with their attributes.
  struct Piece {
    std::span<const Corner> corners;
    PacketWords words;
    std::array<MeshCpu::Texel, 4> texels{};
    bool textured = false;
  };
  // Where the console draws the area the piece belongs to.
  struct Box {
    std::int32_t left = 0;
    std::int32_t right = 0;
    std::int32_t top = 0;
    std::int32_t bottom = 0;
  };

  explicit NearClip(const MeshCpu &c);

  // Whether pieces can be drawn from host memory now: inside the world pass, in a real run.
  [[nodiscard]] bool open() const;
  [[nodiscard]] bool saturated(std::uint32_t depth) const {
    return MeshCpu::sgn(depth) * 2 <= h_;
  }
  // The whole picture.
  [[nodiscard]] Box picture() const;
  // Whether the piece, where its corners really are, reaches into the box; and faces the eye, or need not.
  [[nodiscard]] bool shown(std::span<const Corner> corners, const Box &box, bool bothSides) const;
  // Whether the piece's plane passes between the eye and `watched`: a wall the camera has backed into, which the
  // console leaves out to keep the view open.
  [[nodiscard]] bool blocksView(std::span<const Corner> corners, const Position &watched) const;
  // At the head of the bucket `head`; only while `open()`.
  void draw(const Piece &piece, std::uint32_t head) const;

private:
  [[nodiscard]] Position positionOf(const Corner &corner) const;

  const MeshCpu &c_;
  std::int32_t h_ = 0;
  double centreX_ = 0;
  double centreY_ = 0;
};

} // namespace ts2
