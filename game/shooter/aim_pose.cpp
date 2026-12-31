#include "shooter/aim_pose.h"

#include "core.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "shooter/shooter_facts.h"
#include "shoulder/view_angles.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace ts2::shooter {
namespace {

using lucent::rotation::Matrix3;
using lucent::rotation::Vector3;
using psx::shoulder::turnBetween;

constexpr const char *kOwner = "aim over the shoulder";

// The shot's animation, in fields: the arm comes up, is held where it fires, and goes down.
constexpr double kArmHeld = 0x16;
constexpr double kArmLowers = 0x34;
constexpr double kArmDown = 0x40;
constexpr std::int32_t kFireStarts = 0xC;

// The run's sequence: 24 frames with the marks of his two steps among them, and its rate.
constexpr double kRunFrames = 24.0;
constexpr double kFirstMark = 7.0;
constexpr double kSecondMark = 19.0;
constexpr double kRunRate = 0x30;
constexpr double kFraction = 65536.0;
constexpr double kMostBackwards = 0.98; // of a frame: the guest takes a longer step in parts

constexpr double kMoving = 0x100;
constexpr double kQuarter = 1024.0;
constexpr double kHalf = 2048.0;
constexpr double kStayBackwards = 160.0; // past the quarter turn, so that a strafe does not flicker between the two
constexpr double kLegsMost = 800.0;
constexpr double kEase = 0.4; // of what is left, a tick

// Buzz is model 0, whose parts are the table's first; each stands in the model's own space, y down, facing -z. A part
// is drawn at its rotation times the model's point, plus its offset, so a joint is a point of the model.
constexpr std::uint32_t kParts = 0x800A9618u;
constexpr std::uint32_t kPartBytes = 0x6Cu;
constexpr std::uint32_t kPartRotation = 0x58u;
struct Parts {
  std::uint32_t first;
  std::uint32_t last;
};
constexpr Parts kLegs{.first = 0, .last = 6}; // with the hips
constexpr Parts kTorso{.first = 7, .last = 19};
constexpr Parts kLaserArm{.first = 14, .last = 16};
constexpr std::array<Parts, 2> kWings{{{.first = 11, .last = 12}, {.first = 17, .last = 18}}};
constexpr std::uint32_t kHips = 6;
constexpr std::uint32_t kChest = 13;
constexpr Vector3 kWaist{0.0, -208.0, 0.0};             // the chest's joint with the hips
constexpr Vector3 kLaserShoulder{-107.0, -318.0, 12.0}; // the arm's with the chest
constexpr std::uint32_t kLaserPart = 0xFu;
constexpr std::array<std::int32_t, 3> kLaserEnd{-0x85, -0xD3, -6}; // in that part, as the pose update has it
constexpr double kTorsoShare = 0.35;                               // of the tilt; the arm makes up the rest
constexpr double kOne = 4096.0;

std::uint32_t partAt(std::uint32_t part) {
  return kParts + part * kPartBytes;
}

double signedWord(Core &core, std::uint32_t address) {
  return static_cast<std::int32_t>(core.mem_r32(address));
}

Vector3 offsetOf(Core &core, std::uint32_t part) {
  const std::uint32_t at = partAt(part);
  return {signedWord(core, at), signedWord(core, at + 4u), signedWord(core, at + 8u)};
}

Matrix3 rotationOf(Core &core, std::uint32_t part) {
  Matrix3 rows{};
  for (std::uint32_t row = 0; row < 3u; ++row) {
    for (std::uint32_t column = 0; column < 3u; ++column) {
      rows[row][column] = core.mem_r16s(partAt(part) + kPartRotation + 2u * (3u * row + column)) / kOne;
    }
  }
  return rows;
}

// Where the pose has `point` of the model, as it moves with `part`.
Vector3 posed(Core &core, std::uint32_t part, const Vector3 &point) {
  const Matrix3 rotation = rotationOf(core, part);
  Vector3 place = offsetOf(core, part);
  for (std::size_t row = 0; row < place.size(); ++row) {
    for (std::size_t column = 0; column < point.size(); ++column) {
      place[row] += rotation[row][column] * point[column];
    }
  }
  return place;
}

Matrix3 aboutY(double angle) {
  const double s = std::sin(angle * psx::shoulder::kRadiansPerUnit);
  const double c = std::cos(angle * psx::shoulder::kRadiansPerUnit);
  return {{{c, 0.0, s}, {0.0, 1.0, 0.0}, {-s, 0.0, c}}};
}

Matrix3 aboutX(double angle) {
  const double s = std::sin(angle * psx::shoulder::kRadiansPerUnit);
  const double c = std::cos(angle * psx::shoulder::kRadiansPerUnit);
  return {{{1.0, 0.0, 0.0}, {0.0, c, -s}, {0.0, s, c}}};
}

// Turns the parts about `about`, which goes to `to`.
void carryParts(Core &core, const Parts &parts, const Matrix3 &turn, const Vector3 &about, const Vector3 &to) {
  for (std::uint32_t part = parts.first; part <= parts.last; ++part) {
    const std::uint32_t at = partAt(part);
    const Vector3 offset = offsetOf(core, part);
    const Matrix3 rows = rotationOf(core, part);
    for (std::uint32_t row = 0; row < 3u; ++row) {
      double place = to[row];
      for (std::uint32_t axis = 0; axis < 3u; ++axis) {
        place += turn[row][axis] * (offset[axis] - about[axis]);
      }
      core.mem_w32(at + 4u * row, static_cast<std::uint32_t>(static_cast<std::int32_t>(std::lround(place))));
      for (std::uint32_t column = 0; column < 3u; ++column) {
        double value = 0.0;
        for (std::uint32_t axis = 0; axis < 3u; ++axis) {
          value += turn[row][axis] * rows[axis][column];
        }
        core.mem_w16(
            at + kPartRotation + 2u * (3u * row + column),
            static_cast<std::uint16_t>(static_cast<std::int16_t>(std::lround(std::clamp(value, -7.0, 7.0) * kOne))));
      }
    }
  }
}

void turnParts(Core &core, const Parts &parts, const Matrix3 &turn, const Vector3 &about) {
  carryParts(core, parts, turn, about, about);
}

// Where frame `frame` of the run stands in its sequence.
double sequenceOf(double frame) {
  return frame + (frame >= kFirstMark ? 1.0 : 0.0) + (frame >= kSecondMark ? 1.0 : 0.0);
}

double after(double now, double wanted, double ticks) {
  return now + (wanted - now) * (1.0 - std::pow(1.0 - kEase, ticks));
}

} // namespace

