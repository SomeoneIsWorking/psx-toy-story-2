// autosave.h — the between-level save prompt answered by the game's own save routine into psxport CardAutosave host
// copies, and the title's CONTINUE GAME loading the newest copy. RE: external/toystory2-decomp docs/notes/saving.md.
#pragma once

#include "config_var.h"

#include <cstdint>

class Core;

namespace ts2::save {

// PSXPORT_TS2_AUTOSAVE: on by default.
psx::config::Var<bool> &autosaveCvar();

class Autosave {
public:
  // Replaces the SAVE GAME? prompt 0x80041818 with the retail save routine; false when the setting is off and the
  // retail prompt must run.
  bool offer(Core &core);
  // A valid newest copy exists.
  bool hasContinue(Core &core);
  // A new game takes the place of the one in memory; no save changes.
  void newGame(Core &core);
  // The newest copy becomes the game state CONTINUE GAME starts. False without a valid one.
  bool continueNewest(Core &core);
  // The MEMORY overlay is resident: the player's own saves become copies too.
  void installOverlayHooks(Core &core);

  // The retail save routine is running for the autosave, not for the player.
  bool writing = false;
};

} // namespace ts2::save
