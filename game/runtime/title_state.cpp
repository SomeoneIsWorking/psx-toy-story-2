#include "runtime/title_state.h"

#include "core.h"
#include "frame/frame_driver.h"
#include "game.h"
#include "runtime/session.h"

#include <lucent/log.h>

namespace ts2 {

bool TitleState::save(psx::platform::BlobWriter &, std::string &) const {
  return true;
}

bool TitleState::load(psx::platform::BlobReader &, std::string &) {
  return true;
}

void TitleState::restored(Core &core) {
  session(core).overlays.adopt(core);
  if (auto *driver = core.game->frameDriverIf<FrameDriver>()) {
    driver->drawReplay().forget();
    if (!driver->resumeLevel(core)) {
      lucent::warn("state", "saved outside a level: the front end's running screen is not carried and does not resume");
    }
  }
}

} // namespace ts2