void AimPose::forget() {
  *this = {};
}

bool AimPose::raised() const {
  return arm_ >= kArmHeld;
}

void AimPose::moveArm(const Stance &stance) {
  const double fields = 2.0 * stance.ticks;
  if (stance.aiming) {
    // From wherever it was on its way down.
    arm_ = std::min((arm_ >= kArmLowers ? kArmDown - arm_ : arm_) + fields, kArmHeld);
    return;
  }
  if (arm_ == 0.0) {
    return;
  }
  arm_ = (arm_ >= kArmLowers ? arm_ : std::max(kArmDown - arm_, kArmLowers)) + fields;
  if (arm_ >= kArmDown) {
    arm_ = 0.0;
  }
}

std::uint32_t AimPose::armShown(std::int32_t fire, bool aiming) const {
  if (fire >= kFireStarts && (!aiming || fire < static_cast<std::int32_t>(kArmHeld))) {
    return static_cast<std::uint32_t>(fire);
  }
  return static_cast<std::uint32_t>(std::max<std::int32_t>(fire > 0 && !aiming ? fire : 0, static_cast<int>(arm_)));
}

void AimPose::turnLegs(Core &core, const Stance &stance) {
  const double x = signedWord(core, kPlayer + kPlayerVelocityX);
  const double z = signedWord(core, kPlayer + kPlayerVelocityZ);
  const bool runs = stance.aiming && core.mem_r16s(kPlayer + kPlayerOnGround) > 0 && std::hypot(x, z) > kMoving;
  double wanted = 0.0;
  if (runs) {
    const double heading = std::atan2(x, z) / psx::shoulder::kRadiansPerUnit;
    const double aside = turnBetween(stance.yaw, heading);
    backwards_ = std::abs(aside) > kQuarter + (backwards_ ? -kStayBackwards : kStayBackwards);
    wanted = std::clamp(backwards_ ? aside - std::copysign(kHalf, aside) : aside, -kLegsMost, kLegsMost);
  } else {
    backwards_ = false;
  }
  legs_ = after(legs_, wanted, stance.ticks);
}

// The raised arm takes the whole upper layer of the double jump's animation, wings with it: they are posed by it
// again and carried over to the chest as the arm has it.
void AimPose::openWings(Core &core) {
  using Words = std::array<std::uint32_t, kPartBytes / 4u>;
  std::array<Words, kTorso.last - kTorso.first + 1u> held{};
  const auto each = [&held](auto &&visit) {
    for (std::uint32_t part = kTorso.first; part <= kTorso.last; ++part) {
      for (std::uint32_t word = 0; word < kPartBytes / 4u; ++word) {
        visit(part, partAt(part) + 4u * word, held[part - kTorso.first][word]);
      }
    }
  };
  each([&core](std::uint32_t, std::uint32_t at, std::uint32_t &word) {
    word = core.mem_r32(at);
  });
  const Matrix3 aimed = rotationOf(core, kChest);
  const Vector3 chest = offsetOf(core, kChest);

  const std::uint32_t upper = core.mem_r32(kAnimations + kDoubleJump * kAnimationBytes + kAnimationUpper);
  const std::uint32_t animation = core.mem_r32(core.mem_r32(kModelAnimations) + 8u + 4u * upper);
  {
    const psx::cpu::GuestCalls calls(core);
    core.mem_w32(kPosingUpper, 1u);
    psx::cpu::callGuestNow(core, kOwner, kPoseParts, animation, core.mem_r32(kPlayer + kPlayerFrame), 0u, 1u);
    core.mem_w32(kPosingUpper, 0u);
  }

  const Matrix3 jumping = rotationOf(core, kChest);
  Matrix3 turn{};
  for (std::size_t row = 0; row < 3; ++row) {
    for (std::size_t column = 0; column < 3; ++column) {
      for (std::size_t axis = 0; axis < 3; ++axis) {
        turn[row][column] += aimed[row][axis] * jumping[column][axis];
      }
    }
  }
  const Vector3 from = offsetOf(core, kChest);
  for (const Parts &wing : kWings) {
    carryParts(core, wing, turn, from, chest);
  }
  each([&core](std::uint32_t part, std::uint32_t at, std::uint32_t &word) {
    if (std::ranges::none_of(kWings, [part](const Parts &wing) {
          return part >= wing.first && part <= wing.last;
        })) {
      core.mem_w32(at, word);
    }
  });
}

