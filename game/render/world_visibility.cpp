#include "render/world_visibility.h"

#include "core.h"
#include "execution_exit.h"
#include "facts/guest_facts.h"
#include "native_dispatch.h"
#include "render/distant_detail.h"
#include "render/slot_tables.h"
#include "runtime/session.h"
#include "widescreen/resident_widescreen.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace ts2 {
namespace {

constexpr std::uint32_t kAreaWalk = 0x80020074u;
constexpr std::uint32_t kFlaggedWalk = 0x8001ECD4u;
constexpr std::uint32_t kDrawObjects = 0x8002622Cu;

constexpr std::uint32_t kNearDistance = 0x800A14E8u;
constexpr std::uint32_t kFarDistance = 0x800A134Cu;
constexpr std::uint32_t kNearList = 0x800BB4D8u;
constexpr std::uint32_t kFarList = 0x800C0AB0u;
constexpr std::uint32_t kBuffer = 0x800A11E0u;

// The areas: byte +0 seen, byte +3 nonzero when seen through the box at +4 (s16 left, top, right, bottom), bytes of
// entries +0x10.
constexpr std::uint32_t kAreas = 0x800A8860u;
constexpr std::uint32_t kAreaCount = 0x800A1590u;
constexpr std::uint32_t kAreaBytes = 0x34u;
// The box's edges are whole columns and rows of vertices the GTE rounded.
constexpr std::int32_t kBoxSlack = 2;
// 0x8001ECD4's objects: a bit each, first the top one, in the buffer's 0x100 bytes.
constexpr std::uint32_t kSeenBits = 0x800B14A8u;

constexpr std::uint32_t kEntryBytes = 0x14u;
constexpr std::uint32_t kKindHidden = 5u;
constexpr std::uint32_t kKindFar = 0x40u;
constexpr std::uint32_t kKindBackdrop = 0x80u;
constexpr std::int64_t kBackdropRange = 0x600000; // squared, of a sixteenth of the distance
constexpr double kBackdropDepth = 20000.0;        // the area walk's only
constexpr std::uint32_t kGroup = 0x10u;
constexpr std::uint32_t kGroupSkips = 0x26u; // per buffer: passes to skip after one that drew nothing

// 0x80027724 merges a list with the last one through two arrays of 256 entries on its stack.
constexpr std::size_t kListLimit = 250;

// 0x8002C848's matrix, its x row widened by the console's pixel shape.
constexpr std::uint32_t kCameraMatrix = 0x1F800394u;
constexpr double kCameraWiden = 512.0 / 320.0;

constexpr double kOne = 4096.0;
constexpr double kConsoleHalfWidth = 256.0;
constexpr double kConsoleHalfHeight = 120.0;
constexpr double kConsoleRise = 0.75; // the view's height for its width

using Matrix = std::array<std::uint32_t, 5>;

// A view's side planes, as slopes against z; a sphere passes when any of it does.
struct Sides {
  double left = -1.0;
  double right = 1.0;
  double top = -kConsoleRise;
  double bottom = kConsoleRise;
};

struct View {
  std::array<std::array<double, 3>, 3> rows{};
  Sides sides;
};

struct Reach {
  std::int32_t near = 0;
  std::int32_t far = 0;
};

struct Seen {
  std::uint32_t entry = 0;
  bool far = false;
  bool extra = false; // past the console's own distances
  std::int64_t distance = 0;
};

std::int32_t signedWord(Core &core, std::uint32_t at) {
  return static_cast<std::int32_t>(core.mem_r32(at));
}

Matrix readMatrix(Core &core, std::uint32_t at) {
  Matrix words{};
  for (std::uint32_t i = 0; i != words.size(); ++i) {
    words[i] = core.mem_r32(at + 4u * i);
  }
  return words;
}

View viewOf(const Matrix &words, const Sides &sides) {
  View view{.sides = sides};
  for (std::size_t i = 0; i != 9; ++i) {
    view.rows[i / 3][i % 3] = static_cast<std::int16_t>(words[i / 2] >> (16 * (i % 2))) / kOne;
  }
  return view;
}

std::int64_t squaredRange(std::int32_t distance) {
  const std::int64_t range = (distance * 5) >> 4;
  return range * range;
}

std::array<double, 3> turned(const View &view, const std::array<double, 3> &from) {
  std::array<double, 3> at{};
  for (std::size_t row = 0; row != 3; ++row) {
    for (std::size_t i = 0; i != 3; ++i) {
      at[row] += view.rows[row][i] * from[i];
    }
  }
  return at;
}

bool inside(double side, double depth, double low, double high, double radius) {
  return side >= low * depth - radius * std::sqrt(1.0 + low * low) &&
         side <= high * depth + radius * std::sqrt(1.0 + high * high);
}

class Lists {
public:
  Lists(Core &core, std::uint32_t eye, double backdropDepth)
      : core_(core), backdropDepth_(backdropDepth),
        eye_{signedWord(core, eye), signedWord(core, eye + 4u), signedWord(core, eye + 8u)} {
    retail_ = {signedWord(core, kNearDistance), signedWord(core, kFarDistance)};
    reach_ = {DistantDetail::reach(retail_.near), DistantDetail::reach(retail_.far)};
  }

