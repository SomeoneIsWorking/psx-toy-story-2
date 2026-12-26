#include "frame/frame_driver.h"

#include "core.h"
#include "facts/guest_facts.h"
#include "frame/resident_frame.h"
#include "front_end/pause_menu.h"
#include "game.h"
#include "options/game_options.h"
#include "runtime/session.h"

#include <memory>

namespace ts2 {

void FrameDriver::stepFrame(Core &core, uint32_t frame) {
  GpuPerf &perf = core.game->perf;
  perf.frameBegin();
  warp_.applyArmed(frame);
  if (state_.outerLoop().phase > OuterLoopPhase::introMovies) { // the program has set its own defaults
    game_options::follow(core);
    pause_menu::nameRows(core);
  }
  CoreFrameBoundary boundary(core, state_, replay_);
  {
    const GpuPerf::PhaseScope logic(perf, GpuPerf::Phase::GameLogic);
    stepResidentFrame(boundary, frame);
  }
  replay_.endFrame();
  perf.frameEnd();
}

bool FrameDriver::inLevel(Core &core) {
  return state_.outerLoop().phase == OuterLoopPhase::resident &&
         CoreFrameBoundary(core, state_, replay_).residentActive();
}

psx::input::EscapeStep FrameDriver::escapeStep(Core &core) {
  using psx::input::EscapeStep;
  if (inLevel(core)) {
    if (CoreFrameBoundary(core, state_, replay_).playbackMode()) {
      return EscapeStep::back(psx::input::kButtonStart); // a press ends the demo
    }
    if (pause_menu::isOpen(core)) {
      return pause_menu::escapeStep(core);
    }
    return playersLevel(core) ? EscapeStep::pause(psx::input::kButtonStart) : EscapeStep{};
  }
  switch (state_.outerLoop().phase) {
  case OuterLoopPhase::memoryScreen:
  case OuterLoopPhase::interactiveSelection:
    return EscapeStep::back(psx::input::kButtonTriangle);
  default:
    return {};
  }
}

bool FrameDriver::playersLevel(Core &core) {
  return inLevel(core) && core.mem_r16(facts::kLoopExitReason) == 0 &&
         !CoreFrameBoundary(core, state_, replay_).playbackMode();
}

bool FrameDriver::resumeLevel(Core &core, std::optional<bool> savedInLevel) {
  if (!savedInLevel.value_or(session(core).overlays.levelLoaded(core)) ||
      !CoreFrameBoundary(core, state_, replay_).residentActive()) {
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
