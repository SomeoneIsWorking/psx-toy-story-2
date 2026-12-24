// look_aim.h — the mouse, or a drag on a touch screen, aims Buzz's first-person view.
//
// LookCameraUpdate 0x80066328 turns Buzz's own yaw and the look pitch by a speed the left stick sets, and eases the
// shown view after them (decomp docs/notes/camera.md). The mouse is a distance: it goes into the same two angles and
// into the shown view, before that update aims the laser, draws the crosshair and applies its own limits.
#pragma once

#include "mouse_look.h"

class Core;

namespace ts2 {

class LookAim {
public:
  // Before the guest's look update.
  void turn(Core &core);

private:
  psx::input::MouseTurn turn_;
};

} // namespace ts2
