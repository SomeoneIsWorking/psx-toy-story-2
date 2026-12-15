#include "asset/raw_decompressor.h"

#include "core.h"
#include "guest_memory_map.h"
#include "invalidation.h"
#include "native_dispatch.h"

#include <cstdint>
#include <cstdlib>
#include <lucent/log.h>
#include <optional>

namespace ts2 {
namespace {

constexpr std::uint32_t kDecompressRaw = 0x80021190u;
// The two big-endian lengths, then the stream.
constexpr std::uint32_t kStreamOffset = 14u;

constexpr std::uint32_t kV0 = 2u;
constexpr std::uint32_t kA0 = 4u;
constexpr std::uint32_t kA1 = 5u;

// Byte access to guest RAM by guest address, as the guest's lbu/sb reach it.
class GuestBytes {
public:
  explicit GuestBytes(Core &core) : core_(core) {}

  std::uint8_t &at(std::uint32_t address) {
    const std::optional<std::uint32_t> offset = psx::mainRamOffset(address);
    if (!offset) {
      lucent::error("ts2-raw", "DecompressRAW reached 0x{:08X}, outside main RAM", address);
      std::abort();
    }
    return core_.ram[*offset];
  }

  std::uint32_t bigEndian(std::uint32_t address) {
    return static_cast<std::uint32_t>(at(address)) << 24 | static_cast<std::uint32_t>(at(address + 1u)) << 16 |
           static_cast<std::uint32_t>(at(address + 2u)) << 8 | at(address + 3u);
  }

private:
  Core &core_;
};

void decompressOverride(Core *core) {
  RawDecompressor::run(*core);
}

} // namespace

void RawDecompressor::install(Core &core) {
  psx::cpu::installNativeOverride(core, kDecompressRaw, "decompress-raw", decompressOverride);
}

// The guest's register names; the labels are the guest's branch targets, as the stream's state is its PC.
void RawDecompressor::run(Core &core) {
  GuestBytes ram(core);
  const std::uint32_t source = core.r[kA0];
  const std::uint32_t destination = core.r[kA1];
  const std::uint32_t unpacked = ram.bigEndian(source);

  std::uint32_t v1 = source + kStreamOffset;
  std::uint32_t a1 = destination;
  std::uint32_t t0 = 0;
  std::uint32_t t1 = 0;
  std::uint32_t t2 = 0;
  std::uint32_t t6 = 0;
  std::uint32_t t7 = 0;

  // The bit buffer: a sentinel bit behind the byte's eight, so an empty low byte means a refill.
  const auto shift = [&] {
    t2 += t2;
    t7 = (t2 >> 8) & 1u;
  };
  const auto shiftMasked = [&] {
    shift();
    t2 &= 0xFFu;
    return t2 == 0u;
  };
  const auto refill = [&] {
    t2 = ram.at(v1++);
    t2 = t2 + t2 + t7;
    t7 = (t2 >> 8) & 1u;
  };
  const auto out = [&](std::uint8_t value) {
    ram.at(a1++) = value;
  };

  t7 = 1u;
  t2 = ram.at(v1++);
  t2 = (t2 + t2 + t7) * 2u;
  t7 = (t2 >> 8) & 1u;

literal:
  shift();
  if (t7 == 0u) {
    out(ram.at(v1++));
    shift();
    if (t7 == 0u) {
      goto literalAgain;
    }
  }
  t2 &= 0xFFu;
  if (t2 == 0u) {
    refill();
    if (t7 == 0u) {
      goto literalAgain;
    }
  }
  goto match;
literalAgain:
  out(ram.at(v1++));
  goto literal;

match:
  t0 = 2u;
  t1 = 0u;
  if (shiftMasked()) {
    refill();
  }
  if (t7 == 0u) {
    goto lengthTwoBits;
  }
  if (shiftMasked()) {
    refill();
  }
  if (t7 == 0u) {
    goto copy;
  }
  t0 += 1u;
  if (shiftMasked()) {
    refill();
  }
  if (t7 == 0u) {
    goto offset;
  }
  t0 = ram.at(v1++);
  if (t0 == 0u) {
    goto endOfChunk;
  }
  t0 += 8u;
  goto offset;

lengthTwoBits:
  if (shiftMasked()) {
    refill();
  }
  t0 = t0 + t0 + t7;
  if (shiftMasked()) {
    refill();
  }
  if (t7 == 0u) {
    goto offset;
  }
  t0 -= 1u;
  if (shiftMasked()) {
    refill();
  }
  t0 = t0 + t0 + t7;
  t7 = (t0 >> 16) & 1u;
  if (t0 == 9u) {
    t0 = 3u;
    do {
      if (shiftMasked()) {
        refill();
      }
      t1 = t1 + t1 + t7;
      t7 = (t1 >> 16) & 1u;
      t0 -= 1u;
    } while (static_cast<std::int32_t>(t0) >= 0);
    t1 += 2u;
    do {
      const std::uint8_t b0 = ram.at(v1);
      const std::uint8_t b1 = ram.at(v1 + 1u);
      ram.at(a1) = b0;
      ram.at(a1 + 1u) = b1;
      const std::uint8_t b2 = ram.at(v1 + 2u);
      const std::uint8_t b3 = ram.at(v1 + 3u);
      ram.at(a1 + 2u) = b2;
      ram.at(a1 + 3u) = b3;
      v1 += 4u;
      t1 -= 1u;
      a1 += 4u;
    } while (static_cast<std::int32_t>(t1) >= 0);
    goto literal;
  }

offset:
  if (shiftMasked()) {
    refill();
  }
  if (t7 == 0u) {
    goto copy;
  }
  if (shiftMasked()) {
    refill();
  }
  t1 = t1 + t1 + t7;
  if (shiftMasked()) {
    refill();
  }
  if (t7 != 0u) {
    if (shiftMasked()) {
      refill();
    }
    t1 = t1 + t1 + t7;
    t7 = (t1 >> 16) & 1u;
    t1 |= 4u;
    if (shiftMasked()) {
      refill();
    }
    if (t7 != 0u) {
      goto highByte;
    }
  } else {
    if (t1 != 0u) {
      goto highByte;
    }
    t1 += 1u;
  }
  if (shiftMasked()) {
    refill();
  }
  t1 = t1 + t1 + t7;
  t7 = (t1 >> 16) & 1u;
highByte:
  t1 = (t1 >> 8) | ((t1 << 8) & 0xFF00u);

copy:
  t1 = ram.at(v1++) | (t1 & 0xFF00u);
  t6 = a1 - t1 - 1u;
  t7 = t0 & 1u;
  t0 >>= 1;
  if (t7 != 0u) {
    out(ram.at(t6++));
  }
  t0 -= 1u;
  if (t1 == 0u) {
    const std::uint8_t repeated = ram.at(t6);
    do {
      ram.at(a1) = repeated;
      t0 -= 1u;
      ram.at(a1 + 1u) = repeated;
      a1 += 2u;
    } while (static_cast<std::int32_t>(t0) >= 0);
  } else {
    do {
      const std::uint8_t second = ram.at(t6 + 1u);
      const std::uint8_t first = ram.at(t6);
      ram.at(a1 + 1u) = second;
      ram.at(a1) = first;
      t6 += 2u;
      t0 -= 1u;
      a1 += 2u;
    } while (static_cast<std::int32_t>(t0) >= 0);
  }
  goto literal;

endOfChunk:
  if (shiftMasked()) {
    refill();
  }
  if (t7 != 0u) {
    goto literal;
  }

  if (a1 != destination) {
    psx::cpu::notifyExecutableWrite(core,
                                    {psx::physical(destination), psx::physical(destination) + (a1 - destination)},
                                    psx::cpu::ExecutableWriteSource::Native);
  }
  core.r[kV0] = unpacked;
}

} // namespace ts2
