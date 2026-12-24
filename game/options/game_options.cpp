#include "options/game_options.h"

#include "config.h"
#include "config_var.h"
#include "core.h"
#include "execution/guest_execution.h"
#include "game.h"

#include <lucent/log.h>

#include <cstdint>

namespace ts2::game_options {
namespace {

constexpr long kVolumeMax = 10;
constexpr long kVolumeDefault = 8; // what the main loop's entry stores
psx::config::Var<long> cvMusicVolume("PSXPORT_TS2_MUSIC_VOLUME", kVolumeDefault, psx::config::kSaved);
psx::config::Var<long> cvEffectsVolume("PSXPORT_TS2_EFFECTS_VOLUME", kVolumeDefault, psx::config::kSaved);
psx::config::Var<long> cvActiveCamera("PSXPORT_TS2_ACTIVE_CAMERA", 1, psx::config::kSaved);
const psx::config::Registration kRegistration{cvMusicVolume, cvEffectsVolume, cvActiveCamera};

constexpr std::array<const char *, 2> kCameras{"Passive", "Active"};

// In the saved game state.
constexpr std::uint32_t kFlags = 0x800C160Cu;
constexpr std::uint8_t kActiveCamera = 0x40u;
constexpr std::uint32_t kMusicVolume = 0x800C160Du;
constexpr std::uint32_t kEffectsVolume = 0x800C160Eu;
constexpr std::uint32_t kSetVolumes = 0x80073018u; // (music, effects), each 0 to 10
constexpr std::uint32_t kStateLoaded = 0x800A1420u;

long chosen(const psx::config::Var<long> &var, long most) {
  return psx::config::SteppedRange{.min = 0, .max = most, .step = 1}.clamp(var.get());
}

void takeUp(psx::config::Var<long> &var, long most, long held) {
  if (var.layer() == psx::config::Layer::Default && held <= most && held != var.get()) {
    var.set(held, psx::config::Layer::Value);
    psx::config::save_settings();
    lucent::info("ts2-options", "{} {} taken from the save", var.name(), held);
  }
}

} // namespace

std::array<psx::game::TitleIntSetting, 3> settings() {
  constexpr psx::config::SteppedRange kVolumes{.min = 0, .max = kVolumeMax, .step = 1};
  return {{{.id = "music_volume", .label = "Music", .unit = "", .var = &cvMusicVolume, .range = kVolumes},
           {.id = "effects_volume", .label = "Sound effects", .unit = "", .var = &cvEffectsVolume, .range = kVolumes},
           {.id = "camera_mode",
            .label = "Follow camera",
            .unit = "",
            .var = &cvActiveCamera,
            .range = {.min = 0, .max = 1, .step = 1},
            .labels = kCameras}}};
}

void follow(Core &core) {
  const std::uint8_t flags = core.mem_r8(kFlags);
  if (core.mem_r32(kStateLoaded) != 0) {
    takeUp(cvMusicVolume, kVolumeMax, core.mem_r8(kMusicVolume));
    takeUp(cvEffectsVolume, kVolumeMax, core.mem_r8(kEffectsVolume));
    takeUp(cvActiveCamera, 1, (flags & kActiveCamera) != 0 ? 1 : 0);
  }
  const auto camera =
      static_cast<std::uint8_t>((flags & ~kActiveCamera) | (chosen(cvActiveCamera, 1) != 0 ? kActiveCamera : 0));
  if (camera != flags) {
    core.mem_w8(kFlags, camera);
    lucent::info("ts2-options", "follow camera: {}", kCameras.at((camera & kActiveCamera) != 0 ? 1 : 0));
  }
  const auto music = static_cast<std::uint8_t>(chosen(cvMusicVolume, kVolumeMax));
  const auto effects = static_cast<std::uint8_t>(chosen(cvEffectsVolume, kVolumeMax));
  if (core.mem_r8(kMusicVolume) == music && core.mem_r8(kEffectsVolume) == effects) {
    return;
  }
  core.mem_w8(kMusicVolume, music);
  core.mem_w8(kEffectsVolume, effects);
  // A screen's loop may be suspended between two fields.
  const GuestRegisters registers(core);
  const std::array<std::uint32_t, 2> volumes{music, effects};
  callGuestToReturn(core, {kSetVolumes, 0x8007A9E8u, volumes, std::nullopt, "game options"});
  lucent::info("ts2-options", "volumes: music {}, effects {}", music, effects);
}

void open(Core &core) {
  core.game->rml_overlay.setVisible(true);
  lucent::info("ts2-options", "OPTIONS opens the port's menu");
}

} // namespace ts2::game_options
