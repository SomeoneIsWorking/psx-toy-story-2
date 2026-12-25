// world_depth.h — which of the world pass's draws test each other by depth, beside the ordering table's own order.
#pragma once

class Core;

namespace ts2 {

// The console sorts each polygon into one bucket by its average depth plus its object's bias, so a long polygon covers
// what stands on it or before it: a table top the feet on it, the hall's wall the kitchen's, a sofa the toy lying on
// it. The scenery's polygons and the characters' name a depth per vertex, all in one unit (32 world units; the second
// list's depth is scaled to it), so psxport's depth test decides between them. Sprites, effects, shadows and 2D keep
// the table's order.
void installWorldDepth(Core &core);

// The marked polygons name a depth per vertex, so "Straight textures" is on unless the player turned it off: the
// console's own mapping bends floor boards and stripes (0068).
void applyStraightTexturesDefault();

} // namespace ts2
