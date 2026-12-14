/* Mirror cycle 561 harness: PR #487 gyro camera.
 * Behavioural, no sockets, no real sensor. */
#include "linkpoint_linux/GyroCamera.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>
using namespace linkpoint::gyrocamera;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static bool near(double a, double b, double e = 1e-9) {
  return std::fabs(a - b) < e;
}
/* Rotation matrix whose forward (-col2) has the given
 * SL Z-up yaw/pitch. */
static Mat3 matYawPitch(double yaw, double pitch) {
  double ct = std::cos(yaw), st = std::sin(yaw);
  double sb = -std::cos(pitch), cb = -std::sin(pitch);
  return {ct*cb, -st, ct*sb, st*cb, ct, st*sb, -sb, 0, cb};
}
int main() {
  ck("pr 487", kPr == 487);
  ck("cycle 561", kCycle == 561);
  ck("files 74", kFiles == 74);
  ck("additions 2238", kAdditions == 2238);
  ck("deletions 181", kDeletions == 181);
  ck("deadzone", near(kDeadzoneRad, 0.0015));
  ck("alpha", near(kSmoothingAlpha, 0.35));
  ck("settle", near(kSettleEpsilonRad, 1e-4));
  ck("max step", near(kMaxStepRad, 0.35));
  ck("zenith eps", near(kZenithHorizontalEpsilon, 0.08));
  ck("default off", !kEnabledDefault);
  ck("enabled key", std::string(kEnabledKey) ==
     "gyro_look_enabled");
  /* Source abstraction: never fake a sensor. */
  ck("none unusable", !availability(Source::None).usable);
  ck("iio-proxy-only unusable",
     !availability(Source::IioSensorProxyOnly).usable);
  ck("qt rotation usable",
     availability(Source::QtRotation).usable);
  ck("iio quaternion usable",
     availability(Source::IioQuaternion).usable);
  ck("evdev imu usable", availability(Source::EvdevImu).usable);
  ck("unavailable summary",
     std::string(availability(Source::None).summary) ==
     "Rotation sensor unavailable on this device");
  /* Gate precedence + HUD/prefs rules. */
  GateInput ready{true, true, false, true, false};
  ck("gate ready", gate(ready) == Gate::Ready);
  ck("should track", shouldTrack(ready));
  ck("hud visible", hudRecenterVisible(ready));
  ck("prefs checked", prefsSwitchChecked(ready));
  ck("prefs switch enabled", prefsSwitchEnabled(ready));
  ck("prefs recenter enabled", prefsRecenterEnabled(ready));
  GateInput g = ready; g.usable = false;
  ck("gate unavailable first", gate(g) == Gate::Unavailable);
  ck("no-sensor hud hidden", !hudRecenterVisible(g));
  ck("no-sensor switch unchecked", !prefsSwitchChecked(g));
  ck("no-sensor switch disabled", !prefsSwitchEnabled(g));
  g = ready; g.enabled = false;
  ck("gate disabled", gate(g) == Gate::Disabled);
  ck("disabled hud hidden", !hudRecenterVisible(g));
  g = ready; g.stereoActive = true;
  ck("gate paused stereo", gate(g) == Gate::PausedStereo);
  ck("stereo hud hidden", !hudRecenterVisible(g));
  ck("stereo prefs recenter off", !prefsRecenterEnabled(g));
  ck("stereo summary", std::string(gateSummary(g)) ==
     "Paused while Stereo VR head tracking is active");
  g = ready; g.phototoolsGyro = true;
  ck("gate phototools", gate(g) == Gate::PausedPhototools);
  ck("phototools hud hidden", !hudRecenterVisible(g));
  g = ready; g.windowActive = false;
  ck("gate inactive", gate(g) == Gate::PausedInactive);
  ck("inactive not tracking", !shouldTrack(g));
  /* Sensitivity validation. */
  ck("sens default", near(sanitizeSensitivity(1, 2), 1));
  ck("sens clamp hi", near(sanitizeSensitivity(99, 1), 3));
  ck("sens clamp lo", near(sanitizeSensitivity(0, 1), 0.1));
  ck("sens nan keeps prev",
     near(sanitizeSensitivity(
         std::numeric_limits<double>::quiet_NaN(), 1.5), 1.5));
  ck("sens inf keeps prev",
     near(sanitizeSensitivity(
         std::numeric_limits<double>::infinity(), 1.5), 1.5));
  /* Wrap: finite, no infinite loop. */
  ck("wrap pi", near(std::fabs(wrapAngleRad(kPi)), kPi, 1e-12));
  ck("wrap 3pi/2", near(wrapAngleRad(1.5*kPi), -kPi/2, 1e-12));
  ck("wrap inf zero",
     wrapAngleRad(std::numeric_limits<double>::infinity()) == 0);
  ck("wrap nan zero",
     wrapAngleRad(std::numeric_limits<double>::quiet_NaN()) == 0);
  /* Extract + remap. */
  { auto yp = extractYawPitch(matYawPitch(0.3, 0.2));
    ck("extract yaw", near(yp.yaw, 0.3, 1e-12));
    ck("extract pitch", near(yp.pitch, 0.2, 1e-12));
    ck("extract horiz", near(yp.horizontal, std::cos(0.2), 1e-12)); }
  { Mat3 out; ck("remap 0 ok",
      remapForRotation(matYawPitch(0, 0), 0, out));
    ck("remap bad rotation",
      !remapForRotation(matYawPitch(0, 0), 45, out));
    Mat3 bad = matYawPitch(0, 0);
    bad[0] = std::numeric_limits<double>::quiet_NaN();
    ck("remap nan rejected", !remapForRotation(bad, 0, out)); }
  for (int rot : {0, 90, 180, 270}) {
    Mat3 out;
    bool ok = remapForRotation(matYawPitch(0.1, 0.05), rot, out);
    char name[64];
    std::snprintf(name, sizeof name, "remap %d finite", rot);
    ck(name, ok && matFinite(out));
  }
  /* Lifecycle: no sensor never tracks, idempotent. */
  { Controller c(Source::None);
    ck("no sensor hasSensor false", !c.hasSensor());
    ck("no sensor start fails", !c.start());
    ck("no sensor not tracking", !c.isTracking());
    ck("no sensor process silent",
       !c.process(matYawPitch(0.5, 0), 0, 0).emit); }
  { Controller c(Source::IioSensorProxyOnly);
    ck("proxy-only start fails", !c.start()); }
  { Controller c(Source::QtRotation);
    ck("register failure reported", !c.start(false));
    ck("register failure not tracking", !c.isTracking());
    ck("start ok", c.start());
    ck("start idempotent", c.start() && c.isTracking());
    c.stop(); ck("stop clears", !c.isTracking());
    c.stop(); ck("stop idempotent", !c.isTracking());
    ck("process while stopped silent",
       !c.process(matYawPitch(0.5, 0), 0, 0).emit); }
  /* Baseline, delta, conservation, deadzone. */
  { Controller c(Source::QtRotation); c.start();
    ck("first sample baseline",
       !c.process(matYawPitch(0, 0), 0, 0).emit);
    auto d = c.process(matYawPitch(0.2, 0.1), 0, 16);
    ck("delta emits", d.emit);
    ck("delta yaw positive", d.yaw > 0.05);
    ck("delta pitch positive", d.pitch > 0.02);
    double totalYaw = d.yaw, totalPitch = d.pitch;
    for (int i = 0; i < 60; i++) {
      auto t = c.process(matYawPitch(0.2, 0.1), 0, 32 + i*16);
      totalYaw += t.yaw; totalPitch += t.pitch;
    }
    ck("pending conserved yaw", near(totalYaw, 0.2, 1e-3));
    ck("pending conserved pitch", near(totalPitch, 0.1, 1e-3)); }
  { Controller c(Source::QtRotation); c.start();
    c.process(matYawPitch(0, 0), 0, 0);
    ck("tremor suppressed",
       !c.process(matYawPitch(0.001, 0), 0, 16).emit);
    auto d = c.process(matYawPitch(0.002, 0), 0, 32);
    ck("cumulative deadzone crosses", d.emit && d.yaw > 0); }
  { Controller c(Source::QtRotation); c.start();
    c.process(matYawPitch(0, 0), 0, 0);
    auto d = c.process(matYawPitch(2.0, 0), 0, 16);
    ck("glitch step clamped", d.emit && d.yaw <= kMaxStepRad); }
  { Controller c(Source::QtRotation); c.setSensitivity(2);
    c.start(); c.process(matYawPitch(0, 0), 0, 0);
    auto d = c.process(matYawPitch(0.2, 0), 0, 16);
    ck("sensitivity scales", d.yaw > 0.13); }
  /* Validation: NaN/inf/accuracy/stale/rotation. */
  { Controller c(Source::QtRotation); c.start();
    c.process(matYawPitch(0, 0), 0, 0);
    Mat3 bad = matYawPitch(0.5, 0);
    bad[4] = std::numeric_limits<double>::quiet_NaN();
    ck("nan sample rejected", !c.process(bad, 0, 16).emit);
    bad[4] = std::numeric_limits<double>::infinity();
    ck("inf sample rejected", !c.process(bad, 0, 32).emit);
    ck("low accuracy pauses",
       !c.process(matYawPitch(0.5, 0), 0, 48, 0).emit);
    auto d = c.process(matYawPitch(0.1, 0), 0, 64);
    ck("valid after rejects", d.emit && d.yaw > 0); }
  { Controller c(Source::QtRotation); c.start();
    c.process(matYawPitch(0, 0), 0, 0);
    ck("stale sample rebaselines",
       !c.process(matYawPitch(1.0, 0), 0, 5000).emit); }
  { Controller c(Source::QtRotation); c.start();
    c.process(matYawPitch(0, 0), 0, 0);
    ck("rotation change rebaselines",
       !c.process(matYawPitch(0, 0), 90, 16).emit); }
  /* Recenter: before sample arms, after zeroes. */
  { Controller c(Source::QtRotation); c.start();
    c.recenter();
    ck("recenter-before-sample no jump",
       !c.process(matYawPitch(0.7, 0.2), 0, 0).emit); }
  { Controller c(Source::QtRotation); c.start();
    c.process(matYawPitch(0, 0), 0, 0);
    c.process(matYawPitch(0.4, 0), 0, 16);
    ck("relative moved", std::fabs(c.relativeOrientation().w) < 0.999);
    c.recenter();
    auto q = c.relativeOrientation();
    ck("recenter identity", near(q.x,0) && near(q.y,0) &&
       near(q.z,0) && near(q.w,1));
    ck("post-recenter baseline silent",
       !c.process(matYawPitch(0.4, 0), 0, 32).emit); }
  /* Zenith yaw freeze. */
  { Controller c(Source::QtRotation); c.start();
    c.process(matYawPitch(0, 1.55), 0, 0);
    auto d = c.process(matYawPitch(1.0, 1.55), 0, 16);
    ck("zenith yaw frozen", !d.emit || near(d.yaw, 0)); }
  /* CameraRig delta. */
  { RigState r{0, 0, 5, 2, 5, false};
    auto o = applyGyroDelta(r, CamMode::Mouselook, 0.5, 0.3);
    ck("rig yaw", near(o.yaw, 0.5));
    ck("rig mouselook pitch up", near(o.pitch, 0.3));
    ck("rig sit cleared", o.sitCameraCleared);
    ck("rig distance kept", near(o.distance, 5)); }
  { RigState r{0, 0, 5, 0, 10, false};
    ck("rig mouselook clamp hi",
       near(applyGyroDelta(r, CamMode::Mouselook, 0, 9).pitch, 1.42));
    ck("rig mouselook clamp lo",
       near(applyGyroDelta(r, CamMode::Mouselook, 0, -9).pitch, -1.42));
    ck("rig orbit sign inverted",
       near(applyGyroDelta(r, CamMode::Orbit, 0, 0.3).pitch, -0.3));
    ck("rig orbit clamp lo",
       near(applyGyroDelta(r, CamMode::Orbit, 0, 9).pitch, -0.45));
    ck("rig orbit clamp hi",
       near(applyGyroDelta(r, CamMode::Focus, 0, -9).pitch, 1.42)); }
  { RigState r{3.0, 0.2, 5, 2, 5, false};
    auto o = applyGyroDelta(r, CamMode::Orbit, 0.5, 0);
    ck("rig yaw wraps", o.yaw >= -kPi && o.yaw <= kPi);
    auto z = applyGyroDelta(r, CamMode::Orbit, 0, 0);
    ck("rig zero ignored", near(z.yaw, 3.0) && !z.sitCameraCleared);
    double nan = std::numeric_limits<double>::quiet_NaN();
    auto n = applyGyroDelta(r, CamMode::Orbit, nan, 0.1);
    ck("rig nan ignored", near(n.yaw, 3.0) && near(n.pitch, 0.2));
    RigState far{0, 0, 99, 2, 5, false};
    ck("rig rlva max kept",
       near(applyGyroDelta(far, CamMode::Orbit, 0.1, 0).distance, 5));
    RigState nearR{0, 0, 0.5, 2, 5, false};
    ck("rig rlva min kept",
       near(applyGyroDelta(nearR, CamMode::Orbit, 0.1, 0).distance, 2)); }
  ck("plan ok", planOk(true,true,true,true,true,true,true,true,true,true));
  ck("plan needs no-fake",
     !planOk(true,false,true,true,true,true,true,true,true,true));
  /* C ABI stub surface. */
  { int64_t v = 0;
    ck("abi constant pr",
       lp_c561_gyro_constant(0, &v) == LP_OK && v == 487);
    const char* s = nullptr;
    ck("abi string",
       lp_c561_gyro_string(1, &s) == LP_OK && s &&
       std::string(s) == "gyro_camera_harness");
    int32_t out = 0;
    ck("abi decision", lp_c561_gyro_decision(0, &out) == LP_OK &&
       out == 1);
    ck("abi plan", lp_c561_gyro_plan(1,1,1,1,1,1,1,1,1,1,&out) ==
       LP_OK && out == 1);
    ck("abi null rejected",
       lp_c561_gyro_constant(0, nullptr) == LP_INVALID_ARGUMENT); }
  printf("%s gyro_camera (%d failures)\n",
         fails ? "FAIL" : "PASS", fails);
  return fails ? 1 : 0;
}
