// particle_spawns.h — the particle pool 0x800CE1B8 (64 records of 0x3C; dust, sparks, smoke, pickups):
// 0x8006D69C fills the next free record or, when none is free, the one nearest its end, so a record's lives are
// told apart by how many times the spawner filled it.
#pragma once

#include <array>
#include <cstdint>

class Core;

namespace ts2 {

class ParticleSpawns {
public:
  inline static constexpr std::uint32_t kPool = 0x800CE1B8u;
  inline static constexpr std::uint32_t kRecordBytes = 0x3Cu;
  inline static constexpr std::uint32_t kRecords = 64u;

  // The guest body runs unchanged; only the record it returns is noted.
  static void install(Core &core);

  void spawned(std::uint32_t record);
  [[nodiscard]] std::uint32_t generation(std::uint32_t record) const;

private:
  std::array<std::uint32_t, kRecords> generations_{};
};

} // namespace ts2
