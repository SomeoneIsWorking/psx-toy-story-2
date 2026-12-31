// aim_pose.h — Buzz's body while he aims over the shoulder. His own animations: the run, forwards or backwards, with
// the legs turned to where he moves, and over it the raised arm of a shot, tilted to where he aims. A double jump opens
// his wings behind the arm.
#pragma once

#include <cstdint>

class Core;

namespace ts2::shooter {

class AimPose {
public:
  // What the pose is made from.
  struct Stance {
    bool aiming = false;
    double yaw = 0.0;   // where he faces
    double pitch = 0.0; // where the shot goes, up positive
    double ticks = 1.0;
  };

  void forget();
  // The arm is up: a shot need not raise it first.
  [[nodiscard]] bool raised() const;
  // In place of the guest's pose update.
  void update(Core &core, const Stance &stance);

private:
  void turnLegs(Core &core, const Stance &stance);
  void moveArm(const Stance &stance);
  [[nodiscard]] std::uint32_t armShown(std::int32_t fire, bool aiming) const;
  static void openWings(Core &core);
  void shape(Core &core) const;

  double arm_ = 0.0; // where the arm is in the shot's animation, in its fields; 0 is down
  double legs_ = 0.0;
  double tilt_ = 0.0;
  bool backwards_ = false;
};

} // namespace ts2::shooter
