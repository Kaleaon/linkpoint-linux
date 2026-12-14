/* GyroCamera.h -- mirror cycle 561 (Linux).
 * Target: Android PR #487 "Add dedicated handheld
 * GyroCameraController with HUD recenter", merge
 * 4d6b86a5ef6d717b5b34014e34e2fb1596a3f75e, 74 files
 * +2238/-181 exact via PAT gh.py pulls/487+files
 * ?per_page=100 GH_LIMIT=1000000 uppercase. Core:
 * GyroCameraController.kt (+388) + test (+286),
 * CameraRig.applyGyroDelta (+18) + test (+95),
 * QuickPrefsDrawer camera-motion section, WorldScreen
 * HUD recenter chip + lifecycle gating, prefs
 * handheld_gyro_enabled default OFF. Remainder (i18n
 * churn, Map remember, Outfits plurals, unrelated test
 * churn) not mirrored.
 *
 * Android semantics (exact): TYPE_GAME_ROTATION_VECTOR
 * else TYPE_ROTATION_VECTOR at SENSOR_DELAY_GAME;
 * display-rotation axis remap; reference quaternion +
 * relativeOrientation; yaw=atan2(-R[5],-R[2]),
 * pitch=asin(clamp(-R[8])) (SL Z-up, forward -R col2);
 * deadzone 0.0015 rad, smoothing alpha 0.35, settle
 * 1e-4, max step 0.35 rad/sample, zenith horiz<0.08
 * freezes yaw; first sample + rotation change +
 * recenter re-baseline with no delta; tracking only
 * when active && enabled && !stereo && RESUMED, stop
 * on pause/stop/dispose, idempotent start/stop, no
 * sensor never registers; HUD chip only enabled &&
 * !stereo && hasSensor && !phototools-gyro-active;
 * prefs switch checked=enabled&&hasSensor, enabled=
 * hasSensor, summary unavailable/paused-stereo/tilt;
 * recenter chip in prefs enabled=enabled&&!stereo.
 * CameraRig.applyGyroDelta: non-finite/zero ignored,
 * clearSitCamera, yaw wrap, pitch sign + in MOUSELOOK
 * else -, pitch clamp [-1.42,1.42] mouselook /
 * [-0.45,1.42] else, clampDistance (RLVa limits kept).
 *
 * Linux translation (desktop parameters, never a
 * copy): most desktops have NO gyro. Input-source
 * abstraction only: QtSensors QRotationSensor or a
 * raw IIO device exposing a quaternion/rotation
 * matrix is usable; iio-sensor-proxy alone exposes
 * coarse orientation/accelerometer/compass, NOT a
 * rotation vector, so it is reported unavailable --
 * never fake a sensor, never synthesise deltas from
 * mouse/keyboard. Sensitivity pref (Android has
 * none; desktop/tablet/convertible need it), XDG
 * keys gyro_look_enabled (default off) +
 * gyro_look_sensitivity. Window focus replaces
 * RESUMED; monitor/tablet rotation replaces display
 * rotation. Qt6 wiring + base linux .so U-66 pending
 * -- contract-only, labelled.
 *
 * Defects not copied: (a) Android never validates
 * matrix finiteness -- NaN reaches matrixToQuat and
 * wrapAngleRad(inf) loops forever; here non-finite
 * samples are rejected whole, wrap is fmod-based.
 * (b) Smoothing the delta and re-emitting it each
 * sample replays a decaying tail, overshooting the
 * real rotation; here pending-angle conservation
 * emits alpha*pending and carries the rest, total
 * conserved. (c) Deadzone discards slow cumulative
 * motion forever; here sub-deadzone motion
 * accumulates until it crosses. (d) recenter()
 * before any sample inverses identity, so the first
 * real pose jumps; here it arms a pending recenter.
 * (e) Registration failure / accuracy loss are
 * silent; here start() reports failure and accuracy
 * < low pauses emission. (f) No sensitivity, no
 * rate/staleness guard; here bounded sensitivity
 * and stale samples re-baseline. */
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
namespace linkpoint::gyrocamera {
inline constexpr int kPr = 487, kCycle = 561;
inline constexpr int kFiles = 74, kAdditions = 2238;
inline constexpr int kDeletions = 181;
inline constexpr double kDeadzoneRad = 0.0015;
inline constexpr double kSmoothingAlpha = 0.35;
inline constexpr double kSettleEpsilonRad = 1e-4;
inline constexpr double kMaxStepRad = 0.35;
inline constexpr double kZenithHorizontalEpsilon = 0.08;
inline constexpr double kPi = 3.141592653589793;
inline constexpr double kSensitivityDefault = 1.0;
inline constexpr double kSensitivityMin = 0.1;
inline constexpr double kSensitivityMax = 3.0;
inline constexpr int64_t kStaleSampleMs = 1000;
inline constexpr const char* kEnabledKey = "gyro_look_enabled";
inline constexpr const char* kSensitivityKey =
    "gyro_look_sensitivity";
inline constexpr bool kEnabledDefault = false;

inline bool finite(double v) { return std::isfinite(v); }
inline double clampd(double v, double lo, double hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}
/* fmod wrap to [-pi,pi]; non-finite -> 0 (never loop). */
inline double wrapAngleRad(double a) {
  if (!finite(a)) return 0.0;
  double r = std::fmod(a + kPi, 2.0 * kPi);
  if (r < 0) r += 2.0 * kPi;
  return r - kPi;
}
/* Invalid sensitivity keeps the previous value. */
inline double sanitizeSensitivity(double v, double prev) {
  if (!finite(v)) return prev;
  return clampd(v, kSensitivityMin, kSensitivityMax);
}

enum class Source { None, QtRotation, IioQuaternion,
                    IioSensorProxyOnly, EvdevImu };
struct Availability { bool usable; Source source;
                      const char* summary; };
/* Only a true rotation-vector/quaternion source is
 * usable. iio-sensor-proxy orientation-only is not. */
inline Availability availability(Source s) {
  switch (s) {
    case Source::QtRotation:
    case Source::IioQuaternion:
    case Source::EvdevImu:
      return {true, s, "Tilt device to look around"};
    case Source::IioSensorProxyOnly:
      return {false, s,
              "Rotation sensor unavailable on this device"};
    default:
      return {false, Source::None,
              "Rotation sensor unavailable on this device"};
  }
}

enum class Gate { Ready, Disabled, Unavailable,
                  PausedStereo, PausedInactive,
                  PausedPhototools };
struct GateInput { bool enabled, usable, stereoActive;
                   bool windowActive, phototoolsGyro; };
inline Gate gate(const GateInput& g) {
  if (!g.usable) return Gate::Unavailable;
  if (!g.enabled) return Gate::Disabled;
  if (g.stereoActive) return Gate::PausedStereo;
  if (g.phototoolsGyro) return Gate::PausedPhototools;
  if (!g.windowActive) return Gate::PausedInactive;
  return Gate::Ready;
}
inline bool shouldTrack(const GateInput& g) {
  return gate(g) == Gate::Ready;
}
inline const char* gateSummary(const GateInput& g) {
  switch (gate(g)) {
    case Gate::Unavailable:
      return "Rotation sensor unavailable on this device";
    case Gate::PausedStereo:
      return "Paused while Stereo VR head tracking is active";
    case Gate::PausedPhototools:
      return "Paused while Phototools gyro viewfinder is active";
    case Gate::PausedInactive:
      return "Paused while the window is inactive";
    case Gate::Disabled:
      return "Tilt device to look around";
    default: return "Tilt device to look around";
  }
}
/* HUD chip mirrors Android exactly; prefs switch and
 * prefs recenter follow QuickPrefsDrawer rules. */
inline bool hudRecenterVisible(const GateInput& g) {
  return g.enabled && !g.stereoActive && g.usable &&
         !g.phototoolsGyro;
}
inline bool prefsSwitchChecked(const GateInput& g) {
  return g.enabled && g.usable;
}
inline bool prefsSwitchEnabled(const GateInput& g) {
  return g.usable;
}
inline bool prefsRecenterEnabled(const GateInput& g) {
  return g.enabled && !g.stereoActive && g.usable;
}

struct Quat { double x, y, z, w; };
inline Quat quatNormalize(Quat q) {
  double n = std::sqrt(q.x*q.x + q.y*q.y + q.z*q.z + q.w*q.w);
  if (!finite(n) || n < 1e-12) return {0, 0, 0, 1};
  return {q.x/n, q.y/n, q.z/n, q.w/n};
}
inline Quat quatInverse(Quat q) {
  q = quatNormalize(q); return {-q.x, -q.y, -q.z, q.w};
}
inline Quat quatMul(Quat a, Quat b) {
  return quatNormalize({
    a.w*b.x + a.x*b.w + a.y*b.z - a.z*b.y,
    a.w*b.y - a.x*b.z + a.y*b.w + a.z*b.x,
    a.w*b.z + a.x*b.y - a.y*b.x + a.z*b.w,
    a.w*b.w - a.x*b.x - a.y*b.y - a.z*b.z});
}
using Mat3 = std::array<double, 9>;
inline bool matFinite(const Mat3& m) {
  for (double v : m) if (!finite(v)) return false;
  return true;
}
inline Quat matrixToQuat(const Mat3& m) {
  if (!matFinite(m)) return {0, 0, 0, 1};
  double tr = m[0] + m[4] + m[8];
  Quat q;
  if (tr > 0) {
    double s = std::sqrt(tr + 1.0) * 2.0;
    q = {(m[7]-m[5])/s, (m[2]-m[6])/s, (m[3]-m[1])/s, 0.25*s};
  } else if (m[0] > m[4] && m[0] > m[8]) {
    double s = std::sqrt(1.0 + m[0] - m[4] - m[8]) * 2.0;
    q = {0.25*s, (m[1]+m[3])/s, (m[2]+m[6])/s, (m[7]-m[5])/s};
  } else if (m[4] > m[8]) {
    double s = std::sqrt(1.0 + m[4] - m[0] - m[8]) * 2.0;
    q = {(m[1]+m[3])/s, 0.25*s, (m[5]+m[7])/s, (m[2]-m[6])/s};
  } else {
    double s = std::sqrt(1.0 + m[8] - m[0] - m[4]) * 2.0;
    q = {(m[2]+m[6])/s, (m[5]+m[7])/s, 0.25*s, (m[3]-m[1])/s};
  }
  return quatNormalize(q);
}
/* Axis remap for monitor rotation 0/90/180/270,
 * same pairs as Android axesForDisplayRotation. */
inline bool remapForRotation(const Mat3& in, int rotationDeg,
                             Mat3& out) {
  if (!matFinite(in)) return false;
  int ax, ay; /* signed 1..3 */
  switch (((rotationDeg % 360) + 360) % 360) {
    case 90:  ax = 2;  ay = -1; break;
    case 180: ax = -1; ay = -2; break;
    case 270: ax = -2; ay = 1;  break;
    case 0:   ax = 1;  ay = 2;  break;
    default: return false;
  }
  int xa = ax < 0 ? -ax : ax, ya = ay < 0 ? -ay : ay;
  int za = 6 - xa - ya;
  double xs = ax < 0 ? -1 : 1, ys = ay < 0 ? -1 : 1;
  double cyclic = ((xa % 3) + 1 == ya) ? 1 : -1;
  double zs = xs * ys * cyclic;
  int col[3] = {xa - 1, ya - 1, za - 1};
  double sign[3] = {xs, ys, zs};
  Mat3 tmp{};
  for (int r = 0; r < 3; r++)
    for (int c = 0; c < 3; c++)
      tmp[r*3 + col[c]] = in[r*3 + c] * sign[c];
  out = tmp; return true;
}
struct YawPitch { double yaw, pitch, horizontal; };
inline YawPitch extractYawPitch(const Mat3& m) {
  double fx = -m[2], fy = -m[5], fz = -m[8];
  return {std::atan2(fy, fx),
          std::asin(clampd(fz, -1.0, 1.0)),
          std::hypot(fx, fy)};
}

struct Delta { bool emit; double yaw, pitch; };
class Controller {
 public:
  explicit Controller(Source s) : avail_(availability(s)) {}
  bool hasSensor() const { return avail_.usable; }
  bool isTracking() const { return tracking_; }
  Quat relativeOrientation() const { return relative_; }
  double sensitivity() const { return sensitivity_; }
  void setSensitivity(double v) {
    sensitivity_ = sanitizeSensitivity(v, sensitivity_);
  }
  /* registerOk=false models a failed QtSensors/IIO
   * registration: reported, never silently tracking. */
  bool start(bool registerOk = true) {
    if (tracking_) return true;
    if (!avail_.usable || !registerOk) return false;
    resetBaseline(); tracking_ = true; return true;
  }
  void stop() {
    if (!tracking_) return;
    tracking_ = false; resetBaseline();
  }
  void recenter() {
    if (!haveSample_) { recenterPending_ = true; return; }
    refInv_ = quatInverse(lastQuat_);
    relative_ = {0, 0, 0, 1};
    haveLast_ = false; clearPending();
  }
  /* accuracy: 0 unreliable .. 3 high; <1 pauses. */
  Delta process(const Mat3& raw, int rotationDeg,
                int64_t nowMs, int accuracy = 3) {
    if (!tracking_ || accuracy < 1) return {false, 0, 0};
    Mat3 m;
    if (!remapForRotation(raw, rotationDeg, m))
      return {false, 0, 0};
    bool stale = haveSample_ && nowMs >= 0 &&
                 lastMs_ >= 0 && nowMs - lastMs_ > kStaleSampleMs;
    lastMs_ = nowMs;
    Quat cur = matrixToQuat(m);
    lastQuat_ = cur; haveSample_ = true;
    if (recenterPending_ || stale ||
        rotationDeg != lastRotation_) {
      recenterPending_ = false;
      lastRotation_ = rotationDeg;
      refInv_ = quatInverse(cur);
      relative_ = {0, 0, 0, 1};
      haveLast_ = false; clearPending();
      auto yp = extractYawPitch(m);
      lastYaw_ = yp.yaw; lastPitch_ = yp.pitch;
      haveLast_ = true;
      return {false, 0, 0};
    }
    relative_ = quatMul(refInv_, cur);
    auto yp = extractYawPitch(m);
    if (!haveLast_) {
      lastYaw_ = yp.yaw; lastPitch_ = yp.pitch;
      haveLast_ = true; return {false, 0, 0};
    }
    double rawYaw = yp.horizontal < kZenithHorizontalEpsilon
        ? 0.0 : wrapAngleRad(yp.yaw - lastYaw_);
    double rawPitch = clampd(yp.pitch - lastPitch_, -kPi, kPi);
    lastYaw_ = yp.yaw; lastPitch_ = yp.pitch;
    accYaw_ += rawYaw; accPitch_ += rawPitch;
    double dzYaw = 0, dzPitch = 0;
    if (std::fabs(accYaw_) >= kDeadzoneRad) {
      dzYaw = accYaw_; accYaw_ = 0;
    }
    if (std::fabs(accPitch_) >= kDeadzoneRad) {
      dzPitch = accPitch_; accPitch_ = 0;
    }
    pendingYaw_ += dzYaw; pendingPitch_ += dzPitch;
    double emitYaw = takePending(pendingYaw_);
    double emitPitch = takePending(pendingPitch_);
    emitYaw = clampd(emitYaw, -kMaxStepRad, kMaxStepRad) *
              sensitivity_;
    emitPitch = clampd(emitPitch, -kMaxStepRad, kMaxStepRad) *
                sensitivity_;
    if (emitYaw == 0.0 && emitPitch == 0.0)
      return {false, 0, 0};
    return {true, emitYaw, emitPitch};
  }
 private:
  double takePending(double& pending) {
    if (std::fabs(pending) < kSettleEpsilonRad) {
      double v = pending; pending = 0; return v;
    }
    double emit = kSmoothingAlpha * pending;
    pending -= emit;
    if (std::fabs(pending) < kSettleEpsilonRad) {
      emit += pending; pending = 0;
    }
    return emit;
  }
  void clearPending() {
    accYaw_ = accPitch_ = pendingYaw_ = pendingPitch_ = 0;
  }
  void resetBaseline() {
    refInv_ = {0, 0, 0, 1}; lastQuat_ = {0, 0, 0, 1};
    relative_ = {0, 0, 0, 1};
    haveLast_ = false; haveSample_ = false;
    recenterPending_ = false; lastRotation_ = -1;
    lastMs_ = -1; clearPending();
  }
  Availability avail_;
  bool tracking_ = false, haveLast_ = false;
  bool haveSample_ = false, recenterPending_ = false;
  double sensitivity_ = kSensitivityDefault;
  double lastYaw_ = 0, lastPitch_ = 0;
  double accYaw_ = 0, accPitch_ = 0;
  double pendingYaw_ = 0, pendingPitch_ = 0;
  int lastRotation_ = -1;
  int64_t lastMs_ = -1;
  Quat refInv_{0, 0, 0, 1}, lastQuat_{0, 0, 0, 1};
  Quat relative_{0, 0, 0, 1};
};

/* CameraRig.applyGyroDelta, pure. */
enum class CamMode { Mouselook, Orbit, Focus, FreePan };
struct RigState { double yaw, pitch, distance;
                  double minDistance, maxDistance;
                  bool sitCameraCleared; };
inline RigState applyGyroDelta(RigState r, CamMode mode,
                               double dYaw, double dPitch) {
  if (!finite(dYaw) || !finite(dPitch)) return r;
  if (dYaw == 0.0 && dPitch == 0.0) return r;
  r.sitCameraCleared = true;
  r.yaw = wrapAngleRad(r.yaw + dYaw);
  double signedPitch = mode == CamMode::Mouselook ? dPitch
                                                  : -dPitch;
  double minPitch = mode == CamMode::Mouselook ? -1.42 : -0.45;
  r.pitch = clampd(r.pitch + signedPitch, minPitch, 1.42);
  double lo = finite(r.minDistance) ? r.minDistance : 0.0;
  double hi = finite(r.maxDistance) && r.maxDistance >= lo
                  ? r.maxDistance : lo;
  r.distance = clampd(r.distance, lo, hi);
  return r;
}

inline bool planOk(bool sourceAbstraction, bool noFakeSensor,
                   bool validatedSamples, bool recenter,
                   bool hudGate, bool sensitivityPref,
                   bool rigDelta, bool lifecycleGate,
                   bool qtWiringLabelled, bool baseSoLabelled) {
  return sourceAbstraction && noFakeSensor &&
         validatedSamples && recenter && hudGate &&
         sensitivityPref && rigDelta && lifecycleGate &&
         qtWiringLabelled && baseSoLabelled;
}
}  // namespace linkpoint::gyrocamera
