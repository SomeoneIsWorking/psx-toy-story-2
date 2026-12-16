// world_object_motion.h — the area's world objects that update code moves or turns between draws (platforms,
// fans): each instance's position and its group's rotation, which the world objects pass 0x8002622C draws from.
#pragma once

#include "gte_registers.h"
#include "motion_set.h"

#include <array>
#include <cstdint>
#include <vector>

class Core;

namespace ts2 {

class WorldObjectMotion final : public psx::present::MotionSource {
public:
  [[nodiscard]] const char *name() const override {
    return "world objects";
  }
  void sample(Core &core) override;
  psx::present::MotionCount write(psx::present::GuestRedraw &redraw, float t) const override;

private:
  struct Object {
    std::uint32_t group = 0;
    std::uint32_t instance = 0;
    std::array<std::uint32_t, 3> position{};
    psx::gte::RotationWords rotation{};
  };

  // By AreaObjects index; a null entry keeps an empty slot so indices pair.
  std::vector<Object> from_;
  std::vector<Object> to_;
};

} // namespace ts2