  void test(std::uint32_t entry, const View &view) {
    const std::uint32_t kind = core_.mem_r8(entry + 0xEu);
    if (kind == kKindHidden) {
      return;
    }
    const std::int32_t radius = core_.mem_r16(entry + 0xCu);
    const std::array<std::int32_t, 3> from{signedWord(core_, entry) - eye_[0],
                                           signedWord(core_, entry + 4u) - eye_[1],
                                           signedWord(core_, entry + 8u) - eye_[2]};
    const std::int64_t dx = from[0] >> 4;
    const std::int64_t dz = from[2] >> 4;
    const std::int64_t r = radius >> 4;
    const std::int64_t distance = dx * dx - r * r + dz * dz;
    const std::array<double, 3> at =
        turned(view, {static_cast<double>(from[0]), static_cast<double>(from[1]), static_cast<double>(from[2])});
    if (at[2] + radius <= 0.0 || !inside(at[0], at[2], view.sides.left, view.sides.right, radius) ||
        !inside(at[1], at[2], view.sides.top, view.sides.bottom, radius)) {
      return;
    }
    const auto within = [&](std::int32_t range, std::int32_t depth) {
      return distance < squaredRange(range) && at[2] - radius < depth * 4.0;
    };
    Seen seen{.entry = entry, .far = true, .distance = distance};
    if ((kind & kKindBackdrop) != 0u) {
      if (distance >= kBackdropRange || at[2] >= backdropDepth_) {
        return;
      }
    } else {
      seen.far = (kind & kKindFar) != 0u;
      if (!within(seen.far ? reach_.far : reach_.near, reach_.far)) {
        return;
      }
      seen.extra = !within(seen.far ? retail_.far : retail_.near, retail_.far);
    }
    seen_.push_back(seen);
  }

  // Writes both lists; $v0 holds the near count and, in the high half, the far one.
  void store() {
    limit(false);
    limit(true);
    std::uint32_t nearCount = 0;
    std::uint32_t farCount = 0;
    const std::uint32_t skips = kGroupSkips + core_.mem_r32(kBuffer);
    for (const Seen &seen : seen_) {
      if (seen.far) {
        core_.mem_w32(kFarList + 4u * farCount++, seen.entry);
      } else {
        core_.mem_w32(kNearList + 4u * nearCount++, seen.entry);
      }
      // A skip hides an object that has since turned into the picture.
      const std::uint32_t group = core_.mem_r32(seen.entry + kGroup);
      core_.mem_w8(group + skips, 0);
      if (seen.extra) {
        session(core_).slotTables.past(group);
      }
    }
    core_.r[3] = farCount << 16;
    core_.r[2] = nearCount + core_.r[3];
  }

private:
  // Drops the farthest of the extra objects past what the merge holds.
  void limit(bool far) {
    std::size_t held = 0;
    std::vector<std::int64_t> extras;
    for (const Seen &seen : seen_) {
      if (seen.far == far) {
        ++held;
        if (seen.extra) {
          extras.push_back(seen.distance);
        }
      }
    }
    if (held <= kListLimit || extras.empty()) {
      return;
    }
    const std::size_t keep = extras.size() - std::min(extras.size(), held - kListLimit);
    std::ranges::sort(extras);
    const std::int64_t bound = keep == extras.size() ? extras.back() + 1 : extras[keep];
    std::erase_if(seen_, [&](const Seen &seen) {
      return seen.far == far && seen.extra && seen.distance >= bound;
    });
  }

