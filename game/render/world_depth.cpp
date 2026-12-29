#include "render/world_depth.h"

#include "config_var.h"
#include "core.h"
#include "depth_test.h"
#include "render/mesh_submitters.h"

#include <array>
#include <cstdint>
#include <lucent/log.h>

namespace ts2 {
namespace {

// Surfaces nearer each other than this keep the table's order: a mat on the floor, a face on a head.
constexpr float kContact = 8.0f;

// Who places a scenery polygon's vertices: the submitter, and its subdividers for the pieces of a near one in the
// meshes the guest's own body draws.
constexpr std::array kScenery{
    MeshSubmitters::kStaticMeshSubmitter,
    0x80014D3Cu,
    0x80016690u,
    0x8001A4D4u,
    0x8001B8ACu,
};

// Who projects a character part's vertices: the parts' own drawers, and RotTransPers, which only the drawers of jointed
// parts call (0x80031C3C, 0x80033C58, 0x800362C0).
constexpr std::array kPartDrawers{
    0x8001C920u,
    0x8001CD34u,
    0x8001D240u,
    0x8001DFE4u,
    0x80083F14u,
};

// RotAverage4: places the corners of the pickups' sprites.
constexpr std::uint32_t kSpriteProjection = 0x80084024u;

} // namespace

void installWorldDepth(Core &core) {
  const auto mark = [&core](const auto &functions) {
    for (const std::uint32_t function : functions) {
      core.depthTest.mark(function, psx::present::DepthOrder::Polygon, kContact);
    }
  };
  mark(kScenery);
  for (const std::uint32_t function : kScenery) {
    core.depthTest.testsGlass(function);
  }
  mark(kPartDrawers);
  core.depthTest.fades(kSpriteProjection);
  // The second list's coarse copies stick out past the lit surfaces before them, so they give way to what lies nearer
  // and hide nothing drawn after them.
  core.depthTest.mark(MeshSubmitters::kRigidMeshDrawer, psx::present::DepthOrder::Tested);
}

void applyStraightTexturesDefault() {
  lucent::cvar::VarBase *const perspective = lucent::cvar::find("perspective");
  if (perspective == nullptr || !perspective->apply("true", psx::config::Layer::Default)) {
    lucent::error("ts2", "the straight textures setting did not take its default");
  }
}

} // namespace ts2
