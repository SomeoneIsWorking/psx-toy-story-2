#include "render/slotless_packets.h"

#include "core.h"
#include "emit_memory.h"
#include "execution_exit.h"
#include "facts/guest_facts.h"
#include "frame/draw_replay.h"
#include "frame/draw_section.h"
#include "native_dispatch.h"
#include "ordering_table.h"
#include "runtime/session.h"

#include <lucent/log.h>

#include <ranges>

namespace ts2 {
namespace {

// A packet's GP0 words follow its header.
constexpr std::uint32_t wordAt(std::uint32_t offset) {
  return offset / 4u - 1u;
}

} // namespace

bool SlotlessPackets::add(const psx::present::EmitMemory &memory, const Polygon &polygon) {
  if (!open_) {
    return false;
  }
  // A trial of the walk, whose real run follows.
  if (memory.hosted()) {
    return true;
  }
  Packet packet;
  const PacketShape shape = polygon.shape;
  const PacketWords words = packetWords(memory, shape, polygon.descriptor, polygon.corners, polygon.level);
  const std::uint32_t step = shape.textured ? 12u : 8u;
  const std::uint32_t corners = shape.quad ? 4u : 3u;
  for (std::uint32_t i = 0; i != corners; ++i) {
    packet.store(wordAt(4u + i * step), words.colour[i]);
    packet.storeVertex(wordAt(8u + i * step), polygon.xy[i]);
    if (shape.textured) {
      packet.store(wordAt(12u + i * step), words.texel[i]);
    }
  }
  put(memory.core(), packet, corners * (step / 4u), polygon.head, polygon.site);
  return true;
}

void SlotlessPackets::put(
    Core &core, const Packet &packet, std::uint32_t words, std::uint32_t head, std::uint32_t site) {
  Gathered &out = gathered_.emplace_back();
  out.packet = packet;
  out.words = words;
  // At the bucket's head: drawn before what is linked there now, and after what is linked there next.
  const std::uint32_t chained = core.mem_r32(head) & psx::gpu::kOtNextAddressMask;
  out.after = chained == psx::gpu::kOtChainEnd || chained == psx::gpu::kOtChainEndZero;
  out.node = out.after ? head : psx::gpu::guestAddressOf(chained);
  out.site = site;
}

// Of two at one node the later is drawn first, as at a bucket's head.
void SlotlessPackets::linkGathered(Core &core) {
  const std::uint32_t root = core.mem_r32(facts::kDrawBuffer) + facts::kOrderingTableHead;
  for (const Gathered &at : std::views::reverse(gathered_)) {
    const psx::gpu::PacketView whole = at.packet.view();
    const psx::gpu::PacketView packet{whole.words.first(at.words), whole.places.first(at.words)};
    if (at.after) {
      core.hostPackets.insertAfter(core, root, at.node, packet, at.site);
    } else {
      core.hostPackets.insertBefore(core, root, at.node, packet, at.site);
    }
  }
  lucent::debug("ts2.detail", "{} polygons without a slot", gathered_.size());
  gathered_.clear();
}

void SlotlessPackets::worldPass(Core *core) {
  SlotlessPackets &self = session(*core).slotlessPackets;
  const std::uint32_t root = core->mem_r32(facts::kDrawBuffer) + facts::kOrderingTableHead;
  // A table built and never shown still holds what it was given.
  const bool kept = !replaying(*core);
  if (kept) {
    core->hostPackets.discard(root);
  }
  session(*core).slotTables.begin(*core, kept);
  session(*core).hudSides.begin(kept);
  session(*core).packetRoom.begin(*core);
  self.gathered_.clear();
  self.open_ = true;
  psx::cpu::callOriginalToReturn(
      *core, DrawSection::kWorldPass, psx::cpu::ExecutionBudget::currentTurn(*core), "world pass");
  self.open_ = false;
  self.linkGathered(*core);
  session(*core).hudSides.place(*core, root);
  session(*core).shoulderAim.drawCrosshair(*core, root);
}

void SlotlessPackets::install(Core &core) {
  psx::cpu::installNativeOverride(core, DrawSection::kWorldPass, "world-pass-slotless", &worldPass);
}

} // namespace ts2
