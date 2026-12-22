#pragma once

class Core;

namespace ts2 {

// The level select's red viewfinder, drawn by 0x800D9F30 over the scenery as eight 128x128 sprites through
// 0x80046550(x, y, image, tile, r, g, b, blend): image 0x3B the left half, 0x46 the right. Its width is the
// console's; in a widened picture the outer sprites move to the edges and a plain stretch of the frame fills the gap.
class ViewfinderFrame {
public:
  static void install(Core &core);
};

} // namespace ts2
