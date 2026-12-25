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

constexpr double kRows = 240.0;
// Past the picture's edge, so a cut lies outside it; and the nearest depth a cut corner takes.
constexpr double kMargin = 32.0;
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

} // namespace

bool NearClip::saturated(std::uint32_t depth) const {
  const std::uint32_t h = c_.memory().core().gte().readControl(psx::gte::kH) & 0xFFFFu;
  return MeshCpu::sgn(depth) * 2 <= static_cast<std::int32_t>(h);
}

void NearClip::draw(std::uint32_t packet, std::uint32_t head, std::span<const Corner> corners) const {
  Core &core = c_.memory().core();
  psx::cpu::Gte &gte = core.gte();
  const double h = gte.readControl(psx::gte::kH) & 0xFFFFu;
  const auto offset = [&](std::uint32_t reg) {
    return static_cast<std::int32_t>(gte.readControl(reg)) / 65536.0;
  };
  const double centreX = offset(psx::gte::kOfx);
  const double centreY = offset(psx::gte::kOfy);
  std::array<double, 9> rotation{};
  for (std::uint32_t i = 0; i != rotation.size(); ++i) {
    const std::uint32_t word = gte.readControl(psx::gte::kRotation + i / 2u);
    rotation[i] = static_cast<std::int16_t>(word >> (16u * (i % 2u))) / 4096.0;
  }

  const auto pointOf = [&](unsigned k) {
    const Corner &corner = corners[k];
    Point point{.screen = corner.screen, .exact = !saturated(corner.depth)};
    for (std::uint32_t row = 0; row != 3u; ++row) {
      double &at = point.value[kX + row];
      at = MeshCpu::sgn(gte.readControl(psx::gte::kTranslationX + row));
      for (std::uint32_t axis = 0; axis != 3u; ++axis) {
        at += rotation[row * 3u + axis] * MeshCpu::sgn(c_.lh(corner.vertex + axis * 2u));
      }
    }
    const std::uint32_t colour = c_.lw(packet + f_.colour(k));
    point.value[kRed] = colour & 0xFFu;
    point.value[kGreen] = (colour >> 8u) & 0xFFu;
    point.value[kBlue] = (colour >> 16u) & 0xFFu;
    if (f_.textured()) {
      const std::uint32_t texel = c_.lw(packet + f_.uv(k));
      point.value[kU] = texel & 0xFFu;
      point.value[kV] = (texel >> 8u) & 0xFFu;
    }
    return point;
  };
  // A quad's packet names its corners in Z order.
  std::vector<Point> ring{pointOf(0), pointOf(1)};
  if (corners.size() == 4) {
    ring.push_back(pointOf(3));
  }
  ring.push_back(pointOf(2));

  const ScreenColumns columns = ResidentWidescreenCull::drawnColumns(core);
  const std::array<Plane, 5> planes{{
      {0.0, 0.0, 1.0, -kNearest},
      {h, 0.0, centreX - columns.left + kMargin, 0.0},
      {-h, 0.0, columns.right + kMargin - centreX, 0.0},
      {0.0, h, centreY + kMargin, 0.0},
      {0.0, -h, kRows + kMargin - centreY, 0.0},
  }};
  for (const Plane &plane : planes) {
    ring = cut(ring, plane);
    if (ring.size() < 3) {
      return;
    }
  }

  // A depth of the piece's places is the GTE's times the unit its translation carries.
  const GtePlace sample = corners[0].screen.place();
  const double unit = sample.z / std::max(h / 2.0, static_cast<double>(MeshCpu::sgn(corners[0].depth)));
  const auto screenOf = [&](const Point &point) {
    if (point.exact) {
      return point.screen;
    }
    const double z = point.value[kZ];
    GtePlace place = sample;
    place.x = static_cast<float>(centreX + point.value[kX] * h / z);
    place.y = static_cast<float>(centreY + point.value[kY] * h / z);
    place.z = static_cast<float>(z * unit);
    return psx::gte::ProjectedVertex::nearest(place);
  };
  const std::uint32_t command = c_.lw(packet + f_.colour(0)) & 0xFF000000u & ~kQuadBit;
  const std::uint32_t step = f_.stride / 4u;
  for (std::size_t i = 1; i + 1 < ring.size(); ++i) {
    SlotlessPackets::Packet triangle;
    const std::array<const Point *, 3> points{&ring[0], &ring[i], &ring[i + 1]};
    for (std::uint32_t k = 0; k != points.size(); ++k) {
      const std::array<double, kValues> &value = points[k]->value;
      triangle.store(k * step,
                     (k == 0 ? command : 0u) | byteOf(value[kRed]) | (byteOf(value[kGreen]) << 8u) |
                         (byteOf(value[kBlue]) << 16u));
      triangle.storeVertex(k * step + 1u, screenOf(*points[k]));
      if (f_.textured()) {
        // The first two hold the palette and the texture page.
        const std::uint32_t page = k < 2 ? c_.lw(packet + f_.uv(k)) & 0xFFFF0000u : 0u;
        triangle.store(k * step + 2u, page | byteOf(value[kU]) | (byteOf(value[kV]) << 8u));
      }
    }
    session(core).slotlessPackets.put(core, triangle, 3u * step, head, core.active_native_address);
  }
}

} // namespace ts2
