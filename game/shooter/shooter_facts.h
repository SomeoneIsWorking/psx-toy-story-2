// shooter_facts.h — the words and functions of Buzz, his camera and his shots that the aim over the shoulder reads
// (decomp docs/notes/player.md, camera.md).
#pragma once

#include <cstdint>

namespace ts2::shooter {

inline constexpr std::uint32_t kPlayerUpdate = 0x8004C4F8u;     // (player): fire, spin, move, collide
inline constexpr std::uint32_t kStickDirection = 0x800494DCu;   // (buttons): sets the wanted yaw, returns the push
inline constexpr std::uint32_t kPlayerTurn = 0x8004A0F0u;       // (player, move): 1 when he is to speed up
inline constexpr std::uint32_t kPlayerAccelerate = 0x80049BF4u; // (player, move, 1/0/-1)
inline constexpr std::uint32_t kPlayerPose = 0x80079DD4u;       // picks and poses his animation
inline constexpr std::uint32_t kPoseParts = 0x800426E0u;        // (animation*, frame 16.16, 0, layer)
inline constexpr std::uint32_t kPartPoint = 0x80043138u;        // (point*, actor, part): the part's point in the world
inline constexpr std::uint32_t kFireDisc = 0x8007CA60u;         // (pitch, up)
inline constexpr std::uint32_t kWorldRay = 0x800614BCu;         // (from*, delta*, 0x8000, camera, thickness)

// Buzz's record: his place, three s32 with y down, is at its start.
inline constexpr std::uint32_t kPlayer = 0x800B2188u;
inline constexpr std::uint32_t kPlayerYaw = 0x0Eu;
inline constexpr std::uint32_t kPlayerFlags = 0x40u;
inline constexpr std::uint16_t kControlsLocked = 4u;
inline constexpr std::uint32_t kPlayerWantedYaw = 0x48u;
inline constexpr std::uint32_t kPlayerVelocityX = 0x68u; // a field
inline constexpr std::uint32_t kPlayerVelocityZ = 0x70u;
inline constexpr std::uint32_t kPlayerForwardSpeed = 0x74u;
inline constexpr std::uint32_t kPlayerSideSpeed = 0x78u;
inline constexpr std::uint32_t kPlayerFrame = 0x7Cu;     // the frame shown, 16.16
inline constexpr std::uint32_t kPlayerSequence = 0x80u;  // its place in the animation's sequence, 16.16
inline constexpr std::uint32_t kPlayerAnimation = 0x90u; // s16; 0 runs
inline constexpr std::uint32_t kPlayerAnimated = 0x92u;  // the one the sequence belongs to
inline constexpr std::int16_t kDoubleJump = 8;           // the animation whose upper layer opens his wings
inline constexpr std::uint32_t kPlayerOnGround = 0x9Cu;  // s16, above 0 on the ground and just after
inline constexpr double kEyeHeight = 0x3000;             // as his first-person view stands
inline constexpr std::uint32_t kShotHeight = 0x2C00u;    // where a shot starts

inline constexpr std::uint32_t kPlayerState = 0x800A12B4u; // gp+0x5DC, rebuilt at the start of his update
inline constexpr std::uint32_t kStateLooking = 0x100u;
// Climbing, hanging, looking, carried, on a slide and the like: his yaw or his camera is not the player's.
inline constexpr std::uint32_t kStateElsewhere = 0x1F51Cu;
inline constexpr std::uint32_t kFireFields = 0x800A10E0u; // gp+0x408: 0 none, under 0xC raising the arm, to 0x40
inline constexpr std::uint32_t kDiscs = 0x800A15C4u;      // nonzero with the disc launcher
inline constexpr std::uint32_t kLookTarget = 0x800A1628u; // the actor aimed at in the first-person view, or -1
inline constexpr std::uint32_t kPushing = 0x800A13ECu;    // gp+0x714: his yaw is held to the block he pushes
inline constexpr std::uint32_t kNoSpeedUp = 0x800A1554u;
inline constexpr std::uint32_t kTurnFields = 0x800A157Cu; // gp+0x8A4: how long the stick has been held, and
inline constexpr std::uint32_t kTurnFrom = 0x800A1454u;   // gp+0x77C: the yaw it was first pushed at
inline constexpr std::uint32_t kGameButtons = 0x800A15BCu;
inline constexpr std::uint32_t kDirectionButtons = 0xF0u;
inline constexpr std::uint32_t kFields = 0x800A1174u; // the fields this update stands for
inline constexpr std::uint32_t kDemoPlayback = 0x800A120Cu;
// By animation, 0x14 bytes: its sequence, then the model animation of all above his legs.
inline constexpr std::uint32_t kAnimations = 0x8009DC64u;
inline constexpr std::uint32_t kAnimationBytes = 0x14u;
inline constexpr std::uint32_t kAnimationUpper = 4u;
inline constexpr std::uint32_t kModelAnimations = 0x800C7268u; // the model, its animation pointers from +8
inline constexpr std::uint32_t kPosingUpper = 0x800A0D38u;     // 1 while the pose update has the upper layer posed
inline constexpr std::uint32_t kMuzzle = 0x800C2E88u;          // the laser's end in the world, set by the pose

// The camera drawn: three s32, then pitch (down positive), yaw and roll, s16.
inline constexpr std::uint32_t kShownCamera = 0x800C1540u;
inline constexpr std::uint32_t kCameraPitch = 0x0Cu;
inline constexpr std::uint32_t kCameraYaw = 0x0Eu;
inline constexpr std::uint32_t kCameraRoll = 0x10u;
// The follow camera's: what it looks at him from, and its yaw about him.
inline constexpr std::uint32_t kFollowFromX = 0x800BA054u;
inline constexpr std::uint32_t kFollowFromZ = 0x800BA05Cu;
inline constexpr std::uint32_t kOrbitYaw = 0x800BA070u;

// The active actors, a zero-ended list of pointers into the pool.
inline constexpr std::uint32_t kActiveActors = 0x800B18A8u;
inline constexpr std::uint32_t kActorPool = 0x800C2EA0u;
inline constexpr std::uint32_t kActorBytes = 0x98u;
inline constexpr std::uint32_t kActorCount = 64u;
inline constexpr std::uint32_t kActorYaw = 0x0Eu;
inline constexpr std::uint32_t kActorAnimation = 0x12u;
inline constexpr std::uint32_t kActorSpared = 0x6Eu; // s16, under 0 while no shot meets him
inline constexpr std::uint32_t kActorGone = 0x78u;   // s16, the same
// By animation, eight s16: the middle from his place, a word, a scale an axis (256 is one) and the radius.
inline constexpr std::uint32_t kActorShapes = 0x80u;
inline constexpr std::uint32_t kActorKind = 0x94u;
inline constexpr std::uint32_t kKindFlags = 0x1Au;
inline constexpr std::uint8_t kKindTarget = 4u;
inline constexpr std::uint32_t kTurnTable = 0x80097E48u; // s16, 0x4000 is one

inline constexpr std::uint32_t kAngleMask = 0xFFFu;

} // namespace ts2::shooter
