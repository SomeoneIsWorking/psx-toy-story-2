// distant_actors.h — draws actors and pickups past the console's distance.
#pragma once

#include <array>
#include <cstdint>

class Core;

namespace ts2 {

// The console wakes an actor within a distance of the player and draws those alone, polygon by polygon up to the
// actor's own depth limit; a pickup is drawn up to the world's. With the distant reach on (DistantDetail) both are
// drawn as far as the world is. Only the drawing changes: an actor still wakes where it did, and stands still until
// then.
class DistantActors {
public:
  static void install(Core &core);

private:
  // 0x80025E44 and 0x80044C18.
  static void drawActors(Core *core);
  static void drawPickups(Core *core);

  std::int32_t areaOf(Core &core, std::uint32_t slot, std::uint32_t actor);

  // Where a sleeping actor stood when its area was looked up.
  struct Place {
    std::array<std::uint32_t, 4> at{}; // position and level
    std::int32_t area = -1;
    bool known = false;
  };
  std::array<Place, 64> places_{};
};

} // namespace ts2
