#include "widescreen/resident_widescreen.h"

#include "core.h"
#include "execution/guest_execution.h"
#include "execution_exit.h"
#include "game.h"
#include "native_dispatch.h"

#include <algorithm>
#include <cstdint>

namespace ts2 {
namespace {

// The walk through the openings between areas, called with the literal console frame (0, 0x200, 0, 0xf0) at 0x80029AAC
// and recursing with the box it stored for the area it enters. It keeps the part of an opening's box inside its frame.
constexpr std::uint32_t kObjectCullLeaf = 0x80027AF0u;
constexpr std::uint32_t kCullLeft = 5; // $a1
constexpr std::uint32_t kCullRight = 6;

// The mesh submitter publishes an area's box here and drops mesh records outside it.
constexpr std::uint32_t kScreenRectPublisherLeaf = 0x80010000u;
constexpr std::uint32_t kPublishedLeft = 4; // $a0
constexpr std::uint32_t kPublishedRight = 5;
// The level select's box is the opening of its viewfinder (0x8002A070), whose frame stands at the picture's edges.
constexpr std::uint32_t kLevelId = 0x800A16A8u;
constexpr std::uint32_t kLevelSelect = 0x10u;
constexpr std::int32_t kOpeningLeft = 0x18;
constexpr std::int32_t kOpeningRight = 0x1E8;

// libgte's DivideGT4, which the hierarchical drawer 0x8002B6F0 hands its near quads. It drops a piece that lies past
// the GTE's screen centre by more than half the width in its DIVPOLYGON4, 0x200 for good.
constexpr std::uint32_t kDividedQuadLeaf = 0x80084154u;
constexpr std::uint32_t kDividedQuadWork = 0x38u; // on the stack: its 15th argument
constexpr std::uint32_t kDividedQuadWidth = 0x4u;

// The retail screen width the subdividers test against (`sltiu ...,0x200`).
constexpr std::int32_t kRetailColumns = 512;
// 0x80029614 takes a box within this many columns of the frame as the frame.
constexpr std::int32_t kFrameSlack = 2;

void widenColumns(Core &core, std::uint32_t left, std::uint32_t right) {
  const ScreenColumns wide = ResidentWidescreenCull::widened(
      core, {.left = static_cast<std::int32_t>(core.r[left]), .right = static_cast<std::int32_t>(core.r[right])});
  core.r[left] = static_cast<std::uint32_t>(wide.left);
  core.r[right] = static_cast<std::uint32_t>(wide.right);
}

void objectCullOverride(Core *core) {
  widenColumns(*core, kCullLeft, kCullRight);
  psx::cpu::callOriginalToReturn(
      *core, kObjectCullLeaf, psx::cpu::ExecutionBudget::currentTurn(*core), "object visibility cull original");
}

void screenRectPublisherOverride(Core *core) {
  const bool opening = core->mem_r32(kLevelId) == kLevelSelect && core->r[kPublishedLeft] == kOpeningLeft &&
                       core->r[kPublishedRight] == kOpeningRight;
  if (opening) {
    const ScreenColumns drawn = ResidentWidescreenCull::drawnColumns(*core);
    core->r[kPublishedLeft] = static_cast<std::uint32_t>(kOpeningLeft + drawn.left);
    core->r[kPublishedRight] = static_cast<std::uint32_t>(kOpeningRight + drawn.right - kRetailColumns);
  } else {
    widenColumns(*core, kPublishedLeft, kPublishedRight);
  }
  psx::cpu::callOriginalToReturn(
      *core, kScreenRectPublisherLeaf, psx::cpu::ExecutionBudget::currentTurn(*core), "screen rect publisher original");
}

void dividedQuadOverride(Core *core) {
  const ScreenColumns drawn = ResidentWidescreenCull::drawnColumns(*core);
  const std::uint32_t work = core->mem_r32(core->r[29] + kDividedQuadWork);
  core->mem_w32(work + kDividedQuadWidth, static_cast<std::uint32_t>(drawn.right - drawn.left));
  psx::cpu::callOriginalToReturn(
      *core, kDividedQuadLeaf, psx::cpu::ExecutionBudget::currentTurn(*core), "divided quad original");
}

} // namespace

void ResidentWidescreenCull::install(Core &core) {
  psx::cpu::installNativeOverride(core, kObjectCullLeaf, "object-visibility-cull", objectCullOverride);
  psx::cpu::installNativeOverride(core, kScreenRectPublisherLeaf, "screen-rect-publisher", screenRectPublisherOverride);
  psx::cpu::installNativeOverride(core, kDividedQuadLeaf, "divided-quad-width", dividedQuadOverride);
}

bool ResidentWidescreenCull::active(const Core &core) {
  return core.game != nullptr && core.game->guestDisplay.plan().widescreen();
}

ScreenColumns ResidentWidescreenCull::drawnColumns(const Core &core) {
  const std::int32_t margin = active(core) ? core.game->guestDisplay.plan().presentationHorizontalMargin : 0;
  return {.left = -margin, .right = kRetailColumns + margin};
}

ScreenColumns ResidentWidescreenCull::widened(const Core &core, ScreenColumns box) {
  if (!active(core)) {
    return box;
  }
  const ScreenColumns drawn = drawnColumns(core);
  // A shaking picture moves the whole frame.
  const bool frame = box.right - box.left >= kRetailColumns;
  if (frame || box.left <= kFrameSlack) {
    box.left = std::min(box.left, drawn.left);
  }
  if (frame || box.right >= kRetailColumns - kFrameSlack) {
    box.right = std::max(box.right, drawn.right);
  }
  return box;
}

} // namespace ts2
