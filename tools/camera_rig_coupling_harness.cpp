/*
 * camera_rig_coupling_harness — non-Qt check of the
 * mirror-cycle-415 CameraRig coupling contract (Dec 10,
 * 2026: Android 96331384, CameraRig.kt +313/-25 blob
 * da8e7a23, CameraRigCouplingTest.kt +233 blob c0ed596d,
 * read at that ref via gh.py). Vectors transcribe the
 * trunk test's four cases plus the transition edges the
 * diff pins (zoom guard, cycle order, wrap range).
 * Pure resolvers computed FOR REAL by the stub; no
 * session/movement verb (D-C415-2).
 */
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <limits>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;
static const float kPi = 3.14159265358979323846f;

static void check_int(const char* name, long long got,
                      long long want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %lld\n      want: %lld\n",
                    got, want);
        failures++;
    }
}
static void check_float(const char* name, float got, float want) {
    checks++;
    const float d = got - want;
    const int ok = d > -1e-4f && d < 1e-4f;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %f\n      want: %f\n",
                    (double)got, (double)want);
        failures++;
    }
}
static void check_true(const char* name, int cond) {
    check_int(name, cond ? 1 : 0, 1);
}
static void check_str(const char* name, const char* got,
                      const char* want) {
    checks++;
    const int ok = got && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %s\n      want: %s\n",
                    got ? got : "(null)", want);
        failures++;
    }
}
static LpCameraMovementStep step(int32_t mode, float cam_yaw,
    float locked, float cur, float last, int32_t move,
    int32_t turn, int32_t changed, int32_t refresh,
    int32_t idle, int32_t pulse) {
    LpCameraMovementStep s;
    lp_camera_rig_resolve_movement_step(mode, cam_yaw, locked,
        cur, last, move, turn, changed, refresh, idle, pulse,
        &s);
    return s;
}

