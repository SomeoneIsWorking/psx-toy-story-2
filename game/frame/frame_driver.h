#pragma once

#include "debug/dev_warp.h"
#include "frame/draw_replay.h"
#include "frame/frame_boundary.h"
#include "game_runtime.h"

#include <cstdint>
#include <memory>

class Core;
class Game;

namespace ts2 {

// One stepResidentFrame per step; an armed dev warp is applied first, between frames. The resident update's draw
// section is replayed for the in-betweens.
class FrameDriver final : public psx::game::FrameDriver {
public:
  explicit FrameDriver(Core &core) : state_(core), warp_(core, state_.outerLoop()), replay_(core) {}

  void stepFrame(Core &core, uint32_t frame) override;

  DevWarp &devWarp() {
    return warp_;
  }
  DrawReplay &drawReplay() {
    return replay_;
  }

  // In a level's loop, where a machine state saved now resumes.
  [[nodiscard]] bool inLevel(Core &core);
  // The title menu runs, where a level's state may take over.
  [[nodiscard]] bool inTitleMenu() {
    return state_.outerLoop().phase == OuterLoopPhase::pollFrontEnd;
  }
  // A loaded machine state carries no host call: one saved in a level goes on in the level loop. True when it did.
  bool resumeLevel(Core &core);

private:
  // The guest memory holds a level that is being played.
  [[nodiscard]] bool levelRuns(Core &core);

  FrameCallState state_;
  DevWarp warp_;
  DrawReplay replay_;
};

std::unique_ptr<psx::game::FrameDriver> createFrameDriver(Game &game);

} // namespace ts2
