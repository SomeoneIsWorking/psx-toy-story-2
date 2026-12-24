#include "runtime/controls.h"

#include "host_input.h"

#include <SDL3/SDL_scancode.h>

#include <array>

namespace ts2 {
namespace {

using namespace psx::input;

// Jump and Confirm are one button in the game. Start closes the pause menu
// whatever row is chosen, so Enter is Confirm and P pauses. The first-person view is a press on and a press off; the
// shooter mode of plan 0079 is to take the right mouse button and the left trigger from it, held.
constexpr std::array kLayout{
    KeyBinding{"confirm", "Confirm", kButtonCross, {SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER}, {}},
    KeyBinding{"back", "Back", kButtonTriangle, {SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_I}, {kPadNorth}},
    KeyBinding{"jump", "Jump", kButtonCross, {SDL_SCANCODE_SPACE, SDL_SCANCODE_K}, {kPadSouth}},
    KeyBinding{"fire", "Fire Laser", kButtonSquare, {kMouseLeft, SDL_SCANCODE_J}, {kPadRightTrigger, kPadWest}},
    KeyBinding{"spin", "Spin, Stomp", kButtonCircle, {SDL_SCANCODE_LSHIFT, SDL_SCANCODE_L}, {kPadEast}},
    KeyBinding{
        "aim", "First-Person Aim", kButtonL1, {kMouseRight, SDL_SCANCODE_F}, {kPadLeftTrigger, kPadLeftShoulder}},
    KeyBinding{"lock_on", "Lock On, Status", kButtonR1, {SDL_SCANCODE_R, SDL_SCANCODE_TAB}, {kPadRightShoulder}},
    KeyBinding{"camera_left", "Turn Camera Left", kButtonL2, {SDL_SCANCODE_Q}, {}},
    KeyBinding{"camera_right", "Turn Camera Right", kButtonR2, {SDL_SCANCODE_E}, {}},
    KeyBinding{"pause", "Pause", kButtonStart, {SDL_SCANCODE_P}, {kPadStart}},
};

// Jump under the right thumb, Fire above it and Spin beside it, as they follow one another; the two for aiming on the
// outer arc.
constexpr std::array kTouch{
    TouchButton{"jump", "jump", kButtonCross, TouchCorner::BottomRight, 1.1F, 1.1F, 1.5F},
    TouchButton{"fire", "fire", kButtonSquare, TouchCorner::BottomRight, 1.0F, 2.75F, 1.3F, true},
    TouchButton{"spin", "roll", kButtonCircle, TouchCorner::BottomRight, 2.6F, 0.95F, 1.2F},
    TouchButton{"aim", "view", kButtonL1, TouchCorner::BottomRight, 2.4F, 2.35F},
    TouchButton{"lock_on", "lock_on", kButtonR1, TouchCorner::BottomRight, 2.2F, 3.45F},
    TouchButton{"pause", "pause", kButtonStart, TouchCorner::TopRight, 0.4F, 0.4F, 0.8F},
};

} // namespace

psx::input::KeyLayout keyLayout() {
  return kLayout;
}

psx::input::TouchLayout touchLayout() {
  return {.buttons = kTouch, .look = true};
}

} // namespace ts2
