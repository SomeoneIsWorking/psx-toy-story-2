#include "overlay/overlay_images.h"

#include "core.h"
#include "disc.h"
#include "execution/guest_execution.h"
#include "execution_exit.h"
#include "fmv/movie_player.h"
#include "front_end/card_screen.h"
#include "game.h"
#include "native_dispatch.h"
#include "runtime/session.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <lucent/log.h>
#include <optional>
#include <string_view>
#include <vector>

namespace ts2 {
namespace {

constexpr std::uint32_t kFileLoader = 0x80082508u;
constexpr std::uint32_t kSectorBytes = 2048u;

std::vector<std::uint8_t> readDiscImage(Core &core, const OverlayModule &module) {
  const std::string path{module.discPath};
  const std::optional<psx::cd::DiscFile> file = core.game->disc.findFile(path.c_str());
  if (!file || file->size != module.fileBytes) {
    lucent::error(
        "ts2-overlay", "{} lookup refused: expected {} bytes at {}", module.identityName, module.fileBytes, path);
    std::abort();
  }
  const std::uint32_t firstSector = file->lba;
  const std::uint32_t fileBytes = file->size;

  std::vector<std::uint8_t> bytes(fileBytes);
  std::array<std::uint8_t, kSectorBytes> sector{};
  for (std::uint32_t offset = 0; offset < fileBytes; offset += kSectorBytes) {
    if (!core.game->disc.readSector(firstSector + offset / kSectorBytes, sector.data())) {
      lucent::error(
          "ts2-overlay", "{} sector {} could not be read", module.identityName, firstSector + offset / kSectorBytes);
      std::abort();
    }
    const std::size_t count = std::min<std::size_t>(sector.size(), fileBytes - offset);
    std::copy_n(sector.begin(), count, bytes.begin() + offset);
  }
  return bytes;
}

// The native owners of a module that was just made resident.
void installModuleOwners(Core &core, std::string_view module) {
  // The FMV module gets a native movie player: the retail one streams CD sectors that this port serves
  // instantly, flooding the audio ring. Scoped to the module's identity, since 0x800D5D20 is shared.
  if (module == SharedSlotImage::kFmvIdentityName) {
    session(core).moviePlayer.install(core);
  }
  if (module == SharedSlotImage::kMemoryIdentityName) {
    session(core).memoryScreen.install(core);
    CardScreen::install(core);
    session(core).autosave.installOverlayHooks(core);
  }
}

void observeFileLoad(Core *core) {
  const std::uint32_t pathAddress = core->r[4];
  const std::uint32_t destination = core->r[5];
  OverlaySlot *slot = session(*core).overlays.slotAt(destination);
  if (slot == nullptr) {
    psx::cpu::callOriginalToReturn(
        *core, kFileLoader, psx::cpu::ExecutionBudget::currentTurn(*core), "Toy Story 2 file loader original");
    return;
  }

  const auto module = slot->matchLoad(*core, pathAddress, destination);
  std::vector<std::uint8_t> discBytes;
  std::string why;
  if (module) {
    discBytes = readDiscImage(*core, slot->module(*module));
    if (!slot->authenticateSource(*module, discBytes, why)) {
      lucent::error(
          "ts2-overlay", "{} disc image refused before guest transfer: {}", slot->module(*module).identityName, why);
      std::abort();
    }
  }
  psx::cpu::callOriginalToReturn(
      *core, kFileLoader, psx::cpu::ExecutionBudget::currentTurn(*core), "Toy Story 2 file loader original");
  if (!module) {
    // A non-module load (the LEVEL00 placeholder is data) must not leave old code executable.
    lucent::info("ts2-overlay",
                 "slot 0x{:08X} loaded non-module '{}'; identity retired",
                 destination,
                 guestPath(*core, pathAddress));
    slot->retire(*core);
    return;
  }
  if (!slot->publish(*core, *module, discBytes, why)) {
    lucent::error("ts2-overlay", "{} image publication refused: {}", slot->module(*module).identityName, why);
    std::abort();
  }
  installModuleOwners(*core, slot->module(*module).identityName);
  const std::optional<psx::cpu::ImageIdentity> identity = slot->activeIdentity();
  if (!identity) {
    lucent::error("ts2-overlay", "published image at 0x{:08X} has no active identity", destination);
    std::abort();
  }
  lucent::info("ts2-overlay",
               "authenticated {} image {}:{} at 0x{:08X}, {} bytes",
               slot->module(*module).identityName,
               identity->id,
               identity->generation,
               destination,
               discBytes.size());
}

} // namespace

OverlaySlot *OverlayImages::slotAt(std::uint32_t destination) {
  for (OverlaySlot *slot : {&level_, &shared_}) {
    if (slot->loadAddress() == destination) {
      return slot;
    }
  }
  return nullptr;
}

void OverlayImages::adopt(Core &core) {
  level_.adopt(core);
  const std::optional<psx::cpu::ImageIdentity> before = shared_.activeIdentity();
  shared_.adopt(core);
  const std::optional<psx::cpu::ImageIdentity> shared = shared_.activeIdentity();
  if (!shared || shared == before) {
    return; // an unchanged residency keeps its owners
  }
  if (const auto image = core.imageCatalog().describe(*shared)) {
    installModuleOwners(core, image->name);
  }
}

bool OverlayImages::levelLoaded(Core &core) const {
  if (!level_.activeIdentity()) {
    return false;
  }
  const std::optional<psx::cpu::ImageIdentity> shared = shared_.activeIdentity();
  const std::optional<psx::cpu::ImageDescription> image = shared ? core.imageCatalog().describe(*shared) : std::nullopt;
  return !image || image->name != SharedSlotImage::kMemoryIdentityName;
}

void OverlayImages::installLoadObserver(Core &core) {
  psx::cpu::installNativeOverride(core, kFileLoader, "overlay-image-loader", observeFileLoad);
}

} // namespace ts2
