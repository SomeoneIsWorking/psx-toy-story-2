#pragma once

#include <cstdint>

class Core;

namespace ts2 {

// 0x800412F0: the end screen of a level whose number is a multiple of 3. It fades in, shows a blinking prompt until
// Cross, fades out and returns, one display field per host turn. Retail inlines the field barrier 0x8003FA68 here
// and spins on the deferred display, which a host turn never services, so the loop is owned natively.
class LevelEndScreen {
public:
  void install(Core &core);

  void enter(Core &core);

private:
  enum class Phase : std::uint8_t { idle, fadingIn, waiting };

  void yieldField(Core &core, Phase next);

  Phase phase_ = Phase::idle;
  std::uint32_t levelId_ = 0;
  std::int32_t fields_ = 0;
  std::uint32_t blink_ = 0;
  bool leaving_ = false;
};

} // namespace ts2
