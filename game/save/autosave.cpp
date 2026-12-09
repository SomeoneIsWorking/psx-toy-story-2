#include "save/autosave.h"

#include "core.h"
#include "enhancement_gate.h"
#include "execution/guest_execution.h"
#include "game.h"
#include "memcard.h"
#include "native_dispatch.h"
#include "resumable_guest_call.h"
#include "runtime/session.h"

#include <lucent/log.h>

#include <array>
#include <optional>
#include <string>

namespace ts2::save {
namespace {

constexpr std::uint32_t kMainLoop = 0x8007A9E8u;
constexpr std::uint32_t kSaveOffered = 0x800A141Cu; // gp+0x744: set when the level offers a save
constexpr std::uint32_t kLevelId = 0x800A16A8u;
constexpr std::uint32_t kAssetFlags = 0x800A138Cu; // gp+0x6b4
constexpr std::uint32_t kMemorySet = 0x10;
constexpr std::uint32_t kGraphicsInit = 0x80039D9Cu;
constexpr std::uint32_t kLoadAssetSet = 0x8003D88Cu;
constexpr std::uint32_t kCaptureState = 0x80078C84u; // game variables into the 0x50-byte state
constexpr std::uint32_t kCommitState = 0x80078CC4u;  // the state into the game variables
constexpr std::uint32_t kState = 0x800C1608u;
constexpr std::uint32_t kStateBytes = 0x50;
constexpr std::uint32_t kSelectionActive = 0x800A1420u; // title row 0 reads CONTINUE GAME while set

// The MEMORY overlay's card screen.
constexpr std::uint32_t kWorkAreaBase = 0x800A124Cu;
constexpr std::uint32_t kWorkArea = 0x800A1490u;
constexpr std::uint32_t kWorkAreaOffset = 0x2000;
constexpr std::uint32_t kWorkAreaWords = 0x21C9;
constexpr std::uint32_t kIconSetup = 0x800DE848u;
constexpr std::uint32_t kEntryScan = 0x800DDD14u; // (port) lists the card's files, new entries marked 'E'
constexpr std::uint32_t kWriteSave = 0x800DEAE8u;
constexpr std::uint32_t kWriteCardFile = 0x800DE678u; // (name, port, data) -> 1 when the card holds the file
constexpr std::uint32_t kSelectedEntry = 0x800E5448u;
constexpr std::uint32_t kLastOperation = 0x800E5434u;
constexpr std::uint32_t kSaved = 4;
constexpr std::uint32_t kEntryMarkers = 0x4224u; // +0x200 per entry; 'E' is a new entry
constexpr std::uint32_t kEntries = 16;
constexpr std::uint8_t kNewEntry = 'E';

// The file: a 0x200 header, then the state's word sum and the state.
constexpr std::uint32_t kChecksumOffset = 0x200;
constexpr std::uint32_t kStateOffset = 0x204;

constexpr const char *kCardName = "BASLUS-00893";

psx::config::Var<bool> cv_autosave("PSXPORT_TS2_AUTOSAVE", false, psx::config::kSaved);
const psx::config::Registration kRegistration{cv_autosave};

bool enabled() {
  return psx::config::enh(cv_autosave);
}

std::uint32_t call(Core &core, std::uint32_t address, std::uint32_t a0 = 0) {
  const std::array arguments{a0};
  return callFiniteGuestToReturn(
      core, {address, kMainLoop, arguments, std::nullopt, "autosave"}, kFiniteInitializationSliceLimit);
}

std::uint32_t wordSum(const std::uint8_t *bytes) {
  std::uint32_t sum = 0;
  for (std::uint32_t i = 0; i < kStateBytes; i += 4) {
    sum += bytes[i] | (bytes[i + 1] << 8) | (bytes[i + 2] << 16) | (static_cast<std::uint32_t>(bytes[i + 3]) << 24);
  }
  return sum;
}

// A manual save keeps its file as a copy too, so CONTINUE knows the newest of both kinds.
void writeCardFile(Core *core) {
  Core &c = *core;
  const std::uint32_t link = c.r[31];
  const std::string name = std::string(kCardName) + guestPath(c, c.r[4]);
  psx::cpu::callOriginalResumingToReturn(c, "autosave::writeCardFile original", kWriteCardFile, link);
  const bool ok = (c.r[2] & 0xFFu) != 0;
  lucent::debug("ts2-autosave", "card file {} written: {}", name, ok);
  Autosave &state = session(c).autosave;
  if (ok && enabled() && !state.writing) {
    if (c.game->cardAutosave.kept(name.c_str(), 0x2000 - 0x80, false)) {
      state.noteSaved(c);
    }
  }
  c.r[31] = link;
}

} // namespace

psx::config::Var<bool> &autosaveCvar() {
  return cv_autosave;
}

void Autosave::installOverlayHooks(Core &core) {
  psx::cpu::installNativeOverride(core, kWriteCardFile, "autosave::writeCardFile", writeCardFile);
}

bool Autosave::offer(Core &core) {
  if (!enabled()) {
    return false;
  }
  if (core.mem_r32(kSaveOffered) == 0) {
    return true;
  }
  Memcard &card = core.game->memcard;
  card.init();
  const std::uint32_t workBase = core.mem_r32(kWorkAreaBase);
  if (!card.present() || workBase == 0) {
    lucent::warn("ts2-autosave", "no memory card or card work area: the level is not saved");
    core.mem_w32(kSaveOffered, 0);
    return true;
  }
  const std::uint32_t savedLevel = core.mem_r32(kLevelId);
  // The retail prompt's preamble: the MEMORY overlay's asset set, whose icon the header is read from.
  core.mem_w32(kLevelId, kMemorySet);
  core.mem_w32(kAssetFlags, 0xF8);
  call(core, kGraphicsInit);
  call(core, kLoadAssetSet, core.mem_r32(kLevelId));
  core.mem_w32(kSaveOffered, 1);
  call(core, kCaptureState, kState);

  // The card screen's set-up, then its list of the card's files.
  const std::uint32_t area = workBase + kWorkAreaOffset;
  core.mem_w32(kWorkArea, area);
  for (std::uint32_t i = 0; i < kWorkAreaWords; ++i) {
    core.mem_w32(area + 4 * i, 0);
  }
  core.mem_w32(kLastOperation, 0);
  call(core, kIconSetup);
  call(core, kEntryScan, 0);
  std::uint32_t entry = 0;
  while (entry < kEntries && core.mem_r8(area + kEntryMarkers + 0x200 * entry) != kNewEntry) {
    ++entry;
  }
  bool kept = false;
  if (entry < kEntries) {
    core.mem_w32(kSelectedEntry, entry);
    writing = true;
    kept = core.game->cardAutosave.keptThrough([&] {
      call(core, kWriteSave);
      return core.mem_r32(kLastOperation) == kSaved;
    });
    writing = false;
  } else {
    lucent::warn("ts2-autosave", "the card lists no new entry: the level is not saved");
  }
  if (kept) {
    noteSaved(core);
  }
  call(core, kCommitState, kState);
  core.mem_w32(kSaveOffered, 0);
  core.mem_w32(kLevelId, savedLevel);
  return true;
}

void Autosave::noteSaved(Core &core) {
  seen_ = core.game->cardAutosave.newestBytes().value_or(std::vector<std::uint8_t>{});
}

bool Autosave::continueNewest(Core &core) {
  if (!enabled()) {
    return false;
  }
  const std::optional<std::vector<std::uint8_t>> newest = core.game->cardAutosave.newestBytes();
  if (!newest || newest->size() < kStateOffset + kStateBytes) {
    return false;
  }
  const std::uint8_t *file = newest->data();
  const std::uint32_t stored = file[kChecksumOffset] | (file[kChecksumOffset + 1] << 8) |
                               (file[kChecksumOffset + 2] << 16) |
                               (static_cast<std::uint32_t>(file[kChecksumOffset + 3]) << 24);
  if (stored != wordSum(file + kStateOffset)) {
    lucent::warn("ts2-autosave", "the newest copy fails the retail load's word sum: not continued");
    return false;
  }
  for (std::uint32_t i = 0; i < kStateBytes; ++i) {
    core.mem_w8(kState + i, file[kStateOffset + i]);
  }
  call(core, kCommitState, kState);
  core.mem_w32(kSelectionActive, 1);
  seen_ = *newest;
  lucent::info("ts2-autosave", "the newest copy is the game state: level cursor {}, lives {}", core.mem_r16(kState + 1), core.mem_r16(kState));
  return true;
}

void Autosave::restoredBackup(Core &core) {
  if (!enabled()) {
    return;
  }
  const std::optional<std::vector<std::uint8_t>> newest = core.game->cardAutosave.newestBytes();
  if (newest && *newest != seen_) {
    continueNewest(core);
  }
}

} // namespace ts2::save
