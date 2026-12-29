#include "render/split_engine.h"

#include "gte.h"
#include "gte_registers.h"
#include "render/near_clip.h"
#include "render/slot_packets.h"
#include "render/slot_tables.h"
#include "render/slotless_packets.h"
#include "render/static_mesh_layout.h"
#include "runtime/session.h"
#include "widescreen/resident_widescreen.h"

#include <algorithm>
#include <array>
#include <numeric>

namespace ts2 {
namespace {

using namespace mesh_scratch;
using namespace static_scratch;

constexpr unsigned kChildFlag = 39;
constexpr unsigned kUvFlag = 7;
constexpr std::uint32_t kSwapped = 8;
constexpr unsigned kLodLevel = 38;
constexpr std::uint32_t kRows = 240;
constexpr std::uint32_t kRowLimit = kRows << 16u; // in the top half of a word

std::int32_t column(std::uint32_t sxy) {
  return static_cast<std::int16_t>(sxy & 0xFFFFu);
}

} // namespace

std::uint32_t &SplitEngine::child(unsigned i) {
  switch (i) {
  case 0:
    return c_.t0;
  case 1:
    return c_.t1;
  case 2:
    return c_.t2;
  default:
    return c_.t3;
  }
}

void SplitEngine::saveFrame() {
  MeshCpu &c = c_;
  const std::array<std::uint32_t, 4> depths{c.t0, c.t1, c.t2, c.t3};
  for (unsigned i = 0; i != corners_; ++i) {
    c.sh(c.t9 + points_[i].depth, depths[i]);
    c.storeVertex(c.t9 + points_[i].sxy, c.screen(i));
  }
  const std::array<std::uint32_t, 6> saved{c.a0, c.a1, c.s0, c.s2, c.s5, c.s6};
  for (unsigned i = 0; i != saved.size(); ++i) {
    c.sw(c.t9 + split_frame::kSaved + 4u * i, saved[i]);
  }
  if (c.texels) {
    std::array<MeshCpu::Texel, 9> &at = texels_.emplace();
    std::copy_n(c.texels->begin(), corners_, at.begin());
    for (unsigned i = corners_; i != points_.size(); ++i) {
      const MeshCpu::Texel &from = at.at(points_[i].from);
      const MeshCpu::Texel &to = at.at(points_[i].to);
      at.at(i) = {std::midpoint(from.u, to.u), std::midpoint(from.v, to.v)};
    }
    c.texels.reset();
  }
}

void SplitEngine::leave() {
  MeshCpu &c = c_;
  c.a0 = c.lw(c.t9 + split_frame::kSaved + 0);
  c.a1 = c.lw(c.t9 + split_frame::kSaved + 4);
  c.s0 = c.lw(c.t9 + split_frame::kSaved + 8);
  c.s2 = c.lw(c.t9 + split_frame::kSaved + 12);
  c.s5 = c.lw(c.t9 + split_frame::kSaved + 16);
  c.s6 = c.lw(c.t9 + split_frame::kSaved + 20);
  host_.reset();
}

void SplitEngine::release(std::uint32_t site) {
  c_.ra = site;
  releaseSubtree(c_, f_.kind);
}

std::uint32_t SplitEngine::shownAxes(std::uint32_t centre) const {
  const ScreenColumns columns = ResidentWidescreenCull::drawnColumns(c_.memory().core());
  const std::int32_t x = column(centre);
  const bool shownX = x >= columns.left && x < columns.right;
  return (shownX ? 2u : 0u) | (centre < kRowLimit ? 1u : 0u);
}

// The eight or six tested points are the middles the two projections give and the corners. The x byte and the y
// byte each hold a bit per point, the first point in the top bit. A coordinate the centre already shows on
// screen counts for all points; else a point counts when it lies on the same side as the centre. Columns are the
// guest's drawn window, retail 0..511 widened by the record canvas's margins.
void SplitEngine::storeScreenMask(ScreenCentre centre, std::span<const std::uint32_t> points) {
  std::uint32_t xs = 0xFFu;
  if ((centre.shownAxes & 2u) == 0u) {
    const ScreenColumns columns = ResidentWidescreenCull::drawnColumns(c_.memory().core());
    const bool left = column(centre.x) < columns.left;
    xs = 0;
    for (const std::uint32_t p : points) {
      const bool on = left ? column(p) >= columns.left : column(p) < columns.right;
      xs = (xs << 1) | (on ? 1u : 0u);
    }
  }
  std::uint32_t ys = 0xFFu;
  if ((centre.shownAxes & 1u) == 0u) {
    const bool above = negative(centre.y);
    ys = 0;
    for (const std::uint32_t p : points) {
      const bool on = above ? !negative(p) : MeshCpu::slt(p, kRowLimit) != 0u;
      ys = (ys << 1) | (on ? 1u : 0u);
    }
  }
  c_.sw(c_.t9 + split_frame::kMask, (xs << 8) | ys);
}

bool SplitEngine::visible(std::uint32_t mask) const {
  const std::uint32_t seen = c_.lw(c_.t9 + split_frame::kMask);
  return (seen & mask) != 0u && ((seen >> 8) & mask) != 0u;
}

std::uint32_t SplitEngine::depth(unsigned point) const {
  const PointSlot &slot = points_[point];
  return slot.corner ? c_.lh(c_.t9 + slot.depth) : c_.lw(c_.t9 + slot.depth);
}

std::uint32_t SplitEngine::vertexOf(unsigned point) const {
  const PointSlot &slot = points_[point];
  return slot.corner ? c_.lw(c_.t9 + slot.vertex) : c_.t9 + slot.vertex;
}

bool SplitEngine::fan() const {
  return fan_;
}

bool SplitEngine::settleChildren() {
  MeshCpu &c = c_;
  c.s6 = c.lb(c.a3 + kChildFlag);
  c.at = c.lw(kAltPackets);
  if (c.s6 != 0u) {
    adoptChildren();
    return true;
  }
  c.s0 = c.lw(kFree);
  c.t0 = c.lhu(c.s0 + 0);
  c.t1 = c.lhu(c.s0 + 2);
  c.t2 = c.lhu(c.s0 + 4);
  c.t3 = c.lhu(c.s0 + 6);
  const bool none = c.t0 == 0u || c.t1 == 0u || c.t2 == 0u || c.t3 == 0u;
  // The reserve is the console pool's: the host's own slots are all free to take.
  if (none || (!c.splitOnHost && SlotTables::reserved(c.memory(), c.s0))) {
    if (!HostSplit::available(c)) {
      return false;
    }
    const std::uint32_t packet = c.a3;
    host_.emplace(c).adopt(packet);
    return settleChildren();
  }
  c.s2 = (c.t1 << 16) + c.t0;
  c.s5 = (c.t3 << 16) + c.t2;
  c.t4 = (c.a3 - c.s3) + c.at;
  c.sw(c.a3 + 8, c.s2);
  c.sw(c.a3 + 8 + f_.stride, c.s5);
  for (unsigned i = 0; i != 4; ++i) {
    child(i) <<= 2;
  }
  c.s0 += 8;
  c.sw(kFree, c.s0);
  c.v1 = MeshCpu::slt(c.v0, fanBelow_);
  fan_ = c.v1 != 0u;
  c.t5 = fan_ ? 2u : 1u;
  c.sb(c.a3 + kChildFlag, c.t5);
  c.t5 = 0 - c.t5;
  c.sb(c.t4 + kChildFlag, c.t5);
  std::array<std::uint32_t, 4> primary{};
  std::array<std::uint32_t, 4> alt{};
  for (unsigned i = 0; i != 4; ++i) {
    alt[i] = c.at + child(i);
    primary[i] = c.s3 + child(i);
  }
  c.t4 = alt[0];
  c.t5 = alt[1];
  c.t6 = alt[2];
  c.t7 = alt[3];
  for (unsigned i = 0; i != 4; ++i) {
    child(i) = primary[i];
  }
  for (unsigned i = 0; i != 4; ++i) {
    c.sh(primary[i] + kLodLevel, 0);
  }
  for (unsigned i = 0; i != 4; ++i) {
    c.sh(alt[i] + kLodLevel, 0);
  }
  splitAttributes(fan_ ? SplitLayout::Fan : SplitLayout::Quarters, SplitOrigin::Fresh, c.a3, primary, alt);
  return true;
}

// A primitive already split keeps its children, but a change of layout or of texture detail cuts them again.
void SplitEngine::adoptChildren() {
  MeshCpu &c = c_;
  if (negative(c.s6)) {
    c.t4 = (c.a3 - c.s3) + c.at;
    c.t0 = c.lw(c.t4 + 8);
    c.t2 = c.lw(c.t4 + 8 + f_.stride);
    c.sw(c.a3 + 8, c.t0);
    c.sw(c.a3 + 8 + f_.stride, c.t2);
    c.s6 = 0 - c.s6;
    c.sb(c.a3 + kChildFlag, c.s6);
  } else {
    c.t0 = c.lw(c.a3 + 8);
    c.t2 = c.lw(c.a3 + 8 + f_.stride);
  }
  c.s6 -= 1;
  c.t1 = c.t0 >> 16;
  c.t3 = c.t2 >> 16;
  c.t0 &= 0xFFFFu;
  c.t2 &= 0xFFFFu;
  for (unsigned i = 0; i != 4; ++i) {
    child(i) = (child(i) << 2) + c.s3;
  }
  c.v1 = MeshCpu::slt(c.v0, fanBelow_);
  c.a0 = c.lb(kLodChanged);
  fan_ = c.v1 != 0u;
  const bool wrongLayout = fan_ ? c.s6 == 0u : c.sgn(c.s6) > 0;
  if (!wrongLayout && c.sgn(c.a0) <= 0) {
    return;
  }
  c.sb(c.a3 + kChildFlag, fan_ ? 2u : 1u);
  const std::array<std::uint32_t, 4> primary{c.t0, c.t1, c.t2, c.t3};
  splitAttributes(fan_ ? SplitLayout::Fan : SplitLayout::Quarters, SplitOrigin::Adopted, c.a3, primary, {});
}

// A culled quarter hands back whatever it held.
void SplitEngine::cullQuarter(unsigned i) {
  MeshCpu &c = c_;
  c.t4 = c.lb(child(i) + kChildFlag);
  c.t5 = c.ra;
  c.a3 = child(i);
  if (c.t4 != 0u) {
    release(f_.sites.culled[i]);
    c.ra = c.t5;
  }
}

// Calls the subdivider on the child as a primitive of its own, in a new frame. True when it handled the child.
bool SplitEngine::subdivideChild(unsigned i, std::span<const unsigned> ring) {
  MeshCpu &c = c_;
  c.s0 = c.t0;
  c.s2 = c.t1;
  c.s5 = c.t2;
  c.s6 = c.t3;
  c.a3 = child(i);
  std::array<std::uint32_t, 4> vertices{};
  for (unsigned k = 0; k != ring.size(); ++k) {
    vertices[k] = vertexOf(ring[k]);
    c.holdScreen(k, c.loadVertex(c.t9 + points_[ring[k]].sxy));
  }
  c.t0 = vertices[0];
  c.t1 = vertices[1];
  c.t2 = vertices[2];
  if (ring.size() == 4) {
    c.t3 = vertices[3];
  }
  c.t9 += split_frame::kSize;
  for (unsigned k = 0; k != ring.size(); ++k) {
    c.sw(c.t9 + split_frame::kVertices + 4u * k, vertices[k]);
  }
  if (texels_) {
    std::array<MeshCpu::Texel, 4> &corners = c.texels.emplace();
    for (unsigned k = 0; k != ring.size(); ++k) {
      corners.at(k) = texels_->at(ring[k]);
    }
  }
  c.ra = f_.sites.subdivide[i];
  f_.subdivide(c);
  c.texels.reset();
  c.t9 -= split_frame::kSize;
  c.t0 = c.s0;
  c.t1 = c.s2;
  c.t2 = c.s5;
  c.t3 = c.s6;
  return c.v0 != 0u;
}

void SplitEngine::releaseWhole(unsigned i) {
  MeshCpu &c = c_;
  c.t4 = c.lb(child(i) + kChildFlag);
  c.t5 = c.ra;
  c.a3 = child(i);
  if (c.t4 != 0u) {
    release(f_.sites.whole[i]);
    c.ra = c.t5;
  }
}

std::array<NearClip::Corner, 4> SplitEngine::nearCorners(std::span<const unsigned> corners) const {
  std::array<NearClip::Corner, 4> at{};
  for (unsigned k = 0; k != corners.size(); ++k) {
    at.at(k) = {vertexOf(corners[k]), depth(corners[k]), c_.loadVertex(c_.t9 + points_[corners[k]].sxy)};
  }
  return at;
}

bool SplitEngine::shownNear(std::span<const unsigned> corners) const {
  const NearClip clip(c_);
  if (!clip.open() || std::ranges::none_of(corners, [&](unsigned point) {
        return clip.saturated(depth(point));
      })) {
    return false;
  }
  const std::array<NearClip::Corner, 4> at = nearCorners(corners);
  return clip.shown(std::span(at).first(corners.size()), clip.picture(), true);
}

bool SplitEngine::drawNear(ChildLink child, std::span<const unsigned> corners) const {
  const NearClip clip(c_);
  if (!clip.open() || std::ranges::none_of(corners, [&](unsigned point) {
        return clip.saturated(depth(point));
      })) {
    return false;
  }
  const std::array<NearClip::Corner, 4> at = nearCorners(corners);
  NearClip::Piece piece{.corners = std::span(at).first(corners.size()), .words = {}, .textured = f_.textured()};
  for (unsigned k = 0; k != corners.size(); ++k) {
    piece.words.colour.at(k) = c_.lw(child.packet + f_.colour(k));
    piece.words.texel.at(k) = piece.textured ? c_.lw(child.packet + f_.uv(k)) : 0u;
    piece.texels.at(k) = texels_ ? texels_->at(corners[k])
                                 : MeshCpu::Texel{static_cast<double>(piece.words.texel.at(k) & 0xFFu),
                                                  static_cast<double>((piece.words.texel.at(k) >> 8u) & 0xFFu)};
  }
  clip.draw(piece, c_.lhu(child.bucket) + c_.a2);
  return true;
}

// Puts a child on the ordering table at `bucket`, the address of the offset its depth selects, and fills in its
// corners.
void SplitEngine::link(ChildLink child, std::uint32_t command, std::span<const unsigned> corners) {
  MeshCpu &c = c_;
  if (drawNear(child, corners)) {
    return;
  }
  if (c.splitOnHost) {
    drawPiece(child, command, corners);
    return;
  }
  const std::uint32_t packet = child.packet;
  c.at = child.bucket;
  c.t4 = command;
  c.t5 = c.lhu(c.at + 0);
  c.t6 = packet << 8;
  c.at = c.t5 + c.a2;
  c.v1 = c.lw(c.at + 0);
  c.t6 >>= 8;
  c.v1 += c.t4;
  c.sw(c.at + 0, c.t6);
  c.sw(packet + 0, c.v1);
  for (unsigned k = 0; k != corners.size(); ++k) {
    c.storeVertex(packet + f_.xy(k), c.loadVertex(c.t9 + points_[corners[k]].sxy));
  }
}

// The child as a host packet: its attributes as the split wrote them, its corners from the frame.
void SplitEngine::drawPiece(ChildLink child, std::uint32_t command, std::span<const unsigned> corners) {
  const std::uint32_t words = command >> 24;
  SlotlessPackets::Packet packet;
  for (std::uint32_t i = 0; i != words; ++i) {
    packet.store(i, c_.lw(child.packet + 4u + 4u * i));
  }
  for (unsigned k = 0; k != corners.size(); ++k) {
    const psx::gte::ProjectedVertex vertex = c_.loadVertex(c_.t9 + points_[corners[k]].sxy);
    const std::uint32_t word = f_.xy(k) / 4u - 1u;
    if (texels_ && f_.textured()) {
      const PlacedTexel texel(texels_->at(corners[k]));
      packet.store(word + 1u, (c_.lw(child.packet + f_.uv(k)) & 0xFFFF0000u) | texel.word());
      packet.storeVertex(word, texel.carriedBy(vertex));
    } else {
      packet.storeVertex(word, vertex);
    }
  }
  Core &core = c_.memory().core();
  session(core).slotlessPackets.put(core, packet, words, c_.lhu(child.bucket) + c_.a2, core.active_native_address);
}

void SplitEngine::releaseSpare() {
  MeshCpu &c = c_;
  c.t4 = c.lb(c.t3 + kChildFlag);
  c.t5 = c.ra;
  c.a3 = c.t3;
  if (c.t4 != 0u) {
    release(f_.sites.spare);
    c.ra = c.t5;
  }
}

void SplitEngine::swapLastCorners(std::uint32_t packet) {
  MeshCpu &c = c_;
  c.t6 = c.lw(packet + f_.colour(2));
  c.t7 = c.lw(packet + f_.colour(3));
  c.sw(packet + f_.colour(3), c.t6);
  c.sw(packet + f_.colour(2), c.t7);
  if (f_.textured()) {
    c.t6 = c.lh(packet + f_.uv(2));
    c.t7 = c.lh(packet + f_.uv(3));
    c.sh(packet + f_.uv(3), c.t6);
    c.sh(packet + f_.uv(2), c.t7);
  }
}

// A fan child is a quad when its edge was cut short by a neighbour, which keeps the edge's middle as a corner,
// else a triangle; the packet's last two corners swap places when the form changes.
void SplitEngine::band(unsigned i, const Band &b) {
  MeshCpu &c = c_;
  const std::uint32_t packet = child(i);
  if (!visible(b.mask) && !shownNear(b.quad)) {
    return;
  }
  c.at = depth(b.depths[0]) + depth(b.depths[1]);
  c.at += depth(b.depths[2]);
  const std::uint32_t sum = c.at + depth(b.depths[3]);
  c.t4 = c.lb(packet + kChildFlag);
  c.t5 = c.ra;
  c.a3 = packet;
  if (c.t4 != 0u) {
    c.s0 = c.v0;
    release(f_.sites.band[i]);
    c.v0 = c.s0;
    c.ra = c.t5;
  }
  c.t6 = c.v0 & b.edge;
  const bool isQuad = c.t6 != 0u;
  c.t6 = c.lb(packet + kUvFlag);
  const bool swapped = (c.t6 & kSwapped) != 0u;
  c.t7 = c.t6 & kSwapped;
  c.t6 = isQuad ? (c.t6 | kSwapped) : (c.t6 & 0xFFF7u);
  if (swapped != isQuad) {
    c.sb(packet + kUvFlag, c.t6);
    swapLastCorners(packet);
  }
  const std::uint32_t bucket = ((sum >> 2) & 0xFFFCu) + c.s1;
  if (isQuad) {
    link({.packet = packet, .bucket = bucket}, f_.quadCommand, b.quad);
  } else {
    link({.packet = packet, .bucket = bucket}, f_.triangleCommand, b.triangle);
  }
}

} // namespace ts2
