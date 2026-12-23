// title_window.h — what the title keeps in the expansion data window (Core::mapTitleData), beyond the console's memory.
#pragma once

#include "guest_memory_map.h"

#include <cstdint>

namespace ts2::title_window {

inline constexpr std::uint32_t kBase = psx::kKseg0Base | psx::kExpansion1PhysicalBase;

// The slot table an object without one borrows: zeros, never written.
inline constexpr std::uint32_t kZeroTable = kBase;
inline constexpr std::uint32_t kZeroTableBytes = 0x4000u;

// The packet slots a polygon is split into when the console's pool has none (HostSplit): a free list, and the two
// buffers' packets. Slot 0 names no slot, slot 1 is the polygon's own, and the splitters go three levels deep.
inline constexpr std::uint32_t kSplitPacketBytes = 0x40u;
inline constexpr std::uint32_t kSplitChildren = 4u + 16u + 64u;
inline constexpr std::uint32_t kSplitSlots = 2u + kSplitChildren;
inline constexpr std::uint32_t kSplitFree = kZeroTable + kZeroTableBytes;
inline constexpr std::uint32_t kSplitFreeBytes = 0x100u;
inline constexpr std::uint32_t kSplitPackets = kSplitFree + kSplitFreeBytes;
inline constexpr std::uint32_t kSplitAltPackets = kSplitPackets + kSplitSlots * kSplitPacketBytes;
static_assert((kSplitChildren + 4u) * 2u <= kSplitFreeBytes);

inline constexpr std::uint32_t kBytes = kSplitAltPackets + kSplitSlots * kSplitPacketBytes - kBase;

} // namespace ts2::title_window
