// world_ray.h — the game's own rays through the level and its enemies, from native code.
#pragma once

#include <lucent/rotation.h>

#include <cstdint>
#include <optional>

class Core;

namespace ts2::shooter {

enum class RayKind : std::uint8_t { Shot, Camera };

lucent::rotation::Vector3 placeAt(Core &core, std::uint32_t address);

// Where the level stops a ray, or nothing.
std::optional<lucent::rotation::Vector3>
traceLevel(Core &core, const lucent::rotation::Vector3 &from, const lucent::rotation::Vector3 &to, RayKind kind);

struct ActorHit {
  lucent::rotation::Vector3 point{}; // where the ray goes in
  lucent::rotation::Vector3 heart{}; // the middle of it
  std::uint32_t actor = 0;
};
// The nearest enemy between two points, by the shapes the game's shots are tested against.
std::optional<ActorHit>
traceActors(Core &core, const lucent::rotation::Vector3 &from, const lucent::rotation::Vector3 &to);

} // namespace ts2::shooter
