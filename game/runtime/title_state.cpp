#include "runtime/title_state.h"

#include "blob_codec.h"
#include "core.h"
#include "frame/frame_driver.h"
#include "game.h"
#include "runtime/session.h"

#include <lucent/log.h>

#include <type_traits>
#include <utility>

namespace ts2 {
namespace {

constexpr std::uint32_t kPlaybackMode = 0x800A120Cu;

// The native screens, kept as plain bytes: a field added to one is a new version of the section.
struct Screens {
  LevelEndScreen levelEnd;
  MemoryScreen memory;
  TitleMenu title;
  CardScreen card;
  bool yieldAtFieldBarrier = false;
  bool displayedAtBarrier = false;
};
static_assert(std::is_trivially_copyable_v<Screens>);

Screens screensOf(const Session &from) {
  return {from.levelEndScreen,
          from.memoryScreen,
          from.titleMenu,
          from.cardScreen,
          from.yieldAtFieldBarrier,
          from.displayedAtBarrier};
}

} // namespace

struct TitleState::Resume {
  FrameCallState calls;
  Screens screens;
  save::KeptPickups kept;
};

TitleState::TitleState(Core &core) : core_(core) {}
TitleState::~TitleState() = default;

bool TitleState::save(psx::platform::BlobWriter &out, std::string &error) const {
  auto *driver = core_.game->frameDriverIf<FrameDriver>();
  if (driver == nullptr) {
    error = "no frame driver runs";
    return false;
  }
  driver->calls().save(out);
  out.value(screensOf(session(core_)));
  session(core_).keptPickups.save(out);
  return true;
}

bool TitleState::load(psx::platform::BlobReader &in, std::string &error) {
  return loadVersion(in, version(), error);
}

bool TitleState::loadVersion(psx::platform::BlobReader &in, std::uint32_t fileVersion, std::string &error) {
  resume_.reset();
  savedInLevel_.reset();
  if (fileVersion == 1u) {
    return true;
  }
  if (fileVersion == 2u) {
    savedInLevel_ = in.boolean();
    return in.decoded("ts2", error);
  }
  auto resume = std::make_unique<Resume>();
  if (!resume->calls.load(core_, in, error)) {
    return false;
  }
  resume->screens = in.value<Screens>();
  if (fileVersion >= 4u) {
    resume->kept.load(in);
  }
  if (!in.decoded("ts2", error)) {
    return false;
  }
  resume_ = std::move(resume);
  return true;
}

void TitleState::restored(Core &core) {
  Session &own = session(core);
  own.overlays.adopt(core);
  auto *driver = core.game->frameDriverIf<FrameDriver>();
  if (driver == nullptr) {
    return;
  }
  driver->drawReplay().forget();
  own.shoulderAim.forget();
  const std::unique_ptr<Resume> resume = std::move(resume_);
  if (resume) {
    driver->calls() = std::move(resume->calls);
    own.levelEndScreen = resume->screens.levelEnd;
    own.memoryScreen = resume->screens.memory;
    own.titleMenu = resume->screens.title;
    own.cardScreen = resume->screens.card;
    own.yieldAtFieldBarrier = resume->screens.yieldAtFieldBarrier;
    own.displayedAtBarrier = resume->screens.displayedAtBarrier;
    own.keptPickups = std::move(resume->kept);
    if (driver->calls().levelStartPending()) {
      own.levelStartPresentation.arm(core, static_cast<int>(core.mem_r32(kPlaybackMode)));
    }
  } else if (!driver->resumeLevel(core, savedInLevel_)) {
    lucent::warn("state", "saved outside a level by an older version, which did not keep the running screen");
  }
}

} // namespace ts2
