#include "runtime/runtime.h"

#include "asset/raw_decompressor.h"
#include "camera/stick_camera.h"
#include "camera/visor_reflection.h"
#include "cd/file_transfer.h"
#include "core.h"
#include "crt0_boot.h"
#include "facts/guest_facts.h"
#include "frame/draw_replay.h"
#include "frame/frame_driver.h"
#include "front_end/pause_menu.h"
#include "front_end/still_picture_margins.h"
#include "front_end/viewfinder_frame.h"
#include "game.h"
#include "guest_packet_pool_windows.h"
#include "input/pad_owner.h"
#include "options/game_options.h"
#include "overlay/overlay_images.h"
#include "render/actor_incarnation.h"
#include "render/distant_detail.h"
#include "render/glow_probe.h"
#include "render/host_split.h"
#include "render/hud_sides.h"
#include "render/mesh_submitters.h"
#include "render/ordering_tables.h"
#include "render/packet_room.h"
#include "render/panorama_backdrop.h"
#include "render/slot_tables.h"
#include "render/slotless_packets.h"
#include "render/title_window.h"
#include "render/world_depth.h"
#include "render/world_visibility.h"
#include "runtime/controls.h"
#include "runtime/session.h"
#include "toystory2_menu_skin.h"
#include "widescreen/guest_widescreen.h"
#include "widescreen/resident_widescreen.h"

#include <array>
#include <cstdlib>
#include <lucent/log.h>
#include <string_view>

