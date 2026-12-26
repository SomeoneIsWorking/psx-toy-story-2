#pragma once

#include "debug/dev_warp.h"
#include "escape_key.h"
#include "frame/draw_replay.h"
#include "frame/frame_boundary.h"
#include "game_runtime.h"

#include <cstdint>
#include <memory>
#include <optional>

class Core;
class Game;

namespace ts2 {

// One stepResidentFrame per step; an armed dev warp is applied first, between frames. The resident update's draw
// section is replayed for the in-betweens.
class FrameDriver final : public psx::game::FrameDriver {
public:
  explicit FrameDriver(Core &core) : warp_(core, state_.outerLoop()), replay_(core) {}

  void stepFrame(Core &core, uint32_t frame) override;

  DevWarp &devWarp() {
    return warp_;
  }
  DrawReplay &drawReplay() {
    return replay_;
  }

  // In a level's loop, where a machine state saved now resumes.
  [[nodiscard]] bool inLevel(Core &core);
  // In a level the player plays and is not leaving: not the attract demo, not the fade after an ending.
  [[nodiscard]] bool playersLevel(Core &core);
  // The title menu runs, where a level's state may take over.
  [[nodiscard]] bool inTitleMenu() {
    return state_.outerLoop().phase == OuterLoopPhase::pollFrontEnd;
  }
  // What Esc does now (psx::game::GameRuntime::escapeStep).
  [[nodiscard]] psx::input::EscapeStep escapeStep(Core &core);
  // The frame loop's own state, part of a machine state.
  FrameCallState &calls() {
    return state_;
  }
  // A machine state from before `calls()` was kept: one saved in a level goes on in the level loop. True when it did.
  // `savedInLevel` is empty for a file from before it was kept; the loaded overlays then tell it.
  bool resumeLevel(Core &core, std::optional<bool> savedInLevel);

private:
  FrameCallState state_;
  DevWarp warp_;
  DrawReplay replay_;
};

std::unique_ptr<psx::game::FrameDriver> createFrameDriver(Game &game);

} // namespace ts2
