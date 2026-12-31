#pragma once

#include <cstdint>
#include <optional>

class Core;

namespace ts2 {

// MEMORY 0x800D7D78: the title menu's loop, one display field per host turn. With a game in memory or a save to go on
// from it leads with CONTINUE GAME; START GAME is always a new game (the console's row is one or the other), and QUIT
// GAME closes the program. OPTIONS opens the port's menu over it.
class TitleMenu {
public:
  // 0x800D5D20 is a slot FMV.BIN also occupies, so install only once the MEMORY image is resident.
  void install(Core &core);

  void enter(Core &core);

private:
  enum class Phase : std::uint8_t { idle, atBarrier };
  // Top to bottom; without a game to go on from the first is left out.
  enum class Row : std::uint8_t { resume, start, options, saves, movies, quit };

  void begin(Core &core);
  // The event the menu returns once its exit fade is done.
  std::optional<std::uint32_t> field(Core &core);
  void choose(Core &core, Row row);
  void drawRows(Core &core, std::uint32_t pulse);
  void drawQuit(Core &core, std::uint32_t y);
  void yieldField(Core &core);
  Row firstRow() const;
  std::int32_t rowCount() const;
  std::uint32_t rowStep() const;
  std::uint32_t lastRowY() const;

  Phase phase_ = Phase::idle;
  bool leadsWithContinue_ = false;
  std::int32_t fields_ = 0;
  std::int32_t cursorY_ = 0;
  std::int32_t targetY_ = 0;
  std::int32_t row_ = 0;
};

} // namespace ts2
