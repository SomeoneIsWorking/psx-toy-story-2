#include "runtime/title_state.h"

#include "blob_codec.h"
#include "core.h"
#include "frame/frame_driver.h"
#include "game.h"
#include "runtime/session.h"

#include <lucent/log.h>

namespace ts2 {

bool TitleState::save(psx::platform::BlobWriter &out, std::string &) const {
  auto *driver = core_.game->frameDriverIf<FrameDriver>();
  out.boolean(driver != nullptr && driver->inLevel(core_));
  return true;
}

bool TitleState::load(psx::platform::BlobReader &in, std::string &error) {
  const bool inLevel = in.boolean();
  if (!in.ok()) {
    error = "the ts2 section does not say whether a level ran";
    return false;
  }
  savedInLevel_ = inLevel;
  return true;
}

bool TitleState::loadVersion(psx::platform::BlobReader &in, std::uint32_t fileVersion, std::string &error) {
  if (fileVersion == 1u) {
    savedInLevel_.reset();
    return true;
  }
  return load(in, error);
}

void TitleState::restored(Core &core) {
  session(core).overlays.adopt(core);
  if (auto *driver = core.game->frameDriverIf<FrameDriver>()) {
    driver->drawReplay().forget();
    if (!driver->resumeLevel(core, savedInLevel_)) {
      lucent::warn("state", "saved outside a level: the front end's running screen is not carried and does not resume");
    }
  }
}

} // namespace ts2
