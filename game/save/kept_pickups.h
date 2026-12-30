// kept_pickups.h — PSXPORT_TS2_KEEP_COLLECTED: a level's coins and its five lost things stay collected on the next
// visit, with their counts (plan 0111). RE: external/toystory2-decomp docs/notes/pickups.md.
#pragma once

#include "blob_codec.h"
#include "title_settings.h"

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

class Core;

namespace ts2::save {

const psx::game::TitleIntSetting &keepCollectedSetting();

class KeptPickups {
public:
  static constexpr std::size_t kLevels = 16;

  static void install(Core &core);

  // The level start 0x8007BEC4 has run for a player's visit: what earlier visits took is taken.
  void levelStarted(Core &core);

  // Every save has what was kept beside it in a file of the port, found by the save's own 0x50-byte state: it has no
  // room for more there. `state` was saved, or is the game now.
  void saved(Core &core, std::span<const std::uint8_t> state);
  void loaded(Core &core, std::span<const std::uint8_t> state);
  // A new game.
  void begin();

  void save(psx::platform::BlobWriter &out) const;
  void load(psx::platform::BlobReader &in);

private:
  struct Level {
    std::vector<std::uint16_t> coins;  // entries of the level's pickup table
    std::uint16_t coinCount = 0;       // with the coins enemies dropped
    std::vector<std::uint16_t> things; // actors: the low byte the actor's place in the pool, the high its type
  };
  using Levels = std::array<Level, kLevels>;

  static void testPickupsOverride(Core *core);
  static void removeActorOverride(Core *core);
  static void writeLevels(psx::platform::BlobWriter &out, const Levels &levels);
  static Levels readLevels(psx::platform::BlobReader &in);
  static void writeLevel(psx::platform::BlobWriter &out, const Level &level);
  static Level readLevel(psx::platform::BlobReader &in);
  // Whether a level runs and the player plays it.
  [[nodiscard]] bool playing(Core &core) const;
  // `visit_` has more than before.
  void taken(Core &core);
  void store(Core &core);

  Levels levels_{};
  Level visit_;           // what is gone from the level now; the option can be turned on at any time
  std::uint64_t key_ = 0; // of the save this game goes on from; 0 before the first
};

} // namespace ts2::save
