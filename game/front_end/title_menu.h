#pragma once

#include <cstdint>
#include <optional>

class Core;

namespace ts2 {

// MEMORY 0x800D7D78: the title menu's loop, one display field per host turn. With a save to continue it leads with
// CONTINUE GAME and keeps every retail row (START GAME, OPTIONS, MEMORY CARD, MOVIE VIEWER) below it. OPTIONS opens the
// port's menu over it.
class TitleMenu {
public:
  // 0x800D5D20 is a slot FMV.BIN also occupies, so install only once the MEMORY image is resident.
  void install(Core &core);

  void enter(Core &core);

private:
  enum class Phase : std::uint8_t { idle, atBarrier };

  void begin(Core &core);
  // The event the menu returns once its exit fade is done.
  std::optional<std::uint32_t> field(Core &core);
  void drawRows(Core &core, std::uint32_t pulse);
  void yieldField(Core &core);
  std::uint32_t rowStep() const;
  std::uint32_t firstRowY() const;
  std::uint32_t lastRowY() const;

  Phase phase_ = Phase::idle;
  bool leadsWithContinue_ = false;
  std::int32_t fields_ = 0;
  std::int32_t cursorY_ = 0;
  std::int32_t targetY_ = 0;
  std::int32_t row_ = 0;
};

} // namespace ts2