int main() {
    /* Labels + coupling (renamed in 96331384). */
    check_str("label ORBIT Follow",
              lp_camera_rig_mode_label(0), "Follow");
    check_str("label MOUSELOOK",
              lp_camera_rig_mode_label(1), "Mouselook");
    check_str("label FOCUS Free Orbit",
              lp_camera_rig_mode_label(2), "Free Orbit");
    check_str("label FREE_PAN Camera Pan",
              lp_camera_rig_mode_label(3), "Camera Pan");
    check_true("label out of range NULL",
               lp_camera_rig_mode_label(4) == nullptr);
    check_int("ORBIT couples",
              lp_camera_rig_couples_avatar_heading(0), 1);
    check_int("MOUSELOOK couples",
              lp_camera_rig_couples_avatar_heading(1), 1);
    check_int("FOCUS decoupled",
              lp_camera_rig_couples_avatar_heading(2), 0);
    check_int("FREE_PAN decoupled",
              lp_camera_rig_couples_avatar_heading(3), 0);

    /* wrapAngle: code range [-PI, PI), non-finite -> 0. */
    check_float("wrap 0", lp_camera_rig_wrap_angle(0.0f), 0.0f);
    check_float("wrap PI -> -PI",
                lp_camera_rig_wrap_angle(kPi), -kPi);
    check_float("wrap -PI stays -PI",
                lp_camera_rig_wrap_angle(-kPi), -kPi);
    check_float("wrap 3PI/2 -> -PI/2",
                lp_camera_rig_wrap_angle(1.5f * kPi), -kPi / 2);
    check_float("wrap NaN -> 0",
        lp_camera_rig_wrap_angle(
            std::numeric_limits<float>::quiet_NaN()), 0.0f);
    check_float("wrap inf -> 0",
        lp_camera_rig_wrap_angle(
            std::numeric_limits<float>::infinity()), 0.0f);

    /* Defaults. */
    LpCameraRigState rig, out;
    check_int("default ok",
              lp_camera_rig_default_state(&rig), LP_OK);
    check_int("default mode ORBIT", rig.mode, 0);
    check_float("default yaw 0", rig.yaw, 0.0f);
    check_float("default pitch 0.32", rig.pitch, 0.32f);
    check_float("default distance 7.5", rig.distance, 7.5f);
    check_float("default fov 60", rig.fov_degrees, 60.0f);
    check_float("default locked 0", rig.locked_yaw_offset, 0.0f);
    check_int("default NULL invalid",
              lp_camera_rig_default_state(nullptr),
              LP_INVALID_ARGUMENT);

    /* Trunk test 1: movement follow behind head, drag
     * turns avatar, settle tick, idle silence. */
    lp_camera_rig_enter_movement_follow(&rig, 0.0f, &rig);
    check_int("follow mode ORBIT", rig.mode, 0);
    check_float("follow locked 0", rig.locked_yaw_offset, 0.0f);
    const float avatar[3] = {128.0f, 128.0f, 25.0f};
    LpCameraMonoPose pose;
    lp_camera_rig_resolve_mono(&rig, avatar, 1.62f, &pose);
    check_true("eye behind avatar -X", pose.eye[0] < 128.0f);
    check_float("eye y == avatar y", pose.eye[1], 128.0f);
    check_float("center x == avatar x", pose.center[0], 128.0f);
    check_float("center y == avatar y", pose.center[1], 128.0f);
    check_float("center z == head z", pose.center[2], 26.62f);
    lp_camera_rig_handle_drag(&rig, -60.0f, 0.0f, &rig);
    check_true("drag -60px yaw > 0.2", rig.yaw > 0.2f);
    check_float("drag yaw exactly 0.36", rig.yaw, 0.36f);
    LpCameraMovementStep s = step(rig.mode, rig.yaw,
        rig.locked_yaw_offset, 0.0f, 0.0f, 0, 0, 0, 0, 1, 0);
    check_int("turn step dispatches", s.should_dispatch, 1);
    check_float("turn step avatarYaw == camera yaw",
                s.avatar_yaw, rig.yaw);
    check_int("turn step effectiveTurn +1", s.effective_turn, 1);
    s = step(rig.mode, rig.yaw, rig.locked_yaw_offset,
             s.avatar_yaw, s.avatar_yaw, 0, 0, 0, 0, 1, 1);
    check_int("settle dispatches", s.should_dispatch, 1);
    check_int("settle turn 0", s.effective_turn, 0);
    check_float("settle avatarYaw", s.avatar_yaw, rig.yaw);
    s = step(rig.mode, rig.yaw, rig.locked_yaw_offset,
             rig.yaw, rig.yaw, 0, 0, 0, 0, 1, 0);
    check_int("idle silent", s.should_dispatch, 0);
    check_int("idle turn 0", s.effective_turn, 0);

    /* Trunk test 2: camera-only pan/orbit never turn. */
    lp_camera_rig_default_state(&rig);
    lp_camera_rig_enter_movement_follow(&rig, 0.75f, &rig);
    lp_camera_rig_enter_camera_only_pan(&rig, &rig);
    check_int("pan mode FREE_PAN", rig.mode, 3);
    const float yaw_before = rig.yaw;
    lp_camera_rig_handle_drag(&rig, 120.0f, -80.0f, &rig);
    check_float("pan drag yaw unchanged", rig.yaw, yaw_before);
    check_true("pan freeOffset xy nonzero",
               std::fabs(rig.free_offset[0]) > 1e-3f ||
               std::fabs(rig.free_offset[1]) > 1e-3f);
    check_true("pan freeOffset z nonzero",
               std::fabs(rig.free_offset[2]) > 1e-3f);
    s = step(rig.mode, rig.yaw, rig.locked_yaw_offset,
             0.75f, 0.75f, 0, 0, 0, 0, 1, 0);
    check_int("pan step silent", s.should_dispatch, 0);
    check_int("pan step turn 0", s.effective_turn, 0);
    check_float("pan step avatarYaw kept", s.avatar_yaw, 0.75f);
    lp_camera_rig_enter_camera_only_orbit(&rig, &rig);
    check_int("orbit mode FOCUS", rig.mode, 2);
    lp_camera_rig_handle_drag(&rig, -200.0f, 40.0f, &rig);
    check_true("orbit yaw moved > 0.5 from avatar",
        std::fabs(lp_camera_rig_wrap_angle(rig.yaw - 0.75f)) >
            0.5f);
    s = step(rig.mode, rig.yaw, rig.locked_yaw_offset,
             0.75f, 0.75f, 0, 0, 0, 0, 1, 0);
    check_int("orbit step silent", s.should_dispatch, 0);
    check_float("orbit step avatarYaw kept", s.avatar_yaw, 0.75f);
    check_float("heading decoupled keeps current",
        lp_camera_rig_avatar_heading_for_movement(&rig, 0.75f),
        0.75f);

    /* Preset table. */
    const char* labels[6] = {"Behind", "Shoulder", "Front",
                             "Left", "Right", "Overhead"};
    const float pyaw[6] = {0.0f, 0.24f, kPi, kPi / 2,
                           -kPi / 2, 0.0f};
    const float ppitch[6] = {0.32f, 0.18f, 0.14f, 0.18f,
                             0.18f, 1.15f};
    const float pdist[6] = {7.5f, 3.2f, 3.8f, 4.6f, 4.6f, 12.0f};
    const int pdec[6] = {0, 0, 1, 1, 1, 0};
    for (int i = 0; i < 6; i++) {
        LpCameraSnapPresetInfo info;
        char name[64];
        std::snprintf(name, sizeof(name), "preset %d ok", i);
        check_int(name, lp_camera_rig_snap_preset(i, &info),
                  LP_OK);
        std::snprintf(name, sizeof(name), "preset %d label", i);
        check_str(name, info.label, labels[i]);
        std::snprintf(name, sizeof(name), "preset %d yaw", i);
        check_float(name, info.yaw_offset_rad, pyaw[i]);
        std::snprintf(name, sizeof(name), "preset %d pitch", i);
        check_float(name, info.pitch_rad, ppitch[i]);
        std::snprintf(name, sizeof(name), "preset %d dist", i);
        check_float(name, info.distance_m, pdist[i]);
        std::snprintf(name, sizeof(name), "preset %d dec", i);
        check_int(name, info.decouples_avatar, pdec[i]);
    }
    LpCameraSnapPresetInfo info;
    check_int("preset 6 invalid",
              lp_camera_rig_snap_preset(6, &info),
              LP_INVALID_ARGUMENT);

    /* Trunk test 3: snap presets deterministic. */
    lp_camera_rig_default_state(&rig);
    lp_camera_rig_snap_to_preset(&rig, LP_CAMERA_SNAP_FRONT,
                                 1.0f, &rig);
    const float front1 = rig.yaw;
    check_int("FRONT mode FOCUS", rig.mode, 2);
    check_float("FRONT yaw wrap(1+PI)", front1,
                lp_camera_rig_wrap_angle(1.0f + kPi));
    lp_camera_rig_snap_to_preset(&rig, LP_CAMERA_SNAP_FRONT,
                                 1.0f, &rig);
    check_float("FRONT repeat no drift", rig.yaw, front1);
    check_float("FRONT heading keeps avatar",
        lp_camera_rig_avatar_heading_for_movement(&rig, 1.0f),
        1.0f);
    lp_camera_rig_snap_to_preset(&rig, LP_CAMERA_SNAP_LEFT,
                                 1.0f, &rig);
    check_int("LEFT mode FOCUS", rig.mode, 2);
    check_float("LEFT yaw", rig.yaw,
                lp_camera_rig_wrap_angle(1.0f + kPi / 2));
    lp_camera_rig_snap_to_preset(&rig, LP_CAMERA_SNAP_RIGHT,
                                 1.0f, &rig);
    check_float("RIGHT yaw", rig.yaw,
                lp_camera_rig_wrap_angle(1.0f - kPi / 2));
    lp_camera_rig_snap_to_preset(&rig, LP_CAMERA_SNAP_SHOULDER,
                                 1.0f, &rig);
    check_int("SHOULDER mode ORBIT", rig.mode, 0);
    check_float("SHOULDER locked 0.24",
                rig.locked_yaw_offset, 0.24f);
    check_float("SHOULDER heading == avatar",
        lp_camera_rig_avatar_heading_for_movement(&rig, 1.0f),
        1.0f);
    lp_camera_rig_snap_to_preset(&rig, LP_CAMERA_SNAP_OVERHEAD,
                                 1.0f, &rig);
    check_int("OVERHEAD mode ORBIT", rig.mode, 0);
    check_float("OVERHEAD distance 12", rig.distance, 12.0f);
    lp_camera_rig_reset_to_default(&rig, 1, 1.0f, &rig);
    check_int("reset mode ORBIT", rig.mode, 0);
    check_float("reset yaw avatar", rig.yaw, 1.0f);
    check_float("reset locked 0", rig.locked_yaw_offset, 0.0f);
    check_float("reset pitch default", rig.pitch, 0.32f);
    check_float("reset distance default", rig.distance, 7.5f);
    check_true("reset freeOffset zero",
               rig.free_offset[0] == 0.0f &&
               rig.free_offset[1] == 0.0f &&
               rig.free_offset[2] == 0.0f);

    /* Trunk test 4: custom angle round-trip + parse. */
    lp_camera_rig_default_state(&rig);
    lp_camera_rig_enter_camera_only_orbit(&rig, &rig);
    rig.yaw = lp_camera_rig_wrap_angle(-0.6f + 1.25f);
    rig.pitch = 0.55f;
    rig.distance = 9.25f;
    LpCameraSnapAngle captured, parsed;
    lp_camera_rig_capture_custom_angle(&rig, -0.6f, &captured);
    char buf[128];
    check_int("serialize ok",
        lp_camera_snap_angle_serialize(&captured, buf,
                                       sizeof(buf)), LP_OK);
    check_int("parse round-trip ok",
              lp_camera_snap_angle_parse(buf, &parsed), LP_OK);
    check_float("round-trip yaw offset", parsed.yaw_offset_rad,
                captured.yaw_offset_rad);
    check_float("round-trip pitch", parsed.pitch_rad,
                captured.pitch_rad);
    check_float("round-trip distance", parsed.distance_m,
                captured.distance_m);
    check_int("round-trip decouples", parsed.decouples_avatar,
              captured.decouples_avatar);
    check_int("captured decouples (FOCUS)",
              captured.decouples_avatar, 1);
    lp_camera_rig_reset_to_default(&rig, 1, 2.0f, &rig);
    lp_camera_rig_snap_to_custom_angle(&rig, &parsed, 2.0f,
                                       &rig);
    check_int("custom snap mode FOCUS", rig.mode, 2);
    check_float("custom snap yaw", rig.yaw,
                lp_camera_rig_wrap_angle(2.0f + 1.25f));
    check_float("custom snap pitch", rig.pitch, 0.55f);
    check_float("custom snap distance", rig.distance, 9.25f);
    check_int("parse empty invalid",
              lp_camera_snap_angle_parse("", &parsed),
              LP_INVALID_ARGUMENT);
    check_int("parse bad|data invalid",
              lp_camera_snap_angle_parse("bad|data", &parsed),
              LP_INVALID_ARGUMENT);
    check_int("parse NaN invalid",
              lp_camera_snap_angle_parse("NaN|0.2|5.0|1",
                                         &parsed),
              LP_INVALID_ARGUMENT);
    check_int("parse maybe invalid",
              lp_camera_snap_angle_parse("0.2|0.2|5.0|maybe",
                                         &parsed),
              LP_INVALID_ARGUMENT);
    check_int("parse clamped ok",
              lp_camera_snap_angle_parse("0.0|9.0|500.0|0",
                                         &parsed), LP_OK);
    check_float("clamped pitch 1.42", parsed.pitch_rad, 1.42f);
    check_float("clamped distance MAX", parsed.distance_m,
                64.0f);
    check_int("clamped decouples false",
              parsed.decouples_avatar, 0);
    check_int("parse true ok",
              lp_camera_snap_angle_parse("0.1|0.2|5|true",
                                         &parsed), LP_OK);
    check_int("parse true decouples", parsed.decouples_avatar, 1);

    /* resolveMovementStep edges. */
    s = step(0, -0.36f, 0.0f, 0.0f, 0.0f, 0, 0, 0, 0, 1, 0);
    check_int("negative turn -1", s.effective_turn, -1);
    check_int("negative turn dispatches", s.should_dispatch, 1);
    s = step(0, 0.02f, 0.0f, 0.0f, 0.0f, 0, 0, 0, 0, 1, 0);
    check_int("idle threshold 0.03 silent",
              s.should_dispatch, 0);
    s = step(0, 0.025f, 0.0f, 0.0f, 0.0f, 1, 0, 0, 0, 1, 0);
    check_int("moving threshold 0.02 dispatches",
              s.should_dispatch, 1);
    s = step(0, 0.5f, 0.0f, 0.0f, 0.0f, 0, -1, 0, 0, 1, 0);
    check_int("explicit turn wins", s.effective_turn, -1);
    s = step(2, 2.0f, 0.0f, 0.75f, 0.75f, 1, 0, 0, 1, 1, 0);
    check_int("decoupled+movement+refresh dispatches",
              s.should_dispatch, 1);
    check_float("decoupled target keeps avatar", s.avatar_yaw,
                0.75f);
    s = step(0, 0.5f, 0.24f, 0.0f, 0.0f, 0, 0, 0, 0, 1, 0);
    check_float("locked offset subtracted", s.avatar_yaw,
                0.26f);
    s = step(0, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 1, 0, 1, 0);
    check_int("stateChanged dispatches", s.should_dispatch, 1);
    s = step(0, 0.5f, 0.0f, 0.0f, 0.0f, 0, 0, 0, 0, 0, 0);
    check_int("yaw change not idle: no dispatch",
              s.should_dispatch, 0);
    check_int("yaw change not idle: turn 0",
              s.effective_turn, 0);

    /* Zoom guard + mouselook exit, cycle order, toggle. */
    lp_camera_rig_default_state(&rig);
    rig.distance = 1.3f;
    lp_camera_rig_zoom(&rig, -0.5f, &out);
    check_int("zoom-in ORBIT -> MOUSELOOK", out.mode, 1);
    check_float("zoom-in distance clamp 1.2", out.distance,
                1.2f);
    rig.mode = LP_CAMERA_RIG_FOCUS;
    lp_camera_rig_zoom(&rig, -0.5f, &out);
    check_int("zoom-in FOCUS stays FOCUS", out.mode, 2);
    rig.mode = LP_CAMERA_RIG_FREE_PAN;
    lp_camera_rig_zoom(&rig, -0.5f, &out);
    check_int("zoom-in FREE_PAN stays", out.mode, 3);
    rig.mode = LP_CAMERA_RIG_MOUSELOOK;
    lp_camera_rig_zoom(&rig, 0.1f, &out);
    check_int("mouselook small zoom stays", out.mode, 1);
    lp_camera_rig_zoom(&rig, 0.3f, &out);
    check_int("mouselook zoom-out -> ORBIT", out.mode, 0);
    check_float("mouselook exit distance 2.5", out.distance,
                2.5f);
    lp_camera_rig_default_state(&rig);
    const int cycle_want[4] = {2, 3, 1, 0};
    for (int i = 0; i < 4; i++) {
        lp_camera_rig_cycle_mode(&rig, 1, 0.9f, &rig);
        char name[48];
        std::snprintf(name, sizeof(name), "cycle step %d", i);
        check_int(name, rig.mode, cycle_want[i]);
    }
    check_float("cycle to ORBIT snaps yaw", rig.yaw, 0.9f);
    lp_camera_rig_default_state(&rig);
    rig.distance = 2.0f;
    rig.pitch = 1.4f;
    lp_camera_rig_toggle_mouselook(&rig, &out);
    check_int("toggle enter MOUSELOOK", out.mode, 1);
    check_float("toggle enter pitch -1.2 (c504)", out.pitch, -1.2f);
    lp_camera_rig_toggle_mouselook(&out, &out);
    check_int("toggle exit ORBIT", out.mode, 0);
    check_float("toggle exit distance floor 4.5", out.distance,
                4.5f);

    /* Orbit pitch clamps differ by mode; drag zero no-op;
     * pan entry preserves offset on re-enter. */
    lp_camera_rig_default_state(&rig);
    lp_camera_rig_orbit(&rig, 0.0f, 2.0f, &out);
    check_float("orbit pitch floor -0.45", out.pitch, -0.45f);
    rig.mode = LP_CAMERA_RIG_MOUSELOOK;
    lp_camera_rig_orbit(&rig, 0.0f, -2.0f, &out);
    check_float("mouselook pitch floor -1.42", out.pitch,
                -1.42f);
    lp_camera_rig_default_state(&rig);
    lp_camera_rig_handle_drag(&rig, 0.0f, 0.0f, &out);
    check_float("zero drag yaw same", out.yaw, rig.yaw);
    check_int("zero drag mode same", out.mode, rig.mode);
    lp_camera_rig_enter_camera_only_pan(&rig, &rig);
    lp_camera_rig_handle_drag(&rig, 10.0f, 10.0f, &rig);
    const float fx = rig.free_offset[0];
    lp_camera_rig_enter_camera_only_pan(&rig, &out);
    check_float("pan re-enter preserves offset",
                out.free_offset[0], fx);

    /* resolveMono mouselook + focus anchor. */
    lp_camera_rig_default_state(&rig);
    rig.mode = LP_CAMERA_RIG_MOUSELOOK;
    rig.yaw = 0.0f;
    rig.pitch = 0.0f;
    lp_camera_rig_resolve_mono(&rig, avatar, 1.62f, &pose);
    check_float("mouselook eye x", pose.eye[0], 128.0f);
    check_float("mouselook eye z head", pose.eye[2], 26.62f);
    check_float("mouselook center +X", pose.center[0], 129.0f);
    check_float("mouselook center z", pose.center[2], 26.62f);
    rig.mode = LP_CAMERA_RIG_FOCUS;
    rig.has_focus_target = 1;
    rig.focus_target[0] = 10.0f;
    rig.focus_target[1] = 20.0f;
    rig.focus_target[2] = 30.0f;
    lp_camera_rig_resolve_mono(&rig, avatar, 1.62f, &pose);
    check_float("focus center x", pose.center[0], 10.0f);
    check_float("focus center z", pose.center[2], 30.0f);

    std::printf("camera_rig_coupling_harness: %d checks, "
                "%d failures\n", checks, failures);
    return failures ? 1 : 0;
}
