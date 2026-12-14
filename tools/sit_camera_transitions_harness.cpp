/* Mirror cycle 549 harness: PR #403 sit-camera
 * transition clearing. Behavioural, no sockets. */
#include "linkpoint_linux/SitCameraTransitions.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
using namespace linkpoint::sitcamtrans;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static bool near(double a, double b) {
  return std::fabs(a - b) < 1e-4;
}
static Rig seated() {
  Rig r;
  r.applySitCamera({0, 10, 4}, {0, 2, 1}, false);
  r.updateSitFrame(Vec3{140, 132, 26},
                   linkpoint::parentframe::aroundZ(kPi / 2));
  return r;
}
static bool matchesFresh(Rig& r) {
  Rig fresh;
  fresh.mode = r.mode; fresh.yaw = r.yaw;
  fresh.pitch = r.pitch; fresh.distance = r.distance;
  fresh.fovDegrees = r.fovDegrees;
  fresh.rollDegrees = r.rollDegrees;
  fresh.focusTarget = r.focusTarget;
  fresh.freeOffset = r.freeOffset;
  auto a = r.resolveMono({128, 128, 25});
  auto e = fresh.resolveMono({128, 128, 25});
  return near(a.eye.x, e.eye.x) && near(a.eye.y, e.eye.y) &&
         near(a.eye.z, e.eye.z) &&
         near(a.center.x, e.center.x) &&
         near(a.center.y, e.center.y) &&
         near(a.center.z, e.center.z);
}
int main() {
  ck("pr shape", kPrNumber == 403 && kPrFiles == 2 &&
                     kPrAdd == 160 && kPrDel == 0);
  ck("merge sha", std::strcmp(kMergeSha,
      "dfc728a056209ccd0f0655f4356333503387ab37") == 0);
  ck("head sha", std::strcmp(kHeadSha,
      "5b657651155cdb7504b6589c9b59d7c0c5cc7109") == 0);
  ck("base sha", std::strcmp(kBaseSha,
      "aaf71c4159af414b2926d3260ed380963ca9763c") == 0);
  ck("defects 8 transitions 9", kDefectCount == 8 &&
      kTransitionCount == 9);
  ck("constants", kMinDistance == 1.2 && kMaxDistance == 64 &&
      kFocusMaxDistance == 48 && kDefaultDistance == 7.5 &&
      near(kDefaultPitch, 0.32));
  ck("labels", std::string(modeLabel(Mode::Orbit)) ==
      "Follow" && std::string(modeLabel(Mode::Focus)) ==
      "Free Orbit" &&
      std::string(modeLabel(Mode::FreePan)) == "Camera Pan");
  ck("couples", couplesAvatarHeading(Mode::Orbit) &&
      couplesAvatarHeading(Mode::Mouselook) &&
      !couplesAvatarHeading(Mode::Focus) &&
      !couplesAvatarHeading(Mode::FreePan));
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1) &&
                    !planOk(1,1,1,1,1,1,1,1,1,0));
  /* seated rig really resolves sit pose */
  { Rig r = seated();
    ck("seated armed", r.sitArmed() && !r.sitCleared());
    auto p = r.resolveMono({128, 128, 25});
    ck("sit eye seat frame", near(p.eye.x, 130) &&
        near(p.eye.y, 132) && near(p.eye.z, 30));
    ck("sit center seat frame", near(p.center.x, 138) &&
        near(p.center.y, 132) && near(p.center.z, 27)); }
  /* nine transitions, Android test vector */
  { Rig r = seated(); ck("follow ok",
      r.enterMovementFollow(0.5));
    ck("follow mode+clear", r.mode == Mode::Orbit &&
        r.sitCleared() && near(r.yaw, 0.5));
    ck("follow fresh pose", matchesFresh(r)); }
  { Rig r = seated(); r.toggleMouselook(0.4);
    ck("mouselook enter clear", r.mode == Mode::Mouselook &&
        r.sitCleared());
    r.toggleMouselook(0.4);
    ck("mouselook exit clear", r.mode == Mode::Orbit &&
        r.sitCleared() && matchesFresh(r)); }
  { Rig r = seated(); r.mode = Mode::Mouselook;
    r.toggleMouselook();
    ck("mouselook direct exit", r.mode == Mode::Orbit &&
        r.sitCleared() && matchesFresh(r)); }
  { Rig r = seated(); r.cycleMode(0.3);
    ck("cycle orbit-focus", r.mode == Mode::Focus &&
        r.sitCleared());
    r.cycleMode(0.3);
    ck("cycle focus-pan", r.mode == Mode::FreePan);
    r.cycleMode(0.3);
    ck("cycle pan-mouselook", r.mode == Mode::Mouselook);
    r.cycleMode(0.3);
    ck("cycle mouselook-orbit", r.mode == Mode::Orbit &&
        r.sitCleared() && matchesFresh(r)); }
  for (Preset p : {Preset::Behind, Preset::Shoulder,
                   Preset::Front}) {
    Rig r = seated(); r.snapToPreset(p, 0.8);
    ck("preset clears", r.sitCleared() && matchesFresh(r)); }
  { Rig r = seated(); r.snapToPreset(Preset::Shoulder, 0.8);
    ck("shoulder coupled", r.mode == Mode::Orbit &&
        near(r.lockedYawOffset, 0.24) && near(r.yaw, 1.04) &&
        near(r.distance, 3.2)); }
  { Rig r = seated(); r.snapToPreset(Preset::Front, 0.8);
    ck("front decoupled", r.mode == Mode::Focus &&
        r.lockedYawOffset == 0); }
  { Rig r = seated();
    r.snapToCustomAngle({0.2, 0.35, 6.0, false}, 0.6);
    ck("custom coupled clears", r.sitCleared() &&
        r.mode == Mode::Orbit && near(r.lockedYawOffset, 0.2) &&
        matchesFresh(r)); }
  { Rig r = seated();
    r.snapToCustomAngle({1.1, 0.25, 8.0, true}, 0.6);
    ck("custom decoupled clears", r.sitCleared() &&
        r.mode == Mode::Focus && matchesFresh(r)); }
  { Rig r = seated();
    Bookmark b; b.id = "orb-seat"; b.name = "Orbit Seat";
    b.yaw = 0.9; b.pitch = 0.4; b.distance = 5.5;
    ck("bookmark ok", r.applyBookmark(b));
    ck("bookmark clears", r.mode == Mode::Orbit &&
        r.sitCleared() && matchesFresh(r)); }
  { Rig r = seated(); r.focusOn({132, 129, 26}, 5.0);
    ck("focus clears", r.mode == Mode::Focus &&
        r.sitCleared() && near(r.distance, 5.0));
    r.setMode(Mode::Orbit);
    ck("focus-orbit fresh", matchesFresh(r)); }
  { Rig r = seated(); r.enterCameraOnlyOrbit();
    ck("orbit-only clears", r.mode == Mode::Focus &&
        r.sitCleared());
    r.setMode(Mode::Orbit);
    ck("orbit-only-orbit fresh", matchesFresh(r)); }
  { Rig r = seated(); r.enterCameraOnlyPan();
    ck("pan-only clears", r.mode == Mode::FreePan &&
        r.sitCleared());
    r.setMode(Mode::Orbit);
    ck("pan-only-orbit fresh", matchesFresh(r)); }
  /* transition details */
  { Rig r; r.focusOn({0,0,0}, 100);
    ck("focus cap 48", r.distance == 48); }
  { Rig r; r.focusOn({0,0,0}, 0.5);
    ck("focus floor 1.2", near(r.distance, 1.2)); }
  { Rig r; r.focusOn({0,0,0});
    ck("focus default 4.5", near(r.distance, 4.5)); }
  { Rig r = seated(); r.mode = Mode::FreePan;
    r.focusTarget = Vec3{1,2,3}; r.freeOffset = {4,5,6};
    r.enterCameraOnlyPan();
    ck("pan already clears sit+focus keeps offset",
        r.sitCleared() && !r.focusTarget &&
        r.freeOffset == Vec3({4,5,6})); }
  { Rig r; r.distance = 2; r.mode = Mode::Mouselook;
    r.toggleMouselook();
    ck("mouselook exit distance floor", near(r.distance, 4.5)); }
  { Rig r; r.distance = 2; r.mode = Mode::Mouselook;
    r.maxDistanceLimit = 3; r.toggleMouselook();
    ck("rlva clamp wins over exit floor",
        near(r.distance, 3)); }
  { Rig r; r.lockedYawOffset = 0.7; r.cycleMode();
    ck("cycle focus clears locked", r.lockedYawOffset == 0); }
  { Rig r; r.yaw = 0.2; r.cycleMode(9.9);
    ck("cycle focus ignores avatarYaw", near(r.yaw, 0.2)); }
  { Rig r; r.pitch = 0.32; r.setMode(Mode::Mouselook);
    ck("pitch flip into mouselook", near(r.pitch, -0.32));
    r.setMode(Mode::Orbit);
    ck("pitch flip out", near(r.pitch, 0.32)); }
  { Rig r; r.pitch = 0.32; r.setMode(Mode::Orbit);
    ck("same mode no flip", near(r.pitch, 0.32)); }
  { Rig r = seated(); r.setMode(Mode::Focus);
    ck("direct setMode clears (defect1)", r.sitCleared());
    r.setMode(Mode::Orbit);
    ck("no resurrection", matchesFresh(r)); }
  { Rig r; Bookmark b; b.pitch = 9; b.distance = 100;
    b.fovDegrees = 999; b.rollDegrees = 999;
    r.applyBookmark(b);
    ck("bookmark clamps (defect2)", near(r.pitch, 1.42) &&
        near(r.distance, 64) && near(r.fovDegrees, 150) &&
        near(r.rollDegrees, 180)); }
  { Rig r; Bookmark b; b.mode = Mode::Mouselook;
    b.pitch = -9; r.applyBookmark(b);
    ck("bookmark mouselook pitch clamp",
        near(r.pitch, -1.2)); }
  { Rig r; Bookmark b; b.mode = Mode::Focus;
    b.focusTarget = Vec3{1,2,3}; b.freeOffset = {4,5,6};
    r.applyBookmark(b);
    ck("bookmark focus keeps target drops free",
        r.focusTarget.has_value() &&
        r.freeOffset == Vec3{}); }
  { Rig r; Bookmark b; b.mode = Mode::FreePan;
    b.focusTarget = Vec3{1,2,3}; b.freeOffset = {4,5,6};
    r.applyBookmark(b);
    ck("bookmark pan keeps free drops target",
        !r.focusTarget && r.freeOffset == Vec3({4,5,6})); }
  /* defect 3: atomic rejection */
  { Rig r = seated(); double yaw = r.yaw;
    ck("nan focus rejected", !r.focusOn({NAN,0,0}));
    ck("nan focus atomic", r.sitArmed() && r.yaw == yaw); }
  { Rig r = seated();
    ck("nan follow rejected", !r.enterMovementFollow(NAN) &&
        r.sitArmed()); }
  { Rig r = seated();
    ck("nan preset yaw rejected",
        !r.snapToPreset(Preset::Behind, NAN) && r.sitArmed()); }
  { Rig r = seated(); Bookmark b; b.yaw = NAN;
    ck("nan bookmark rejected", !r.applyBookmark(b) &&
        r.sitArmed()); }
  { Rig r = seated();
    ck("nan custom rejected",
        !r.snapToCustomAngle({NAN,0,5,false}, 0) &&
        r.sitArmed()); }
  /* defect 4: stale frame */
  { Rig r = seated(); r.enterMovementFollow(0);
    ck("frame update unarmed rejected",
        !r.updateSitFrame(Vec3{1,2,3}, Quat{}) &&
        r.sitCleared()); }
  { Rig r = seated();
    r.applySitCamera({1,0,0}, {2,0,0}, false);
    ck("reapply clears stale frame", r.sitArmed() &&
        !r.sit.frameOrigin && !r.sit.frameRotation); }
  { Rig r = seated();
    r.applySitCamera({0,0,0}, {0,0,0}, false);
    ck("zero offsets clear", r.sitCleared()); }
  { Rig r = seated();
    r.applySitCamera({1,0,0}, {2,0,0}, true);
    ck("force mouselook clears", r.sitCleared() &&
        r.mode == Mode::Mouselook); }
  { Rig r = seated(); Rig c; c.copyFrom(r);
    ck("copyFrom preserves sit", c.sitArmed() &&
        c.sit.frameOrigin.has_value()); }
  { Rig r; r.snapToPreset(Preset::Overhead, 0);
    ck("overhead preset", near(r.pitch, 1.15) &&
        near(r.distance, 12) && r.mode == Mode::Orbit); }
  { Rig r; r.snapToCustomAngle({7.0, 9, 100, false}, 0);
    ck("custom wraps+clamps",
        near(r.lockedYawOffset, wrapAngle(7.0)) &&
        near(r.pitch, 1.42) && near(r.distance, 64)); }
  ck("wrap identity", near(wrapAngle(0.5), 0.5) &&
      near(wrapAngle(kPi), kPi));
  ck("wrap over", near(wrapAngle(kPi + 0.5), -kPi + 0.5));
  /* ABI */
  int64_t c = 0; const char* str = nullptr; int32_t d = 0;
  ck("abi constant", lp_c549_sitcam_constant(0, &c) == LP_OK
      && c == 403);
  ck("abi constant range", lp_c549_sitcam_constant(99, &c)
      != LP_OK && lp_c549_sitcam_constant(0, nullptr) != LP_OK);
  ck("abi string", lp_c549_sitcam_string(1, &str) == LP_OK &&
      std::string(str) == "sit_camera_transitions_harness");
  ck("abi string range", lp_c549_sitcam_string(99, &str)
      != LP_OK);
  for (int k = 0; k < 4; k++)
    ck("abi decision", lp_c549_sitcam_decision(k, &d)
        == LP_OK && d == 1);
  ck("abi decision range", lp_c549_sitcam_decision(99, &d)
      != LP_OK);
  ck("abi plan", lp_c549_sitcam_plan(1,1,1,1,1,1,1,1,1,1,
      &d) == LP_OK && d == 1);
  ck("abi plan false", lp_c549_sitcam_plan(1,1,1,1,1,1,1,1,1,
      0, &d) == LP_OK && d == 0);
  printf(fails ? "FAILURES %d\n" : "ALL OK\n", fails);
  return fails ? 1 : 0;
}
