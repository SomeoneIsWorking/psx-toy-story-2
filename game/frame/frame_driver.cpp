#include "frame/frame_driver.h"

#include "core.h"
#include "frame/resident_frame.h"
#include "game.h"
#include "runtime/session.h"

#include <memory>

namespace ts2 {

void FrameDriver::stepFrame(Core &core, uint32_t frame) {
  warp_.applyArmed(frame);
  CoreFrameBoundary boundary(core, state_, replay_);
  stepResidentFrame(boundary, frame);
  replay_.endFrame();
}

bool FrameDriver::resumeLevel(Core &core) {
  if (!session(core).overlays.levelLoaded(core) || !CoreFrameBoundary(core, state_, replay_).residentActive()) {
    return false;
  }
  state_.fieldCall().giveUp();
  state_.outerLoop() = {.phase = OuterLoopPhase::resident};
  session(core).yieldAtFieldBarrier = false;
  session(core).displayedAtBarrier = false;
  return true;
}

std::unique_ptr<psx::game::FrameDriver> createFrameDriver(Game &game) {
  return std::make_unique<FrameDriver>(game.core);
}

} // namespace ts2
