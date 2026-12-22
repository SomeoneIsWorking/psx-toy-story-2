#pragma once

class Core;

namespace ts2 {

// The world pass's object lists. 0x80020074 (areas seen through their own rectangles) and 0x8001ECD4 (one bit per
// object) test every object's sphere against the console's 4:3 view and the near and far distances, and fill the near
// list 0x800BB4D8 and the far list 0x800C0AB0. A widened picture tests its own view, and distant detail its own
// reach; with neither the original runs. 0x8002622C draws a list: its depth limit follows the same reach.
class WorldVisibility {
public:
  static void install(Core &core);
};

} // namespace ts2