namespace ts2 {
namespace {

constexpr psx::game::Crt0Image kCrt0{.entry = 0x80082D60u};

// Each parity's window runs from OT bucket 4 (+0x2C4, published at gp+0x3E4) to the next buffer, spanning the
// +0x1924 packet pool.
constexpr psx::gpu::GuestPacketPoolWindows kPacketPool{
    .representation = psx::gpu::GuestPacketPoolWindows::Representation::FixedBaseStride,
    .base = facts::kGraphicsBufferA + 0x2C4u,
    .stride = facts::kPacketPoolStride,
};

constexpr psx::game::HostIdentity kHostIdentity{.userDataName = "toystory2"};

// Stock libcd from 0x80091108 to 0x80093C50. CdReadyCallback lives at 0x800A0808 and the guest's INT1
// service delivers it with libcd's data-ready code; a synchronous CdRead is polled through CdReadSync. CdGetSector
// 0x80091108 stays the guest's: the music callback 0x80082A80 looks in the sector the drive announced for the mark
// that ends the track (0081).
constexpr psx::cd::StockLibcd::Entries kLibcd{
    .read = 0x80093AF0u,
    .readSync = 0x80093BF4u,
    .command = 0x80091DE4u,
    .sync = 0x80091898u,
    .searchFile = 0x80092AE8u,
};
constexpr psx::cd::StockCommandWorkArea kLibcdWorkArea{
    .lastPositionAddress = 0x800A0820u,
    .lastModeAddress = 0x800A0824u,
};
constexpr std::uint32_t kCdReadyCallback = 0x800A0808u;

// libgpu's DMA timeout pair derives its deadline from VSync(-1). DrawSync 0x80085A54 (GPU_SYS +0x3C 0x80088238) waits
// for the queue 0x80087B10 and DMA2, and DMA2 completes at once, so the queue drains as it fills and nothing waits.
constexpr psx::hle::StockLibgpu::Entries kLibgpu{
    .drawSync = facts::kDrawSync,
    .timeoutArm = 0x80088380u,
    .timeoutCheck = 0x800883B4u,
    .timeoutDeadlineWord = 0x8009EC20u,
    .timeoutFlagWord = 0x8009EC24u,
};

// The frame driver owns the display fields, so guest VSync 0x80088628 is never entered as guest code.
constexpr std::uint32_t kVSync = 0x80088628u;
// libapi's per-channel DMA callback table, read by the IRQ3 dispatcher 0x800890C4 (lw at 0x80089154).
constexpr std::uint32_t kDmaCallbackTable = 0x8009FD60u;

} // namespace

Runtime::Runtime()
    : libgte_({.setGeomOffset = 0x80083CD4u, .setGeomScreen = 0x80083CF4u}),
      vsync_({.entry = kVSync, .queryCounter = facts::kVSyncQueryCounter}), libgpu_(kLibgpu),
      dmaCallbacks_(kDmaCallbackTable), libcd_(kLibcd, kLibcdWorkArea, kCdReadyCallback, {}),
      pad_({.slot0Buffer = PadOwner::kSlot0Buffer, .slot1Buffer = PadOwner::kSlot1Buffer}) {
}

void Runtime::startProgram(Core &core) {
  psx::game::Crt0Boot{kCrt0}.run(core);
  session(core).guestMainBoot.initialize(core);
}

void Runtime::registerOverrides(Game &game) {
  libgte_.bind(game);
  vsync_.bind(game);
  libgpu_.bind(game);
  dmaCallbacks_.bind(game);
  libcd_.bind(game);
  Session &title = session(game.core);
  title.graphicsSync.install(game.core);
  title.levelEndScreen.install(game.core);
  title.overlays.installLoadObserver(game.core);
  cd::FileTransfer::install(game.core);
  RawDecompressor::install(game.core);
  title.soundBank.install(game.core);
  audio::CharacterCalls::install(game.core);
  save::KeptPickups::install(game.core);
  title.pad.install(game.core);
  title.stickCamera.install(game.core);
  ShoulderAim::install(game.core);
  VisorReflection::install(game.core);
  pause_menu::install(game.core);
  OrderingTables::name(game.core);
  MeshSubmitters::install(game.core);
  GlowProbe::install(game.core);
  PanoramaBackdrop::install(game.core);
  ActorIncarnations::install(game.core);
  SegmentEmitters::install(game.core);
  ParticleSpawns::install(game.core);
  FrameCut::install(game.core);
  DrawReplay::install(game.core);
  ResidentWidescreenCull::install(game.core);
  WorldVisibility::install(game.core);
  game.core.mapTitleData(title_window::kBytes);
  HostSplit::install(game.core);
  SlotlessPackets::install(game.core);
  SlotTables::install(game.core);
  HudSides::install(game.core);
  PacketRoom::install(game.core);
  DistantActors::install(game.core);
  installWorldDepth(game.core);
  ViewfinderFrame::install(game.core);
  StillPictureMargins::install(game.core);
  game.cardAutosave.setHostOnly(true);
}

std::unique_ptr<psx::game::TitleSessionState> Runtime::createSession(Game &game) {
  return std::make_unique<Session>(game.core);
}

std::unique_ptr<psx::game::FrameDriver> Runtime::createFrameDriver(Game &game) {
  return ts2::createFrameDriver(game);
}

void Runtime::deliverPad(Core &core, const psx::input::PadDelivery &delivery) {
  pad_.deliver(core, delivery);
}

std::optional<psx::gpu::PacketPoolExtent> Runtime::packetPool(Core &core) const {
  return kPacketPool.extent(core);
}

bool Runtime::sealedFrameIsCut(Core &core) const {
  return session(core).frameCut.isCut();
}

psx::present::ReplayFrame *Runtime::replayFrame(Core &core) {
  auto *driver = core.game->frameDriverIf<FrameDriver>();
  return driver != nullptr ? &driver->drawReplay().frame() : nullptr;
}

psx::state::NativeStatePort *Runtime::nativeState(Core &core) const {
  return &session(core).titleState;
}

const psx::present::GuestWidescreenProjection *Runtime::guestWidescreenProjection() const {
  return &guestWidescreenPolicy();
}

std::span<const psx::game::TitleIntSetting> Runtime::titleIntSettings() const {
  static const std::array kGame = game_options::settings();
  static const std::array<psx::game::TitleIntSetting, 8> kSettings{kGame[0],
                                                                   kGame[1],
                                                                   kGame[2],
                                                                   rightStickCameraSetting(),
                                                                   noVisorReflectionSetting(),
                                                                   distantDetailSetting(),
                                                                   audio::characterCallsSetting(),
                                                                   save::keepCollectedSetting()};
  return kSettings;
}

psx::input::KeyLayout Runtime::keyLayout() const {
  return ts2::keyLayout();
}

psx::input::TouchLayout Runtime::touchLayout() const {
  return ts2::touchLayout();
}

std::span<const psx::present::OutlineFont> Runtime::outlineFonts(Core &core) const {
  return session(core).promptIcons.fonts(core);
}

const psx::present::OutlineGlyphs *Runtime::outlineGlyphs(Core &core) const {
  return &session(core).promptIcons;
}

bool Runtime::quickSaveReady(Core &core) const {
  return core.game->frameDriverAs<FrameDriver>().playersLevel(core);
}

bool Runtime::quickLoadReady(Core &core) const {
  auto &driver = core.game->frameDriverAs<FrameDriver>();
  return driver.inLevel(core) || driver.inTitleMenu();
}

psx::input::EscapeStep Runtime::escapeStep(Core &core) const {
  return core.game->frameDriverAs<FrameDriver>().escapeStep(core);
}

bool Runtime::skippable(Core &core) const {
  return session(core).memoryScreen.showing();
}

const psx::ui::MenuSkin *Runtime::menuSkin() const {
  return &toystory2_menu::skin;
}

const psx::game::HostIdentity *Runtime::hostIdentity() const {
  return &kHostIdentity;
}

} // namespace ts2
