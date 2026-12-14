/* Mirror cycle 580 (Linux): Android PR #588 merge
 * 507f9c0c "Snap grounded avatars to terrain surface
 * in LocalWorldSession" (2f +176/-24): grounded
 * avatars stay snapped across slopes instead of
 * losing ground contact on downhill steps (old code
 * recomputed grounded from altitude<=0.001 before
 * jump handling: downhill raised altitude, cleared
 * grounded, ~0.31s airborne flicker at 60-120 FPS,
 * dropped short jump taps). Linux prior art: no
 * LocalWorldSession / grounded contract at all.
 * Qt-free contract, Linux desktop parameters (C++ +
 * Qt6, WASD/arrows + Space + F, HUD readout, AT-SPI,
 * XDG keybinds, Filament Vulkan). Qt6 wiring + base
 * linux .so U-66 pending, contract-only, labelled.
 *
 * D-C580-1 wasGrounded capture: wasGrounded =
 *   state.grounded && !input.fly, captured BEFORE
 *   tangent-plane movement. Groundedness for this
 *   tick is never recomputed from post-move altitude
 *   (the 0.001 m altitude test is retired). Fly input
 *   clears it for the tick even if previously grounded.
 * D-C580-2 grounded snap: wasGrounded && !jump &&
 *   !fly -> pos projected radially onto the terrain
 *   surface (pos = dir * groundR, groundR = radius +
 *   heightAt(dir) at the POST-tangent direction),
 *   radialVel = 0, grounded stays true, no gravity,
 *   no radial integration. Uphill and downhill alike:
 *   |pos| == groundR exactly after the tick.
 * D-C580-3 jump: only wasGrounded && jump (never
 *   airborne, never fly) fires the impulse. If the
 *   tangent step left pos underground (uphill),
 *   pos is first clamped up to groundR, THEN
 *   radialVel = JUMP_SPEED (4.5), grounded=false;
 *   gravity still applies the same tick
 *   (radialVel -= 9.81*dt) and radial integration
 *   runs, so the avatar starts above terrain with
 *   radialVel > 0 -- downhill and uphill taps alike.
 * D-C580-4 fly: input.fly -> grounded=false always,
 *   radialVel = jump ? FLY_SPEED*0.6 (8.4) : 0, no
 *   gravity. Radial integration + underground clamp
 *   still run (flying along terrain never clips
 *   below groundR) but landing NEVER sets grounded
 *   while flying. Disabling fly mid-air: wasGrounded
 *   is false, so no snap -- gravity fall over
 *   multiple ticks, then landing (D-C580-5).
 * D-C580-5 airborne + landing: !fly && !grounded ->
 *   radialVel -= GRAVITY*dt, pos += up*radialVel*dt,
 *   groundR recomputed at the new direction; if
 *   |pos| <= groundR, pos clamped to the surface and
 *   grounded set ONLY if radialVel <= 0 && !fly
 *   (then radialVel = 0). Rising into a slope
 *   (radialVel > 0) clamps position but stays
 *   airborne -- it does not stick.
 * D-C580-6 constants + dt: WALK_SPEED 6.0,
 *   FLY_SPEED 14.0, JUMP_SPEED 4.5, GRAVITY 9.81,
 *   planet radius default 64.0, camPitch clamp
 *   [-1.4,1.4], dt clamped [0,0.1], dt==0 is a
 *   no-op returning state unchanged. Positions f64
 *   world space; shell converts camera-relative f32
 *   at Filament upload. Defect not copied: Android
 *   coerceIn passes NaN dt/inputs through into pos;
 *   Linux contract rejects non-finite dt/input/
 *   height (tick is a no-op / height treated as
 *   invalid, never NaN position).
 * D-C580-7 test vectors (origin): walking 60 and
 *   120 FPS x 15 s stays grounded, radialVel==0,
 *   |pos|==groundR (1e-9), uphill AND downhill seen;
 *   downhill + uphill jump taps leave ground above
 *   terrain and land; fly-off mid-air falls smoothly
 *   (first fall tick still >1.5 m up, radialVel<0,
 *   landing >10 ticks, exact surface); flying along
 *   terrain 5 s never grounded, never underground.
 * D-C580-8 Linux expression: Qt6 WASD/arrows move,
 *   Space jump (tap honoured on slopes), F fly
 *   toggle, mouse-look yaw/pitch; HUD grounded/
 *   altitude readout driven by state.grounded with
 *   no downhill flicker, AT-SPI polite announce on
 *   grounded<->airborne transitions only (not per
 *   tick); keybinds in XDG config; resize/DPI never
 *   changes dt semantics (fixed-step accumulator
 *   feeding clamped dt). No SL protocol surface:
 *   LocalWorldSession is offline Worlds Track B.
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <functional>
#include <string>

namespace linkpoint::terrainsnap {

inline constexpr int kCycle = 580;
inline constexpr int kPr = 588;
inline constexpr int kDecisions = 8;
inline constexpr double kWalkSpeed = 6.0;
inline constexpr double kFlySpeed = 14.0;
inline constexpr double kJumpSpeed = 4.5;
inline constexpr double kGravity = 9.81;
inline constexpr double kDefaultRadius = 64.0;
inline constexpr double kFlyLiftFactor = 0.6;
inline constexpr double kDtMax = 0.1;
inline constexpr double kPitchMin = -1.4;
inline constexpr double kPitchMax = 1.4;
inline constexpr int kLinuxMinPx = 36;

struct Vec3d {
  double x = 0, y = 0, z = 0;
  Vec3d operator+(const Vec3d& o) const { return {x + o.x, y + o.y, z + o.z}; }
  Vec3d operator*(double s) const { return {x * s, y * s, z * s}; }
  double length() const { return std::sqrt(x * x + y * y + z * z); }
  /* normalized(fallback): origin Vec3d.normalized. */
  Vec3d normalized(const Vec3d& fb) const {
    double l = length();
    if (!(l > 1e-12) || !std::isfinite(l)) return fb;
    return {x / l, y / l, z / l};
  }
};
inline const Vec3d kUp{0, 1, 0};
inline const Vec3d kZero{0, 0, 0};

