#pragma once

class Core;

namespace ts2 {

// DecompressRAW 0x80021190 (src, dst): one Traveller's Tales `.RAW` chunk, a big-endian unpacked and packed length
// and the flag-bit LZ stream from src + 14, decoded into dst. It keeps every register but v0, the unpacked length.
// The native body walks guest RAM in the guest's byte order, so in-place and overlapping chunks decode alike.
class RawDecompressor {
public:
  static void install(Core &core);
  static void run(Core &core);
};

} // namespace ts2
