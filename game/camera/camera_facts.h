// Words of the camera code that more than one camera owner reads (decomp docs/notes/camera.md).
#pragma once

#include <cstdint>

namespace ts2::camera {

inline constexpr std::uint32_t kLookState = 0x800A11F4u; // gp+0x51C: 3 entering, 4 looking, 5 leaving
inline constexpr std::uint32_t kLooking = 4u;
// A count of the mouse, or of a touch drag, in 4096ths of a turn.
inline constexpr double kMouseStepsPerCount = 1.0;

} // namespace ts2::camera