  Core &core_;
  double backdropDepth_;
  std::array<std::int32_t, 3> eye_;
  Reach retail_;
  Reach reach_;
  std::vector<Seen> seen_;
};

double slopeOf(std::int32_t column) {
  return (column - kConsoleHalfWidth) / kConsoleHalfWidth;
}

Sides pictureSides(Core &core) {
  const ScreenColumns columns = ResidentWidescreenCull::drawnColumns(core);
  return {.left = slopeOf(columns.left), .right = slopeOf(columns.right)};
}

// The box of an area seen through an opening.
Sides boxSides(Core &core, std::uint32_t box) {
  const ScreenColumns columns =
      ResidentWidescreenCull::widened(core, {.left = core.mem_r16s(box), .right = core.mem_r16s(box + 4u)});
  const auto rise = [](std::int32_t row) {
    return (row - kConsoleHalfHeight) / kConsoleHalfHeight * kConsoleRise;
  };
  return {.left = slopeOf(columns.left - kBoxSlack),
          .right = slopeOf(columns.right + kBoxSlack),
          .top = rise(core.mem_r16s(box + 2u) - kBoxSlack),
          .bottom = rise(core.mem_r16s(box + 6u) + kBoxSlack)};
}

bool ownLists(Core &core) {
  return ResidentWidescreenCull::active(core) || DistantDetail::enabled();
}

// 0x80020074(entries, view matrix, eye).
void areaWalk(Core *core) {
  if (!ownLists(*core)) {
    psx::cpu::callOriginalToReturn(
        *core, kAreaWalk, psx::cpu::ExecutionBudget::currentTurn(*core), "world visibility by area");
    return;
  }
  const View whole = viewOf(readMatrix(*core, core->r[5]), pictureSides(*core));
  Lists lists(*core, core->r[6], kBackdropDepth);
  std::uint32_t entry = core->r[4];
  const std::int32_t areas = signedWord(*core, kAreaCount);
  for (std::int32_t i = 0; i < areas; ++i) {
    const std::uint32_t area = kAreas + static_cast<std::uint32_t>(i) * kAreaBytes;
    const std::uint32_t end = entry + static_cast<std::uint32_t>(core->mem_r16s(area + 0x10u));
    if (core->mem_r16(area) != 0) {
      View view = whole;
      if (core->mem_r8(area + 3u) != 0) {
        view.sides = boxSides(*core, area + 4u);
      }
      for (; entry + kEntryBytes <= end; entry += kEntryBytes) {
        lists.test(entry, view);
      }
    }
    entry = end;
  }
  lists.store();
}

// 0x8001ECD4(entries, view matrix, eye): the entries end at kind 0.
void flaggedWalk(Core *core) {
  if (!ownLists(*core)) {
    psx::cpu::callOriginalToReturn(
        *core, kFlaggedWalk, psx::cpu::ExecutionBudget::currentTurn(*core), "world visibility by flag");
    return;
  }
  const View view = viewOf(readMatrix(*core, core->r[5]), pictureSides(*core));
  Lists lists(*core, core->r[6], std::numeric_limits<double>::infinity());
  const std::uint32_t bits = kSeenBits + (core->mem_r32(kBuffer) << 8);
  std::uint32_t entry = core->r[4];
  for (std::uint32_t i = 0; core->mem_r8(entry + 0xEu) != 0; ++i, entry += kEntryBytes) {
    if ((core->mem_r8(bits + i / 8u) & (0x80u >> (i % 8u))) != 0u) {
      lists.test(entry, view);
    }
  }
  lists.store();
}

void drawObjects(Core *core) {
  session(*core).packetRoom.make(*core);
  const std::uint32_t retail = core->mem_r32(facts::kDepthLimit);
  const auto distance = static_cast<std::int32_t>(retail);
  session(*core).distantDetail.drawTo(distance);
  DistantDetail::fade(*core);
  const SlotTables::Reserve reserve(session(*core).slotTables);
  core->mem_w32(facts::kDepthLimit, static_cast<std::uint32_t>(DistantDetail::reach(distance)));
  psx::cpu::callOriginalToReturn(*core, kDrawObjects, psx::cpu::ExecutionBudget::currentTurn(*core), "world objects");
  core->mem_w32(facts::kDepthLimit, retail);
}

} // namespace

bool WorldVisibility::sees(Core &core, std::int32_t area, const Sphere &sphere, double depth) {
  if (area < 0 || area >= signedWord(core, kAreaCount)) {
    return false;
  }
  const std::uint32_t record = kAreas + static_cast<std::uint32_t>(area) * kAreaBytes;
  if (core.mem_r8(record) == 0) {
    return false;
  }
  const Sides sides = core.mem_r8(record + 3u) != 0 ? boxSides(core, record + 4u) : pictureSides(core);
  View view = viewOf(readMatrix(core, kCameraMatrix), sides);
  for (double &value : view.rows[0]) {
    value /= kCameraWiden;
  }
  const std::array<double, 3> at = turned(view, sphere.centre);
  return at[2] + sphere.radius > 0.0 && at[2] - sphere.radius < depth &&
         inside(at[0], at[2], sides.left, sides.right, sphere.radius) &&
         inside(at[1], at[2], sides.top, sides.bottom, sphere.radius);
}

void WorldVisibility::install(Core &core) {
  psx::cpu::installNativeOverride(core, kAreaWalk, "world-visibility-areas", areaWalk);
  psx::cpu::installNativeOverride(core, kFlaggedWalk, "world-visibility-flags", flaggedWalk);
  psx::cpu::installNativeOverride(core, kDrawObjects, "world-objects-depth", drawObjects);
}

} // namespace ts2
