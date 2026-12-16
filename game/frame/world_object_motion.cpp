#include "frame/world_object_motion.h"

#include "blend.h"
#include "core.h"
#include "frame/area_objects.h"
#include "gte_control.h"
#include "guest_redraw.h"

#include <utility>

namespace ts2 {
namespace {

constexpr std::uint32_t kRotationHighHalf = 0xFFFF0000u;

} // namespace

void WorldObjectMotion::sample(Core &core) {
  std::swap(from_, to_);
  to_.clear();
  const std::uint32_t table = area_objects::table(core);
  if (table == 0u) {
    return;
  }
  const std::uint32_t count = area_objects::count(core, table);
  to_.resize(count);
  for (std::uint32_t index = 0; index < count; ++index) {
    const std::uint32_t entry = area_objects::entry(core, table, index);
    if (entry == 0u) {
      continue;
    }
    Object &object = to_[index];
    object.group = area_objects::group(core, entry);
    object.instance = area_objects::instance(core, object.group);
    for (std::uint32_t word = 0; word < object.position.size(); ++word) {
      object.position[word] = core.mem_r32(object.instance + word * 4u);
    }
    for (std::uint32_t word = 0; word < object.rotation.size(); ++word) {
      object.rotation[word] = core.mem_r32(object.group + word * 4u);
    }
  }
}

psx::present::MotionCount WorldObjectMotion::write(psx::present::GuestRedraw &redraw, float t) const {
  psx::present::MotionCount count{};
  for (std::size_t index = 0; index < to_.size(); ++index) {
    const Object &now = to_[index];
    if (now.instance == 0u) {
      continue;
    }
    const bool moved = index < from_.size() && from_[index].position != now.position;
    const bool turned = index < from_.size() && from_[index].rotation != now.rotation;
    if (!moved && !turned) {
      continue;
    }
    ++count.drawn;
    const Object &before = from_[index];
    if (before.group != now.group || before.instance != now.instance) {
      ++count.unpaired;
      continue;
    }
    for (std::uint32_t word = 0; word < now.position.size(); ++word) {
      redraw.writeWord(now.instance + word * 4u, psx::present::lerpWord(before.position[word], now.position[word], t));
    }
    if (turned) {
      psx::gte::RotationWords shown = psx::present::rotationBetween(before.rotation, now.rotation, t);
      // +0x12 is not part of the rotation.
      shown.back() = (shown.back() & ~kRotationHighHalf) | (now.rotation.back() & kRotationHighHalf);
      for (std::uint32_t word = 0; word < shown.size(); ++word) {
        redraw.writeWord(now.group + word * 4u, shown[word]);
      }
    }
  }
  return count;
}

} // namespace ts2
