// pause_menu.h - the pause menu 0x800742C4. Its rows are CONTINUE, OPTIONS, EXIT LEVEL and EXIT GAME: the camera mode
// and the volumes are in the menu OPTIONS opens, and EXIT GAME comes from the retail menu's second page, which Select
// opened.
#pragma once

class Core;

namespace ts2::pause_menu {

void install(Core &core);

// The rows' names, in the program's strings that 0x80074F80 draws the page from.
void nameRows(Core &core);

} // namespace ts2::pause_menu
