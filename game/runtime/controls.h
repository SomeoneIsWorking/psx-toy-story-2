// controls.h — Toy Story 2's controls: keyboard and mouse, controller, and touch screen. docs/controls.md gives the
// reasons.
#pragma once

#include "key_layout.h"
#include "touch_layout.h"

namespace ts2 {

// Held: the aim over the shoulder (ShoulderAim).
inline constexpr const char *kShoulderAimAction = "shoulder_aim";

psx::input::KeyLayout keyLayout();
psx::input::TouchLayout touchLayout();

} // namespace ts2
