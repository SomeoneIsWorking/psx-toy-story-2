#include "render/packet_room.h"

#include "core.h"
#include "execution_exit.h"
#include "facts/guest_facts.h"
#include "gte.h"
#include "native_dispatch.h"
#include "runtime/session.h"

#include <lucent/log.h>

#include <optional>

namespace ts2 {
namespace {

constexpr unsigned kArgument0 = 4;
constexpr std::uint32_t kActor = 0x8002518Cu; // draws one actor of the draw list
// More than any one drawer's packets.
constexpr std::uint32_t kRoom = 0x4000u;

} // namespace

void PacketRoom::begin(Core &core) {
  begin_ = core.mem_r32(facts::kPacketCursor);
}

void PacketRoom::make(Core &core) const {
  const std::uint32_t buffer = core.mem_r32(facts::kDrawBuffer);
  if (begin_ < buffer + facts::kPacketPoolOffset || begin_ >= buffer + facts::kPolygonSlotsOffset) {
    return; // no world pass opened this buffer
  }
  if (buffer + facts::kPolygonSlotsOffset - core.mem_r32(facts::kPacketCursor) >= kRoom) {
    return;
  }
  // What was gathered for the packets here goes in beside them first.
  session(core).slotlessPackets.linkGathered(core);
  if (core.hostPackets.makeRoom(core,
                                {.root = buffer + facts::kOrderingTableHead,
                                 .begin = begin_,
                                 .end = buffer + facts::kPolygonSlotsOffset,
                                 .cursor = facts::kPacketCursor},
                                kRoom)) {
    lucent::debug("ts2.packets", "the packets from 0x{:08X} on moved to the host", begin_);
  }
}

void PacketRoom::actor(Core *core) {
  session(*core).packetRoom.make(*core);
  std::optional<psx::cpu::DepthUnit> named;
  if (const std::uint32_t actor = core->r[kArgument0]; session(*core).shoulderAim.fades(actor)) {
    named.emplace(core->gte(), 1.0F, 0.0F, actor);
  }
  psx::cpu::callOriginalToReturn(*core, kActor, psx::cpu::ExecutionBudget::currentTurn(*core), "actor");
}

void PacketRoom::install(Core &core) {
  psx::cpu::installNativeOverride(core, kActor, "actor-packet-room", &actor);
}

} // namespace ts2
