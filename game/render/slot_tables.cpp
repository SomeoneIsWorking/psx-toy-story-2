#include "render/slot_tables.h"

#include "core.h"
#include "execution_exit.h"
#include "native_dispatch.h"
#include "render/mesh_draw_call.h"
#include "render/static_mesh_drawer.h"
#include "render/title_window.h"
#include "runtime/session.h"

#include <lucent/log.h>

namespace ts2 {
namespace {

using title_window::kZeroTable;
using title_window::kZeroTableBytes;

constexpr std::uint32_t kTake = 0x80023C14u;  // (polygons, where the table's address goes)
constexpr std::uint32_t kMerge = 0x80027724u; // (count, previous count, list, previous list)
constexpr std::uint32_t kBuffer = 0x800A11E0u;

// The pool: blocks of a used halfword, a size in halfwords, the owner's address and the table.
constexpr std::uint32_t kPool = 0x800A4410u;
constexpr std::uint32_t kPoolEnd = 0x800A7098u;
constexpr std::uint32_t kBlockHeader = 8u;

// The objects of the second, nearer world pass (0x80026D34) have drawers of their own.
constexpr std::uint32_t kSecondPrevious = 0x800C26C8u;

// The free slots are the halfwords from a cursor up to a zero, at the latest the list's last halfword.
constexpr std::uint32_t kFreeSlotsEnd = 0x800BFC34u;
// The nearer list holds up to 300 slots in the rooms measured (Andy's House).
constexpr std::uint32_t kReserve = 400u;

constexpr std::uint32_t kEntryKind = 0xEu;
constexpr std::uint32_t kEntryGroup = 0x10u;
constexpr std::uint32_t kGroupInstance = 0x14u;
constexpr std::uint32_t kGroupTables = 0x18u; // per buffer
constexpr std::uint32_t kGroupPolygons = 0x20u;

// Whether 0x8002622C draws the entry through 0x800100E4 with a mesh its native body takes: that one draws without
// slots.
bool drawsWithoutSlots(Core &core, std::uint32_t entry) {
  std::uint32_t meshAt = 0;
  switch (core.mem_r8(entry + kEntryKind) & 0x2Fu) {
  case 1:
  case 4:
    meshAt = 0x14u;
    break;
  case 9:
  case 0xC:
    meshAt = 0x1Cu;
    break;
  default:
    return false;
  }
  const std::uint32_t group = core.mem_r32(entry + kEntryGroup);
  return core.mem_r16(group + kGroupPolygons) * 2u <= kZeroTableBytes &&
         StaticMeshDrawer::handlesMesh(core, core.mem_r32(core.mem_r32(group + kGroupInstance) + meshAt));
}

std::uint32_t blockHalfwords(std::int32_t polygons) {
  return ((static_cast<std::uint32_t>(polygons) + 1u) & 0xFFFEu) + kBlockHeader / 2u;
}

// Compacting an exhausted pool again for every object without a table is most of a field's work.
bool poolHas(Core &core, std::uint32_t halfwords) {
  std::uint32_t free = 0;
  for (std::uint32_t at = kPool; at < kPoolEnd;) {
    const std::uint32_t size = core.mem_r16(at + 2u);
    if (size == 0u) {
      return true; // not set up; the original's own business
    }
    if (core.mem_r16(at) == 0u) {
      free += size;
      if (free >= halfwords) {
        return true;
      }
    }
    at += size * 2u;
  }
  return false;
}

std::uint32_t tableAt(Core &core, std::uint32_t group) {
  return group + kGroupTables + core.mem_r32(kBuffer) * 4u;
}

} // namespace

bool SlotTables::borrowed(Core &core) {
  const std::uint32_t table = core.mem_r32(kInstanceSlotTable);
  return table >= kZeroTable && table < kZeroTable + kZeroTableBytes;
}

bool SlotTables::reserved(const psx::present::EmitMemory &memory, std::uint32_t cursor) {
  // A trial of a draw holds only what the draw may use up.
  if (memory.hosted() || !session(memory.core()).slotTables.reserving_) {
    return false;
  }
  const std::uint32_t last = cursor + 2u * kReserve;
  return last >= kFreeSlotsEnd || memory.mem_r16(last) == 0u;
}

void SlotTables::begin(Core &core, bool kept) {
  past_.clear();
  kept_ = kept;
  if (!kept) {
    return;
  }
  for (const std::uint32_t at : lent_) {
    if (core.mem_r32(at) == kZeroTable) {
      core.mem_w32(at, 0);
    }
  }
  lent_.clear();
}

void SlotTables::take(Core *core) {
  const std::uint32_t at = core->r[5];
  const std::uint32_t group = at - kGroupTables - core->mem_r32(kBuffer) * 4u;
  if (session(*core).slotTables.past_.contains(group) ||
      !poolHas(*core, blockHalfwords(static_cast<std::int32_t>(core->r[4])))) {
    core->mem_w32(at, 0);
    core->r[2] = 0;
    return;
  }
  psx::cpu::callOriginalToReturn(*core, kTake, psx::cpu::ExecutionBudget::currentTurn(*core), "slot table");
}

// Of the objects past the console's distances only those that draw without slots do so. One that went past them hands
// its table back once its polygons have handed back their slots.
void SlotTables::release(Core &core, const List &list) {
  for (std::uint32_t i = 0; i != list.count; ++i) {
    const std::uint32_t entry = core.mem_r32(list.entries + 4u * i);
    const std::uint32_t group = core.mem_r32(entry + kEntryGroup);
    const std::uint32_t at = tableAt(core, group);
    const std::uint32_t table = core.mem_r32(at);
    if (!past_.contains(group)) {
      continue;
    }
    if (!drawsWithoutSlots(core, entry)) {
      past_.erase(group);
      continue;
    }
    if (table < kPool || table >= kPoolEnd) {
      continue;
    }
    const std::uint32_t words = (core.mem_r16(table - 6u) - kBlockHeader / 2u) / 2u;
    bool empty = true;
    for (std::uint32_t word = 0; empty && word != words; ++word) {
      empty = core.mem_r32(table + 4u * word) == 0u;
    }
    if (empty) {
      core.mem_w16(table - kBlockHeader, 0);
      core.mem_w32(at, 0);
    }
  }
}

void SlotTables::lend(Core &core, const List &list) {
  std::uint32_t lent = 0;
  std::uint32_t undrawn = 0;
  for (std::uint32_t i = 0; i != list.count; ++i) {
    const std::uint32_t entry = core.mem_r32(list.entries + 4u * i);
    const std::uint32_t group = core.mem_r32(entry + kEntryGroup);
    const std::uint32_t at = tableAt(core, group);
    if (core.mem_r32(at) != 0u) {
      continue;
    }
    if (!drawsWithoutSlots(core, entry)) {
      ++undrawn;
      continue;
    }
    core.mem_w32(at, kZeroTable);
    ++lent;
    if (kept_) {
      lent_.push_back(at);
    }
  }
  lucent::debug("ts2.detail",
                "list 0x{:08X}: {} objects, {} without slots, {} not drawn",
                list.entries,
                list.count,
                lent,
                undrawn);
}

void SlotTables::merge(Core *core) {
  SlotTables &self = session(*core).slotTables;
  const List list{.entries = core->r[6], .count = core->r[4]};
  const bool drawnHere = core->r[7] != kSecondPrevious;
  if (drawnHere) {
    self.release(*core, list);
  }
  psx::cpu::callOriginalToReturn(*core, kMerge, psx::cpu::ExecutionBudget::currentTurn(*core), "world list merge");
  if (drawnHere) {
    self.lend(*core, list);
    return;
  }
  std::uint32_t undrawn = 0;
  for (std::uint32_t i = 0; i != list.count; ++i) {
    undrawn += core->mem_r32(tableAt(*core, core->mem_r32(core->mem_r32(list.entries + 4u * i) + kEntryGroup))) == 0u;
  }
  lucent::debug("ts2.detail", "nearer list: {} objects, {} not drawn", list.count, undrawn);
}

void SlotTables::install(Core &core) {
  psx::cpu::installNativeOverride(core, kTake, "slot-table-take", &take);
  psx::cpu::installNativeOverride(core, kMerge, "world-list-merge", &merge);
}

} // namespace ts2
