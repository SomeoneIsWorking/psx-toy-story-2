#include "frame/outer_loop.h"

#include <utility>

namespace ts2 {
namespace {

void beginResidentPreparation(OuterLoopState &state) {
  state.phase = OuterLoopPhase::residentSetup;
}

void beginCurrentMode(OuterLoopState &state, OuterLoopBoundary &boundary) {
  if (boundary.playbackMode()) {
    boundary.selectPlaybackLevel();
    beginResidentPreparation(state);
    return;
  }
  if (boundary.needsInteractiveSelection()) {
    state.phase = OuterLoopPhase::interactiveSelection;
    return;
  }
  beginResidentPreparation(state);
}

void routeAfterResident(OuterLoopState &state, OuterLoopBoundary &boundary, PostResidentTransition next) {
  switch (next) {
  case PostResidentTransition::coldRestart:
    state.phase = OuterLoopPhase::coldRestart;
    return;
  case PostResidentTransition::frontEndSetup:
    state.phase = OuterLoopPhase::frontEndSetup;
    return;
  case PostResidentTransition::levelScreens:
    state.phase = OuterLoopPhase::levelScreens;
    return;
  case PostResidentTransition::nextLevel:
    state.phase =
        boundary.needsInteractiveSelection() ? OuterLoopPhase::interactiveSelection : OuterLoopPhase::residentSetup;
    return;
  case PostResidentTransition::respawn:
    boundary.keepLevelLoaded();
    state.phase = OuterLoopPhase::residentSetup;
    return;
  case PostResidentTransition::finished:
    state.phase = OuterLoopPhase::finished;
    boundary.shutdown();
    return;
  }
}

// A warp taken here replaces the route the game chose, unless the game is ending.
void leaveResident(OuterLoopState &state, OuterLoopBoundary &boundary) {
  const PostResidentTransition next = boundary.finishResident();
  const std::optional<uint16_t> warp = std::exchange(state.warpLevel, std::nullopt);
  if (warp && next != PostResidentTransition::finished) {
    boundary.selectWarpLevel(*warp);
    beginResidentPreparation(state);
    return;
  }
  routeAfterResident(state, boundary, next);
}

} // namespace

void stepOuterLoop(OuterLoopState &state, OuterLoopBoundary &boundary) {
  switch (state.phase) {
  case OuterLoopPhase::coldSetup:
    boundary.initializeFrontEnd();
    state.phase = OuterLoopPhase::coldRestart;
    return;

  case OuterLoopPhase::coldRestart:
    if (boundary.stepColdFrontEnd()) {
      state.phase = OuterLoopPhase::introMovies;
    }
    return;

  case OuterLoopPhase::introMovies:
    if (boundary.stepIntroMovies()) {
      boundary.finishColdFrontEnd();
      state.phase = OuterLoopPhase::pollFrontEnd;
    }
    return;

  case OuterLoopPhase::frontEndSetup:
    boundary.prepareFrontEnd();
    state.phase = OuterLoopPhase::pollFrontEnd;
    return;

  case OuterLoopPhase::pollFrontEnd: {
    const std::optional<int> polled = boundary.pollFrontEndEvent();
    if (!polled) {
      return;
    }
    switch (*polled) {
    case 0:
      boundary.setPlaybackMode(true);
      boundary.acknowledgeResidentEntry();
      beginCurrentMode(state, boundary);
      return;
    case 1:
      boundary.setPlaybackMode(false);
      boundary.acknowledgeResidentEntry();
      beginCurrentMode(state, boundary);
      return;
    case 2:
      state.phase = OuterLoopPhase::memoryScreen;
      boundary.beginOptions();
      return;
    case 3:
      boundary.beginMemorySelection();
      state.phase = OuterLoopPhase::memoryScreen;
      return;
    case 4:
      state.phase = OuterLoopPhase::memoryScreen;
      boundary.beginMovieViewer();
      return;
    case 8:
      boundary.restartFrontEnd();
      return;
    case 9:
      boundary.shutdown();
      state.phase = OuterLoopPhase::finished;
      return;
    default:
      // Events 5/6/7 and anything else share the guest switch's default leg and keep the playback flag.
      boundary.acknowledgeResidentEntry();
      beginCurrentMode(state, boundary);
      return;
    }
  }

  // Own phase: both overlays share the driver's single resumable call, so re-entering pollFrontEnd
  // would read the overlay's return value as the poll event.
  case OuterLoopPhase::memoryScreen: {
    if (!boundary.stepMemoryScreen()) {
      return;
    }
    boundary.finishFrontEndPoll();
    state.phase = OuterLoopPhase::pollFrontEnd;
    return;
  }

  case OuterLoopPhase::interactiveSelection:
    switch (boundary.stepInteractiveSelection()) {
    case SelectionProgress::pending:
      return;
    case SelectionProgress::chosen:
      beginResidentPreparation(state);
      return;
    case SelectionProgress::backToFrontEnd:
      state.phase = OuterLoopPhase::pollFrontEnd;
      return;
    }
    return;

  case OuterLoopPhase::levelScreens: {
    // Field-spanning calls, not finite ones: a finite call supplies barriers without delivering a field, so the
    // guest's screen loops would run free.
    const std::optional<PostResidentTransition> next = boundary.stepLevelScreens();
    if (next) {
      routeAfterResident(state, boundary, *next);
    }
    return;
  }

  case OuterLoopPhase::residentSetup:
    switch (boundary.prepareResident()) {
    case ResidentPreparationProgress::pending:
      return;
    case ResidentPreparationProgress::ready:
      state.phase = OuterLoopPhase::resident;
      return;
    case ResidentPreparationProgress::finished:
      state.phase = OuterLoopPhase::finished;
      boundary.shutdown();
      return;
    }
    return;

  case OuterLoopPhase::resident:
    if (boundary.residentActive()) {
      boundary.updateResident();
      return;
    }
    leaveResident(state, boundary);
    return;

  case OuterLoopPhase::finished:
    return;
  }
}

} // namespace ts2
