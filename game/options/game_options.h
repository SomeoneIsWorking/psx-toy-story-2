// game_options.h - the game's own settings, held by the settings file and shown in the port's menu (assets/menu), which
// the title menu's and the pause menu's OPTIONS open. The guest's copies follow (docs/plans/0089).
#pragma once

#include "title_settings.h"

#include <array>

class Core;

namespace ts2::game_options {

// Music volume, sound effects volume and the camera mode.
std::array<psx::game::TitleIntSetting, 3> settings();

// Puts the settings into the game before a step of its loop. A loaded save's values are taken up while the player has
// chosen none himself.
void follow(Core &core);

// Opens the port's menu over the screen it was asked for on.
void open(Core &core);

} // namespace ts2::game_options
