// card_screen.h — MEMORY 0x800DEF6C, the screen of the player's saves (title SAVED GAMES and, without the autosave,
// the between-level save). Its timed waits stand in for card latency, and the port's card answers at once.
#pragma once

#include <cstdint>

class Core;

namespace ts2 {

// The screen keeps its look and its list. It opens on the newest save to load and on a new one to save, shows when a
// save was made in place of its blocks, asks only before a save is overwritten, and does not speak of a card.
class CardScreen {
public:
  // 0x800D5D20 is a slot FMV.BIN also occupies, so install only once the MEMORY image is resident.
  static void install(Core &core);

private:
  static void drawText(Core *core);
  static void flushText(Core *core);
  void advance(Core &core);

  std::int32_t shownMode_ = 0; // of the last field
};

} // namespace ts2
