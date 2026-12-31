#include "shooter/world_ray.h"

#include "core.h"
#include "guest_call.h"
#include "shooter/shooter_facts.h"

#include <algorithm>
#include <cmath>

namespace ts2::shooter {
namespace {

using lucent::rotation::Vector3;

constexpr const char *kOwner = "aim over the shoulder";
constexpr std::uint32_t kFrom = 0x0u;
constexpr std::uint32_t kDelta = 0x10u;
constexpr std::uint32_t kPointBytes = 0x20u;
constexpr std::uint32_t kEveryFace = 0x8000u;
// As the laser and the follow camera pass them.
constexpr std::uint32_t kShotThickness = 0x100u;
constexpr std::uint32_t kCameraThickness = 200u;

void writePoint(Core &core, std::uint32_t address, const Vector3 &point) {
  for (std::uint32_t axis = 0; axis < point.size(); ++axis) {
    core.mem_w32(address + 4u * axis, static_cast<std::uint32_t>(static_cast<std::int32_t>(std::lround(point[axis]))));
  }
}

// The guest's rays shorten the vector they are given to what they meet.
void writeRay(Core &core, std::uint32_t scratch, const Vector3 &from, const Vector3 &to) {
  writePoint(core, scratch + kFrom, from);
  writePoint(core, scratch + kDelta, {to[0] - from[0], to[1] - from[1], to[2] - from[2]});
}

Vector3 rayEnd(Core &core, std::uint32_t scratch) {
  const Vector3 from = placeAt(core, scratch + kFrom);
  const Vector3 delta = placeAt(core, scratch + kDelta);
  return {from[0] + delta[0], from[1] + delta[1], from[2] + delta[2]};
}

// An enemy to a shot: an ellipsoid that turns with him.
struct TargetShape {
  Vector3 heart{};
  Vector3 radii{};
  double cosine = 1.0;
  double sine = 0.0;
};

bool targetable(Core &core, std::uint32_t actor) {
  return (core.mem_r8(core.mem_r32(actor + kActorKind) + kKindFlags) & kKindTarget) != 0u &&
         core.mem_r16s(actor + kActorGone) >= 0 && core.mem_r16s(actor + kActorSpared) >= 0;
}

double turnWord(Core &core, std::uint32_t turn) {
  return core.mem_r16s(kTurnTable + 2u * (turn & kAngleMask)) / 16384.0;
}

TargetShape shapeOf(Core &core, std::uint32_t actor) {
  const std::uint32_t words =
      core.mem_r32(actor + kActorShapes) + static_cast<std::uint32_t>(core.mem_r16s(actor + kActorAnimation) * 16);
  const auto word = [&](std::uint32_t index) {
    return static_cast<double>(core.mem_r16s(words + 2u * index));
  };
  const std::uint32_t yaw = core.mem_r16(actor + kActorYaw);
  TargetShape shape{.cosine = turnWord(core, yaw + 0xC00u), .sine = turnWord(core, yaw + 0x800u)};
  const Vector3 at = placeAt(core, actor);
  shape.heart = {at[0] + word(0) * shape.cosine + word(2) * shape.sine,
                 at[1] + word(1),
                 at[2] + word(2) * shape.cosine - word(0) * shape.sine};
  for (std::uint32_t axis = 0; axis < shape.radii.size(); ++axis) {
    shape.radii[axis] = word(7) * 0x2000 / std::max(word(4u + axis), 1.0);
  }
  return shape;
}

// How far along the way it goes in, or nothing.
std::optional<double> entersAt(const TargetShape &shape, const Vector3 &from, const Vector3 &to) {
  const auto within = [&shape](double x, double y, double z) -> Vector3 {
    return {(x * shape.cosine + z * shape.sine) / shape.radii[0],
            y / shape.radii[1],
            (z * shape.cosine - x * shape.sine) / shape.radii[2]};
  };
  const Vector3 start = within(from[0] - shape.heart[0], from[1] - shape.heart[1], from[2] - shape.heart[2]);
  const Vector3 way = within(to[0] - from[0], to[1] - from[1], to[2] - from[2]);
  const double square = way[0] * way[0] + way[1] * way[1] + way[2] * way[2];
  const double half = start[0] * way[0] + start[1] * way[1] + start[2] * way[2];
  const double outside = start[0] * start[0] + start[1] * start[1] + start[2] * start[2] - 1.0;
  const double under = half * half - square * outside;
  if (square == 0.0 || under < 0.0 || half > 0.0) {
    return std::nullopt;
  }
  return std::max((-half - std::sqrt(under)) / square, 0.0);
}

} // namespace

Vector3 placeAt(Core &core, std::uint32_t address) {
  Vector3 place{};
  for (std::uint32_t axis = 0; axis < place.size(); ++axis) {
    place[axis] = static_cast<std::int32_t>(core.mem_r32(address + 4u * axis));
  }
  return place;
}

std::optional<Vector3> traceLevel(Core &core, const Vector3 &from, const Vector3 &to, RayKind kind) {
  psx::cpu::GuestCalls calls(core, kPointBytes);
  const std::uint32_t scratch = calls.scratch();
  writeRay(core, scratch, from, to);
  const bool camera = kind == RayKind::Camera;
  calls.stackArgument(4, camera ? kCameraThickness : kShotThickness);
  if (psx::cpu::callGuestNowResult(
          core, kOwner, kWorldRay, scratch + kFrom, scratch + kDelta, kEveryFace, camera ? 1u : 0u) == 0u) {
    return std::nullopt;
  }
  return rayEnd(core, scratch);
}

std::optional<ActorHit> traceActors(Core &core, const Vector3 &from, const Vector3 &to) {
  std::optional<ActorHit> nearest;
  double share = 1.0;
  for (std::uint32_t entry = 0; entry < kActorCount; ++entry) {
    const std::uint32_t actor = core.mem_r32(kActiveActors + 4u * entry);
    if (actor == 0u) {
      break;
    }
    if (!targetable(core, actor)) {
      continue;
    }
    const TargetShape shape = shapeOf(core, actor);
    if (const auto met = entersAt(shape, from, to); met && *met < share) {
      share = *met;
      nearest = {.point = {std::lerp(from[0], to[0], share),
                           std::lerp(from[1], to[1], share),
                           std::lerp(from[2], to[2], share)},
                 .heart = shape.heart,
                 .actor = actor};
    }
  }
  return nearest;
}

} // namespace ts2::shooter
