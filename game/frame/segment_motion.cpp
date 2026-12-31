#include "frame/segment_motion.h"

#include "blend.h"
#include "core.h"
#include "execution_exit.h"
#include "frame/draw_replay.h"
#include "guest_redraw.h"
#include "native_dispatch.h"
#include "runtime/session.h"

#include <algorithm>

namespace ts2 {
namespace {

// 0x80046D54(texture, width, length, start*, vector*, r, g, b) appends to the list at 0x800C5DB0 while its count
// gp+0x7CC is below ten.
constexpr std::uint32_t kAppendSegment = 0x80046D54u;
constexpr std::uint32_t kSegmentCount = 0x800A14A4u;
constexpr std::uint32_t kSegments = 0x800C5DB0u;
constexpr std::uint32_t kSegmentBytes = 0x38u;
constexpr std::array<std::uint32_t, 6> kSegmentWords{0x18u, 0x1Cu, 0x20u, 0x28u, 0x2Cu, 0x30u};

// 0x8007E6F0 fires a shot into the pool 0x800B23B0 (four records of 0x2C); 0x8007E520 appends each live one with
// $s0 at its +0x08.
constexpr std::uint32_t kFireShot = 0x8007E6F0u;
constexpr std::uint32_t kShots = 0x800B23B0u;
constexpr std::uint32_t kShotBytes = 0x2Cu;
constexpr std::uint32_t kShotCount = 4u;
constexpr std::uint32_t kShotCursor = 0x08u;

constexpr unsigned kS0 = 16;
constexpr unsigned kS1 = 17;
constexpr unsigned kA3 = 7;
constexpr unsigned kRa = 31;

// What names the emitter at each call of 0x80046D54, by its return address (the decomp's call sites).
enum class Emitter : std::uint8_t {
  Only,  // one emission a frame
  Actor, // the actor in $s1, in its life
  Shot,  // the shot record whose +0x08 is in $s0, in its life
  Start, // the start in $a3, one entry of the emitter's own table
};
struct Site {
  std::uint32_t returnAddress = 0;
  Emitter emitter = Emitter::Only;
};
constexpr std::array kSites{
    Site{.returnAddress = 0x8006A2E4u, .emitter = Emitter::Actor}, // an actor's laser 0x8006A0E4
    Site{.returnAddress = 0x8007DBB4u, .emitter = Emitter::Only},  // the player's rope 0x8007D9E8
    Site{.returnAddress = 0x8007DD4Cu, .emitter = Emitter::Only},
    Site{.returnAddress = 0x8007E618u, .emitter = Emitter::Shot},  // the shots 0x8007E520
    Site{.returnAddress = 0x800D20B8u, .emitter = Emitter::Start}, // LEVEL08's beams from its table 0x800D4410
    Site{.returnAddress = 0x800D2958u, .emitter = Emitter::Only},  // LEVEL09's boss beam
};

std::optional<SegmentEmitter> emitterOf(Core &core) {
  const std::uint32_t site = core.r[kRa];
  const auto found = std::ranges::find(kSites, site, &Site::returnAddress);
  if (found == kSites.end()) {
    return std::nullopt;
  }
  switch (found->emitter) {
  case Emitter::Only:
    return SegmentEmitter{.site = site};
  case Emitter::Actor: {
    const std::uint32_t actor = core.r[kS1];
    return SegmentEmitter{.site = site, .object = actor, .life = session(core).actorIncarnations.generation(actor)};
  }
  case Emitter::Shot: {
    const std::uint32_t shot = (core.r[kS0] - kShotCursor - kShots) / kShotBytes;
    if (shot >= kShotCount) {
      return std::nullopt;
    }
    return SegmentEmitter{.site = site, .object = shot, .life = session(core).segmentEmitters.shotLife(shot)};
  }
  case Emitter::Start:
    return SegmentEmitter{.site = site, .object = core.r[kA3]};
  }
  return std::nullopt;
}

void appendSegment(Core *core) {
  const std::uint32_t index = core->mem_r32(kSegmentCount);
  const std::optional<SegmentEmitter> emitter = emitterOf(*core);
  psx::cpu::callOriginalToReturn(
      *core, kAppendSegment, psx::cpu::ExecutionBudget::currentTurn(*core), "append segment");
  if (!replaying(*core) && core->mem_r32(kSegmentCount) == index + 1u) {
    session(*core).segmentEmitters.appended(index, emitter);
  }
}

void fireShot(Core *core) {
  session(*core).shoulderAim.aimShot(*core);
  std::array<std::uint32_t, kShotCount * kShotBytes / 4u> before{};
  for (std::uint32_t word = 0; word < before.size(); ++word) {
    before[word] = core->mem_r32(kShots + word * 4u);
  }
  psx::cpu::callOriginalToReturn(*core, kFireShot, psx::cpu::ExecutionBudget::currentTurn(*core), "fire shot");
  if (replaying(*core)) {
    return;
  }
  for (std::uint32_t shot = 0; shot < kShotCount; ++shot) {
    for (std::uint32_t word = 0; word < kShotBytes / 4u; ++word) {
      const std::uint32_t at = shot * kShotBytes / 4u + word;
      if (core->mem_r32(kShots + at * 4u) != before[at]) {
        session(*core).segmentEmitters.spawned(shot);
        break;
      }
    }
  }
}

} // namespace

void SegmentEmitters::install(Core &core) {
  psx::cpu::installNativeOverride(core, kAppendSegment, "append-segment", &appendSegment);
  psx::cpu::installNativeOverride(core, kFireShot, "fire-shot", &fireShot);
}

void SegmentEmitters::appended(std::uint32_t index, std::optional<SegmentEmitter> emitter) {
  if (index < emitters_.size()) {
    emitters_[index] = emitter;
  }
}

std::optional<SegmentEmitter> SegmentEmitters::at(std::uint32_t index) const {
  return index < emitters_.size() ? emitters_[index] : std::nullopt;
}

void SegmentEmitters::spawned(std::uint32_t shot) {
  ++shotLives_.at(shot);
}

std::uint32_t SegmentEmitters::shotLife(std::uint32_t shot) const {
  return shotLives_.at(shot);
}

void SegmentMotion::sample(Core &core) {
  std::swap(from_, to_);
  to_.clear();
  const std::uint32_t count = std::min(core.mem_r32(kSegmentCount), SegmentEmitters::kMaxSegments);
  const SegmentEmitters &emitters = session(core).segmentEmitters;
  for (std::uint32_t index = 0; index < count; ++index) {
    const std::uint32_t record = kSegments + index * kSegmentBytes;
    Segment &segment = to_.emplace_back();
    segment.emitter = emitters.at(index);
    segment.texture = core.mem_r32(record);
    for (std::size_t word = 0; word < kSegmentWords.size(); ++word) {
      segment.words[word] = core.mem_r32(record + kSegmentWords[word]);
    }
  }
}

const SegmentMotion::Segment *SegmentMotion::partner(const std::vector<Segment> &segments, const Segment &of) {
  const Segment *found = nullptr;
  for (const Segment &segment : segments) {
    if (segment.emitter != of.emitter || segment.texture != of.texture) {
      continue;
    }
    // Two emissions from one emitter in a frame name neither.
    if (found != nullptr) {
      return nullptr;
    }
    found = &segment;
  }
  return found;
}

psx::present::MotionCount SegmentMotion::write(psx::present::GuestRedraw &redraw, float t) const {
  psx::present::MotionCount count{.drawn = to_.size()};
  for (std::size_t index = 0; index < to_.size(); ++index) {
    const Segment &now = to_[index];
    const Segment *before = now.emitter ? partner(from_, now) : nullptr;
    if (before == nullptr || partner(to_, now) != &now) {
      ++count.unpaired;
      continue;
    }
    const std::uint32_t record = kSegments + static_cast<std::uint32_t>(index) * kSegmentBytes;
    for (std::size_t word = 0; word < kSegmentWords.size(); ++word) {
      redraw.writeWord(record + kSegmentWords[word], psx::present::lerpWord(before->words[word], now.words[word], t));
    }
  }
  return count;
}

} // namespace ts2
