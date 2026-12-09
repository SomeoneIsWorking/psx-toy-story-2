// autosave.h — the between-level save prompt answered by the game's own save routine into psxport CardAutosave host
// copies, and the title's CONTINUE GAME loading the newest copy. RE: external/toystory2-decomp docs/notes/saving.md.
#pragma once

#include "config_var.h"

#include <cstdint>
#include <vector>

class Core;

namespace ts2::save {

// PSXPORT_TS2_AUTOSAVE: off by default.
psx::config::Var<bool> &autosaveCvar();

class Autosave {
public:
  // Replaces the SAVE GAME? prompt 0x80041818 with the retail save routine; false when the setting is off and the
  // retail prompt must run.
  bool offer(Core &core);
  // The newest copy becomes the game state the title's first row, CONTINUE GAME, starts. False without one.
  bool continueNewest(Core &core);
  // The newest copy changed since it was last seen (a backup the menu restored): it becomes the game state again.
  void restoredBackup(Core &core);
  // A save just kept a copy: the game already is that state.
  void noteSaved(Core &core);
  // The MEMORY overlay is resident: the player's own saves become copies too.
  void installOverlayHooks(Core &core);

  // The retail save routine is running for the autosave, not for the player.
  bool writing = false;

private:
  // The newest copy as the game last saw it: loaded, or kept by a save.
  std::vector<std::uint8_t> seen_;
};

} // namespace ts2::save
