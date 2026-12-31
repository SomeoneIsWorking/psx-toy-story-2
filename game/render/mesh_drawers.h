// The ported resident mesh drawers behind one entry; their split paths test the widened screen columns.
#pragma once

#include "emit_memory.h"
#include "render/mesh_draw_call.h"

#include <optional>

namespace ts2 {

class MeshDrawers {
public:
  // Whether the call's drawer has a native body for all of its mesh; else it stays on the guest original.
  static bool handles(const psx::present::EmitMemory &memory, const MeshDrawCall &call);

  // nullopt when the call reaches a path without a native body: the memory is then dirty.
  static std::optional<MeshDrawResult> run(const psx::present::EmitMemory &memory, const MeshDrawCall &call);
};

} // namespace ts2
