#include "render/panorama_backdrop.h"

#include "core.h"
#include "execution/guest_execution.h"
#include "facts/guest_facts.h"
#include "native_dispatch.h"
#include "widescreen/resident_widescreen.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <lucent/log.h>
#include <vector>

namespace ts2 {
namespace {

constexpr std::uint32_t kPanoramaBackdrop = 0x8003EFD4u;
// libgpu SetShadeTex(p, 1), AddPrim(ot, p), SetDrawMode(p, dfe, dtd, tpage, RECT *).
constexpr std::uint32_t kSetShadeTex = 0x800850A8u;
constexpr std::uint32_t kAddPrim = 0x80084FCCu;
constexpr std::uint32_t kSetDrawMode = 0x80086960u;

// s32: 1 while the backdrop shows only through the regions listed at kRegionSource; their count.
constexpr std::uint32_t kRegionMode = 0x800A130Cu;
constexpr std::uint32_t kRegionCount = 0x800A1220u;
constexpr std::uint32_t kRegionSource = 0x800A4398u;
// The regions as the loops test them: s16 left, top, right, bottom, both edges inclusive.
constexpr std::uint32_t kRegions = 0x1F800000u;
constexpr std::uint32_t kRegionBytes = 8u;
// s32: the level index; level 2 always draws.
constexpr std::uint32_t kLevel = 0x800A16A8u;
constexpr std::int32_t kAlwaysDrawnLevel = 2;

// s16: the camera yaw the strip scrolls by.
constexpr std::uint32_t kCameraYaw = 0x800A161Au;
// gp+0x58 (s32, -1 until the first run), gp+0x68C, gp+0x528, gp+0x4E8: the last yaw column, the yaw step, the
// accumulated yaw and the strip's scroll column.
constexpr std::uint32_t kYawColumn = 0x800A0D30u;
constexpr std::uint32_t kYawStep = 0x800A1364u;
constexpr std::uint32_t kAccumulatedYaw = 0x800A1200u;
constexpr std::uint32_t kScroll = 0x800A11C0u;
// gp+8 (s32): a scroll column that replaces the camera's, unless -0x8000.
constexpr std::uint32_t kScrollOverride = 0x800A0CE0u;
constexpr std::int32_t kNoScrollOverride = -0x8000;
// s32: the strip's width and height.
constexpr std::uint32_t kStripWidth = 0x8009A688u;
constexpr std::uint32_t kStripHeight = 0x8009A68Cu;
// s32: the horizon's screen row (negative: rows above the top), and the backdrop's visibility (drawn above 0x800).
constexpr std::uint32_t kHorizon = 0x800BE32Cu;
constexpr std::uint32_t kVisibility = 0x800BE330u;
constexpr std::int32_t kVisibleAbove = 0x800;
// s16: the rows the backdrop covers.
constexpr std::uint32_t kCoveredRows = 0x800A13AEu;
// s16 texture page, u16 CLUT of the strip's first 256 columns; the next page holds the rest.
constexpr std::uint32_t kStripTexturePage = 0x800CD2C0u;
constexpr std::uint32_t kStripClut = 0x800CD2C2u;
constexpr std::int32_t kNextTexturePage = 2;
// Both texture pages link into the table at this offset of the draw buffer.
constexpr std::uint32_t kBackdropBucket = 0x18A0u;

constexpr std::int32_t kTileWidth = 0x40;
constexpr std::int32_t kTileHeight = 0x20;
constexpr std::int32_t kPageColumns = 0x100;
constexpr std::int32_t kScreenRows = 0xF0;
// Rows -31..239 have a tile on screen.
constexpr std::uint32_t kRowLimit = 0x10F;
constexpr std::int16_t kRetailRight = 0x200;

// SPRT, 0x14 bytes: tag, colour (count 4 at +3, code 0x64 at +7), x, y, u, v, CLUT, w, h.
constexpr std::uint8_t kSpriteWords = 4;
constexpr std::uint8_t kSpriteCode = 0x64;
constexpr std::uint32_t kSpriteBytes = 0x14u;
constexpr std::uint32_t kDrawModeBytes = 0xCu;

// The guest's frame: the fifth SetDrawMode argument at sp+0x10, its RECT at sp+0x18.
constexpr std::uint32_t kFrameBytes = 0x68u;
constexpr std::uint32_t kStackArgumentOffset = 0x10u;
constexpr std::uint32_t kRectOffset = 0x18u;

struct Region {
  std::int32_t left;
  std::int32_t top;
  std::int32_t right;
  std::int32_t bottom;
};

void backdropOverride(Core *core) {
  PanoramaBackdrop::run(*core);
}

bool call(Core &core, std::uint32_t address, std::uint32_t a0, std::uint32_t a1) {
  core.r[4] = a0;
  core.r[5] = a1;
  return psx::cpu::dispatchGuestOrPropagate(core, address, "panorama backdrop");
}

std::int32_t stripWidth(Core &core) {
  const auto width = static_cast<std::int32_t>(core.mem_r32(kStripWidth));
  if (width <= 0) {
    // Retail divides by it (break 7 on zero).
    lucent::error("ts2-backdrop", "panorama strip width {} at 0x{:08X}", width, kStripWidth);
    std::abort();
  }
  return width;
}

// The yaw's column on a 256-column circle, as the guest rounds it: (yaw * 0xE00) / 0x2000, low byte.
std::int32_t yawColumn(std::int32_t yaw) {
  auto scaled = static_cast<std::int32_t>(static_cast<std::uint32_t>(yaw) * 0xE00u);
  if (scaled < 0) {
    scaled += 0x1FFF;
  }
  return (scaled >> 13) & 0xFF;
}

void scroll(Core &core) {
  const std::int32_t width = stripWidth(core);
  const std::int32_t yaw = -core.mem_r16s(kCameraYaw);
  if (static_cast<std::int32_t>(core.mem_r32(kYawColumn)) == -1) {
    core.mem_w32(kYawStep, static_cast<std::uint32_t>(yaw));
    core.mem_w32(kAccumulatedYaw, static_cast<std::uint32_t>(yaw));
    core.mem_w32(kScroll, static_cast<std::uint32_t>(yawColumn(yaw) % width));
  } else {
    std::int32_t step = yaw - static_cast<std::int32_t>(core.mem_r32(kYawStep));
    if (step < -0x800) {
      step += 0x1000;
    } else if (step > 0x800) {
      step -= 0x1000;
    }
    const std::int32_t accumulated = static_cast<std::int32_t>(core.mem_r32(kAccumulatedYaw)) + step;
    core.mem_w32(kAccumulatedYaw, static_cast<std::uint32_t>(accumulated));
    core.mem_w32(kYawStep, static_cast<std::uint32_t>(yaw));
    std::int32_t moved = yawColumn(accumulated) - static_cast<std::int32_t>(core.mem_r32(kYawColumn));
    if (moved < -0x80) {
      moved += 0x100;
    } else if (moved > 0x80) {
      moved -= 0x100;
    }
    std::int32_t column = (static_cast<std::int32_t>(core.mem_r32(kScroll)) + moved) % width;
    while (column < 0) {
      column += width;
    }
    core.mem_w32(kScroll, static_cast<std::uint32_t>(column));
  }
  core.mem_w32(kYawColumn,
               static_cast<std::uint32_t>(yawColumn(static_cast<std::int32_t>(core.mem_r32(kAccumulatedYaw)))));
}

// Retail's one default region is the console frame; a widened picture's is the drawn columns.
std::vector<Region> regions(Core &core, bool defaultRegion) {
  const auto count = static_cast<std::int32_t>(core.mem_r32(kRegionCount));
  std::vector<Region> out;
  for (std::int32_t i = 0; i < count; ++i) {
    const std::uint32_t at = kRegions + static_cast<std::uint32_t>(i) * kRegionBytes;
    out.push_back({core.mem_r16s(at), core.mem_r16s(at + 2u), core.mem_r16s(at + 4u), core.mem_r16s(at + 6u)});
  }
  if (defaultRegion && !out.empty()) {
    const ScreenColumns columns = ResidentWidescreenCull::drawnColumns(core);
    out.front().left = columns.left;
    out.front().right = columns.right;
  }
  return out;
}

bool showsThrough(const std::vector<Region> &regions, std::int32_t x, std::int32_t top, std::int32_t bottom) {
  for (const Region &region : regions) {
    if (x <= region.right && region.left <= x + kTileWidth && top <= region.bottom && region.top <= bottom) {
      return true;
    }
  }
  return false;
}

class Emitter {
public:
  Emitter(Core &core, std::uint32_t frame) : core_(core), frame_(frame) {}

