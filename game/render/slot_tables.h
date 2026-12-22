// slot_tables.h — which objects in view hold a table of packet slots, and what the others are drawn with.
#pragma once

#include <cstdint>
#include <unordered_set>
#include <vector>

class Core;

namespace ts2 {

// The world pass gives each object that enters a list a table of its polygons' slots from one pool (0x80023C14) and
// does not draw an object that gets none. An object without one, and one past the console's own distances, borrows a
// table of zeros for the pass: its polygons are drawn without a slot (SlotlessPackets). So the pool serves the objects
// the console draws, whose near polygons are split.
class SlotTables {
public:
  static void install(Core &core);
  // Whether the object being drawn borrows its table: a drawer that would store slots in it must not run.
  [[nodiscard]] static bool borrowed(Core &core);

  // The world pass begins; `kept` when its writes stay (not an in-between).
  void begin(Core &core, bool kept);
  // An object (its group) past the console's own distances is in view.
  void past(std::uint32_t group) {
    past_.insert(group);
  }

private:
  static void take(Core *core);
  static void merge(Core *core);
  struct List {
    std::uint32_t entries = 0; // their addresses
    std::uint32_t count = 0;
  };
  void release(Core &core, const List &list);
  void lend(Core &core, const List &list);

  std::unordered_set<std::uint32_t> past_;
  std::vector<std::uint32_t> lent_; // where the last kept pass put the borrowed table
  bool kept_ = false;
};

} // namespace ts2
