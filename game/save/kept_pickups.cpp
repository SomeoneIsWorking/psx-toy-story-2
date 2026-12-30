#include "save/kept_pickups.h"

#include "core.h"
#include "enhancement_gate.h"
#include "execution/guest_execution.h"
#include "fs_util.h"
#include "game.h"
#include "memcard.h"
#include "native_dispatch.h"
#include "resumable_guest_call.h"
#include "runtime/session.h"

#include <lucent/log.h>

#include <algorithm>
#include <optional>
#include <utility>

namespace ts2::save {
namespace {

constexpr const char *kChannel = "ts2-kept";

psx::config::Var<long> cvKeepCollected("PSXPORT_TS2_KEEP_COLLECTED", 0, psx::config::kSaved);
const psx::config::Registration kRegistration{cvKeepCollected};
const std::array<const char *, 2> kChoices{"Off", "On"};
const psx::game::TitleIntSetting kSetting{.id = "keep_collected",
                                          .label = "Keep collected items",
                                          .unit = "",
                                          .var = &cvKeepCollected,
                                          .range = {.min = 0, .max = 1, .step = 1},
                                          .labels = kChoices};

constexpr std::uint32_t kMainLoop = 0x8007A9E8u;
constexpr std::uint32_t kLevelId = 0x800A16A8u;
constexpr std::uint32_t kPlaybackMode = 0x800A120Cu;

// The pickup table: a u16 count, then entries from +4: x, y, z, the object's id and its reach.
constexpr std::uint32_t kPickupTable = 0x800BB3CCu;
constexpr std::uint32_t kPickupBytes = 16;
constexpr std::uint32_t kPickupY = 4;
constexpr std::uint32_t kPickupObject = 12;
constexpr std::uint32_t kTakenY = 0x80000000u;
constexpr std::uint32_t kCoinObjects = 0x30; // ids below it are coins
constexpr std::uint32_t kTestPickups = 0x8007678Cu;
constexpr std::uint32_t kScaleObject = 0x8002DFFCu; // (id, x, y, z)
constexpr std::uint32_t kCoinCount = 0x800B2226u;   // s16
constexpr std::uint32_t kMostCoins = 99;

// The lost things are actors. The level's code for one that Buzz reaches counts it and removes it.
constexpr std::uint32_t kThingCount = 0x800A11F8u; // -1 once its character has had all five
constexpr std::uint32_t kThings = 5;
constexpr std::uint32_t kRemoveActor = 0x80069488u; // (actor, how); how 2 is without an effect
constexpr std::uint32_t kGone = 2;
constexpr std::uint32_t kActorPool = 0x800C2EA0u;
constexpr std::uint32_t kActorBytes = 0x98;
constexpr std::uint32_t kActors = 64;
constexpr std::uint32_t kActorType = 0x14;
constexpr std::uint32_t kActorAnimation = 0x32;
constexpr std::uint32_t kActorFlags = 0x40;
constexpr std::uint32_t kActorState = 0x7A;

// The file beside the memory card: a word, a count, then for each save its key and its levels, the newest last.
constexpr std::uint32_t kFileMark = 0x3150324Bu; // "K2P1"
constexpr std::size_t kMostSaves = 64;
constexpr std::uint32_t kMostEntries = 0x1000;

bool enabled() {
  return psx::config::enh_int(cvKeepCollected) != 0;
}

std::uint64_t keyOf(std::span<const std::uint8_t> state) {
  std::uint64_t hash = 0xCBF29CE484222325u;
  for (const std::uint8_t byte : state) {
    hash = (hash ^ byte) * 0x100000001B3u;
  }
  return hash == 0 ? 1 : hash;
}

std::string filePath(Core &core) {
  return std::string(core.game->memcard.path()) + ".kept";
}

void call(Core &core, std::uint32_t address, const std::array<std::uint32_t, 4> &arguments) {
  callFiniteGuestToReturn(
      core, {address, kMainLoop, arguments, std::nullopt, "kept pickups"}, kFiniteInitializationSliceLimit);
}

std::uint32_t entryAt(std::uint32_t table, std::uint32_t index) {
  return table + 4u + index * kPickupBytes;
}

void note(std::vector<std::uint16_t> &list, std::uint16_t value) {
  if (std::ranges::find(list, value) == list.end()) {
    list.push_back(value);
  }
}

} // namespace

const psx::game::TitleIntSetting &keepCollectedSetting() {
  return kSetting;
}

void KeptPickups::install(Core &core) {
  psx::cpu::installNativeOverride(core, kTestPickups, "kept-pickups", testPickupsOverride);
  psx::cpu::installNativeOverride(core, kRemoveActor, "kept-lost-things", removeActorOverride);
}

bool KeptPickups::playing(Core &core) const {
  return core.mem_r32(kLevelId) < levels_.size() && core.mem_r32(kPlaybackMode) == 0u;
}

void KeptPickups::taken(Core &core) {
  if (!enabled()) {
    return;
  }
  // A visit begun with the option off never replaces more than it has.
  Level &level = levels_[core.mem_r32(kLevelId)];
  if (visit_.coinCount >= level.coinCount) {
    level.coins = visit_.coins;
    level.coinCount = visit_.coinCount;
  }
  if (visit_.things.size() >= level.things.size()) {
    level.things = visit_.things;
  }
  store(core);
}

void KeptPickups::levelStarted(Core &core) {
  visit_ = playing(core) && enabled() ? levels_[core.mem_r32(kLevelId)] : Level{};
  if (visit_.coins.empty() && visit_.things.empty() && visit_.coinCount == 0u) {
    return;
  }
  const std::uint32_t table = core.mem_r32(kPickupTable);
  const std::uint32_t entries = core.mem_r16(table);
  for (const std::uint16_t index : visit_.coins) {
    const std::uint32_t entry = entryAt(table, index);
    if (index >= entries || core.mem_r8(entry + kPickupObject) >= kCoinObjects) {
      continue;
    }
    call(core, kScaleObject, {core.mem_r8(entry + kPickupObject), 0u, 0u, 0u});
    core.mem_w32(entry + kPickupY, kTakenY);
  }
  core.mem_w16(kCoinCount, visit_.coinCount);

  std::uint32_t things = 0;
  for (const std::uint16_t thing : visit_.things) {
    const std::uint32_t actor = kActorPool + (thing & 0xFFu) * kActorBytes;
    if (core.mem_r16(actor + kActorType) != thing >> 8) {
      lucent::warn(kChannel, "actor {} is not the lost thing kept: type {}", thing & 0xFFu, thing >> 8);
      continue;
    }
    ++things;
    // As the removal without an effect leaves it. The list of the actors near Buzz is made again each frame.
    core.mem_w16(actor + kActorType, 0);
    core.mem_w16(actor + kActorState, 0);
    core.mem_w16(actor + kActorAnimation, 0);
    core.mem_w16(actor + kActorFlags, core.mem_r16(actor + kActorFlags) & ~3u);
  }
  core.mem_w32(kThingCount, things);
  lucent::info(kChannel,
               "level {}: {} coins taken before, {} counted, {} lost things",
               core.mem_r32(kLevelId),
               visit_.coins.size(),
               visit_.coinCount,
               things);
}

void KeptPickups::testPickupsOverride(Core *pointer) {
  Core &core = *pointer;
  KeptPickups &kept = session(core).keptPickups;
  std::vector<std::uint16_t> there;
  const std::uint32_t table = core.mem_r32(kPickupTable);
  const bool playing = kept.playing(core);
  if (playing) {
    const std::uint32_t entries = core.mem_r16(table);
    for (std::uint32_t i = 0; i < entries; ++i) {
      const std::uint32_t entry = entryAt(table, i);
      if (core.mem_r8(entry + kPickupObject) < kCoinObjects && core.mem_r32(entry + kPickupY) != kTakenY) {
        there.push_back(static_cast<std::uint16_t>(i));
      }
    }
  }
  psx::cpu::callOriginalToReturn(core, kTestPickups, psx::cpu::ExecutionBudget::currentTurn(core), "pickup test");
  if (!playing) {
    return;
  }
  for (const std::uint16_t index : there) {
    if (core.mem_r32(entryAt(table, index) + kPickupY) == kTakenY) {
      note(kept.visit_.coins, index);
    }
  }
  const auto coins = static_cast<std::uint16_t>(std::min<std::uint32_t>(core.mem_r16(kCoinCount), kMostCoins));
  if (coins != kept.visit_.coinCount) {
    kept.visit_.coinCount = coins;
    kept.taken(core);
  }
}

void KeptPickups::removeActorOverride(Core *pointer) {
  Core &core = *pointer;
  KeptPickups &kept = session(core).keptPickups;
  const std::uint32_t index = (core.r[4] - kActorPool) / kActorBytes;
  // The level counts a lost thing just before it removes its actor.
  std::vector<std::uint16_t> &things = kept.visit_.things;
  if (kept.playing(core) && core.r[5] == kGone && index < kActors && core.mem_r32(kThingCount) == things.size() + 1u &&
      things.size() < kThings) {
    note(things, static_cast<std::uint16_t>(index | (core.mem_r16(core.r[4] + kActorType) << 8)));
    lucent::debug(kChannel, "lost thing {} of the level: actor {}", things.size(), index);
    kept.taken(core);
  }
  psx::cpu::callOriginalToReturn(core, kRemoveActor, psx::cpu::ExecutionBudget::currentTurn(core), "actor removal");
}

void KeptPickups::writeLevel(psx::platform::BlobWriter &out, const Level &level) {
  const auto list = [&](const std::vector<std::uint16_t> &values) {
    out.u16(static_cast<std::uint16_t>(values.size()));
    for (const std::uint16_t value : values) {
      out.u16(value);
    }
  };
  list(level.coins);
  out.u16(level.coinCount);
  list(level.things);
}

KeptPickups::Level KeptPickups::readLevel(psx::platform::BlobReader &in) {
  const auto list = [&] {
    std::vector<std::uint16_t> values;
    const std::uint32_t count = in.u16();
    for (std::uint32_t i = 0; i < count && in.ok() && count <= kMostEntries; ++i) {
      values.push_back(in.u16());
    }
    return values;
  };
  Level level;
  level.coins = list();
  level.coinCount = in.u16();
  level.things = list();
  return level;
}

void KeptPickups::writeLevels(psx::platform::BlobWriter &out, const Levels &levels) {
  for (const Level &level : levels) {
    writeLevel(out, level);
  }
}

KeptPickups::Levels KeptPickups::readLevels(psx::platform::BlobReader &in) {
  Levels levels{};
  for (Level &level : levels) {
    level = readLevel(in);
  }
  return levels;
}

void KeptPickups::store(Core &core) {
  if (key_ == 0) {
    return; // no save to go on from yet
  }
  struct Entry {
    std::uint64_t key = 0;
    Levels levels;
  };
  std::vector<Entry> saves;
  std::string error;
  const std::string path = filePath(core);
  if (Fs::exists(path)) {
    if (const auto bytes = Fs::readFile(path, error)) {
      psx::platform::BlobReader in(*bytes);
      const bool ours = in.u32() == kFileMark;
      const std::uint32_t count = ours ? in.u32() : 0u;
      for (std::uint32_t i = 0; i < count && in.ok(); ++i) {
        Entry entry{.key = in.u64()};
        entry.levels = readLevels(in);
        if (in.ok() && entry.key != key_) {
          saves.push_back(std::move(entry));
        }
      }
    }
  }
  saves.push_back({.key = key_, .levels = levels_});
  if (saves.size() > kMostSaves) {
    saves.erase(saves.begin(), saves.end() - kMostSaves);
  }
  psx::platform::BlobWriter out;
  out.u32(kFileMark);
  out.u32(static_cast<std::uint32_t>(saves.size()));
  for (const Entry &entry : saves) {
    out.u64(entry.key);
    writeLevels(out, entry.levels);
  }
  if (!Fs::writeFile(path, out.bytesOut().data(), out.bytesOut().size(), error)) {
    lucent::warn(kChannel, "what the levels keep was not written: {}", error);
  }
}

void KeptPickups::saved(Core &core, std::span<const std::uint8_t> state) {
  key_ = keyOf(state);
  if (enabled()) {
    store(core);
  }
}

void KeptPickups::loaded(Core &core, std::span<const std::uint8_t> state) {
  key_ = keyOf(state);
  levels_ = {};
  std::string error;
  const std::string path = filePath(core);
  if (!Fs::exists(path)) {
    return;
  }
  const auto bytes = Fs::readFile(path, error);
  if (!bytes) {
    lucent::warn(kChannel, "what the levels keep was not read: {}", error);
    return;
  }
  psx::platform::BlobReader in(*bytes);
  if (in.u32() != kFileMark) {
    return;
  }
  const std::uint32_t count = in.u32();
  for (std::uint32_t i = 0; i < count && in.ok(); ++i) {
    const std::uint64_t key = in.u64();
    Levels levels = readLevels(in);
    if (in.ok() && key == key_) {
      levels_ = std::move(levels);
      return;
    }
  }
}

void KeptPickups::begin() {
  key_ = 0;
  levels_ = {};
}

void KeptPickups::save(psx::platform::BlobWriter &out) const {
  out.u64(key_);
  writeLevels(out, levels_);
  writeLevel(out, visit_);
}

void KeptPickups::load(psx::platform::BlobReader &in) {
  key_ = in.u64();
  levels_ = readLevels(in);
  visit_ = readLevel(in);
}

} // namespace ts2::save
