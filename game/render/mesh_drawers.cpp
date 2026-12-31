#include "render/mesh_drawers.h"

#include "render/rigid_mesh_drawer.h"
#include "render/static_mesh_drawer.h"

#include <cstdlib>
#include <lucent/log.h>

namespace ts2 {

using psx::present::EmitMemory;

namespace {

[[noreturn]] void unknown(std::uint32_t drawer) {
  lucent::error("ts2-mesh", "0x{:08X} is not a ported mesh drawer", drawer);
  std::abort();
}

} // namespace

bool MeshDrawers::handles(const EmitMemory &memory, const MeshDrawCall &call) {
  switch (call.drawer) {
  case RigidMeshDrawer::kEntry:
    return RigidMeshDrawer::handlesMesh(memory, call.args[0]);
  case StaticMeshDrawer::kEntry:
    return StaticMeshDrawer::handlesMesh(memory, call.args[0]);
  default:
    return false;
  }
}

std::optional<MeshDrawResult> MeshDrawers::run(const EmitMemory &memory, const MeshDrawCall &call) {
  switch (call.drawer) {
  case RigidMeshDrawer::kEntry:
    return RigidMeshDrawer::run(memory, call);
  case StaticMeshDrawer::kEntry:
    return StaticMeshDrawer::run(memory, call);
  default:
    unknown(call.drawer);
  }
}

} // namespace ts2