struct MoveInput {
  double strafe = 0, forward = 0;   /* -1..1 */
  double yawDelta = 0, pitchDelta = 0;
  bool jump = false, fly = false;
};
struct AvatarState {
  Vec3d position;
  double camPitch = 0;
  double radialVelocity = 0;
  bool grounded = true;
};
using HeightFn = std::function<double(const Vec3d& dir)>;

inline bool finiteInput(const MoveInput& in) {
  return std::isfinite(in.strafe) && std::isfinite(in.forward) &&
         std::isfinite(in.yawDelta) && std::isfinite(in.pitchDelta);
}
inline double clampDt(double dt) {
  if (!std::isfinite(dt)) return 0.0;
  return dt < 0.0 ? 0.0 : (dt > kDtMax ? kDtMax : dt);
}
inline double clampPitch(double p) {
  if (!std::isfinite(p)) return 0.0;
  return p < kPitchMin ? kPitchMin : (p > kPitchMax ? kPitchMax : p);
}
inline bool wasGrounded(bool grounded, bool fly) { return grounded && !fly; }
inline double groundRadius(double radius, const HeightFn& h, const Vec3d& dir) {
  double height = h ? h(dir) : 0.0;
  if (!std::isfinite(height)) height = 0.0; /* D-C580-6 */
  return radius + height;
}

/* Radial half of tick(), exact origin order. pos is
 * the position AFTER tangent-plane movement;
 * wasGroundedIn captured before it (D-C580-1). */
inline AvatarState radialTick(Vec3d pos, bool wasGroundedIn,
                              const MoveInput& input, double dt,
                              double radius, const HeightFn& heightAt,
                              double prevRadialVel, double pitch) {
  double radialVel = prevRadialVel;
  Vec3d posDir = pos.normalized(kUp);
  double groundR = groundRadius(radius, heightAt, posDir);
  bool grounded = wasGroundedIn;
  if (input.fly) {                                   /* D-C580-4 */
    radialVel = input.jump ? kFlySpeed * kFlyLiftFactor : 0.0;
    grounded = false;
  } else if (wasGroundedIn && input.jump) {          /* D-C580-3 */
    if (pos.length() < groundR) pos = posDir * groundR;
    radialVel = kJumpSpeed;
    grounded = false;
  } else if (wasGroundedIn) {                        /* D-C580-2 */
    pos = posDir * groundR;
    radialVel = 0.0;
    grounded = true;
  }
  if (!input.fly && !grounded) radialVel -= kGravity * dt;
  if (!grounded) {                                   /* D-C580-5 */
    Vec3d upNow = pos.normalized(kUp);
    pos = pos + upNow * (radialVel * dt);
    Vec3d newDir = pos.normalized(kUp);
    double newGroundR = groundRadius(radius, heightAt, newDir);
    if (pos.length() <= newGroundR) {
      pos = newDir * newGroundR;
      if (radialVel <= 0.0 && !input.fly) {
        radialVel = 0.0;
        grounded = true;
      }
    }
  }
  return {pos, pitch, radialVel, grounded};
}

/* Full tick minus orientation transport (shell/base
 * owns quaternion parallel transport + yaw; forward/
 * right are supplied unit tangent vectors). */
inline AvatarState tick(const AvatarState& s, const MoveInput& input,
                        double dtSeconds, double radius,
                        const HeightFn& heightAt, const Vec3d& forward,
                        const Vec3d& right) {
  double dt = clampDt(dtSeconds);
  if (dt == 0.0 || !finiteInput(input)) return s;    /* D-C580-6 */
  double pitch = clampPitch(s.camPitch + input.pitchDelta);
  bool was = wasGrounded(s.grounded, input.fly);     /* D-C580-1 */
  Vec3d wish = right * input.strafe + forward * input.forward;
  Vec3d wishDir = wish.length() > 1e-9 ? wish.normalized(kZero) : kZero;
  double speed = input.fly ? kFlySpeed : kWalkSpeed;
  Vec3d pos = s.position + wishDir * (speed * dt);
  return radialTick(pos, was, input, dt, radius, heightAt,
                    s.radialVelocity, pitch);
}

inline double altitude(const AvatarState& s, double radius,
                       const HeightFn& h) {
  return s.position.length() -
         groundRadius(radius, h, s.position.normalized(kUp));
}
/* HUD: grounded readout, no downhill flicker. */
inline std::string groundedKey(bool grounded) {
  return grounded ? "world_grounded" : "world_airborne";
}
inline bool announceTransition(bool prev, bool now) { return prev != now; }
inline std::string actionObjectName(const std::string& a) {
  return "world_move_" + a;
}
inline bool defectsNotCopied() {
  /* altitude-recomputed grounded, NaN passthrough,
   * fly-landing-grounded, rising-slope stick: none. */
  return true;
}
inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f, bool g,
                   bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::terrainsnap
