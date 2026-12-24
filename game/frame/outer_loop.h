#pragma once

#include <cstdint>
#include <optional>

namespace ts2 {

enum class OuterLoopPhase {
  coldSetup,
  coldRestart,
  introMovies,
  frontEndSetup,
  pollFrontEnd,
  // MEMORY CARD / LOAD-SAVE overlays; a separate phase so pollFrontEnd does not start a second guest call.
  memoryScreen,
  interactiveSelection,
  residentSetup,
  resident,
  levelScreens,
  finished,
};

enum class PostResidentTransition {
  coldRestart,
  frontEndSetup,
  // The loop's own way back, 0x8007B228 to 0x8007AD74: the level select for a player, else the level start.
  nextLevel,
  // 0x8007BCE4 put the player back at the respawn point: the play loop is entered again without a level start.
  respawn,
  levelScreens,
  finished,
};

enum class SelectionProgress {
  pending,
  chosen,
  backToFrontEnd,
};

enum class ResidentPreparationProgress {
  pending,
  ready,
  finished,
};

struct OuterLoopState {
  OuterLoopPhase phase = OuterLoopPhase::coldSetup;
  // A dev warp's level cursor, taken when the running level has ended.
  std::optional<uint16_t> warpLevel;
};

// Finite operations of main 0x8007A9E8; one stepOuterLoop call performs at most one of them.
class OuterLoopBoundary {
public:
  virtual ~OuterLoopBoundary() = default;

  virtual void initializeFrontEnd() = 0;
  // One display field of the cold front-end load and its two MEMORY screens; true once it has returned.
  virtual bool stepColdFrontEnd() = 0;
  // One display field of the intro movies; true once finished.
  virtual bool stepIntroMovies() = 0;
  virtual void finishColdFrontEnd() = 0;
  virtual void prepareFrontEnd() = 0;
  // One display field of the front-end poll: nullopt while running, the event once it returns.
  virtual std::optional<int> pollFrontEndEvent() = 0;
  virtual void acknowledgeResidentEntry() = 0;
  virtual void finishFrontEndPoll() = 0;
  virtual bool playbackMode() const = 0;
  virtual void setPlaybackMode(bool enabled) = 0;
  virtual void selectPlaybackLevel() = 0;
  // The player leg into level cursor `level`, in place of the front end's selection.
  virtual void selectWarpLevel(uint16_t level) = 0;
  virtual bool needsInteractiveSelection() const = 0;
  virtual SelectionProgress stepInteractiveSelection() = 0;
  virtual ResidentPreparationProgress prepareResident() = 0;
  // The next prepareResident() keeps the loaded level and only enters the play loop (0x8007AE20).
  virtual void keepLevelLoaded() = 0;
  // One display field of the overlay (0x800415E4 MEMORY CARD, 0x8004171C MOVIE VIEWER, OPTIONS), chosen by the
  // begin* call; true once the guest call has returned.
  virtual bool stepMemoryScreen() = 0;
  virtual void beginMemorySelection() = 0;
  virtual void beginMovieViewer() = 0;
  virtual void beginOptions() = 0;
  virtual void restartFrontEnd() = 0;
  virtual bool residentActive() const = 0;
  virtual void updateResident() = 0;
  virtual PostResidentTransition finishResident() = 0;
  // One display field of the screens a finished level shows (transition or end screen, save prompt, unlock
  // screens): nullopt while running, the route once the last one has returned.
  virtual std::optional<PostResidentTransition> stepLevelScreens() = 0;
  virtual void shutdown() = 0;
};

void stepOuterLoop(OuterLoopState &state, OuterLoopBoundary &boundary);

constexpr uint32_t residentUpdateAddress(bool alternateMode) {
  return alternateMode ? 0x8007B850u : 0x8007B254u;
}

} // namespace ts2
