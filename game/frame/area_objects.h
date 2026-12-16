// area_objects.h — the AreaObjects table 0x800A1274 (FrameCut::kAreaObjects): a count, then entry pointers. An
// entry's group +0x10 starts with the object's rotation (nine s16) and holds its instance at +0x14: position s32
// +0x00/+0x04/+0x08, angles s16 +0x0C/+0x0E/+0x10. RE: external/toystory2-decomp docs/notes/frame-loop.md.
#pragma once

#include "core.h"
#include "frame/frame_cut.h"

#include <cstdint>

namespace ts2::area_objects {

inline constexpr std::uint32_t kEntryGroup = 0x10u;
inline constexpr std::uint32_t kGroupInstance = 0x14u;

// The table, or 0 when no area is loaded.
inline std::uint32_t table(Core &core) {
  return core.mem_r32(FrameCut::kAreaObjects);
}
inline std::uint32_t count(Core &core, std::uint32_t table) {
  return core.mem_r32(table);
}
// Entry `index`, or 0.
inline std::uint32_t entry(Core &core, std::uint32_t table, std::uint32_t index) {
  return core.mem_r32(table + 4u + index * 4u);
}
inline std::uint32_t group(Core &core, std::uint32_t entry) {
  return core.mem_r32(entry + kEntryGroup);
}
inline std::uint32_t instance(Core &core, std::uint32_t group) {
  return core.mem_r32(group + kGroupInstance);
}

} // namespace ts2::area_objects
