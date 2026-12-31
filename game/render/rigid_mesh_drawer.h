// The rigid mesh drawer 0x80017FF8, ported: a command stream of quads and triangles over a vertex array, each
// primitive projected, culled and linked into the ordering table through a retained packet slot.
#pragma once

#include "emit_memory.h"
#include "render/mesh_draw_call.h"

#include <cstdint>

namespace ts2 {

class RigidMeshDrawer {
public:
  inline static constexpr std::uint32_t kEntry = 0x80017FF8u;

  // Whether the body draws every polygon of the mesh.
  static bool handlesMesh(const psx::present::EmitMemory &memory, std::uint32_t mesh);

  static MeshDrawResult run(const psx::present::EmitMemory &memory, const MeshDrawCall &call);
};

} // namespace ts2
