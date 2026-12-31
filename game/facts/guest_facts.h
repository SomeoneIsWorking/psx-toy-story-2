// SLUS_008.93 facts shared by the boot, frame, debug and render owners.
#pragma once

#include <cstdint>

namespace ts2::facts {

// Graphics init 0x80039D9C builds the buffer objects at 0x801BBD28/0x801DD21C. Each holds its ClearOTagR
// table (0x80085F5C, 0x57C buckets) at +0x2B4; the packets the frame's drawers link into it come from the
// pool at +0x1924.
inline constexpr uint32_t kGraphicsBufferA = 0x801BBD28u;
inline constexpr uint32_t kGraphicsBufferB = 0x801DD21Cu;
inline constexpr uint32_t kOrderingTableOffset = 0x2B4u;
inline constexpr uint32_t kOrderingTableBuckets = 0x57Cu;
// The reversed table's head, which DrawOTag takes: its last bucket.
inline constexpr uint32_t kOrderingTableHead = kOrderingTableOffset + (kOrderingTableBuckets - 1u) * 4u;
inline constexpr uint32_t kPacketPoolOffset = 0x1924u;
// The pool runs to the buffer's polygon slots, 0x73A of 52 bytes.
inline constexpr uint32_t kPolygonSlotsOffset = 0x9CF8u;
inline constexpr uint32_t kPacketPoolStride = kGraphicsBufferB - kGraphicsBufferA;

// gp+0x790: the buffer the resident update builds and the next deferred display 0x8003A888 draws.
inline constexpr uint32_t kDrawBuffer = 0x800A1468u;
// libgpu's DrawSync wrapper.
inline constexpr uint32_t kDrawSync = 0x80085A54u;
// Links the draw-mode packet every screen's frame opens with (SetDrawMode into the OT).
inline constexpr uint32_t kDrawModePacket = 0x80046A88u;

// The frame's drawers take packets at this cursor (gp+0x930) and add bucket offsets to the ordering table
// pointer (gp+0x3E4, bucket 4 of the selected buffer's table).
inline constexpr uint32_t kPacketCursor = 0x800A1608u;
inline constexpr uint32_t kOrderingTablePointer = 0x800A10BCu;
// Pointer to the u16 bucket offsets, one per OTZ at OTZ * 4.
inline constexpr uint32_t kBucketOffsets = 0x800A12F8u;
// gp+0x684: the deepest OTZ a primitive may take.
inline constexpr uint32_t kDepthLimit = 0x800A135Cu;
// Texture page entries, 16 bytes each: tpage, then CLUT base.
inline constexpr uint32_t kTexturePages = 0x800CD200u;
inline constexpr uint32_t kTexturePageTableBytes = 0x200u;

// Buzz's record, which opens with his position, three s32.
inline constexpr uint32_t kPlayer = 0x800B2188u;
// The camera's position, three s32 (0x8002C848).
inline constexpr uint32_t kCameraPosition = 0x1F800374u;

// VSync(-1) returns this word (0x8008866C lw 0x800A0000-0x2AC); the frame driver mirrors the host field count.
inline constexpr uint32_t kVSyncQueryCounter = 0x8009FD54u;

// Main loop 0x8007A9E8: the play loop runs while the exit reason (s16) is 0 or its fade countdown (s16) is
// nonzero; the reason then routes the loop (RE-24).
inline constexpr uint32_t kLoopExitReason = 0x800A136Eu;
inline constexpr uint32_t kExitCountdown = 0x800A155Cu;
inline constexpr uint32_t kPaused = 0x800A10F4u; // the update is the orbit one, with the menu

} // namespace ts2::facts
