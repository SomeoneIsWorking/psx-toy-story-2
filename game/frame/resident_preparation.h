#pragma once

#include "frame/outer_loop.h"

#include "frame/field_call.h"

#include <cstdint>
#include <cstdlib>
#include <optional>
#include <string>

class Core;

namespace ts2 {

// Runs the guest's level start 0x8007BEC4(level) then the main loop's entry block at 0x8007AE20, one
// presented display field per step. The entry block parks the guest in the play loop's field barrier.
class ResidentPreparation {
public:
  // A respawn: the next step() enters the play loop of the level that is already loaded.
  void keepLevelLoaded() {
    levelLoaded_ = true;
  }
  // A warp: the next level's card goes by without a press.
  void passCard() {
    passCard_ = true;
  }
  ResidentPreparationProgress step(Core &core, uint32_t level, int playbackMode);
  // The level start is suspended between display fields.
  [[nodiscard]] bool pending() const {
    return levelStart_.has_value() && levelStart_->pending();
  }

  // The level start for a machine state. The play-loop entry never outlives a step.
  void save(psx::platform::BlobWriter &out) const;
  bool load(Core &core, psx::platform::BlobReader &in, std::string &error);

private:
  bool levelLoaded_ = false;
  bool passCard_ = false;
  std::optional<FieldCall> levelStart_{};
  std::optional<FieldCall> playLoopEntry_{};
};

} // namespace ts2
