#include "render/slot_packets.h"

#include "facts/guest_facts.h"
#include "render/mesh_culling.h"
#include "render/mesh_scratch.h"

namespace ts2 {

using psx::present::EmitMemory;

namespace {

using namespace mesh_scratch;

constexpr std::uint32_t kQuadLength = 0x0C000000u;
constexpr std::uint32_t kPlainQuadLength = 0x08000000u;
constexpr std::uint32_t kTriangleLength = 0x09000000u;
constexpr std::uint32_t kPlainTriangleLength = 0x06000000u;
constexpr std::uint32_t kPlainBias = 0x04000000u; // GT4 -> G4 and GT3 -> G3 command bytes

} // namespace

std::uint32_t setTexturePage(const EmitMemory &memory, std::int32_t word) {
  const auto bits = static_cast<std::uint32_t>(word);
  const std::uint32_t mode = bits & 0x60u;
  const std::uint32_t select = (bits >> 4) & 0x1F0u;
  const std::uint32_t entry = facts::kTexturePages + select;
  const std::uint32_t clutWord = memory.mem_r32(entry);
  const std::uint32_t pageLow = clutWord & 0xFFFFu;
  memory.mem_w32(kClutHigh, clutWord ^ pageLow);
  memory.mem_w16(kClutMode, memory.mem_r16(entry + 8u));
  memory.mem_w16(kPageLow, static_cast<std::uint16_t>(pageLow + mode));
  const std::uint32_t semi = (mode + 0x20u) & 0x60u;
  memory.mem_w32(kSemiMode, semi);
  memory.mem_w32(kQuadCommand, semi == 0u ? 0x3C000000u : 0x3E000000u);
  memory.mem_w32(kTriangleCommand, semi == 0u ? 0x34000000u : 0x36000000u);
  return select;
}

PacketWords packetWords(const EmitMemory &m,
                        PacketShape shape,
                        std::uint32_t descriptor,
                        const std::array<std::uint32_t, 4> &corners,
                        std::uint32_t level) {
  PacketWords words;
  const std::uint32_t count = shape.quad ? 4u : 3u;
  // The packet's third and fourth corners are the descriptor's fourth and third.
  const std::array<std::uint32_t, 4> order{0u, 1u, shape.quad ? 3u : 2u, 2u};
  for (std::uint32_t i = 0; i != count; ++i) {
    words.colour[i] = packColour(m.mem_r16s(corners[order[i]] + 6u), order[i] == 0);
  }
  const std::uint32_t command = m.mem_r32(shape.quad ? kQuadCommand : kTriangleCommand);
  words.colour[0] += shape.textured ? command : command - kPlainBias;
  if (!shape.textured) {
    return words;
  }
  std::uint32_t clut = m.mem_r32(kClutHigh);
  const std::uint32_t uv = shape.quad ? m.mem_r32(descriptor + 4u) : m.mem_r16(descriptor + 6u);
  const std::uint32_t rest = m.mem_r32(descriptor + 8u);
  if (m.mem_r16(kClutMode) == 0u) {
    clut += (((uv >> 12) & 0xCu) + ((uv >> 6) & 3u)) << 16;
  }
  const auto scaled = [level](std::uint32_t texel) {
    return scaledTexel(texel & 0xFFFFu, level);
  };
  words.texel[0] = scaled(uv) + clut;
  words.texel[1] = scaled(shape.quad ? uv >> 16 : rest) + m.mem_r32(kPageWord);
  words.texel[2] = scaled(rest >> 16);
  words.texel[3] = scaled(rest);
  return words;
}

SlotPair fillNewSlot(const EmitMemory &m,
                     PacketShape shape,
                     std::uint32_t descriptor,
                     const std::array<std::uint32_t, 4> &corners,
                     PacketSlot slot) {
  const std::uint32_t offset = slot.index << 2;
  const SlotPair pair{m.mem_r32(kAltPackets) + offset, slot.packets + offset};
  const auto both32 = [&](std::uint32_t at, std::uint32_t value) {
    m.mem_w32(pair.alt + at, value);
    m.mem_w32(pair.own + at, value);
  };
  const auto both16 = [&](std::uint32_t at, std::uint32_t value) {
    m.mem_w16(pair.alt + at, static_cast<std::uint16_t>(value));
    m.mem_w16(pair.own + at, static_cast<std::uint16_t>(value));
  };
  const PacketWords words = packetWords(m, shape, descriptor, corners, 0);
  const std::uint32_t step = shape.textured ? 12u : 8u;
  for (std::uint32_t i = 0; i != (shape.quad ? 4u : 3u); ++i) {
    both32(4u + i * step, words.colour[i]);
  }
  if (shape.textured) {
    both32(12, words.texel[0]);
    both32(24, words.texel[1]);
    both16(36, words.texel[2]);
    if (shape.quad) {
      both16(48, words.texel[3]);
    }
  }
  both16(38, 0);
  return pair;
}

void linkPacket(const EmitMemory &m,
                PacketShape shape,
                std::uint32_t packet,
                std::uint32_t head,
                const std::array<psx::gte::ProjectedVertex, 4> &xy) {
  const std::uint32_t chained = m.mem_r32(head);
  const std::uint32_t step = shape.textured ? 12u : 8u;
  m.storeVertex(packet + 8u, xy[0]);
  m.storeVertex(packet + 8u + step, xy[1]);
  m.storeVertex(packet + 8u + 2u * step, xy[2]);
  if (shape.quad) {
    m.storeVertex(packet + 8u + 3u * step, xy[3]);
  }
  std::uint32_t length = shape.textured ? (shape.quad ? kQuadLength : kTriangleLength)
                                        : (shape.quad ? kPlainQuadLength : kPlainTriangleLength);
  m.mem_w32(head, (packet << 8) >> 8);
  m.mem_w32(packet, chained + length);
}

} // namespace ts2
