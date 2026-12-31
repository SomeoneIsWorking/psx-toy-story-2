#include "shooter/shoulder_aim.h"

#include "camera/camera_facts.h"
#include "core.h"
#include "depth_test.h"
#include "facts/guest_facts.h"
#include "frame/draw_replay.h"
#include "frame/frame_cut.h"
#include "game.h"
#include "guest_call.h"
#include "native_dispatch.h"
#include "runtime/controls.h"
#include "runtime/session.h"
#include "shooter/shooter_facts.h"
#include "shooter/world_ray.h"
#include "shoulder/crosshair.h"

#include <lucent/log.h>

#include <algorithm>
#include <cmath>
#include <numeric>

namespace ts2 {
namespace {

using lucent::rotation::Matrix3;
using lucent::rotation::Vector3;
using psx::shoulder::columnOf;
using psx::shoulder::distanceBetween;
using psx::shoulder::pointAlong;
using psx::shoulder::turnBetween;
using psx::shoulder::viewAlong;
using psx::shoulder::ViewAngles;
using psx::shoulder::viewAxes;
using namespace shooter;

constexpr const char *kOwner = "aim over the shoulder";
constexpr unsigned kResult = 2;
constexpr unsigned kArgument0 = 4;
constexpr unsigned kArgument1 = 5;
constexpr unsigned kArgument2 = 6;
constexpr unsigned kArgument3 = 7;
constexpr unsigned kStackPointer = 29;

constexpr psx::shoulder::Framing kFraming{.side = 0.62, .rise = 0.1, .back = 1.7};
constexpr double kPitchLimit = 0x2E0;
// The follow camera looks down at him; the crosshair wants the view nearly level.
constexpr double kPitchAtStart = -0x30;
constexpr double kLevelling = 0.25;
constexpr double kComesIn = 1.0 / 8.0; // of the way, a tick
constexpr double kGoesOut = 1.0 / 10.0;
constexpr double kBodyTurns = 0.45;

// How fast he moves while he aims, a field; the game runs him at 0x380.
constexpr double kAhead = 0x2A0;
constexpr double kBack = 0x240;
constexpr double kStrengthOne = 0x4000;
// What StickDirection takes for the camera's place, as far behind him as it needs to tell the direction.
constexpr double kDirectionFrom = 0x10000;

// Four of these is what the game's shot reaches; its sums take seven.
constexpr std::uint32_t kReach = 7;
constexpr double kReachUnits = 0x8000;
constexpr double kTargetsFrom = 0.35;  // eye heights past him: nothing nearer to the camera is a target
constexpr double kReachedWithin = 0.2; // eye heights from the point
// Of a disc's own aiming word, over the actor numbers.
constexpr std::uint32_t kNoTarget = 0xFFFFFFFFu;

// Eye heights from the camera to his head: gone at the first, whole at the second.
constexpr double kGoneAt = 0.55;
constexpr double kWholeAt = 1.05;

// The game's camera stands this far from him, in eye heights, and shows no Buzz with a wall much nearer.
constexpr double kFollowBack = 3.2;
constexpr double kFollowRise = 0.4;
constexpr double kFollowRoom = 2.4;
constexpr int kYawSteps = 8; // to either side, as far as right before him

constexpr double kCrosshairFrom = 0.55; // of the way over
constexpr float kMiddleColumn = 256.0F;
constexpr float kMiddleLine = 120.0F;
constexpr float kColumnsPerLine = 1.6F;
constexpr std::uint32_t kCrosshairColour = 0xF0F0F0u;
constexpr std::uint32_t kOnTargetColour = 0x3838FFu;
constexpr std::uint32_t kBlockedColour = 0x808080u;

std::uint32_t angle(double value) {
  return static_cast<std::uint32_t>(std::lround(value)) & kAngleMask;
}

void writeAngle(Core &core, std::uint32_t address, double value) {
  core.mem_w16(address, static_cast<std::uint16_t>(angle(value)));
}

double signedWord(Core &core, std::uint32_t address) {
  return static_cast<std::int32_t>(core.mem_r32(address));
}

void writeWord(Core &core, std::uint32_t address, double value) {
  core.mem_w32(address, static_cast<std::uint32_t>(static_cast<std::int32_t>(std::lround(value))));
}

double ticksNow(Core &core) {
  return std::clamp(core.mem_r32(kFields) / 2.0, 0.5, 4.0);
}

void original(Core &core, std::uint32_t address) {
  psx::cpu::callOriginalToReturn(core, address, psx::cpu::ExecutionBudget::currentTurn(core), kOwner);
}

double smooth(double share) {
  return share * share * (3.0 - 2.0 * share);
}

ViewAngles shownView(Core &core) {
  return {.yaw = static_cast<double>(core.mem_r16s(kShownCamera + kCameraYaw)),
          .pitch = turnBetween(core.mem_r16s(kShownCamera + kCameraPitch), 0.0)};
}

} // namespace

void ShoulderAim::install(Core &core) {
  psx::cpu::installNativeOverride(core, kPlayerUpdate, "shoulder-aim-player-update", playerUpdateOverride);
  psx::cpu::installNativeOverride(core, kStickDirection, "shoulder-aim-stick-direction", stickDirectionOverride);
  psx::cpu::installNativeOverride(core, kPlayerTurn, "shoulder-aim-turn", turnOverride);
  psx::cpu::installNativeOverride(core, kPlayerAccelerate, "shoulder-aim-accelerate", accelerateOverride);
  psx::cpu::installNativeOverride(core, kPlayerPose, "shoulder-aim-pose", poseOverride);
  psx::cpu::installNativeOverride(core, kFireDisc, "shoulder-aim-disc", discOverride);
}

void ShoulderAim::forget() {
  *this = {};
}

bool ShoulderAim::playable(Core &core) {
  return core.mem_r32(camera::kLookState) == 0u && (core.mem_r16(FrameCut::kCameraSource) & 1u) == 0u &&
         static_cast<std::int32_t>(core.mem_r32(FrameCut::kCameraBlendFields)) < 1 &&
         core.mem_r16(facts::kLoopExitReason) == 0u && core.mem_r16(facts::kExitCountdown) == 0u &&
         core.mem_r32(kDemoPlayback) == 0u && (core.mem_r16(kPlayer + kPlayerFlags) & kControlsLocked) == 0u &&
         (core.mem_r32(kPlayerState) & kStateElsewhere & ~kStateLooking) == 0u;
}

double ShoulderAim::bodyYaw() const {
  return view_.yaw + bodyLag_;
}

void ShoulderAim::take(Core &core) {
  // From the camera shown, which may still be on its way back.
  view_ = shownView(core);
  view_.pitch = std::clamp(view_.pitch, -kPitchLimit, kPitchLimit);
  bodyLag_ = turnBetween(view_.yaw, core.mem_r16s(kPlayer + kPlayerYaw));
  moveYaw_ = view_.yaw;
  look_.rest();
  rig_.forget();
  levelling_ = true;
  owns_ = true;
  lucent::debug("ts2.shoulder", "takes the view, yaw {:.0f} pitch {:.0f}", view_.yaw, view_.pitch);
}

void ShoulderAim::turnView(Core &core) {
  const double ticks = ticksNow(core);
  const ViewAngles turned =
      look_.turn(core, {.ticks = ticks, .aiming = 0.0, .onTarget = sight_.actor != 0u && sight_.reached});
  view_.yaw = std::remainder(view_.yaw + turned.yaw, psx::shoulder::kUnitsPerTurn);
  levelling_ = levelling_ && turned.pitch == 0.0 && std::abs(view_.pitch - kPitchAtStart) > 1.0;
  const double level = levelling_ ? (kPitchAtStart - view_.pitch) * (1.0 - std::pow(1.0 - kLevelling, ticks)) : 0.0;
  view_.pitch = std::clamp(view_.pitch + turned.pitch + level, -kPitchLimit, kPitchLimit);
  bodyLag_ *= std::pow(1.0 - kBodyTurns, ticks);
}

// Where the game's camera goes when the view is let go: behind him, or as little aside as shows him, his back to a
// wall.
double ShoulderAim::roomyYaw(Core &core) const {
  Vector3 head = placeAt(core, kPlayer);
  head[1] -= kEyeHeight;
  double best = view_.yaw;
  double most = 0.0;
  for (int turn = 0; turn <= 2 * kYawSteps; ++turn) {
    const int step = (turn + 1) / 2 * (turn % 2 == 0 ? -1 : 1);
    const double yaw = view_.yaw + step * psx::shoulder::kUnitsPerTurn / (2.0 * kYawSteps);
    Vector3 eye = pointAlong(head, columnOf(viewAxes({.yaw = yaw}), 2), -kFollowBack * kEyeHeight);
    eye[1] -= kFollowRise * kEyeHeight;
    const auto hit = traceLevel(core, head, eye, RayKind::Camera);
    const double room = distanceBetween(head, hit.value_or(eye)) / kEyeHeight;
    if (room >= kFollowRoom) {
      return yaw;
    }
    if (room > most) {
      most = room;
      best = yaw;
    }
  }
  return best;
}

// The start of his update: who has the camera and his heading this tick.
void ShoulderAim::begin(Core &core) {
  const bool wanted = core.game->pad.actionDown(kShoulderAimAction) && playable(core);
  if (wanted && !owns_) {
    take(core);
  } else if (!wanted && owns_) {
    owns_ = false;
    const double yaw = roomyYaw(core);
    aside_ = yaw != view_.yaw;
    writeAngle(core, kOrbitYaw, yaw);
    lucent::debug("ts2.shoulder", "lets the view go");
  }
  if (!owns_) {
    return;
  }
  turnView(core);
  writeAngle(core, kPlayer + kPlayerYaw, bodyYaw());
  // The game's camera goes behind him meanwhile, where it is wanted when the button is let go.
  writeAngle(core, kOrbitYaw, view_.yaw);
  core.mem_w32(kPushing, 0u);
  if (const std::uint32_t fire = core.mem_r32(kFireFields); pose_.raised() && fire > 0u && fire < 0xBu) {
    core.mem_w32(kFireFields, 0xBu); // the arm is up already
  }
}

void ShoulderAim::playerUpdateOverride(Core *host) {
  Core &core = *host;
  ShoulderAim &self = session(core).shoulderAim;
  if (!replaying(core)) {
    self.begin(core);
  }
  original(core, kPlayerUpdate);
  if (self.owns_ && core.mem_r32(camera::kLookState) == 0u) {
    core.mem_w32(kPlayerState, core.mem_r32(kPlayerState) & ~kStateLooking); // accelerate's
  }
}

// The game takes the stick from its own follow camera, which is still on its way behind him.
void ShoulderAim::stickDirectionOverride(Core *host) {
  Core &core = *host;
  const ShoulderAim &self = session(core).shoulderAim;
  if (!self.owns_) {
    original(core, kStickDirection);
    return;
  }
  const std::uint32_t x = core.mem_r32(kFollowFromX);
  const std::uint32_t z = core.mem_r32(kFollowFromZ);
  const Vector3 behind =
      pointAlong(placeAt(core, kPlayer), columnOf(viewAxes({.yaw = self.view_.yaw}), 2), -kDirectionFrom);
  writeWord(core, kFollowFromX, behind[0]);
  writeWord(core, kFollowFromZ, behind[2]);
  original(core, kStickDirection);
  core.mem_w32(kFollowFromX, x);
  core.mem_w32(kFollowFromZ, z);
}

// In PlayerTurn's place: he keeps facing where the view does, whichever way he goes.
void ShoulderAim::turn(Core &core) {
  const std::uint32_t move = core.r[kArgument1];
  const std::uint32_t buttons = core.mem_r16(kGameButtons);
  bool speedsUp = false;
  if ((buttons & kDirectionButtons) != 0u) {
    double push = 0.0;
    {
      const psx::cpu::GuestCalls calls(core);
      push = psx::cpu::callGuestNowResult(core, kOwner, kStickDirection, buttons) / kStrengthOne;
    }
    moveYaw_ = core.mem_r16(kPlayer + kPlayerWantedYaw);
    double most = signedWord(core, move + 0x10u);
    if (core.mem_r16s(kPlayer + kPlayerOnGround) > 0) {
      const double aside = std::abs(turnBetween(view_.yaw, moveYaw_)) / 2048.0;
      most = std::min(most, std::lerp(kAhead, kBack, std::max(0.0, 2.0 * aside - 1.0)));
    }
    writeWord(core, move + 0x10u, most * push);
    speedsUp = core.mem_r32(kNoSpeedUp) == 0u;
  }
  writeAngle(core, kPlayer + kPlayerWantedYaw, bodyYaw());
  core.mem_w32(kTurnFields, 0u);
  writeWord(core, kTurnFrom, angle(bodyYaw()));
  core.r[kResult] = speedsUp ? 1u : 0u;
}

void ShoulderAim::turnOverride(Core *host) {
  Core &core = *host;
  if (ShoulderAim &self = session(core).shoulderAim; self.owns_) {
    self.turn(core);
  } else {
    original(core, kPlayerTurn);
  }
}

// The game speeds him up along his own heading: it is lent the way he moves.
void ShoulderAim::accelerate(Core &core) {
  writeAngle(core, kPlayer + kPlayerYaw, moveYaw_);
  original(core, kPlayerAccelerate);
  writeAngle(core, kPlayer + kPlayerYaw, bodyYaw());
  const Matrix3 axes = viewAxes({.yaw = bodyYaw()});
  const double x = signedWord(core, kPlayer + kPlayerVelocityX);
  const double z = signedWord(core, kPlayer + kPlayerVelocityZ);
  writeWord(core, kPlayer + kPlayerForwardSpeed, x * axes[0][2] + z * axes[2][2]);
  writeWord(core, kPlayer + kPlayerSideSpeed, x * axes[0][0] + z * axes[2][0]);
  // While he looks through his visor he takes hold of no block he touches; nor while he aims.
  core.mem_w32(kPlayerState, core.mem_r32(kPlayerState) | kStateLooking);
}

void ShoulderAim::accelerateOverride(Core *host) {
  Core &core = *host;
  if (ShoulderAim &self = session(core).shoulderAim; self.owns_) {
    self.accelerate(core);
  } else {
    original(core, kPlayerAccelerate);
  }
}

void ShoulderAim::poseOverride(Core *host) {
  Core &core = *host;
  ShoulderAim &self = session(core).shoulderAim;
  if (replaying(core)) {
    original(core, kPlayerPose);
    return;
  }
  self.pose_.update(core,
                    {.aiming = self.owns_,
                     .yaw = self.bodyYaw(),
                     .pitch = self.owns_ ? turnBetween(0.0, shotAt(core, self.sight_.point).pitch) : 0.0,
                     .ticks = ticksNow(core)});
}

ShoulderAim::Direction ShoulderAim::shotAt(Core &core, const Vector3 &point) {
  Vector3 from = placeAt(core, kPlayer);
  from[1] -= kShotHeight;
  const Vector3 way{point[0] - from[0], point[1] - from[1], point[2] - from[2]};
  const ViewAngles view = viewAlong(way);
  return {.yaw = view.yaw, .pitch = view.pitch};
}

ShoulderAim::Sight ShoulderAim::sightFrom(Core &core, const Vector3 &eye) const {
  const Vector3 forward = columnOf(viewAxes(view_), 2);
  const Vector3 &head = rig_.pivot();
  // Nothing between the camera and him is a target.
  double past = kTargetsFrom * kEyeHeight;
  for (std::size_t axis = 0; axis < head.size(); ++axis) {
    past += forward[axis] * (head[axis] - eye[axis]);
  }
  const Vector3 from = pointAlong(eye, forward, std::max(past, 0.0));
  const Vector3 far = pointAlong(from, forward, kReach * kReachUnits * 0.96);
  Sight sight{.point = traceLevel(core, from, far, RayKind::Shot).value_or(far)};
  if (const auto hit = traceActors(core, from, sight.point)) {
    // Well inside him, or a shot from Buzz at his edge would graze past.
    for (std::size_t axis = 0; axis < sight.point.size(); ++axis) {
      sight.point[axis] = std::midpoint(hit->point[axis], hit->heart[axis]);
    }
    sight.actor = hit->actor;
  }
  Vector3 chest = placeAt(core, kPlayer);
  chest[1] -= kShotHeight;
  const auto stopped = traceLevel(core, chest, sight.point, RayKind::Shot);
  sight.reached = !stopped || distanceBetween(*stopped, sight.point) < kReachedWithin * kEyeHeight;
  return sight;
}

ShoulderAim::Sight ShoulderAim::sightNow(Core &core) const {
  const Matrix3 axes = viewAxes(view_);
  Vector3 eye = rig_.pivot();
  for (std::size_t axis = 0; axis < offset_.size(); ++axis) {
    eye = pointAlong(eye, columnOf(axes, axis), offset_[axis]);
  }
  return sightFrom(core, eye);
}

void ShoulderAim::fadeBody(Core &core, const Vector3 &eye) {
  if (faded_) {
    core.depthTest.showModels();
  }
  const double away = distanceBetween(eye, rig_.pivot()) / kEyeHeight;
  const double shown = share_ > 0.0 ? std::clamp((away - kGoneAt) / (kWholeAt - kGoneAt), 0.0, 1.0) : 1.0;
  faded_ = shown < 1.0;
  if (faded_) {
    core.depthTest.fadeModel(kPlayer, static_cast<float>(shown));
  }
}

bool ShoulderAim::fades(std::uint32_t actor) const {
  return faded_ && actor == kPlayer;
}

void ShoulderAim::placeCamera(Core &core) {
  if (static_cast<std::int32_t>(core.mem_r32(FrameCut::kCameraBlendFields)) > 0 ||
      (core.mem_r16(FrameCut::kCameraSource) & 1u) != 0u || core.mem_r32(camera::kLookState) != 0u) {
    share_ = 0.0; // the game's own camera leaves from where this one stood
    fadeBody(core, {});
    return;
  }
  const double ticks = ticksNow(core);
  share_ = std::clamp(share_ + (owns_ ? kComesIn : -kGoesOut) * ticks, 0.0, 1.0);
  if (share_ == 0.0) {
    fadeBody(core, {});
    return;
  }
  Vector3 head = placeAt(core, kPlayer);
  head[1] -= kEyeHeight;
  rig_.follow(head, kEyeHeight);
  const Matrix3 axes = viewAxes(view_);
  const Vector3 eye =
      rig_.stand(axes, kFraming, [&core](const Vector3 &from, const Vector3 &direction, double length, double margin) {
        const auto hit = traceLevel(core, from, pointAlong(from, direction, length + margin), RayKind::Camera);
        return hit ? std::clamp(distanceBetween(from, *hit) - margin, 0.0, length) : length;
      });
  for (std::size_t axis = 0; axis < offset_.size(); ++axis) {
    const Vector3 along = columnOf(axes, axis);
    const Vector3 &pivot = rig_.pivot();
    offset_[axis] = along[0] * (eye[0] - pivot[0]) + along[1] * (eye[1] - pivot[1]) + along[2] * (eye[2] - pivot[2]);
  }
  if (owns_) {
    sight_ = sightFrom(core, eye);
  }

  const double share = smooth(share_);
  const Vector3 guest = placeAt(core, kShownCamera);
  for (std::uint32_t axis = 0; axis < eye.size(); ++axis) {
    writeWord(core, kShownCamera + 4u * axis, std::lerp(guest[axis], eye[axis], share));
  }
  fadeBody(core, placeAt(core, kShownCamera));
  const ViewAngles there = shownView(core);
  writeAngle(core, kShownCamera + kCameraYaw, there.yaw + turnBetween(there.yaw, view_.yaw) * share);
  writeAngle(core, kShownCamera + kCameraPitch, -std::lerp(there.pitch, view_.pitch, share));
  const double roll = turnBetween(0.0, core.mem_r16s(kShownCamera + kCameraRoll));
  writeAngle(core, kShownCamera + kCameraRoll, roll * (1.0 - share));
}

void ShoulderAim::aimShot(Core &core) const {
  // (kind, yaw, pitch, from*, muzzle*, reach, finds a target): a ricochet finds none and goes its own way.
  const std::uint32_t reach = core.r[kStackPointer] + 0x14u;
  const std::uint32_t finds = core.r[kStackPointer] + 0x18u;
  if (!owns_ || core.mem_r32(finds) == 0u) {
    return;
  }
  const Sight sight = sightNow(core);
  const ViewAngles way = [&] {
    Vector3 from = placeAt(core, core.r[kArgument3]);
    return viewAlong({sight.point[0] - from[0], sight.point[1] - from[1], sight.point[2] - from[2]});
  }();
  core.r[kArgument1] = angle(way.yaw);
  core.r[kArgument2] = static_cast<std::uint32_t>(static_cast<std::int32_t>(std::lround(way.pitch)));
  core.mem_w32(reach, kReach);
  core.mem_w32(finds, 0u);
  lucent::debug("ts2.shoulder",
                "shot yaw {:.0f} pitch {:.0f} at ({:.0f}, {:.0f}, {:.0f}) actor {:08X} reached {}",
                way.yaw,
                way.pitch,
                sight.point[0],
                sight.point[1],
                sight.point[2],
                sight.actor,
                sight.reached);
}

// A disc flies after the nearest enemy, or in the first-person view after the one aimed at: here the one under the
// crosshair, or straight to the crosshair's point.
void ShoulderAim::discOverride(Core *host) {
  Core &core = *host;
  const ShoulderAim &self = session(core).shoulderAim;
  if (!self.owns_) {
    original(core, kFireDisc);
    return;
  }
  const Sight sight = self.sightNow(core);
  const std::uint32_t lookState = core.mem_r32(camera::kLookState);
  const std::uint32_t target = core.mem_r32(kLookTarget);
  const Vector3 from = placeAt(core, kMuzzle);
  const ViewAngles way = viewAlong({sight.point[0] - from[0], sight.point[1] - from[1], sight.point[2] - from[2]});
  core.mem_w32(camera::kLookState, camera::kLooking);
  core.mem_w32(kLookTarget, sight.actor != 0u ? (sight.actor - kActorPool) / kActorBytes : kNoTarget);
  writeAngle(core, kPlayer + kPlayerYaw, way.yaw);
  core.r[kArgument0] = angle(way.pitch);
  original(core, kFireDisc);
  writeAngle(core, kPlayer + kPlayerYaw, self.bodyYaw());
  core.mem_w32(kLookTarget, target);
  core.mem_w32(camera::kLookState, lookState);
}

void ShoulderAim::drawCrosshair(Core &core, std::uint32_t root) const {
  if (!owns_ || share_ < kCrosshairFrom || core.mem_r32(camera::kLookState) != 0u ||
      core.mem_r32(facts::kPaused) != 0u) {
    return;
  }
  const std::uint32_t front = core.mem_r32(facts::kDrawBuffer) + facts::kOrderingTableOffset;
  const double out = (1.0 - share_) / (1.0 - kCrosshairFrom);
  psx::shoulder::drawCrosshair(core,
                               root,
                               front,
                               {.x = kMiddleColumn,
                                .y = kMiddleLine,
                                .columnsPerLine = kColumnsPerLine,
                                .spread = static_cast<float>(1.0 + 2.0 * out),
                                .colour = !sight_.reached      ? kBlockedColour
                                          : sight_.actor != 0u ? kOnTargetColour
                                                               : kCrosshairColour});
}

} // namespace ts2
