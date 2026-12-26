#pragma once

#include "debug/debug_menu.h"
#include "game_runtime.h"
#include "input/recording_phase.h"
#include "stock_dma_callbacks.h"
#include "stock_libcd.h"
#include "stock_libgpu.h"
#include "stock_libgte.h"
#include "stock_pad_buffers.h"
#include "stock_vsync.h"

#include <cstdint>

namespace ts2 {

// Replays crt0 and guest main's prefix, then FrameDriver owns each field and replays the resident update's draw
// section for the in-betweens.
class Runtime final : public psx::game::GameRuntime {
public:
  Runtime();

  void startProgram(Core &core) override;
  void registerOverrides(Game &game) override;
  std::unique_ptr<psx::game::TitleSessionState> createSession(Game &game) override;
  std::unique_ptr<psx::game::FrameDriver> createFrameDriver(Game &game) override;
  void deliverPad(Core &core, const psx::input::PadDelivery &delivery) override;
  // The pad decode (0x8003AC58, PadOwner) reads the DualShock packet's sticks.
  bool analogPad() const override {
    return true;
  }
  psx::input::CameraStickAxes cameraStickAxes() const override {
    return psx::input::CameraStickAxes::Turn;
  }
  bool mouseLook() const override {
    return true;
  }
  const psx::ui::MenuSkin *menuSkin() const override;
  psx::input::KeyLayout keyLayout() const override;
  psx::input::TouchLayout touchLayout() const override;
  std::span<const psx::present::OutlineFont> outlineFonts(Core &core) const override;
  const psx::present::OutlineGlyphs *outlineGlyphs(Core &core) const override;
  std::optional<psx::gpu::PacketPoolExtent> packetPool(Core &core) const override;
  bool interpolates() const override {
    return true;
  }
  bool sealedFrameIsCut(Core &core) const override;
  psx::present::ReplayFrame *replayFrame(Core &core) override;
  psx::state::NativeStatePort *nativeState(Core &core) const override;
  const psx::present::GuestWidescreenProjection *guestWidescreenProjection() const override;
  // The title screen discards Start inside its 30-field lockout, so absolute pad frames would miss it.
  std::uint64_t inputPhase(Core &core) const override {
    return inputPhase_.of(core);
  }
  const psx::game::HostIdentity *hostIdentity() const override;
  bool autosaves() const override {
    return true;
  }
  bool quickSaves() const override {
    return true;
  }
  bool quickSaveReady(Core &core) const override;
  bool quickLoadReady(Core &core) const override;
  psx::input::EscapeStep escapeStep(Core &core) const override;
  bool skippable(Core &core) const override;
  std::span<const psx::game::TitleIntSetting> titleIntSettings() const override;
  const psx::game::TitleDebugMenu &debugMenu() const override {
    return debugMenu_;
  }

private:
  DebugMenu debugMenu_;
  psx::hle::StockLibgte libgte_;
  psx::hle::StockVSync vsync_;
  psx::hle::StockLibgpu libgpu_;
  psx::hle::StockDmaCallbacks dmaCallbacks_;
  psx::cd::GuestInterruptLibcd libcd_;
  psx::input::StockPadBuffers pad_;
  InputPhase inputPhase_;
};

} // namespace ts2
