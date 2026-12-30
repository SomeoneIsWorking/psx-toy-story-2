#include "frame/frame_boundary.h"

#include "frame/field_call.h"

#include "blob_codec.h"
#include "core.h"
#include "facts/guest_facts.h"
#include "game.h"
#include "game_runtime.h"
#include "runtime/session.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <lucent/log.h>
#include <utility>

namespace ts2 {
namespace {

constexpr uint32_t kFieldAccumulator = 0x800A14D4u; // gp+0x7FC, incremented by guest VBlank
constexpr uint32_t kElapsedFields = 0x800A1174u;    // barrier result consumed by update logic
constexpr uint32_t kMaxPublishedFields = 4;         // 0x8003FA68 clamps the count it publishes
constexpr uint32_t kDeferredDisplayRequest = 0x800A10F8u;
constexpr uint32_t kAlternateUpdateMode = 0x800A10F4u;
constexpr uint32_t kDeferredFieldService = 0x80021028u;

constexpr uint32_t kFrontEndEvent = 0x800A1374u; // gp+0x69c
constexpr uint32_t kPlaybackMode = 0x800A120Cu;
constexpr uint32_t kPlaybackLevel = 0x800A1530u;
constexpr uint32_t kPlaybackPhase = 0x800A14D8u;
constexpr uint32_t kLevelId = 0x800A16A8u;
constexpr uint32_t kBootCountdown = 0x800C166Cu;
constexpr uint32_t kMemoryState = 0x800C1608u;
constexpr uint32_t kSelectionActive = 0x800A1420u;
constexpr uint32_t kLevelTable = 0x8009DEF8u;
constexpr uint32_t kReturnToFrontEnd = 0x800A1600u;
constexpr uint32_t kSequenceRemaining = 0x800B2222u;
constexpr uint32_t kSequenceGate = 0x800B221Eu;

constexpr uint32_t kMemoryDispatcher = 0x8007BC74u;
constexpr uint32_t kMemoryStatus = 0x8003EE4Cu;
constexpr uint32_t kQueueScreen = 0x80073408u;
constexpr uint32_t kPrepareMemoryState = 0x80078C34u;
constexpr uint32_t kCommitMemoryState = 0x80078CC4u;
constexpr uint32_t kResetGraphics = 0x8003A774u;
constexpr uint32_t kPlaybackSetup = 0x80079B58u;
constexpr uint32_t kInteractiveSelection = 0x80041240u;
constexpr uint32_t kMemoryCardScreen = 0x800415E4u;
constexpr uint32_t kMovieViewer = 0x8004171Cu;
constexpr uint32_t kShutdownGraphics = 0x8003A838u;
constexpr uint32_t kEndResidentDisplay = 0x8003AA74u;
constexpr uint32_t kReleaseResident = 0x8007F010u;
constexpr uint32_t kReleaseMemory = 0x8008214Cu;
constexpr uint32_t kRespawn = 0x8007BCE4u;
constexpr uint32_t kSetSequenceMode = 0x800412F0u;
// SAVE GAME? and the card screen while 0x800A141C is set (decomp notes/saving.md).
constexpr uint32_t kSavePrompt = 0x80041818u;
constexpr uint32_t kScreenStatus = 0x80073458u;

struct MovieStep {
  uint32_t address;
  uint32_t a0;
  uint32_t a1;
  uint32_t a2;
};
// The attract rotation's level selection per playback phase.
constexpr std::array<uint16_t, 5> kPhaseSelections{0, 3, 7, 10, 13};

constexpr std::array<MovieStep, 4> kIntroMovieSteps{{
    {kMemoryStatus, 2, 0, 0},
    {kMemoryStatus, 0, 0, 0},
    {kMemoryStatus, 1, 0, 0},
    {kQueueScreen, 0, 0, 1},
}};

// The transition screen retail queues after a selection that is neither a sequence level nor already
// queued; the last level is the finale screen.
std::optional<uint32_t> queuedScreenFor(int selection) {
  const int screen = selection == 11 ? 16 : selection + 1;
  if ((screen % 3) == 0 && selection != 11) {
    return std::nullopt;
  }
  return static_cast<uint32_t>(screen);
}

uint32_t callGuest(Core &core, uint32_t address, const std::array<uint32_t, 4> &arguments = {}) {
  return callGuestToReturn(core, {address, 0x8007A9E8u, arguments, std::nullopt, "frame driver"});
}

} // namespace

FieldCall &FrameCallState::fieldCall() {
  return fieldCall_;
}

void FrameCallState::save(psx::platform::BlobWriter &out) const {
  residentPreparation_.save(out);
  fieldCall_.save(out);
  out.value(outerLoop_);
  out.value(introMovieStep_);
  out.value(selectionCall_);
  out.value(queuedScreen_);
  out.value(levelStage_);
  out.value(levelStageAfterPrompt_);
  out.value(levelId_);
  out.value(levelSelection_);
  out.value(levelWasComplete_);
}

bool FrameCallState::load(Core &core, psx::platform::BlobReader &in, std::string &error) {
  FrameCallState state;
  if (!state.residentPreparation_.load(core, in, error) || !state.fieldCall_.load(core, in, error)) {
    return false;
  }
  in.array(&state.outerLoop_, 1);
  in.array(&state.introMovieStep_, 1);
  in.array(&state.selectionCall_, 1);
  in.array(&state.queuedScreen_, 1);
  in.array(&state.levelStage_, 1);
  in.array(&state.levelStageAfterPrompt_, 1);
  in.array(&state.levelId_, 1);
  in.array(&state.levelSelection_, 1);
  in.array(&state.levelWasComplete_, 1);
  if (!in.decoded("frame driver", error)) {
    return false;
  }
  *this = std::move(state);
  return true;
}

int CoreFrameBoundary::displayFieldQuota() {
  movieFields_ = core_.game->fmv.takeStepFields();
  if (movieFields_) {
    return *movieFields_;
  }
  // The resident loop's barrier(2) at 0x8007AEAC; the selection screen 0x80041240 publishes 2 as well. The barrier
  // waits for its count from the last release, so an update that overran it ends on the field the guest clock reached.
  const bool pacedAtTwoFields = state_.outerLoop_.phase == OuterLoopPhase::resident ||
                                state_.outerLoop_.phase == OuterLoopPhase::interactiveSelection;
  return pacedAtTwoFields ? static_cast<int>(core_.game->timing.vsyncFields(2)) : 1;
}

void CoreFrameBoundary::beginLogicFrame(uint32_t frame) {
  fieldsDelivered_ = 0;
  core_.game->timing.logicFrame = frame;
}

// The pad hands its packet to Runtime::deliverPad, which fills the buffers the decoder reads.
void CoreFrameBoundary::sampleInput() {
  core_.game->pad.serviceFrame();
}

void CoreFrameBoundary::tickDisplayField() {
  // VSync(-1) reads the field count from facts::kVSyncQueryCounter.
  ++core_.game->timing.vblank;
  ++fieldsDelivered_;
  core_.mem_w32(facts::kVSyncQueryCounter, core_.game->timing.vblank);
}

void CoreFrameBoundary::serviceDeferredDisplay() {
  // One deferred display per field: the guest barrier that ended the last step already ran it.
  const bool displayedAtBarrier = std::exchange(session(core_).displayedAtBarrier, false);
  if (state_.outerLoop_.phase == OuterLoopPhase::introMovies) {
    return; // the FMV overlay owns the display; 0x80021028 belongs to the resident front end
  }
  if (displayedAtBarrier || state_.fieldCall().pending() || state_.residentPreparation_.pending()) {
    // A suspended guest call owns its display loop; a host call here would clobber its registers.
    return;
  }
  // What 0x8003FA68 does at its barrier: publish elapsed fields, clear the accumulator, request 0x80021028.
  core_.mem_w32(kElapsedFields, std::min(static_cast<uint32_t>(fieldsDelivered_), kMaxPublishedFields));
  core_.mem_w32(kFieldAccumulator, 0);
  core_.mem_w32(kDeferredDisplayRequest, 1);
  callGuest(core_, kDeferredFieldService);
  if (core_.mem_r32(kDeferredDisplayRequest) != 0) {
    lucent::error("ts2-frame",
                  "deferred field service 0x{:08X} did not acknowledge request 0x{:08X}",
                  kDeferredFieldService,
                  kDeferredDisplayRequest);
    std::abort();
  }
}

void CoreFrameBoundary::updateResidentGame() {
  stepOuterLoop(state_.outerLoop_, *this);
  session(core_).frameCut.notePassEnded(core_);
}

// SpuAudio::frame advances the SPU by one display field.
void CoreFrameBoundary::advanceAudio() {
  for (int field = 0; field < fieldsDelivered_; ++field) {
    core_.game->spu_audio.frame();
  }
}

void CoreFrameBoundary::present(int guestFields) {
  if (movieFields_) {
    // The movie paced and presented its own frames; the fields they were held for elapse.
    core_.game->presentation.commitUnpresented(core_, guestFields);
    // A movie ended since the last turn: it has stopped, or the next one has just begun.
    if (!core_.game->fmv.presenting() || core_.game->fmv.framesPlayed() == 0) {
      lucent::info("ts2-fmv",
                   "movie fields delivered: VSync count {}, guest field {}",
                   core_.game->timing.vblank,
                   core_.game->timing.displayField());
    }
    return;
  }
  // On the record path the presenter owns the in-between.
  core_.game->presentation.commit(&core_, guestFields);
  // Packet spans live as long as the record: the OT the next update builds is walked before the next seal.
  core_.rsub.otAttr.beginLogicFrame(core_.game->timing.logicFrame);
}

void CoreFrameBoundary::initializeFrontEnd() {
  session(core_).guestMainBoot.finishOverlayInitialization(core_);
}

// 0x8007BC74(10,0) decodes the front-end set, then shows MEMORY screens 2 and 3 (MemoryScreen), a field per step.
bool CoreFrameBoundary::stepColdFrontEnd() {
  if (!state_.fieldCall().pending()) {
    core_.mem_w32(kPlaybackMode, 0);
    core_.mem_w32(kFrontEndEvent, 0);
    const std::array arguments{10u, 0u};
    state_.fieldCall().begin(core_, {kMemoryDispatcher, 0x8007A9E8u, arguments, std::nullopt, "cold front-end load"});
    session(core_).yieldAtFieldBarrier = true;
  }
  if (state_.fieldCall().advance(core_) != FieldCall::Step::returned) {
    return false;
  }
  session(core_).yieldAtFieldBarrier = false;
  state_.introMovieStep_ = kIntroMovieSteps.size();
  if (core_.mem_r32(kFrontEndEvent) != 9) {
    state_.introMovieStep_ = 0;
  }
  return true;
}

// Intro: MEMORY status 2, 0, 1, then the queued screen. Each plays a movie inside one guest call; a movie step
// yields a hostSlice and the next turn delivers the fields its frame held. A nonzero status ends it.
bool CoreFrameBoundary::stepIntroMovies() {
  while (true) {
    if (!state_.fieldCall().pending()) {
      if (state_.introMovieStep_ >= kIntroMovieSteps.size()) {
        return true;
      }
      const MovieStep &step = kIntroMovieSteps[state_.introMovieStep_];
      const std::array arguments{step.a0, step.a1, step.a2, 0u};
      state_.fieldCall().begin(core_, {step.address, 0x8007A9E8u, arguments, std::nullopt, "front-end movie"});
    }
    const auto progress = state_.fieldCall().advance(core_);
    if (progress == FieldCall::Step::fieldBoundary || progress == FieldCall::Step::hostSlice) {
      return false;
    }
    const bool gated = kIntroMovieSteps[state_.introMovieStep_].address == kMemoryStatus;
    state_.introMovieStep_ =
        gated && state_.fieldCall().result(core_) != 0 ? kIntroMovieSteps.size() : state_.introMovieStep_ + 1;
  }
}

void CoreFrameBoundary::finishColdFrontEnd() {
  core_.mem_w32(0x800A1670u, 1);
  prepareFrontEnd();
}

void CoreFrameBoundary::prepareFrontEnd() {
  // Both decode the front end's asset set (0x80021190 DecompressRAW) over many guest turns.
  callFiniteInitialization(kPrepareMemoryState, "front-end memory-state preparation", kMemoryState);
  callFiniteInitialization(kCommitMemoryState, "front-end memory-state commit", kMemoryState);
  session(core_).keptPickups.begin();
  core_.mem_w32(kFrontEndEvent, 0);
  core_.mem_w32(kSelectionActive, 0);
  callGuest(core_, kResetGraphics);
}

// The front-end poll (MEMORY 0x800D92C4) is the title screen's own loop and spans display fields.
std::optional<int> CoreFrameBoundary::pollFrontEndEvent() {
  if (!state_.fieldCall().pending()) {
    const std::array arguments{2u, 0u};
    state_.fieldCall().begin(core_, {kMemoryDispatcher, 0x8007A9E8u, arguments, std::nullopt, "front-end poll"});
    session(core_).yieldAtFieldBarrier = true;
  }
  if (state_.fieldCall().advance(core_) != FieldCall::Step::returned) {
    return std::nullopt;
  }
  session(core_).yieldAtFieldBarrier = false;
  const auto event = static_cast<int>(core_.mem_r32(kFrontEndEvent));
  lucent::info("ts2-frame", "front-end poll returned event {}", event);
  return event;
}

void CoreFrameBoundary::acknowledgeResidentEntry() {
  core_.mem_w32(kFrontEndEvent, 0);
}

void CoreFrameBoundary::finishFrontEndPoll() {
  core_.mem_w32(kFrontEndEvent, static_cast<uint32_t>(-1));
}

bool CoreFrameBoundary::playbackMode() const {
  return core_.mem_r32(kPlaybackMode) != 0;
}

void CoreFrameBoundary::setPlaybackMode(bool enabled) {
  core_.mem_w32(kPlaybackMode, enabled ? 1 : 0);
}

void CoreFrameBoundary::selectPlaybackLevel() {
  uint32_t phase = core_.mem_r32(kPlaybackPhase);
  if (phase >= std::size(kPhaseSelections)) {
    lucent::error("ts2-frame", "invalid playback phase {} at 0x{:08X}", phase, kPlaybackPhase);
    std::abort();
  }

  const uint16_t selection = kPhaseSelections[phase];
  lucent::info("ts2-frame",
               "attract rotation step {} selects level index {}, level id 0x{:08X}",
               phase,
               selection,
               levelId(selection));
  core_.mem_w16(kPlaybackLevel, selection);
  phase = (phase + 1) % std::size(kPhaseSelections);
  core_.mem_w32(kPlaybackPhase, phase);
  core_.mem_w32(kLevelId, levelId(selection));
  callGuest(core_, kPlaybackSetup);
  core_.mem_w32(0x800A1640u, static_cast<uint32_t>(-2));
  core_.mem_w32(0x800A163Cu, 0);
  // Same finite asset decoders as prepareFrontEnd.
  callFiniteInitialization(kPrepareMemoryState, "playback memory-state preparation", kMemoryState);
  callFiniteInitialization(kCommitMemoryState, "playback memory-state commit", kMemoryState);
  core_.mem_w16(kPlaybackLevel, selection);
}

// The event-1 player leg with the selection screen's cursor written directly; the same memory-state decode as
// selectPlaybackLevel, whose commit writes the cursor first.
void CoreFrameBoundary::selectWarpLevel(uint16_t level) {
  setPlaybackMode(false);
  callFiniteInitialization(kPrepareMemoryState, "warp memory-state preparation", kMemoryState);
  callFiniteInitialization(kCommitMemoryState, "warp memory-state commit", kMemoryState);
  session(core_).keptPickups.begin();
  core_.mem_w16(kPlaybackLevel, level);
  state_.residentPreparation_.passCard();
  lucent::info("ts2-frame", "warp selects level index {}, level id 0x{:08X}", level, levelId(level));
}

bool CoreFrameBoundary::needsInteractiveSelection() const {
  return !playbackMode() && static_cast<int32_t>(core_.mem_r32(kBootCountdown)) < 0;
}

// Selection step 0x8007AD8C: the screen loop 0x80041240, then the queued transition screen; each spans
// display fields. A nonzero screen-loop return means the player backed out (event -1, re-enter the poll).
SelectionProgress CoreFrameBoundary::stepInteractiveSelection() {
  if (!state_.fieldCall().pending()) {
    beginSelectionCall();
  }
  if (state_.fieldCall().advance(core_) != FieldCall::Step::returned) {
    return SelectionProgress::pending;
  }
  session(core_).yieldAtFieldBarrier = false;
  if (state_.selectionCall_ == SelectionCall::queuedScreen) {
    state_.selectionCall_ = SelectionCall::screenLoop;
    return SelectionProgress::chosen;
  }
  if (state_.fieldCall().result(core_) != 0) {
    core_.mem_w32(kFrontEndEvent, static_cast<uint32_t>(-1));
    return SelectionProgress::backToFrontEnd;
  }
  const std::optional<uint32_t> screen = queuedScreenFor(core_.mem_r16s(kPlaybackLevel));
  if (!screen) {
    return SelectionProgress::chosen;
  }
  state_.queuedScreen_ = *screen;
  state_.selectionCall_ = SelectionCall::queuedScreen;
  return SelectionProgress::pending;
}

ResidentPreparationProgress CoreFrameBoundary::prepareResident() {
  const uint16_t selection = core_.mem_r16(kPlaybackLevel);
  const uint32_t level = levelId(selection);
  core_.mem_w32(kLevelId, level);
  // 0x8007AE08 passes the selected level to 0x8007BEC4 as well.
  const ResidentPreparationProgress progress =
      state_.residentPreparation_.step(core_, level, static_cast<int>(core_.mem_r32(kPlaybackMode)));
  if (progress != ResidentPreparationProgress::ready) {
    return progress;
  }

  return ResidentPreparationProgress::ready;
}

void CoreFrameBoundary::keepLevelLoaded() {
  state_.residentPreparation_.keepLevelLoaded();
}

// 0x800415E4 (MEMORY CARD) and 0x8004171C (MOVIE VIEWER) load assets and then run their own display loop
// on the 0x8003FA68 barrier, so each is a field-spanning call: one display field per step.
void CoreFrameBoundary::beginMemorySelection() {
  beginOverlayCall(kMemoryCardScreen, "memory-card selection");
  state_.selectionCall_ = SelectionCall::memoryCardOverlay;
}

void CoreFrameBoundary::beginMovieViewer() {
  beginOverlayCall(kMovieViewer, "movie viewer");
  state_.selectionCall_ = SelectionCall::movieViewerOverlay;
}

bool CoreFrameBoundary::stepMemoryScreen() {
  const FieldCall::Step progress = state_.fieldCall().advance(core_);
  if (progress != FieldCall::Step::returned) {
    return false;
  }
  session(core_).yieldAtFieldBarrier = false;
  if (state_.selectionCall_ == SelectionCall::memoryCardOverlay && state_.fieldCall().result(core_) != 0) {
    core_.mem_w32(kSelectionActive, 1);
  }
  state_.selectionCall_ = SelectionCall::screenLoop;
  return true;
}

void CoreFrameBoundary::restartFrontEnd() {
  callMemoryDispatcher(8, 0, "front-end restart asset load");
  core_.mem_w32(kFrontEndEvent, 0);
  prepareFrontEnd();
}

bool CoreFrameBoundary::residentActive() const {
  return core_.mem_r16(facts::kLoopExitReason) == 0 || core_.mem_r16(facts::kExitCountdown) != 0;
}

void CoreFrameBoundary::updateResident() {
  const bool alternate = core_.mem_r32(kAlternateUpdateMode) != 0;
  replay_.beginUpdate(alternate);
  const std::array noArguments{0u, 0u, 0u, 0u};
  callFiniteGuestToReturn(core_,
                          {residentUpdateAddress(alternate), 0x8007A9E8u, noArguments, std::nullopt, "resident update"},
                          kResidentUpdateSliceLimit);
}

PostResidentTransition CoreFrameBoundary::finishResident() {
  callGuest(core_, kEndResidentDisplay, {0});
  callGuest(core_, kReleaseResident);

  if (core_.mem_r16(facts::kLoopExitReason) != 2) {
    callGuest(core_, kReleaseMemory);
  }
  if (core_.mem_r32(kReturnToFrontEnd) != 0) {
    if (core_.mem_r16(facts::kLoopExitReason) == 2) {
      callGuest(core_, kReleaseMemory);
    }
    return PostResidentTransition::frontEndSetup;
  }

  const uint16_t reason = core_.mem_r16(facts::kLoopExitReason);
  if (reason == 2) {
    if (core_.mem_r16(kSequenceRemaining) == 0) {
      callGuest(core_, kReleaseMemory);
      return finishSequenceMemory();
    }
    callGuest(core_, kRespawn);
    return PostResidentTransition::respawn;
  }

  if (reason == 3 || reason == 4) {
    if (bootCountdownFinished()) {
      return PostResidentTransition::finished;
    }
    return reason == 3 ? PostResidentTransition::coldRestart : PostResidentTransition::frontEndSetup;
  }

  if (reason == 5 && core_.mem_r16s(kSequenceGate) < 0) {
    const int remaining = core_.mem_r16s(kSequenceRemaining);
    if (remaining == 0) {
      return finishSequenceMemory();
    }
    core_.mem_w16(kSequenceRemaining, static_cast<uint16_t>(remaining - 1));
  }
  if (bootCountdownFinished()) {
    return PostResidentTransition::finished;
  }

  const uint32_t level = core_.mem_r32(kLevelId);
  if (reason == 5 && level % 3 != 0) {
    core_.mem_w16(facts::kLoopExitReason, 1);
  }
  if (core_.mem_r16(facts::kLoopExitReason) == 1) {
    return beginSequenceLevel(level);
  }
  return PostResidentTransition::nextLevel;
}

void CoreFrameBoundary::shutdown() {
  callGuest(core_, kShutdownGraphics);
}

void CoreFrameBoundary::beginSelectionCall() {
  if (state_.selectionCall_ == SelectionCall::queuedScreen) {
    const std::array arguments{state_.queuedScreen_, 0u, 0u, 0u};
    state_.fieldCall().begin(core_, {kQueueScreen, 0x8007A9E8u, arguments, std::nullopt, "queued selection screen"});
    return;
  }
  core_.mem_w32(kFrontEndEvent, 0);
  core_.mem_w32(kSelectionActive, 1);
  state_.fieldCall().begin(core_, {kInteractiveSelection, 0x8007A9E8u, {}, std::nullopt, "interactive selection"});
  session(core_).yieldAtFieldBarrier = true;
}

uint32_t CoreFrameBoundary::levelId(uint16_t selection) const {
  return core_.mem_r32(kLevelTable + static_cast<uint32_t>(selection) * 4);
}

bool CoreFrameBoundary::bootCountdownFinished() const {
  return static_cast<int32_t>(core_.mem_r32(kBootCountdown)) >= 0;
}

PostResidentTransition CoreFrameBoundary::finishSequenceMemory() {
  callMemoryDispatcher(5, 0x40, "sequence memory asset load");
  return bootCountdownFinished() ? PostResidentTransition::finished : PostResidentTransition::coldRestart;
}

// Exit reason 1 is the sequence level's end-of-level route; `level % 3 == 0` is the end screen, every other level
// the transition screen. Both are run by stepLevelScreens.
PostResidentTransition CoreFrameBoundary::beginSequenceLevel(uint32_t level) {
  state_.levelId_ = level;
  state_.levelSelection_ = core_.mem_r16(kPlaybackLevel);
  state_.levelStage_ = level % 3 == 0 ? LevelStage::sequenceMode : LevelStage::transition;
  return PostResidentTransition::levelScreens;
}

void CoreFrameBoundary::beginScreenCall(uint32_t address,
                                        const std::array<uint32_t, 4> &arguments,
                                        std::string_view owner) {
  state_.fieldCall().begin(core_, {address, 0x8007A9E8u, arguments, std::nullopt, owner});
  session(core_).yieldAtFieldBarrier = true;
}

// Each screen is a guest loop on the 0x8003FA68 barrier, so each is a field-spanning call: one display field per
// step. The stage moves on when a call begins, so a returned call resumes at the next one.
std::optional<PostResidentTransition> CoreFrameBoundary::stepLevelScreens() {
  const uint32_t level = state_.levelId_;
  const uint16_t selection = state_.levelSelection_;
  while (true) {
    if (state_.fieldCall().pending()) {
      if (state_.fieldCall().advance(core_) != FieldCall::Step::returned) {
        return std::nullopt;
      }
      session(core_).yieldAtFieldBarrier = false;
    }
    switch (state_.levelStage_) {
    case LevelStage::sequenceMode:
      state_.levelStage_ = LevelStage::completion;
      beginScreenCall(kSetSequenceMode, {4}, "sequence mode");
      break;
    case LevelStage::completion: {
      const uint32_t completionFlag = 0x800C1628u + selection;
      state_.levelWasComplete_ = core_.mem_r8(completionFlag) != 0;
      core_.mem_w8(completionFlag, 1);
      if (level == 0xF) {
        core_.mem_w8(0x800C1639u, 1);
      }
      state_.levelStageAfterPrompt_ = LevelStage::unlock;
      state_.levelStage_ = LevelStage::prompt;
      break;
    }
    case LevelStage::transition:
      state_.levelStageAfterPrompt_ = LevelStage::status;
      state_.levelStage_ = LevelStage::prompt;
      beginScreenCall(kMemoryDispatcher, {4, 0x40}, "level transition");
      break;
    case LevelStage::prompt:
      // The retail prompt, unless the autosave answers it.
      state_.levelStage_ = state_.levelStageAfterPrompt_;
      if (!session(core_).autosave.offer(core_)) {
        beginScreenCall(kSavePrompt, {}, "save prompt");
      }
      break;
    case LevelStage::unlock:
      state_.levelStage_ = LevelStage::finale;
      if (!state_.levelWasComplete_) {
        beginScreenCall(kQueueScreen, {selection + 1u, 0x1E, 1}, "unlock screen");
      }
      break;
    case LevelStage::finale:
      state_.levelStage_ = LevelStage::done;
      if (level == 0xF) {
        beginScreenCall(kQueueScreen, {0x12, 0x1F, 1}, "finale screen");
      }
      break;
    case LevelStage::status: {
      const uint32_t authoredLevel = core_.mem_r32(kLevelTable + static_cast<uint32_t>(selection) * 4);
      state_.levelStage_ = LevelStage::done;
      if (core_.mem_r32(0x800A1540u) != core_.mem_r8(0x800C1617u + authoredLevel) &&
          ((callGuest(core_, kScreenStatus) >> 16) & 0xFF) == 0x32) {
        state_.levelStage_ = LevelStage::statusScreen;
      }
      break;
    }
    case LevelStage::statusScreen:
      state_.levelStage_ = LevelStage::done;
      beginScreenCall(kQueueScreen, {0x11, 0x10, 0}, "status screen");
      break;
    case LevelStage::done:
      if (level % 3 == 0) {
        if (level == 0xF) {
          callMemoryDispatcher(0xB, 0xC0, "finale asset load");
          return PostResidentTransition::coldRestart;
        }
        return PostResidentTransition::nextLevel;
      }
      return bootCountdownFinished() ? PostResidentTransition::finished : PostResidentTransition::nextLevel;
    }
  }
}

void CoreFrameBoundary::callFiniteInitialization(uint32_t address, std::string_view owner, uint32_t a0) {
  const std::array arguments{a0};
  callFiniteGuestToReturn(
      core_, {address, 0x8007A9E8u, arguments, std::nullopt, owner}, kFiniteInitializationSliceLimit);
}

// Argument 10 runs as one finite call (issue 0057); 4, 2 and 0/1 draw screens and span fields.
void CoreFrameBoundary::callMemoryDispatcher(uint32_t a0, uint32_t a1, std::string_view owner) {
  const std::array arguments{a0, a1, 0u, 0u};
  callFiniteGuestToReturn(
      core_, {kMemoryDispatcher, 0x8007A9E8u, arguments, std::nullopt, owner}, kFiniteInitializationSliceLimit);
}

void CoreFrameBoundary::beginOverlayCall(uint32_t address, const char *owner) {
  if (state_.fieldCall().pending()) {
    return;
  }
  state_.fieldCall().begin(core_, {address, 0x8007A9E8u, {}, std::nullopt, owner});
  session(core_).yieldAtFieldBarrier = true;
}

} // namespace ts2