void AimPose::shape(Core &core) const {
  if (std::abs(legs_) >= 1.0) {
    turnParts(core, kLegs, aboutY(legs_), posed(core, kHips, kWaist));
  }
  if (std::abs(tilt_) >= 1.0) {
    turnParts(core, kTorso, aboutX(-tilt_ * kTorsoShare), posed(core, kHips, kWaist));
    turnParts(core, kLaserArm, aboutX(-tilt_ * (1.0 - kTorsoShare)), posed(core, kChest, kLaserShoulder));
    for (std::uint32_t axis = 0; axis < kLaserEnd.size(); ++axis) {
      core.mem_w32(kMuzzle + 4u * axis, static_cast<std::uint32_t>(kLaserEnd[axis]));
    }
    const psx::cpu::GuestCalls calls(core);
    psx::cpu::callGuestNow(core, kOwner, kPartPoint, kMuzzle, kPlayer, kLaserPart);
  }
}

void AimPose::update(Core &core, const Stance &stance) {
  const auto pose = [&core] {
    psx::cpu::callOriginalToReturn(core, kPlayerPose, psx::cpu::ExecutionBudget::currentTurn(core), kOwner);
  };
  moveArm(stance);
  turnLegs(core, stance);
  tilt_ = after(tilt_, stance.aiming ? stance.pitch : 0.0, 2.0 * stance.ticks);
  if (!stance.aiming && arm_ == 0.0 && std::abs(legs_) < 1.0) {
    *this = {};
    pose();
    return;
  }

  const auto fire = static_cast<std::int32_t>(core.mem_r32(kFireFields));
  const std::uint32_t forward = core.mem_r32(kPlayer + kPlayerForwardSpeed);
  const std::uint32_t side = core.mem_r32(kPlayer + kPlayerSideSpeed);
  const std::uint32_t armed = fire < 0 ? static_cast<std::uint32_t>(fire) : armShown(fire, stance.aiming);
  core.mem_w32(kFireFields, armed);
  if (stance.aiming) {
    // The legs go by how fast he moves, whichever way; a strafe is no skid.
    double speed = std::hypot(static_cast<double>(static_cast<std::int32_t>(forward)),
                              static_cast<double>(static_cast<std::int32_t>(side)));
    const double fields = core.mem_r32(kFields);
    if (backwards_ && core.mem_r16s(kPlayer + kPlayerAnimation) == 0 && core.mem_r16s(kPlayer + kPlayerAnimated) == 0) {
      speed = std::min(speed, kMostBackwards * kFraction / (kRunRate * fields));
      const double step = std::floor(speed) * kRunRate * fields / kFraction;
      const double shown = core.mem_r32(kPlayer + kPlayerFrame) / kFraction;
      const double wanted = std::fmod(shown - step + kRunFrames, kRunFrames);
      const auto start = static_cast<std::int32_t>(std::lround((sequenceOf(wanted) - step) * kFraction));
      core.mem_w32(kPlayer + kPlayerSequence, static_cast<std::uint32_t>(start));
    }
    core.mem_w32(kPlayer + kPlayerForwardSpeed, static_cast<std::uint32_t>(std::floor(speed)));
    core.mem_w32(kPlayer + kPlayerSideSpeed, 0u);
  }
  pose();
  core.mem_w32(kPlayer + kPlayerForwardSpeed, forward);
  core.mem_w32(kPlayer + kPlayerSideSpeed, side);
  // An animation of the whole body ends a shot; that is kept, the raised arm is not.
  const bool armUp = armed != 0u && core.mem_r32(kFireFields) != 0u;
  const bool ended = fire > 0 && armed != 0u && !armUp;
  core.mem_w32(kFireFields, ended ? 0u : static_cast<std::uint32_t>(fire));
  if (stance.aiming && armUp && core.mem_r16s(kPlayer + kPlayerAnimated) == kDoubleJump) {
    openWings(core);
  }
  shape(core);
}

} // namespace ts2::shooter