  bool sprite(std::int32_t x, std::int32_t y, std::int32_t u, std::int32_t v, std::int32_t height) {
    const std::uint32_t packet = core_.mem_r32(facts::kPacketCursor);
    core_.mem_w8(packet + 3u, kSpriteWords);
    core_.mem_w8(packet + 7u, kSpriteCode);
    if (!call(core_, kSetShadeTex, packet, 1u)) {
      return false;
    }
    core_.mem_w8(packet + 0xCu, static_cast<std::uint8_t>(u));
    core_.mem_w16(packet + 0xEu, core_.mem_r16(kStripClut));
    core_.mem_w8(packet + 0xDu, static_cast<std::uint8_t>(v));
    core_.mem_w16(packet + 0x10u, kTileWidth);
    core_.mem_w16(packet + 8u, static_cast<std::uint16_t>(x));
    core_.mem_w16(packet + 0x12u, static_cast<std::uint16_t>(height));
    core_.mem_w16(packet + 0xAu, static_cast<std::uint16_t>(y));
    core_.mem_w32(facts::kPacketCursor, packet + kSpriteBytes);
    return call(core_, kAddPrim, core_.mem_r32(facts::kDrawBuffer) + kBackdropBucket, packet);
  }

  bool drawMode(std::int32_t texturePage) {
    const std::uint32_t packet = core_.mem_r32(facts::kPacketCursor);
    const std::uint32_t rect = frame_ + kRectOffset;
    core_.mem_w16(rect + 4u, kPageColumns);
    core_.mem_w16(rect + 6u, kPageColumns);
    core_.mem_w16(rect + 0u, 0u);
    core_.mem_w16(rect + 2u, 0u);
    core_.mem_w32(frame_ + kStackArgumentOffset, rect);
    core_.r[6] = 1u;
    core_.r[7] = static_cast<std::uint32_t>(texturePage);
    if (!call(core_, kSetDrawMode, packet, 1u) ||
        !call(core_, kAddPrim, core_.mem_r32(facts::kDrawBuffer) + kBackdropBucket, packet)) {
      return false;
    }
    core_.mem_w32(facts::kPacketCursor, core_.mem_r32(facts::kPacketCursor) + kDrawModeBytes);
    return true;
  }

private:
  Core &core_;
  std::uint32_t frame_;
};

// One strip column's repeats along a tile row: retail starts at the scroll and repeats right to column 512;
// the drawn columns add the repeats that reach into either margin.
template <typename Tile> bool repeats(Core &core, std::int32_t u, Tile &&tile) {
  const ScreenColumns columns = ResidentWidescreenCull::drawnColumns(core);
  const std::int32_t width = stripWidth(core);
  std::int32_t x = u - static_cast<std::int32_t>(core.mem_r32(kScroll));
  while (x - width + kTileWidth > columns.left) {
    x -= width;
  }
  for (; x < columns.right; x += width) {
    if (x + kTileWidth > columns.left && !tile(x)) {
      return false;
    }
  }
  return true;
}

} // namespace

void PanoramaBackdrop::install(Core &core) {
  psx::cpu::installNativeOverride(
      core, kPanoramaBackdrop, "panorama-backdrop", backdropOverride, psx::cpu::NativeReturn::Void);
}

void PanoramaBackdrop::run(Core &core) {
  const bool regionMode = core.mem_r32(kRegionMode) == 1u;
  const bool alwaysDrawn = static_cast<std::int32_t>(core.mem_r32(kLevel)) == kAlwaysDrawnLevel;
  if (regionMode && core.mem_r32(kRegionCount) == 0u && !alwaysDrawn) {
    return;
  }
  const GuestRegisters saved(core);
  core.r[29] -= kFrameBytes;
  const std::uint32_t frame = core.r[29];

  const bool defaultRegion = !regionMode || alwaysDrawn;
  if (defaultRegion) {
    core.mem_w32(kRegionCount, 1u);
    core.mem_w16(kRegions + 4u, static_cast<std::uint16_t>(kRetailRight));
    core.mem_w16(kRegions + 0u, 0u);
    core.mem_w16(kRegions + 6u, kScreenRows);
    core.mem_w16(kRegions + 2u, 0u);
  } else {
    const auto count = static_cast<std::int32_t>(core.mem_r32(kRegionCount));
    for (std::int32_t i = 0; i < count; ++i) {
      const std::uint32_t offset = static_cast<std::uint32_t>(i) * kRegionBytes;
      core.mem_w32(kRegions + offset, core.mem_r32(kRegionSource + offset));
      core.mem_w32(kRegions + offset + 4u, core.mem_r32(kRegionSource + offset + 4u));
    }
  }

  scroll(core);

  std::int32_t hidden = 0;
  if (const auto horizon = static_cast<std::int32_t>(core.mem_r32(kHorizon)); horizon < 0) {
    hidden = -horizon;
    core.mem_w32(kHorizon, 0u);
  }
  if (const auto override = static_cast<std::int32_t>(core.mem_r32(kScrollOverride)); override != kNoScrollOverride) {
    core.mem_w32(kScroll, static_cast<std::uint32_t>(override));
  }
  const auto height = static_cast<std::int32_t>(core.mem_r32(kStripHeight));
  if (height < hidden || hidden < 0 || static_cast<std::int32_t>(core.mem_r32(kVisibility)) <= kVisibleAbove) {
    return;
  }
  const auto horizon = static_cast<std::int32_t>(core.mem_r32(kHorizon));
  core.mem_w16(kCoveredRows, static_cast<std::uint16_t>(height - hidden));
  if (static_cast<std::int16_t>(height - hidden) + horizon > kScreenRows) {
    core.mem_w16(kCoveredRows, static_cast<std::uint16_t>(kScreenRows - horizon));
  }
  const std::int32_t top = hidden - horizon;
  const std::int32_t firstPageColumns = std::min(stripWidth(core), kPageColumns);
  if (core.mem_r16s(kCoveredRows) < 0) {
    return;
  }

  const std::vector<Region> shown = regions(core, defaultRegion);
  Emitter emit(core, frame);
  std::int32_t rowHeight = kTileHeight;
  for (std::int32_t v = 0; v < static_cast<std::int32_t>(core.mem_r32(kStripHeight)); v += kTileHeight) {
    const auto stripHeight = static_cast<std::int32_t>(core.mem_r32(kStripHeight));
    if (stripHeight < v + kTileHeight) {
      rowHeight = stripHeight - v;
    }
    const std::int32_t y = v - top;
    if (static_cast<std::uint32_t>(y + 0x1F) >= kRowLimit) {
      continue;
    }
    for (std::int32_t u = 0; u < firstPageColumns; u += kTileWidth) {
      const bool linked = repeats(core, u, [&](std::int32_t x) {
        return !showsThrough(shown, x, y, y + rowHeight) || emit.sprite(x, y, u, v, rowHeight);
      });
      if (!linked) {
        return;
      }
    }
    const std::int32_t texturePage = core.mem_r16s(kStripTexturePage);
    if (!emit.drawMode(texturePage)) {
      return;
    }
    for (std::int32_t u = kPageColumns; u < stripWidth(core); u += kTileWidth) {
      const bool linked = repeats(core, u, [&](std::int32_t x) {
        const bool through = core.mem_r32(kRegionMode) == 0u || showsThrough(shown, x, y, y + kTileHeight);
        return !through || emit.sprite(x, y, u, v, kTileHeight);
      });
      if (!linked) {
        return;
      }
    }
    if (!emit.drawMode(texturePage + kNextTexturePage)) {
      return;
    }
  }
}

} // namespace ts2
