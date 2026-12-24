#pragma once

#include <cstdint>

class Core;

namespace ts2 {

// Native owner for the pad: boot, shutdown and packet-decode boundaries that libpad would own. The decode answers
// the digital packet and the DualShock's analog one (0x8003AC58's 0x4x and 0x7x arms).
// The runtime's StockPadBuffers delivers each pad frame into the slot buffers the decoder reads.
class PadOwner {
public:
  // 0x8003EEF0 passes these buffers to PadInitDirect.
  inline static constexpr uint32_t kSlot0Buffer = 0x800CF8A0u;
  inline static constexpr uint32_t kSlot1Buffer = 0x800CF8C8u;

  void install(Core &core);

  void initialize(Core &core);
  void shutdown(Core &core);

  // What the guest's own decoder answers from the published packet: active high, nothing when released.
  uint16_t decode(Core &core);

  // The right stick's x in the published analog packet on the guest's stick scale (-0x8000..0x7F00, right
  // positive); 0 for a digital packet. Retail's stick select never names the right stick, so only the port reads it.
  static int32_t rightStickX(Core &core);

private:
  uint16_t decodeHeld(Core &core);

  uint16_t spent_ = 0; // held since the port's menu took them
};

} // namespace ts2
