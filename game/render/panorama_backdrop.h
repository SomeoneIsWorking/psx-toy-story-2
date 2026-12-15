#pragma once

class Core;

namespace ts2 {

// The deferred display's effect mode 2, 0x8003EFD4: the level's panorama behind the world, 64x32 sprites from a
// strip of the panorama's width, scrolled by the camera yaw and repeated across the screen. Retail repeats it over
// columns -63..511; the port repeats it over the drawn columns, so a widened picture's margins show it too.
class PanoramaBackdrop {
public:
  static void install(Core &core);
  static void run(Core &core);
};

} // namespace ts2
