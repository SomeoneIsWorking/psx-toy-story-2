// The shipping frame boundaries: every guest call the frame turn makes.

#pragma once

#include "execution/guest_execution.h"
#include "frame/draw_replay.h"
#include "frame/field_call.h"
#include "frame/outer_loop.h"
#include "frame/resident_frame.h"
#include "frame/resident_preparation.h"

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

class Core;

namespace ts2 {

// Which guest call the one resumable field call is currently running.
enum class SelectionCall { screenLoop, queuedScreen, memoryCardOverlay, movieViewerOverlay };

// Where the screens a finished level shows have got to. The end-screen route (`level % 3 == 0`) runs sequenceMode,
// completion, prompt, unlock, finale; the transition route runs transition, prompt, status.
enum class LevelStage : std::uint8_t {
  sequenceMode,
  completion,
  prompt,
  unlock,
  finale,
  transition,
  status,
  statusScreen,
  done,
};

// State that outlives a step; the boundary is rebuilt every step and only references it.
class FrameCallState {
public:
  FieldCall &fieldCall();
  OuterLoopState &outerLoop() {
    return outerLoop_;
  }
  [[nodiscard]] bool levelStartPending() const {
    return residentPreparation_.pending();
  }

  // Everything here for a machine state. A field added or changed is a new TitleState version.
  void save(psx::platform::BlobWriter &out) const;
  bool load(Core &core, psx::platform::BlobReader &in, std::string &error);

private:
  friend class CoreFrameBoundary;
  OuterLoopState outerLoop_{};
  ResidentPreparation residentPreparation_{};
  FieldCall fieldCall_;
  std::size_t introMovieStep_ = 0;
  SelectionCall selectionCall_ = SelectionCall::screenLoop;
  uint32_t queuedScreen_ = 0;
  LevelStage levelStage_ = LevelStage::done;
  LevelStage levelStageAfterPrompt_ = LevelStage::done;
  uint32_t levelId_ = 0;
  uint16_t levelSelection_ = 0;
  bool levelWasComplete_ = false;
};

class CoreFrameBoundary final : public ResidentFrameBoundary, public OuterLoopBoundary {
public:
  CoreFrameBoundary(Core &core, FrameCallState &state, DrawReplay &replay)
      : core_(core), state_(state), replay_(replay) {}

  int displayFieldQuota() override;
  void beginLogicFrame(uint32_t frame) override;
  void sampleInput() override;
  void tickDisplayField() override;
  void serviceDeferredDisplay() override;
  void updateResidentGame() override;
  void advanceAudio() override;
  void present(int guestFields) override;

  void initializeFrontEnd() override;
  bool stepColdFrontEnd() override;
  bool stepIntroMovies() override;
  void finishColdFrontEnd() override;
  void prepareFrontEnd() override;
  std::optional<int> pollFrontEndEvent() override;
  void acknowledgeResidentEntry() override;
  void finishFrontEndPoll() override;
  bool playbackMode() const override;
  void setPlaybackMode(bool enabled) override;
  void selectPlaybackLevel() override;
  void selectWarpLevel(uint16_t level) override;
  bool needsInteractiveSelection() const override;
  SelectionProgress stepInteractiveSelection() override;
  ResidentPreparationProgress prepareResident() override;
  void keepLevelLoaded() override;
  bool stepMemoryScreen() override;
  void beginMemorySelection() override;
  void beginMovieViewer() override;
  void restartFrontEnd() override;
  bool residentActive() const override;
  void updateResident() override;
  PostResidentTransition finishResident() override;
  std::optional<PostResidentTransition> stepLevelScreens() override;
  void shutdown() override;

private:
  void callFiniteInitialization(uint32_t address, std::string_view owner, uint32_t a0);
  void callMemoryDispatcher(uint32_t a0, uint32_t a1, std::string_view owner);
  void beginScreenCall(uint32_t address, const std::array<uint32_t, 4> &arguments, std::string_view owner);
  void beginOverlayCall(uint32_t address, const char *owner);
  void beginSelectionCall();
  uint32_t levelId(uint16_t selection) const;
  bool bootCountdownFinished() const;
  PostResidentTransition finishSequenceMemory();
  PostResidentTransition beginSequenceLevel(uint32_t level);

  Core &core_;
  FrameCallState &state_;
  DrawReplay &replay_;
  int fieldsDelivered_ = 0;
  // The last turn stepped a movie (GuestMoviePlayer): its fields are this turn's and its frame was the present.
  std::optional<int> movieFields_;
};

} // namespace ts2
