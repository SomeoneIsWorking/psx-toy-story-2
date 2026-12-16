#include "frame/particle_spawns.h"

#include "core.h"
#include "execution_exit.h"
#include "frame/draw_replay.h"
#include "native_dispatch.h"
#include "runtime/session.h"

namespace ts2 {
namespace {

constexpr std::uint32_t kSpawnParticle = 0x8006D69Cu;
constexpr unsigned kV0 = 2;

// Out of range (a far spawn returns the dummy 0x800BA080) names no record.
std::uint32_t indexOf(std::uint32_t record) {
  return (record - ParticleSpawns::kPool) / ParticleSpawns::kRecordBytes;
}

void spawnParticle(Core *core) {
  psx::cpu::callOriginalToReturn(
      *core, kSpawnParticle, psx::cpu::ExecutionBudget::currentTurn(*core), "spawn particle");
  if (!replaying(*core)) {
    session(*core).particleSpawns.spawned(core->r[kV0]);
  }
}

} // namespace

void ParticleSpawns::install(Core &core) {
  psx::cpu::installNativeOverride(core, kSpawnParticle, "spawn-particle", &spawnParticle);
}

void ParticleSpawns::spawned(std::uint32_t record) {
  const std::uint32_t index = indexOf(record);
  if (index < kRecords && (record - kPool) % kRecordBytes == 0u) {
    ++generations_[index];
  }
}

std::uint32_t ParticleSpawns::generation(std::uint32_t record) const {
  const std::uint32_t index = indexOf(record);
  return index < kRecords ? generations_[index] : 0u;
}

} // namespace ts2
