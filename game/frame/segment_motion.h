// segment_motion.h — the segment effects the pass 0x80046E50 draws (lasers, Buzz's shots, a rope): a list of at most
// ten 0x38-byte records at 0x800C5DB0 that update code rebuilds every frame through 0x80046D54, so a record's index
// names no object; the emitter each call came from does.
#pragma once

#include "motion_set.h"

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

class Core;

namespace ts2 {

// Who appended a segment: the call site, the object it was emitted for there, and that object's life.
struct SegmentEmitter {
  std::uint32_t site = 0;
  std::uint32_t object = 0;
  std::uint32_t life = 0;
  bool operator==(const SegmentEmitter &) const = default;
};

// Observes the segment list's appends and the shot pool's spawns; the guest bodies run unchanged.
class SegmentEmitters {
public:
  inline static constexpr std::uint32_t kMaxSegments = 10u;

  static void install(Core &core);

  void appended(std::uint32_t index, std::optional<SegmentEmitter> emitter);
  // The emitter of list entry `index` as this frame's update appended it; nullopt for a call site not known.
  [[nodiscard]] std::optional<SegmentEmitter> at(std::uint32_t index) const;

  void spawned(std::uint32_t shot);
  [[nodiscard]] std::uint32_t shotLife(std::uint32_t shot) const;

private:
  std::array<std::optional<SegmentEmitter>, kMaxSegments> emitters_{};
  // Buzz's shot pool 0x800B23B0: 0x8007E6F0 refills a free record or the one nearest its end.
  std::array<std::uint32_t, 4> shotLives_{};
};

class SegmentMotion final : public psx::present::MotionSource {
public:
  [[nodiscard]] const char *name() const override {
    return "segments";
  }
  void sample(Core &core) override;
  psx::present::MotionCount write(psx::present::GuestRedraw &redraw, float t) const override;

private:
  struct Segment {
    std::optional<SegmentEmitter> emitter;
    std::uint32_t texture = 0;
    // The start +0x18..+0x20 and the vector to the end +0x28..+0x30.
    std::array<std::uint32_t, 6> words{};
  };

  [[nodiscard]] static const Segment *partner(const std::vector<Segment> &segments, const Segment &of);

  std::vector<Segment> from_;
  std::vector<Segment> to_;
};

} // namespace ts2
