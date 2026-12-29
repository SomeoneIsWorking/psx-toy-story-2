#include "render/distant_actors.h"

#include "core.h"
#include "execution_exit.h"
#include "facts/guest_facts.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "render/distant_detail.h"
#include "render/world_visibility.h"
#include "runtime/session.h"

#include <algorithm>
#include <span>
#include <vector>

namespace ts2 {
namespace {

constexpr std::uint32_t kDrawActors = 0x80025E44u;
constexpr std::uint32_t kDrawPickups = 0x80044C18u;
// Its area for a position; the caller passes a point 0x2000 above the feet.
constexpr std::uint32_t kAreaAt = 0x8005A4DCu;
constexpr std::uint32_t kEyeLift = 0x2000u;
constexpr std::uint32_t kPoint = 0x1F8003C8u;

constexpr std::uint32_t kActorPool = 0x800C2EA0u;
constexpr std::uint32_t kActorBytes = 0x98u;
constexpr std::uint32_t kActorCount = 64u;
constexpr std::uint32_t kModel = 0x14u;
constexpr std::uint32_t kCentre = 0x38u; // the sphere's, from the position, three s16
constexpr std::uint32_t kRadius = 0x3Eu; // view units
constexpr std::uint32_t kFlags = 0x40u;
constexpr std::uint32_t kInView = 1u;
constexpr std::uint32_t kAwake = 2u;
constexpr std::uint32_t kDepthLimit = 0x42u; // average depth, s16
constexpr std::uint32_t kArea = 0x6Au;       // s8, kept for an awake actor
constexpr std::uint32_t kLife = 0x7Au;
constexpr std::uint32_t kModels = 0x800C7268u;

constexpr std::uint32_t kDrawList = 0x800A4298u; // zero-ended, the player last
constexpr std::uint32_t kLevel = 0x800A16A8u;

constexpr double kViewUnit = 32.0; // of a world position

// The level's pickups, a count first; the ones near enough are listed in the scratchpad, up to the camera at 0x374.
constexpr std::uint32_t kPickups = 0x800BB3CCu;
constexpr std::uint32_t kListedPickups = (0x374u - 0x20u) / 4u;

std::vector<std::uint32_t> readList(Core &core) {
  std::vector<std::uint32_t> list;
  while (list.size() <= kActorCount) {
    const std::uint32_t actor = core.mem_r32(kDrawList + 4u * static_cast<std::uint32_t>(list.size()));
    if (actor == 0u) {
      break;
    }
    list.push_back(actor);
  }
  return list;
}

void writeList(Core &core, std::span<const std::uint32_t> list) {
  std::uint32_t at = kDrawList;
  for (const std::uint32_t actor : list) {
    core.mem_w32(at, actor);
    at += 4u;
  }
  core.mem_w32(at, 0u);
}

bool alive(Core &core, std::uint32_t actor) {
  const std::int16_t model = core.mem_r16s(actor + kModel);
  if (model <= 0 || core.mem_r16s(actor + kLife) <= 0) {
    return false;
  }
  const std::uint32_t record = core.mem_r32(kModels + 4u * static_cast<std::uint32_t>(model));
  return record != 0u && core.mem_r16(record) != 0u;
}

WorldVisibility::Sphere sphereOf(Core &core, std::uint32_t actor) {
  WorldVisibility::Sphere sphere{.radius = core.mem_r16s(actor + kRadius) * kViewUnit};
  for (std::uint32_t i = 0; i != 3u; ++i) {
    sphere.centre.at(i) = static_cast<double>(static_cast<std::int32_t>(core.mem_r32(actor + 4u * i))) +
                          core.mem_r16s(actor + kCentre + 2u * i) -
                          static_cast<std::int32_t>(core.mem_r32(facts::kCameraPosition + 4u * i));
  }
  return sphere;
}

} // namespace

std::int32_t DistantActors::areaOf(Core &core, std::uint32_t slot, std::uint32_t actor) {
  Place &place = places_.at(slot);
  const std::array<std::uint32_t, 4> at{
      core.mem_r32(actor), core.mem_r32(actor + 4u), core.mem_r32(actor + 8u), core.mem_r32(kLevel)};
  if (!place.known || place.at != at) {
    core.mem_w32(kPoint, at[0]);
    core.mem_w32(kPoint + 4u, at[1] - kEyeLift);
    core.mem_w32(kPoint + 8u, at[2]);
    std::array<std::uint32_t, 32> registers{};
    std::copy_n(std::begin(core.r), registers.size(), registers.begin());
    psx::cpu::callGuestNow(core, "actor area", kAreaAt, kPoint);
    const std::uint32_t area = psx::cpu::guestReturnValue(core);
    std::ranges::copy(registers, std::begin(core.r));
    place = {.at = at, .area = static_cast<std::int8_t>(area & 0xFFu), .known = true};
  }
  return place.area;
}

void DistantActors::drawActors(Core *core) {
  const auto original = [core] {
    psx::cpu::callOriginalToReturn(
        *core, kDrawActors, psx::cpu::ExecutionBudget::currentTurn(*core), "actors of the draw list");
  };
  std::vector<std::uint32_t> list = readList(*core);
  if (!DistantDetail::enabled() || list.empty()) {
    original();
    return;
  }
  struct Kept {
    std::uint32_t actor = 0;
    bool listed = false;
    bool inView = false;
    std::uint16_t limit = 0;
  };
  std::vector<Kept> kept;
  DistantActors &self = session(*core).distantActors;
  const std::uint32_t player = list.back();
  list.pop_back();
  for (std::uint32_t slot = 0; slot != kActorCount; ++slot) {
    const std::uint32_t actor = kActorPool + slot * kActorBytes;
    const bool listed = std::ranges::find(list, actor) != list.end();
    const std::uint16_t flags = core->mem_r16(actor + kFlags);
    if (!alive(*core, actor) || (!listed && (flags & kAwake) != 0u)) {
      continue; // an awake one that is not listed was taken out by the level
    }
    const std::int16_t limit = core->mem_r16s(actor + kDepthLimit);
    const std::int32_t reach = DistantDetail::reach(limit);
    const std::int32_t area = listed ? core->mem_r8s(actor + kArea) : self.areaOf(*core, slot, actor);
    if (!WorldVisibility::sees(*core, area, sphereOf(*core, actor), reach * 4.0 * kViewUnit)) {
      continue;
    }
    kept.push_back({actor, listed, (flags & kInView) != 0u, static_cast<std::uint16_t>(limit)});
    core->mem_w16(actor + kFlags, static_cast<std::uint16_t>(flags | kInView));
    core->mem_w16(actor + kDepthLimit, static_cast<std::uint16_t>(reach));
    if (!listed) {
      list.push_back(actor);
    }
  }
  list.push_back(player);
  writeList(*core, list);
  original();
  list = readList(*core);
  for (const Kept &was : kept) {
    if (!was.inView) {
      core->mem_w16(was.actor + kFlags, static_cast<std::uint16_t>(core->mem_r16(was.actor + kFlags) & ~kInView));
    }
    core->mem_w16(was.actor + kDepthLimit, was.limit);
    if (!was.listed) {
      std::erase(list, was.actor);
    }
  }
  writeList(*core, list);
}

void DistantActors::drawPickups(Core *core) {
  const std::uint32_t retail = core->mem_r32(facts::kDepthLimit);
  const std::uint32_t pickups = core->mem_r32(kPickups);
  if (pickups != 0u && core->mem_r16(pickups) <= kListedPickups) {
    core->mem_w32(facts::kDepthLimit,
                  static_cast<std::uint32_t>(DistantDetail::reach(static_cast<std::int32_t>(retail))));
  }
  psx::cpu::callOriginalToReturn(*core, kDrawPickups, psx::cpu::ExecutionBudget::currentTurn(*core), "pickups");
  core->mem_w32(facts::kDepthLimit, retail);
}

void DistantActors::install(Core &core) {
  psx::cpu::installNativeOverride(core, kDrawActors, "distant-actors", &drawActors);
  psx::cpu::installNativeOverride(core, kDrawPickups, "distant-pickups", &drawPickups);
}

} // namespace ts2
