// draw_motion.h — the guest words the draw section reads that move between resident updates: the camera the
// update's 0x8002C848 leaves in the scratchpad, the player, the pooled actors, the effect pass's spinners, the
// world objects update code moves, the sway matrices, the particles, the rain and the segment effects.
#pragma once

#include "frame/segment_motion.h"
#include "frame/spinner_motion.h"
#include "frame/world_object_motion.h"
#include "motion_set.h"

#include <array>
#include <cstdint>
#include <span>
#include <unordered_map>
#include <unordered_set>

class Core;

namespace ts2 {

// An actor record as 0x8002518C reads it: position s32 +0x00/+0x04/+0x08, angles s16 +0x0C/+0x0E/+0x10,
// animation indices s16 +0x12/+0x16 and their 16.16 frame words +0x18/+0x1C. 0x800426E0 poses the model between
// a frame and the next by the low half, the last frame towards frame 0, so a frame word turns round the
// animation's frame count; it blends only while its animation index holds.
class ActorMotion final : public psx::present::MotionRule {
public:
  // An animation layer: its frame word, and the word whose high half holds its animation index.
  struct PoseLayer {
    std::size_t frame = 0;
    std::size_t animation = 0;
  };

  explicit ActorMotion(Core &core) : core_(core) {}
  void blend(const Samples &samples, float t, std::span<std::uint32_t> out) const override;

private:
  // The frame count of `layer`'s animation of the record's model, or 0 when it has none.
  [[nodiscard]] std::uint32_t frameCount(std::span<const std::uint32_t> words, const PoseLayer &layer) const;

  Core &core_;
};

// The actor pool's live records: those on the active list 0x800B18A8 the draw list 0x800A4298 is built from, in
// the life (ActorIncarnations) the previous sample saw.
class ActorLiveness final : public psx::present::MotionLiveness {
public:
  void sample(Core &core) override;
  [[nodiscard]] bool live(std::uint32_t record) const override;

private:
  std::unordered_set<std::uint32_t> listed_;
  std::unordered_map<std::uint32_t, std::uint32_t> generations_;
  std::unordered_set<std::uint32_t> reborn_;
};

// A part record of the shared table 0x800A9618 (0x6C bytes) as 0x8002518C reads it: its offset s32 +0x00/+0x04/
// +0x08 and its rotation, nine s16 from +0x58, whose last word's high half is another field and steps.
class PartMotion final : public psx::present::MotionRule {
public:
  void blend(const Samples &samples, float t, std::span<std::uint32_t> out) const override;
};

// The part records the update posed: those of a model the draw list draws once, for an actor with no animation
// for 0x800426E0 to pose in the draw, while the same actor in the same life poses them. A part folded away by its scale is not live, so the one that opens is not blended from where it was folded.
class PartLiveness final : public psx::present::MotionLiveness {
public:
  void sample(Core &core) override;
  [[nodiscard]] bool live(std::uint32_t record) const override;

private:
  struct Owner {
    std::uint32_t actor = 0;
    std::uint32_t generation = 0;
    bool operator==(const Owner &) const = default;
  };
  // Part record -> the actor that posed it, this sample and the one before.
  std::unordered_map<std::uint32_t, Owner> posed_;
  std::unordered_map<std::uint32_t, Owner> earlier_;
};

// The rain pool 0x80047EC4 moves (64 records of 0x10 at the pointer 0x800A14B0): a drop falls by +0x04 until it
// passes its floor +0x0C, which then becomes 0, and only a record whose floor was 0 at the step's start is
// respawned, so a drop lives while its floor is nonzero and a new one is never sampled in the old one's place.
class RainLiveness final : public psx::present::MotionLiveness {
public:
  void sample(Core &core) override;
  [[nodiscard]] bool live(std::uint32_t record) const override;

private:
  std::unordered_set<std::uint32_t> falling_;
};

// A particle record as 0x8001FB64 draws it: position s32 +0x00..+0x08, life and height s16 +0x24/+0x26, width s16
// +0x28 under two bytes that step, and the spin +0x34, a 12-bit angle it indexes the sine table with (the step
// 0x8006F938 keeps it in one turn) whose high half, the spin rate, steps.
class ParticleMotion final : public psx::present::MotionRule {
public:
  void blend(const Samples &samples, float t, std::span<std::uint32_t> out) const override;
};

// A particle record's life: how many times the spawner 0x8006D69C filled it (ParticleSpawns).
class ParticleIncarnation final : public psx::present::MotionIncarnation {
public:
  [[nodiscard]] std::uint32_t of(Core &core, std::uint32_t record) const override;
};

class DrawMotion {
public:
  explicit DrawMotion(Core &core);
  DrawMotion(const DrawMotion &) = delete;
  DrawMotion &operator=(const DrawMotion &) = delete;
  DrawMotion(DrawMotion &&) = delete;
  DrawMotion &operator=(DrawMotion &&) = delete;

  [[nodiscard]] std::span<const psx::present::MotionTrack> tracks() const {
    return tracks_;
  }
  [[nodiscard]] std::span<psx::present::MotionSource *const> sources() const {
    return sources_;
  }

private:
  static constexpr std::size_t kTracks = 10;

  // RotMatrix of the camera's angles with its x row widened by 512/320 and its rows shaken (0x8002C848).
  psx::present::TransformRule camera_{psx::present::TransformRule::Rows::Scaled};
  // The effect pass's sprite frame counter gp+0x898 runs 0..23; the halfword above it steps.
  psx::present::RingRule spriteFrame_{{24, 0}};
  ActorMotion actor_;
  ActorLiveness actors_;
  PartMotion part_;
  PartLiveness parts_;
  RainLiveness rain_;
  ParticleMotion particle_;
  ParticleIncarnation particles_;
  // The wind's sway matrices: a turn of the camera's matrix, rows stretched by the wave.
  psx::present::TransformRule sway_;
  std::array<psx::present::MotionTrack, kTracks> tracks_;
  SpinnerMotion spinners_;
  WorldObjectMotion worldObjects_;
  SegmentMotion segments_;
  std::array<psx::present::MotionSource *, 3> sources_{&spinners_, &worldObjects_, &segments_};
};

} // namespace ts2
