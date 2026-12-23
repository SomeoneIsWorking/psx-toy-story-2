#pragma once

#include <cstdint>

class Core;

namespace ts2 {

// Guest screen columns the picture shows, left inclusive and right exclusive.
struct ScreenColumns {
  std::int32_t left = 0;
  std::int32_t right = 0;
};

// The guest keeps its retail 512x240 canvas and projection centre; only the boxes it culls against
// its console frame are widened, so objects in the record canvas's margins are still submitted.
class ResidentWidescreenCull {
public:
  static void install(Core &core);

  // Whether the record present latched a picture wider than the console's 4:3.
  static bool active(const Core &core);

  // The retail columns 0..511 plus the record canvas's margins on each side.
  static ScreenColumns drawnColumns(const Core &core);

  // The columns of an area's box on the console's frame as the drawn picture shows them: a side at the frame's edge
  // stands for everything past it (a corner behind the eye is stored there) and goes on to the picture's edge; any
  // other side is where the opening to that area ends.
  static ScreenColumns widened(const Core &core, ScreenColumns box);
};

} // namespace ts2
