#include "front_end/viewfinder_frame.h"

#include "core.h"
#include "execution/guest_execution.h"
#include "execution_exit.h"
#include "facts/guest_facts.h"
#include "native_dispatch.h"
#include "widescreen/resident_widescreen.h"

#include <algorithm>
#include <cstdint>

namespace ts2 {
namespace {

constexpr std::uint32_t kDrawTintedImage = 0x80046550u;
constexpr std::uint32_t kAddPrim = 0x80084FCCu;
constexpr std::uint32_t kForegroundBucket = 0x2BCu;
// The level select's eight calls return between these.
constexpr std::uint32_t kFirstReturn = 0x800DB1B4u;
constexpr std::uint32_t kLastReturn = 0x800DB35Cu;

constexpr std::int32_t kTile = 128;
constexpr std::int32_t kRightTileX = 384;
// Columns of the frame with no lettering over or under the opening: 118..147 and 384..408.
constexpr std::int32_t kPlainLeft = 128;
constexpr std::int32_t kPlainRight = 388;
constexpr std::int32_t kPlainWidth = 16;

// SPRT: x +8, u +0xC, width +0x10; 0x14 bytes.
constexpr std::uint32_t kSpriteBytes = 0x14u;

// The sprite the call just linked, at `x`, again at `to` with `width` columns from `from`.
bool repeat(Core &core, std::uint32_t sprite, std::int32_t x, std::int32_t from, std::int32_t to, std::int32_t width) {
  const std::uint32_t packet = core.mem_r32(facts::kPacketCursor);
  for (std::uint32_t at = 0; at != kSpriteBytes; at += 4u) {
    core.mem_w32(packet + at, core.mem_r32(sprite + at));
  }
  core.mem_w8(packet + 3u, 4u);
  core.mem_w16(packet + 8u, static_cast<std::uint16_t>(to));
  core.mem_w8(packet + 0xCu, static_cast<std::uint8_t>(core.mem_r8(sprite + 0xCu) + (from - x)));
  core.mem_w16(packet + 0x10u, static_cast<std::uint16_t>(width));
  core.mem_w32(facts::kPacketCursor, packet + kSpriteBytes);
  core.r[4] = core.mem_r32(facts::kDrawBuffer) + kForegroundBucket;
  core.r[5] = packet;
  return psx::cpu::dispatchGuestOrPropagate(core, kAddPrim, "viewfinder frame");
}

void drawOriginal(Core &core) {
  psx::cpu::callOriginalToReturn(
      core, kDrawTintedImage, psx::cpu::ExecutionBudget::currentTurn(core), "tinted image");
}

void tintedImage(Core *core) {
  const std::uint32_t caller = core->r[31];
  const std::int32_t margin = -ResidentWidescreenCull::drawnColumns(*core).left;
  if (margin == 0 || caller < kFirstReturn || caller > kLastReturn) {
    drawOriginal(*core);
    return;
  }
  const auto x = static_cast<std::int32_t>(core->r[4]);
  const bool outerLeft = x == 0;
  const bool outerRight = x == kRightTileX;
  if (outerLeft || outerRight) {
    core->r[4] = static_cast<std::uint32_t>(outerLeft ? x - margin : x + margin);
  }
  drawOriginal(*core);
  if (x != kTile && !outerRight) {
    return;
  }
  // The tile holding a plain stretch also fills the gap beside it.
  const GuestRegisters saved(*core);
  const std::uint32_t sprite = core->mem_r32(facts::kPacketCursor) - kSpriteBytes;
  const std::int32_t from = outerRight ? kPlainRight : kPlainLeft;
  const std::int32_t gap = outerRight ? kRightTileX : kTile - margin;
  for (std::int32_t done = 0; done < margin; done += kPlainWidth) {
    if (!repeat(*core, sprite, x, from, gap + done, std::min(kPlainWidth, margin - done))) {
      return;
    }
  }
}

} // namespace

void ViewfinderFrame::install(Core &core) {
  psx::cpu::installNativeOverride(core, kDrawTintedImage, "viewfinder-frame", tintedImage);
}

} // namespace ts2
