// PSXPORT_TS2_CHARACTER_CALLS: how often the characters with a task for Buzz call to him.
#pragma once

#include "config_var.h"
#include "title_settings.h"

#include <array>
#include <bitset>
#include <cstddef>
#include <cstdint>

class Core;

namespace ts2::audio {

// Every level's module hands its characters to four resident routines: Hamm 0x800779C0, Mr. Potato Head's lost part
// 0x8007776C, the gadget's owner 0x80077FF8 and the level's own character 0x8007833C (Bo Peep). Each counts a word down
// by the frame's fields while its actor is shown and no message is up, and below zero plays the call and draws the
// next wait of 240 to 750 fields. The setting holds or lengthens that word; what the routine says when Buzz walks up to
// the character is left alone.
class CharacterCalls {
public:
  static void install(Core &core);

  // A level starts: nobody in it has been spoken to.
  void levelStarts() {
    spokenTo_.reset();
  }

private:
  struct Caller {
    std::uint32_t routine;
    std::uint32_t wait; // its count-down word
  };
  static const std::array<Caller, 4> kCallers;

  template <std::size_t kIndex> static void routineOverride(Core *core);
  static void messageOverride(Core *core);
  void run(Core &core, const Caller &caller);

  // By place in the actor pool: whose message box has been opened.
  std::bitset<256> spokenTo_;
};

const psx::game::TitleIntSetting &characterCallsSetting();

} // namespace ts2::audio
