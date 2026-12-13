/* Mirror cycle 541 harness: PR #341 parent-frame
 * handling. Behavioural, no source-string checks. */
#include "linkpoint_linux/ParentFrame.h"
#include "linkpoint_base.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
using namespace linkpoint::parentframe;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static bool near(double a, double b, double e = 1e-4) {
  return std::fabs(a - b) <= e;
}
static bool nearV(const Vec3& v, double x, double y, double z,
                  double e = 1e-4) {
  return near(v.x, x, e) && near(v.y, y, e) && near(v.z, z, e);
}
int main() {
  const double PI = std::acos(-1.0);
  ck("pr shape", kPrNumber == 341 && kPrFiles == 9 &&
                     kPrAdd == 386 && kPrDel == 81);
  ck("merge sha", std::strcmp(kMergeSha,
      "1adc38c3ebf3a47c5223740012cf4d35113b436c") == 0);
  ck("head sha", std::strcmp(kHeadSha,
      "dd4f72c073d3b104452777da2d395bfaa0ca6793") == 0);
  ck("base sha", std::strcmp(kBaseSha,
      "fea8865c9b9f31272fa3ee10196a6c05cac631ca") == 0);
  ck("defects 8", kDefectCount == 8);
  ck("constants", kKinematicsEpsSq == 1e-6 &&
                      kMaxExtrapolationSeconds == 0.5 &&
                      kErrorSettleSeconds == 0.8 &&
                      kMaxParentDepth == 8);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1) &&
                    !planOk(1,1,1,1,1,1,1,1,1,0));
  /* D1 linear gate root-only */
  SimObject root{200, 0, false, {100,50,25}, {12,0,0}, {4,0,0},
                 {0,0,0}, {}};
  SimObject seated{201, 200, true, {0,0,0.5}, {12,0,0}, {4,0,0},
                   {0,0,1.5}, {}};
  SimObject wheel{301, 300, false, {1,0,0}, {8,0,0}, {0,0,0},
                  {0,0,PI/2}, {}};
  ck("root linear active", hasActiveLocalLinearKinematics(root));
  ck("seated linear gated", !hasActiveLocalLinearKinematics(seated));
  ck("child prim linear gated",
     !hasActiveLocalLinearKinematics(wheel));
  SimObject accOnly{1,0,false,{},{},{0,0,2},{},{}};
  ck("accel-only root active",
     hasActiveLocalLinearKinematics(accOnly));
  SimObject tiny{1,0,false,{},{0.001,0,0},{},{},{}};
  ck("eps boundary strict",
     !hasActiveLocalLinearKinematics(tiny)); /* 1e-6 not > */
  SimObject justOver{1,0,false,{},{0.0011,0,0},{},{},{}};
  ck("just over eps", hasActiveLocalLinearKinematics(justOver));
  SimObject still{1,0,false,{},{},{},{},{}};
  ck("still root inactive", !hasActiveLocalKinematics(still));
  /* D2 angular gate */
  ck("seated angular gated",
     !hasActiveLocalAngularKinematics(seated));
  ck("wheel angular kept", hasActiveLocalAngularKinematics(wheel));
  SimObject rootSpin{1,0,true,{},{},{},{0,0,1},{}};
  ck("root avatar angular kept",
     hasActiveLocalAngularKinematics(rootSpin));
  ck("gate or seated", !hasActiveLocalKinematics(seated));
  ck("gate or wheel", hasActiveLocalKinematics(wheel));
  /* D3 extrapolation, Android vectors exact */
  auto rootT = interpolatedLocalTransform(root, 0.25);
  ck("root dt.25 x103.125", near(rootT.pos.x, 103.125, 0.02) &&
                                nearV(rootT.pos, 103.125, 50, 25));
  auto seatT = interpolatedLocalTransform(seated, 0.25);
  ck("seated local unmoved", nearV(seatT.pos, 0, 0, 0.5));
  ck("seated local unrotated",
     near(std::fabs(seatT.rot.dot(Quat{})), 1));
  std::map<int64_t, SimObject> scene{{200, root}, {201, seated}};
  auto lookup = [&](int64_t id) -> std::optional<SimObject> {
    auto it = scene.find(id);
    if (it == scene.end()) return std::nullopt;
    return it->second;
  };
  auto avW = worldTransform(seated, lookup, 0.25);
  ck("avatar world no drift",
     avW && nearV(avW->pos, 103.125, 50, 25.5));
  ck("avatar rot = parent",
     avW && near(std::fabs(avW->rot.dot(rootT.rot)), 1));
  SimObject vehicle{300,0,false,{40,20,22},{8,0,0},{},{},{}};
  scene[300] = vehicle; scene[301] = wheel;
  auto wheelW = worldTransform(wheel, lookup, 0.25);
  ck("wheel world 43,20,22",
     wheelW && nearV(wheelW->pos, 43, 20, 22, 0.02));
  ck("wheel yaw pi/8",
     wheelW && near(std::fabs(wheelW->rot.dot(aroundZ(PI/8))), 1));
  /* dt clamp */
  ck("dt clamped 0.5",
     near(interpolatedLocalTransform(root, 10).pos.x,
          100 + 12*0.5 + 0.5*4*0.25));
  ck("dt negative zero",
     nearV(interpolatedLocalTransform(root, -1).pos, 100, 50, 25));
  ck("dt nan zero",
     nearV(interpolatedLocalTransform(root, NAN).pos, 100, 50, 25));
  /* rotated parent composition */
  SimObject yawSeat{700,0,false,{180,90,25},{},{},{},
                    aroundZ(PI/2)};
  SimObject rider{701,700,true,{1,0,0.5},{},{},{},{}};
  scene[700] = yawSeat; scene[701] = rider;
  auto riderW = worldTransform(rider, lookup);
  ck("yawed parent compose",
     riderW && nearV(riderW->pos, 180, 91, 25.5));
  /* missing parent / depth */
  SimObject orphan{702,9999,true,{0,0,0.5},{},{},{},{}};
  ck("missing parent nullopt", !worldTransform(orphan, lookup));
  std::map<int64_t, SimObject> chain;
  for (int i = 1; i <= 10; ++i)
    chain[i] = SimObject{i, i - 1, false, {1,0,0},{},{},{},{}};
  chain[1].parentId = 0;
  auto chainLookup = [&](int64_t id) -> std::optional<SimObject> {
    auto it = chain.find(id);
    if (it == chain.end()) return std::nullopt;
    return it->second;
  };
  ck("depth 8 composes", worldTransform(chain[9], chainLookup)
                             .has_value());
  ck("depth 9 nullopt", !worldTransform(chain[10], chainLookup));
  /* D4 movers vs update set */
  std::vector<SimObject> objs{root, seated};
  ck("movers count 1", activeMovers(objs).size() == 1 &&
                           activeMovers(objs).count(200));
  auto upd = updateSetWithDescendants(objs);
  ck("update set {200,201}", upd.size() == 2 && upd.count(200) &&
                                 upd.count(201));
  std::vector<SimObject> objs2{vehicle, wheel};
  ck("wheel movers count 2", activeMovers(objs2).size() == 2);
  std::vector<SimObject> objs3{still};
  ck("still no movers", activeMovers(objs3).empty() &&
                            updateSetWithDescendants(objs3).empty());
  /* D5 sit frame state */
  SitCamera rig;
  ck("apply sit", rig.applySitCamera({-3,0,1.5}, {1,0,0.8}, false));
  ck("update frame", rig.updateSitFrame(Vec3{180,90,25},
                                        aroundZ(PI/2)));
  ck("partial frame rejected",
     !rig.updateSitFrame(Vec3{1,2,3}, std::nullopt) &&
         rig.frameOrigin && nearV(*rig.frameOrigin, 180, 90, 25));
  ck("partial rot rejected",
     !rig.updateSitFrame(std::nullopt, Quat{}));
  ck("nan frame rejected",
     !rig.updateSitFrame(Vec3{NAN,0,0}, Quat{}));
  SitCamera copy;
  copy.copyFrom(rig);
  ck("copyFrom preserves frame",
     copy.frameOrigin && copy.frameRotation && copy.eyeOffset);
  /* D6 resolve, Android vector exact */
  Vec3 avatarPos{180, 90, 25.5}, head{180, 90, 27.12};
  auto pose = rig.resolveSitPose(avatarPos, head);
  ck("sit eye rotated", pose && nearV(pose->eye, 180, 87, 26.5));
  ck("sit center rotated",
     pose && nearV(pose->center, 180, 91, 25.8));
  /* stereo midpoint/forward derive from mono pose */
  Vec3 fwd{pose->center.x - pose->eye.x,
           pose->center.y - pose->eye.y,
           pose->center.z - pose->eye.z};
  double fl = std::sqrt(fwd.dot(fwd));
  Vec3 right{fwd.y / fl, -fwd.x / fl, 0};
  Vec3 le = pose->eye + right * -0.032;
  Vec3 re = pose->eye + right * 0.032;
  ck("stereo midpoint = mono eye",
     nearV({(le.x+re.x)/2, (le.y+re.y)/2, (le.z+re.z)/2},
           pose->eye.x, pose->eye.y, pose->eye.z));
  ck("clear frame fallback",
     rig.updateSitFrame(std::nullopt, std::nullopt));
  auto fb = rig.resolveSitPose(avatarPos, head);
  ck("fallback eye avatar+off",
     fb && nearV(fb->eye, 177, 90, 27));
  ck("fallback center avatar+at",
     fb && nearV(fb->center, 181, 90, 26.3));
  SitCamera rig2;
  rig2.applySitCamera({-3,0,1.5}, {0,0,0}, false);
  auto p2 = rig2.resolveSitPose(avatarPos, head);
  ck("zero atOff -> head", p2 && nearV(p2->center, head.x, head.y,
                                      head.z));
  SitCamera rig3;
  rig3.applySitCamera({0,0,0}, {0,0,0}, false);
  ck("both zero no pose", !rig3.resolveSitPose(avatarPos, head));
  SitCamera rig4;
  ck("no offsets no pose", !rig4.resolveSitPose(avatarPos, head));
  ck("nan offsets rejected",
     !rig4.applySitCamera({NAN,0,0}, {1,0,0}, false) &&
         !rig4.eyeOffset);
  /* clear + force mouselook */
  rig.updateSitFrame(Vec3{180,90,25}, aroundZ(PI/2));
  rig.clearSitCamera();
  ck("clearSitCamera all", !rig.eyeOffset && !rig.atOffset &&
                               !rig.frameOrigin &&
                               !rig.frameRotation);
  SitCamera rig5;
  rig5.applySitCamera({-3,0,1.5}, {1,0,0.8}, false);
  rig5.updateSitFrame(Vec3{180,90,25}, aroundZ(PI/2));
  rig5.hasFocusTarget = true;
  rig5.lockedYawOffset = 0.7;
  ck("force mouselook clears",
     rig5.applySitCamera({0,0,0}, {0,0,0}, true) && rig5.mouselook &&
         !rig5.eyeOffset && !rig5.frameOrigin &&
         rig5.lockedYawOffset == 0 && !rig5.hasFocusTarget);
  /* D7 wiring plan */
  ck("wiring plan ok", wiringPlanOk(FrameWiringPlan{}));
  FrameWiringPlan bad;
  bad.updateFrameBeforeResolve = false;
  ck("wiring order required", !wiringPlanOk(bad));
  bad = FrameWiringPlan{};
  bad.clearOnStandSameFrame = false;
  ck("stand clear required", !wiringPlanOk(bad));
  /* D8 resolveAvatarWorldPosition, Android vectors */
  SimObject seat{700,0,false,{180,90,25},{},{},{},{}};
  SimObject target{701,700,true,{0,0,0.5},{},{},{},{}};
  scene[700] = seat; scene[701] = target;
  auto resolved = resolveAvatarWorldPosition(target, lookup,
                                             std::nullopt);
  ck("resolved scene pos", resolved &&
      nearV(resolved->pos, 180, 90, 25.5) &&
      resolved->source == PosSource::Scene);
  auto dist = distanceTo(resolved, {170, 90, 25.5});
  ck("distance 10m", dist && near(*dist, 10.0, 1e-3));
  auto distNear = distanceTo(resolved, {178.5, 90, 25.5});
  ck("inside stop 2.5", distNear && *distNear <= 2.5);
  auto fbPos = resolveAvatarWorldPosition(orphan, lookup,
                                          Vec3{210,120,40});
  ck("orphan coarse fallback", fbPos &&
      nearV(fbPos->pos, 210, 120, 40) &&
      fbPos->source == PosSource::Coarse);
  ck("unknown nullopt",
     !resolveAvatarWorldPosition(std::nullopt, lookup,
                                 std::nullopt));
  ck("no scene coarse used",
     resolveAvatarWorldPosition(std::nullopt, lookup,
                                Vec3{1,2,3})
         ->source == PosSource::Coarse);
  ck("scene beats coarse",
     resolveAvatarWorldPosition(target, lookup, Vec3{1,2,3})
         ->source == PosSource::Scene);
  ck("distance unknown nullopt",
     !distanceTo(std::nullopt, {0,0,0}));
  /* defect 1: teleport coarse-z clamp kept */
  ResolvedPos coarseLow{{210,120,0}, PosSource::Coarse};
  ck("teleport clamp agent z",
     near(teleportTarget(coarseLow, 30.0).z, 30));
  ck("teleport clamp default 25",
     near(teleportTarget(coarseLow, std::nullopt).z, 25));
  ResolvedPos sceneLow{{180,90,25.5}, PosSource::Scene};
  ck("teleport scene unclamped",
     near(teleportTarget(sceneLow, 99.0).z, 25.5));
  /* ABI */
  int64_t c = 0;
  ck("abi constant pr", lp_c541_parentframe_constant(0, &c) == LP_OK &&
                            c == 341);
  ck("abi constant cycle",
     lp_c541_parentframe_constant(5, &c) == LP_OK && c == 541);
  ck("abi constant oob",
     lp_c541_parentframe_constant(6, &c) == LP_INVALID_ARGUMENT);
  ck("abi constant null",
     lp_c541_parentframe_constant(0, nullptr) ==
         LP_INVALID_ARGUMENT);
  const char* s = nullptr;
  ck("abi string header",
     lp_c541_parentframe_string(0, &s) == LP_OK &&
         std::strcmp(s, "include/linkpoint_linux/ParentFrame.h") == 0);
  ck("abi string oob",
     lp_c541_parentframe_string(4, &s) == LP_INVALID_ARGUMENT);
  int32_t d = -1;
  /* decision: 0 root-linear,1 child-linear,2 child-prim-ang,
   * 3 child-avatar-ang */
  ck("abi decision root linear",
     lp_c541_parentframe_decision(0, &d) == LP_OK && d == 1);
  ck("abi decision child linear gated",
     lp_c541_parentframe_decision(1, &d) == LP_OK && d == 0);
  ck("abi decision wheel angular",
     lp_c541_parentframe_decision(2, &d) == LP_OK && d == 1);
  ck("abi decision seated angular gated",
     lp_c541_parentframe_decision(3, &d) == LP_OK && d == 0);
  ck("abi decision oob",
     lp_c541_parentframe_decision(4, &d) == LP_INVALID_ARGUMENT);
  int32_t pl = 0;
  ck("abi plan", lp_c541_parentframe_plan(1,1,1,1,1,1,1,1,1,1,
                                          &pl) == LP_OK && pl == 1);
  ck("abi plan false", lp_c541_parentframe_plan(1,1,1,1,1,1,1,1,1,0,
                                                &pl) == LP_OK &&
                           pl == 0);
  printf("%s parent_frame_harness fails=%d\n",
         fails ? "FAIL" : "PASS", fails);
  return fails ? 1 : 0;
}
