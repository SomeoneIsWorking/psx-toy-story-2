// card_screen.h — MEMORY 0x800DEF6C, the memory card screen (title MEMORY CARD and the between-level save): its
// timed waits stand in for card latency, and the port's card answers at once.
#pragma once

class Core;

namespace ts2 {

class CardScreen {
public:
  // 0x800D5D20 is a slot FMV.BIN also occupies, so install only once the MEMORY image is resident.
  static void install(Core &core);
};

} // namespace ts2
