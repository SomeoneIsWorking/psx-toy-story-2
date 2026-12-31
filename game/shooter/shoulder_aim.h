// shoulder_aim.h — the game as a third-person shooter while the aim button is held (plan 0079).
//
// Held, the camera stands behind Buzz's right shoulder and looks where the player points it; he faces that way, moves
// relative to it, and his laser goes to what is under the crosshair. Let go, everything is the game's again, whose own
// camera ran on underneath behind him. The camera goes over and back by itself in a few ticks, from wherever it is.
// Climbing, hanging, the first-person view, scripted cameras and the demos keep the game's own.
#pragma once

#include "shooter/aim_pose.h"
#include "shoulder/shoulder_look.h"
#include "shoulder/shoulder_rig.h"
#include "shoulder/view_angles.h"

#include <lucent/rotation.h>

#include <cstdint>

class Core;

namespace ts2 {

class ShoulderAim {
public:
  static void install(Core &core);

  // The player has the camera and Buzz's heading.
  [[nodiscard]] bool owns() const {
    return owns_;
  }
  // The view was let go with a wall behind him: the game's camera is to stay aside until he moves.
  [[nodiscard]] bool restsAside() const {
    return aside_ && !owns_;
  }
  void leavesAside() {
    aside_ = false;
  }
  // After the game's camera update, whose camera this moves.
  void placeCamera(Core &core);
  // Before a shot: a laser that would find its own target goes to the crosshair's point instead.
  void aimShot(Core &core) const;
  // Over the HUD of the table at `root`.
  void drawCrosshair(Core &core, std::uint32_t root) const;
  // The drawn actor is Buzz, thinned out: his polygons are to carry his address as their model's name.
  [[nodiscard]] bool fades(std::uint32_t actor) const;
  // Another state was loaded.
  void forget();

private:
  // What the crosshair is on.
  struct Sight {
    lucent::rotation::Vector3 point{};
    std::uint32_t actor = 0;
    bool reached = true; // nothing stands between Buzz and the point
  };
  struct Direction {
    double yaw = 0.0;
    double pitch = 0.0;
  };

  static void playerUpdateOverride(Core *core);
  static void stickDirectionOverride(Core *core);
  static void turnOverride(Core *core);
  static void accelerateOverride(Core *core);
  static void poseOverride(Core *core);
  static void discOverride(Core *core);

  static bool playable(Core &core);
  void begin(Core &core);
  void take(Core &core);
  void turnView(Core &core);
  void turn(Core &core);
  void accelerate(Core &core);
  [[nodiscard]] double bodyYaw() const;
  [[nodiscard]] double roomyYaw(Core &core) const;
  // Buzz thins out where the camera, before a wall, has to stand in him.
  void fadeBody(Core &core, const lucent::rotation::Vector3 &eye);
  // What lies under the crosshair with the camera at `eye`.
  [[nodiscard]] Sight sightFrom(Core &core, const lucent::rotation::Vector3 &eye) const;
  // The same before this tick's camera is placed: it keeps its place over the shoulder as the view turns.
  [[nodiscard]] Sight sightNow(Core &core) const;
  [[nodiscard]] static Direction shotAt(Core &core, const lucent::rotation::Vector3 &point);

  psx::shoulder::ViewAngles view_;
  psx::shoulder::ShoulderLook look_;
  psx::shoulder::ShoulderRig rig_;
  shooter::AimPose pose_;
  Sight sight_;
  lucent::rotation::Vector3 offset_{}; // the camera from his head, along the view's axes
  double share_ = 0.0;                 // how far the camera has gone over
  double bodyLag_ = 0.0;               // what is left of his turn to the view
  double moveYaw_ = 0.0;
  bool owns_ = false;
  bool aside_ = false;
  bool faded_ = false;
  bool levelling_ = false; // the view tilts to where it starts, until the player tilts it
};

} // namespace ts2
