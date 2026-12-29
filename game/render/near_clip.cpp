#include "render/near_clip.h"

#include "core.h"
#include "gte.h"
#include "gte_registers.h"
#include "render/slotless_packets.h"
#include "runtime/session.h"
#include "widescreen/resident_widescreen.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace ts2 {
namespace {

constexpr std::int32_t kRows = 240;
// Past the picture's edge, so a cut lies outside it; and the nearest depth a cut corner takes.
constexpr std::int32_t kMargin = 32;
constexpr double kNearest = 1.0;
constexpr std::uint32_t kQuadBit = 0x08000000u;

// View position, colour and texture position.
enum Value : std::size_t { kX, kY, kZ, kRed, kGreen, kBlue, kU, kV, kValues };

struct Point {
  std::array<double, kValues> value{};
  psx::gte::ProjectedVertex screen;
  bool exact = false; // `screen` is where the GTE put it, unsaturated
};

// a x + b y + c z + d is at least zero on the side that is kept.
struct Plane {
  double a, b, c, d;
  double operator()(const Point &p) const {
    return a * p.value[kX] + b * p.value[kY] + c * p.value[kZ] + d;
  }
};

std::vector<Point> cut(const std::vector<Point> &ring, const Plane &plane) {
  std::vector<Point> kept;
  for (std::size_t i = 0; i != ring.size(); ++i) {
    const Point &from = ring[i];
    const Point &to = ring[(i + 1) % ring.size()];
    const double before = plane(from);
    const double after = plane(to);
    if (before >= 0.0) {
      kept.push_back(from);
    }
    if ((before >= 0.0) != (after >= 0.0)) {
      const double part = before / (before - after);
      Point &at = kept.emplace_back();
      for (std::size_t v = 0; v != kValues; ++v) {
        at.value[v] = std::lerp(from.value[v], to.value[v], part);
      }
    }
  }
  return kept;
}

std::uint32_t byteOf(double value) {
  return static_cast<std::uint32_t>(std::clamp(std::lround(value), 0L, 255L));
}

using Vector = std::array<double, 3>;

Vector cross(const Vector &a, const Vector &b) {
  return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
}

double dot(const Vector &a, const Vector &b) {
  return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

Vector minus(const Vector &a, const Vector &b) {
  return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}

// The sides of the picture from `box`, and the eye.
std::array<Plane, 5> planesOf(const NearClip::Box &box, double h, double centreX, double centreY) {
  return {{
      {0.0, 0.0, 1.0, -kNearest},
      {h, 0.0, centreX - box.left, 0.0},
      {-h, 0.0, box.right - centreX, 0.0},
      {0.0, h, centreY - box.top, 0.0},
      {0.0, -h, box.bottom - centreY, 0.0},
  }};
}

// The corners' indices around the piece: a quad's packet names them in Z order.
std::span<const unsigned> around(std::size_t corners) {
  static constexpr std::array<unsigned, 3> kTriangle{0, 1, 2};
  static constexpr std::array<unsigned, 4> kQuad{0, 1, 3, 2};
  return corners == 4 ? std::span<const unsigned>(kQuad) : std::span<const unsigned>(kTriangle);
}

} // namespace

PlacedTexel::PlacedTexel(const MeshCpu::Texel &at) {
  const double u = std::clamp(std::floor(at.u), 0.0, 255.0);
  const double v = std::clamp(std::floor(at.v), 0.0, 255.0);
  word_ = static_cast<std::uint32_t>(u) | (static_cast<std::uint32_t>(v) << 8u);
  u_ = static_cast<float>(at.u - u);
  v_ = static_cast<float>(at.v - v);
}

psx::gte::ProjectedVertex PlacedTexel::carriedBy(const psx::gte::ProjectedVertex &vertex) const {
  GtePlace place = vertex.place();
  place.u = u_;
  place.v = v_;
  return {vertex.word(), place};
}

NearClip::NearClip(const MeshCpu &c) : c_(c) {
  psx::cpu::Gte &gte = c.memory().core().gte();
  h_ = static_cast<std::int32_t>(gte.readControl(psx::gte::kH) & 0xFFFFu);
  centreX_ = static_cast<std::int32_t>(gte.readControl(psx::gte::kOfx)) / 65536.0;
  centreY_ = static_cast<std::int32_t>(gte.readControl(psx::gte::kOfy)) / 65536.0;
}

bool NearClip::open() const {
  const psx::present::EmitMemory &memory = c_.memory();
  return !memory.hosted() && session(memory.core()).slotlessPackets.open();
}

NearClip::Position NearClip::positionOf(const Corner &corner) const {
  psx::cpu::Gte &gte = c_.memory().core().gte();
  Position at{};
  for (std::uint32_t row = 0; row != 3u; ++row) {
    at[row] = MeshCpu::sgn(gte.readControl(psx::gte::kTranslationX + row));
    for (std::uint32_t axis = 0; axis != 3u; ++axis) {
      const std::uint32_t i = row * 3u + axis;
      const std::uint32_t word = gte.readControl(psx::gte::kRotation + i / 2u);
      at[row] +=
          static_cast<std::int16_t>(word >> (16u * (i % 2u))) / 4096.0 * MeshCpu::sgn(c_.lh(corner.vertex + axis * 2u));
    }
  }
  return at;
}

NearClip::Box NearClip::picture() const {
  const ScreenColumns columns = ResidentWidescreenCull::drawnColumns(c_.memory().core());
  return {.left = columns.left, .right = columns.right, .top = 0, .bottom = kRows};
}

bool NearClip::shown(std::span<const Corner> corners, const Box &box, bool bothSides) const {
  std::array<Position, 4> at{};
  for (unsigned k = 0; k != corners.size(); ++k) {
    at[k] = positionOf(corners[k]);
  }
  // The console's NCLIP sums, each times its three depths; a quad is kept when either half faces the eye.
  const auto facing = [&](unsigned a, unsigned b, unsigned c) {
    return dot(at[a], cross(at[b], at[c]));
  };
  if (!bothSides) {
    const bool front = corners.size() == 4 ? facing(2, 1, 0) >= 0.0 || facing(2, 1, 3) < 0.0 : facing(2, 1, 0) >= 0.0;
    if (!front) {
      return false;
    }
  }
  std::vector<Point> ring;
  for (const unsigned k : around(corners.size())) {
    Point &point = ring.emplace_back();
    std::ranges::copy(at[k], point.value.begin());
  }
  for (const Plane &plane : planesOf(box, h_, centreX_, centreY_)) {
    ring = cut(ring, plane);
    if (ring.size() < 3) {
      return false;
    }
  }
  return true;
}

bool NearClip::blocksView(std::span<const Corner> corners, const Position &watched) const {
  const Position first = positionOf(corners[0]);
  const Position normal = cross(minus(positionOf(corners[1]), first), minus(positionOf(corners[2]), first));
  const double eye = -dot(normal, first);
  return eye * (eye + dot(normal, watched)) < 0.0;
}

void NearClip::draw(const Piece &piece, std::uint32_t head) const {
  Core &core = c_.memory().core();
  const std::span<const Corner> corners = piece.corners;
  std::vector<Point> ring;
  for (const unsigned k : around(corners.size())) {
    const Corner &corner = corners[k];
    Point &point = ring.emplace_back();
    point.screen = corner.screen;
    point.exact = !saturated(corner.depth);
    std::ranges::copy(positionOf(corner), point.value.begin());
    const std::uint32_t colour = piece.words.colour.at(k);
    point.value[kRed] = colour & 0xFFu;
    point.value[kGreen] = (colour >> 8u) & 0xFFu;
    point.value[kBlue] = (colour >> 16u) & 0xFFu;
    point.value[kU] = piece.texels.at(k).u;
    point.value[kV] = piece.texels.at(k).v;
  }

  Box box = picture();
  box.left -= kMargin;
  box.right += kMargin;
  box.top -= kMargin;
  box.bottom += kMargin;
  for (const Plane &plane : planesOf(box, h_, centreX_, centreY_)) {
    ring = cut(ring, plane);
    if (ring.size() < 3) {
      return;
    }
  }

  // A depth of the piece's places is the GTE's times the unit its translation carries.
  const GtePlace sample = corners[0].screen.place();
  const double unit = sample.z / std::max(h_ / 2.0, static_cast<double>(MeshCpu::sgn(corners[0].depth)));
  const auto screenOf = [&](const Point &point) {
    if (point.exact) {
      return point.screen;
    }
    const double z = point.value[kZ];
    GtePlace place = sample;
    place.x = static_cast<float>(centreX_ + point.value[kX] * h_ / z);
    place.y = static_cast<float>(centreY_ + point.value[kY] * h_ / z);
    place.z = static_cast<float>(z * unit);
    return psx::gte::ProjectedVertex::nearest(place);
  };
  const std::uint32_t command = piece.words.colour[0] & 0xFF000000u & ~kQuadBit;
  const std::uint32_t step = piece.textured ? 3u : 2u;
  for (std::size_t i = 1; i + 1 < ring.size(); ++i) {
    SlotlessPackets::Packet triangle;
    const std::array<const Point *, 3> points{&ring[0], &ring[i], &ring[i + 1]};
    for (std::uint32_t k = 0; k != points.size(); ++k) {
      const std::array<double, kValues> &value = points[k]->value;
      triangle.store(k * step,
                     (k == 0 ? command : 0u) | byteOf(value[kRed]) | (byteOf(value[kGreen]) << 8u) |
                         (byteOf(value[kBlue]) << 16u));
      const PlacedTexel texel({value[kU], value[kV]});
      triangle.storeVertex(k * step + 1u, texel.carriedBy(screenOf(*points[k])));
      if (piece.textured) {
        // The first two hold the palette and the texture page.
        const std::uint32_t page = k < 2 ? piece.words.texel.at(k) & 0xFFFF0000u : 0u;
        triangle.store(k * step + 2u, page | texel.word());
      }
    }
    session(core).slotlessPackets.put(core, triangle, 3u * step, head, core.active_native_address);
  }
}

} // namespace ts2
