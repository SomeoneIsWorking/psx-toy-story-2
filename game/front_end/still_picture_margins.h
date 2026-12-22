#pragma once

class Core;

namespace ts2 {

// 0x8003DEC4(DRAWENV) gives the frame's draw environment the background colour 0x800C1558..0x800C1560. While a still
// picture shows (a legal screen, the title, a level card: the background picture pinned to a row) the console never
// shows that colour, as the picture covers it; a widened picture's margins do, so there it is black.
class StillPictureMargins {
public:
  static void install(Core &core);
};

} // namespace ts2
