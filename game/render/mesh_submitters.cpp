#include "render/mesh_submitters.h"

#include "core.h"
#include "emit_memory.h"
#include "execution_exit.h"
#include "gte.h"
#include "native_dispatch.h"
#include "render/mesh_drawers.h"
#include "render/mesh_subdividers.h"
#include "render/slot_tables.h"

#include <lucent/log.h>

#include <cstdlib>
#include <optional>

namespace ts2 {
namespace {

constexpr std::uint32_t kScratch = 0x1F800000u;

constexpr std::uint32_t kCoarse = MeshSubmitters::kRigidMeshDrawer;

// World units one of a drawer's view units spans over the static submitter's 32: the rigid drawer's list works in 128.
constexpr float viewUnit(std::uint32_t submitter) {
  return submitter == kCoarse ? 4.0f : 1.0f;
}

// A coarse copy lies in the plane of the lit tiles over it, a few view units before or behind them, which the depth
// test leaves to the order of the two: it is put this much further back, past the test's contact and its own rounding.
constexpr float kCoarseBehind = 20.0f;

// s0..s6 are spilled to the scratchpad before the body.
void spillSavedRegisters(Core &core) {
  for (std::uint32_t s = 0; s != 7u; ++s) {
    core.mem_w32(kScratch + s * 4u, core.r[16u + s]);
  }
}

template <std::uint32_t Submitter> void submit(Core *core) {
  const MeshDrawCall call{
      Submitter, {core->r[4], core->r[5], core->r[6], core->r[7]}, core->r[3], core->r[31], core->r[22]};
  const psx::cpu::DepthUnit unit(core->gte(), viewUnit(Submitter), Submitter == kCoarse ? -kCoarseBehind : 0.0f);
  const psx::present::EmitMemory guest(*core);
  if (!MeshDrawers::plan(guest, call)) {
    if (SlotTables::borrowed(*core)) {
      core->r[2] = 1; // nothing drawn
      return;
    }
    psx::cpu::callOriginalToReturn(*core, Submitter, psx::cpu::ExecutionBudget::currentTurn(*core), "mesh submitter");
    return;
  }
  spillSavedRegisters(*core);
  const std::optional<MeshDrawResult> result = MeshDrawers::run(guest, call);
  if (!result) {
    lucent::error("ts2-mesh", "planned call 0x{:08X} on mesh 0x{:08X} left its native body", Submitter, call.args[0]);
    std::abort();
  }
  core->r[2] = result->v0;
  core->r[3] = result->v1;
}

// A subdivider the guest submitter calls itself (the meshes its native body does not take, issue 41), run on the
// native port so its split tests the widened columns too; it reads and leaves the caller's registers.
template <std::uint32_t Entry, void (*Subdivide)(MeshCpu &)> void subdivide(Core *core) {
  constexpr std::uint32_t kS7 = 23;
  if (core->r[kS7] != MeshCpu::s7) {
    psx::cpu::callOriginalToReturn(*core, Entry, psx::cpu::ExecutionBudget::currentTurn(*core), "mesh subdivider");
    return;
  }
  const psx::present::EmitMemory guest(*core);
  MeshCpu c(guest);
  std::uint32_t *const r = core->r;
  std::uint32_t *const temporaries[] = {&c.t0, &c.t1, &c.t2, &c.t3, &c.t4, &c.t5, &c.t6, &c.t7};
  std::uint32_t *const saved[] = {&c.s0, &c.s1, &c.s2, &c.s3, &c.s4, &c.s5, &c.s6};
  const auto exchange = [&](bool in) {
    const auto move = [in](std::uint32_t &reg, std::uint32_t &field) {
      in ? (field = reg) : (reg = field);
    };
    move(r[1], c.at);
    move(r[2], c.v0);
    move(r[3], c.v1);
    move(r[4], c.a0);
    move(r[5], c.a1);
    move(r[6], c.a2);
    move(r[7], c.a3);
    for (std::uint32_t i = 0; i != 8u; ++i) {
      move(r[8u + i], *temporaries[i]);
    }
    for (std::uint32_t i = 0; i != 7u; ++i) {
      move(r[16u + i], *saved[i]);
    }
    move(r[24], c.t8);
    move(r[25], c.t9);
    move(r[31], c.ra);
  };
  exchange(true);
  constexpr std::uint32_t kT4 = 12;
  for (unsigned i = 0; i != 4u; ++i) {
    if (const auto carried = core->vertexPlaces.carried(kT4 + i, r[kT4 + i])) {
      c.holdScreen(i, {r[kT4 + i], carried->place});
    }
  }
  Subdivide(c);
  exchange(false);
}

} // namespace

void MeshSubmitters::install(Core &core) {
  psx::cpu::installNativeOverride(core, kStaticMeshSubmitter, "static-mesh-submitter", &submit<kStaticMeshSubmitter>);
  psx::cpu::installNativeOverride(core, kRigidMeshDrawer, "rigid-mesh-drawer", &submit<kRigidMeshDrawer>);
  psx::cpu::installNativeOverride(
      core, 0x80014D3Cu, "mesh-subdivider-quad-textured", &subdivide<0x80014D3Cu, &subdivideQuadTextured>);
  psx::cpu::installNativeOverride(
      core, 0x80016690u, "mesh-subdivider-triangle-textured", &subdivide<0x80016690u, &subdivideTriangleTextured>);
  psx::cpu::installNativeOverride(
      core, 0x8001A4D4u, "mesh-subdivider-quad-plain", &subdivide<0x8001A4D4u, &subdivideQuadPlain>);
  psx::cpu::installNativeOverride(
      core, 0x8001B8ACu, "mesh-subdivider-triangle-plain", &subdivide<0x8001B8ACu, &subdivideTrianglePlain>);
}

} // namespace ts2
