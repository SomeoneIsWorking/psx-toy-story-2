#include "render/host_split.h"

#include "core.h"
#include "render/mesh_scratch.h"
#include "render/title_window.h"
#include "runtime/session.h"

namespace ts2 {
namespace {

using namespace mesh_scratch;
using namespace title_window;

constexpr std::uint32_t kChildFlag = 39u;
// A slot id counts words.
constexpr std::uint32_t kIdStep = kSplitPacketBytes / 4u;
static_assert(HostSplit::kPolygonSlot == kIdStep);

} // namespace

void HostSplit::install(Core &core) {
  for (std::uint32_t i = 0; i != kSplitChildren; ++i) {
    core.mem_w16(kSplitFree + i * 2u, static_cast<std::uint16_t>((i + 2u) * kIdStep));
  }
}

bool HostSplit::available(const MeshCpu &c) {
  return !c.splitOnHost && !c.memory().hosted() && session(c.memory().core()).slotlessPackets.open();
}

std::uint32_t HostSplit::polygonPacket() {
  return kSplitPackets + kPolygonSlot * 4u;
}

HostSplit::HostSplit(MeshCpu &c) : c_(c), packets_(c.s3), alt_(c.lw(kAltPackets)), free_(c.lw(kFree)), packet_(c.a3) {
  c.s3 = kSplitPackets;
  c.a3 = polygonPacket();
  c.sw(kAltPackets, kSplitAltPackets);
  c.sw(kFree, kSplitFree);
  c.splitOnHost = true;
}

HostSplit::~HostSplit() {
  c_.splitOnHost = false;
  c_.sw(kFree, free_);
  c_.sw(kAltPackets, alt_);
  c_.a3 = packet_;
  c_.s3 = packets_;
}

void HostSplit::adopt(std::uint32_t packet) {
  for (std::uint32_t at = 0; at != kSplitPacketBytes; at += 4u) {
    c_.sw(polygonPacket() + at, c_.lw(packet + at));
  }
  c_.sb(polygonPacket() + kChildFlag, 0);
}

} // namespace ts2
