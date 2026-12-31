// The static mesh submitter 0x800100E4, ported: a command stream of textured and plain quads and triangles over
// an eight-byte vertex array, each primitive projected, culled, given a retained packet slot, subdivided when it
// is near the camera, and linked into the ordering table.
#pragma once

#include "emit_memory.h"
#include "render/mesh_draw_call.h"

#include <optional>

namespace ts2 {

class StaticMeshDrawer {
public:
  inline static constexpr std::uint32_t kEntry = 0x800100E4u;

  // Whether a command with this opcode has a native handler.
  static bool handles(std::uint32_t opcode);
  // Whether the body draws every polygon of the mesh. Nothing else may decide it: the guest's own drawer rounds the
  // texture places of a split, so a mesh that went to one and the other in turn would shake (issue 0112).
  static bool handlesMesh(const psx::present::EmitMemory &memory, std::uint32_t mesh);

  // nullopt when the call reaches a path with no native body; memory is then dirty.
  static std::optional<MeshDrawResult> run(const psx::present::EmitMemory &memory, const MeshDrawCall &call);
};

} // namespace ts2
