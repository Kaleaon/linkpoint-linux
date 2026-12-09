/*
 * quickprefs_harness — non-Qt check of the mirror-cycle-344
 * QuickPrefsDrawer contract (Dec 9, 2026: Kaleaon/Linkpoint-Android
 * remote commit a60b1d1c "feat(viewer): add new UI layout packs and
 * movement preferences", parent cea65f1a; remote Android main
 * d7557524, v2.0.0.106 "Linkpoint 2.0.4", LIVE).
 *
 * This harness pins QuickPrefsDrawer.kt blob
 * ace465e8c94a054bada1262de3102aaa1a1e738a (16,047 B / 396 lines)
 * — fetched fresh via the GitHub API and SHA-verified this cycle —
 * plus Prefs.kt blob 10a46f9e (31,367 B / 622 lines), ViewerHost.kt
 * blob a545103611e0f825089b4340a1482bfd01ddaf7e (85,979 B),
 * WorldScreen.kt blob 005e11213901af53a959f0ea54829bea25f1cc4b
 * (112,775 B), core/scene/CameraRig.kt blob 31f529d42f2216c4e47ae8b
 * 30db077cb69d5a7ec (8,646 B), the trunk ViewerSession.kt blob
 * f43ea556c8de61372c75d2bcd7fb547f9c09f111 (287,671 B),
 * WorldRenderOptimization.kt blob 4b2f03d21ea675273ce29983c30d0591
 * addfbd35 (23,767 B), AvatarComplexity.kt blob 05bdf731c4611d7df0
 * 37d141208caab36297a094 (4,040 B), and PhototoolsDrawer.kt blob
 * 0532724db42932639f7997c71f56a2bca94b3f82 (23,331 B;
 * buildPhototoolsSky :441). The pure companions (drawer open /
 * close, chip labels, hover clamp / snap / reset / sync rules,
 * hover key + format, complexity step + label, draw UI range,
 * camera rig defaults / reset / preset apply, sky preset params)
 * are computed FOR REAL by the stub; every counted session verb
 * fails honestly as LP_NOT_LINKED.
 *
 * What this harness pins (do NOT "fix" these — they are the landed
 * behaviour):
 *  - Mount: "Quick" chip (world_quick_prefs_chip) toggles
 *    ActiveWorldTool.QUICK_PREFS; drawer testTag
 *    world_quick_prefs_drawer, TopStart, max 420 dp wide, 440 dp
 *    tall; title "Quick-Prefs", subtitle "Movement · Camera ·
 *    Lighting · Graphics".
 *  - Active preset chips reset to Region / Rear on EVERY open
 *    (remember-state); the chip selection is NOT the state of
 *    record — the rig / fixed environment is.
 *  - Movement chip labels: "D-Pad" / "Touch Joystick"; axis row
 *    only when JOYSTICK; axis labels "Turn Left / Right" /
 *    "Strafe Left / Right".
 *  - Hover: slider -0.50..+0.50, snap |v| < 0.015 -> 0; clamp
 *    +/-0.50 then |raw| < 0.004 -> 0; Reset enabled iff |hover|
 *    > 0.004; restore syncs to the grid iff |saved| > 0.005;
 *    220 ms debounce; per-avatar key "avatar_hover_z_<uuid>";
 *    label "%+.2f m".
 *  - Complexity step: (v / 5000).roundToInt() * 5000 clamped to
 *    20,000..350,000 — roundToInt is half UP toward +inf, so
 *    22,500 -> 25,000; label "<k>k ARC", 2,500 -> "3k ARC".
 *  - Draw slider range 64..256 m is the UI range only; the pref
 *    spans 32..512 m, default 128 m (the Prefs.kt comment saying
 *    64..256 / 160 is wrong; the code governs).
 *  - Camera presets verbatim: Rear ORBIT 0.28 / 6.5; Front ORBIT
 *    yaw+PI 0.14 / 3.8; Side ORBIT yaw+PI/2 0.18 / 4.6; Overhead
 *    ORBIT 1.15 / 12.0; Mouselook toggles (enter clamps pitch to
 *    [-1.2, 1.2]; leave -> ORBIT, distance >= 4.5, pitch in
 *    [-0.45, 1.42]). Reset -> ORBIT, pitch 0.32, distance 7.5,
 *    yaw UNCHANGED. Rig defaults ORBIT / yaw 0 / pitch 0.32 /
 *    distance 7.5.
 *  - Sky presets verbatim: Region clears the fixed environment
 *    (no params); Midday / Portrait / Sunset / Midnight carry
 *    the eight override numbers; the fixed environment sticks
 *    across region changes / teleports until cleared and is
 *    never persisted.
 *  - Always Run is session-local, never persisted; setAlwaysRun
 *    sends SetAlwaysRun (Low 88) when connected. Fly is
 *    drawer-local state riding the movement channel; no fly
 *    session verb exists.
 *  - D-C344-4: Kotlin roundToInt is (int)floor(v + 0.5), NOT C
 *    roundf and NOT round-half-to-even.
 *
 * SPDX-License-Identifier: MIT
 */
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cmath>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check_str(const char* name, const char* got,
                      const char* want) {
    checks++;
    const int ok = got != nullptr && want != nullptr &&
                   std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %s\n", got ? got : "(null)");
        std::printf("      want: %s\n", want ? want : "(null)");
        failures++;
    }
}

static void check_status(const char* name, LpStatus got, LpStatus want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %d\n", (int)got);
        std::printf("      want: %d\n", (int)want);
        failures++;
    }
}

static void check_int(const char* name, long long got, long long want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %lld\n", got);
        std::printf("      want: %lld\n", want);
        failures++;
    }
}

static void check_float(const char* name, float got, float want) {
    checks++;
    const float d = got - want;
    const int ok = d > -1e-5f && d < 1e-5f;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %f\n", (double)got);
        std::printf("      want: %f\n", (double)want);
        failures++;
    }
}

static void check_double(const char* name, double got, double want) {
    checks++;
    const double d = got - want;
    const int ok = d > -1e-12 && d < 1e-12;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %f\n", got);
        std::printf("      want: %f\n", want);
        failures++;
    }
}

int main() {
    char buf[256];
    char buf2[256];
    LpQuickPrefsDrawerState st;
    LpQuickPrefsCameraRig rig, out;
    LpQuickPrefsSkyParams sky;

    std::printf("defaults\n");
    check_status("defaults status",
        lp_quickprefs_defaults(&st), LP_OK);
    check_int("defaults open", st.open, 0);
    check_int("defaults flying", st.is_flying, 0);
    check_int("defaults always_run", st.always_run, 0);
    check_int("defaults presence", st.presence_status,
              LP_PRESENCE_ONLINE);
    check_int("defaults style", st.movement_style,
              LP_MOVEMENT_CONTROL_STYLE_DPAD);
    check_int("defaults axis", st.joystick_axis_mode,
              LP_JOYSTICK_HORIZONTAL_MODE_TURN);
    check_float("defaults hover", st.hover_height, 0.0f);
    check_float("defaults draw", st.draw_distance_meters, 128.0f);
    check_int("defaults complexity", st.max_avatar_complexity,
              120000);
    check_int("defaults glow", st.glow_on, 1);
    check_int("defaults battery", st.battery_saver_enabled, 0);
    check_int("defaults sky", st.active_sky_preset,
              LP_QUICKPREFS_SKY_REGION);
    check_int("defaults cam", st.active_cam_preset,
              LP_QUICKPREFS_CAM_REAR);
    check_status("defaults NULL",
        lp_quickprefs_defaults(nullptr), LP_INVALID_ARGUMENT);

    std::printf("open/close\n");
    st.active_sky_preset = LP_QUICKPREFS_SKY_MIDNIGHT;
    st.active_cam_preset = LP_QUICKPREFS_CAM_MOUSELOOK;
    check_status("open status", lp_quickprefs_open(&st), LP_OK);
    check_int("open flag", lp_quickprefs_is_open(&st), 1);
    check_int("open resets sky", st.active_sky_preset,
              LP_QUICKPREFS_SKY_REGION);
    check_int("open resets cam", st.active_cam_preset,
              LP_QUICKPREFS_CAM_REAR);
    check_status("close status", lp_quickprefs_close(&st), LP_OK);
    check_int("close flag", lp_quickprefs_is_open(&st), 0);
    check_int("close keeps sky", st.active_sky_preset,
              LP_QUICKPREFS_SKY_REGION);
    check_status("open NULL",
        lp_quickprefs_open(nullptr), LP_INVALID_ARGUMENT);
    check_status("close NULL",
        lp_quickprefs_close(nullptr), LP_INVALID_ARGUMENT);
    check_int("is_open NULL", lp_quickprefs_is_open(nullptr), 0);

    std::printf("flying\n");
    check_status("set_flying 1",
        lp_quickprefs_set_flying(&st, 1), LP_OK);
    check_int("flying set", st.is_flying, 1);
    check_status("set_flying 0",
        lp_quickprefs_set_flying(&st, 0), LP_OK);
    check_int("flying cleared", st.is_flying, 0);
    check_status("set_flying 2",
        lp_quickprefs_set_flying(&st, 2), LP_INVALID_ARGUMENT);
    check_status("set_flying NULL",
        lp_quickprefs_set_flying(nullptr, 1), LP_INVALID_ARGUMENT);

    std::printf("movement labels\n");
    check_status("style label DPAD",
        lp_quickprefs_movement_style_label(
            LP_MOVEMENT_CONTROL_STYLE_DPAD, buf, sizeof(buf)),
        LP_OK);
    check_str("style label DPAD text", buf, "D-Pad");
    check_status("style label JOYSTICK",
        lp_quickprefs_movement_style_label(
            LP_MOVEMENT_CONTROL_STYLE_JOYSTICK, buf, sizeof(buf)),
        LP_OK);
    check_str("style label JOYSTICK text", buf, "Touch Joystick");
    check_status("style label unknown",
        lp_quickprefs_movement_style_label(
            (LpMovementControlStyle)99, buf, sizeof(buf)),
        LP_INVALID_ARGUMENT);
    check_status("style label tiny",
        lp_quickprefs_movement_style_label(
            LP_MOVEMENT_CONTROL_STYLE_DPAD, buf, 4),
        LP_INVALID_ARGUMENT);
    check_status("style label NULL",
        lp_quickprefs_movement_style_label(
            LP_MOVEMENT_CONTROL_STYLE_DPAD, nullptr, sizeof(buf)),
        LP_INVALID_ARGUMENT);
    check_status("axis label TURN",
        lp_quickprefs_joystick_mode_label(
            LP_JOYSTICK_HORIZONTAL_MODE_TURN, buf, sizeof(buf)),
        LP_OK);
    check_str("axis label TURN text", buf, "Turn Left / Right");
    check_status("axis label STRAFE",
        lp_quickprefs_joystick_mode_label(
            LP_JOYSTICK_HORIZONTAL_MODE_STRAFE, buf, sizeof(buf)),
        LP_OK);
    check_str("axis label STRAFE text", buf, "Strafe Left / Right");
    check_status("axis label unknown",
        lp_quickprefs_joystick_mode_label(
            (LpJoystickHorizontalMode)99, buf, sizeof(buf)),
        LP_INVALID_ARGUMENT);
    check_status("axis label tiny",
        lp_quickprefs_joystick_mode_label(
            LP_JOYSTICK_HORIZONTAL_MODE_TURN, buf, 4),
        LP_INVALID_ARGUMENT);
    check_int("axis row DPAD",
        lp_quickprefs_show_axis_row(
            LP_MOVEMENT_CONTROL_STYLE_DPAD), 0);
    check_int("axis row JOYSTICK",
        lp_quickprefs_show_axis_row(
            LP_MOVEMENT_CONTROL_STYLE_JOYSTICK), 1);

    std::printf("hover\n");
    check_float("clamp -0.6", lp_quickprefs_hover_clamp(-0.6f), -0.5f);
    check_float("clamp 0.6", lp_quickprefs_hover_clamp(0.6f), 0.5f);
    check_float("clamp 0.003", lp_quickprefs_hover_clamp(0.003f),
                0.0f);
    check_float("clamp -0.003", lp_quickprefs_hover_clamp(-0.003f),
                0.0f);
    check_float("clamp 0.004", lp_quickprefs_hover_clamp(0.004f),
                0.004f);
    check_float("clamp -0.004", lp_quickprefs_hover_clamp(-0.004f),
                -0.004f);
    check_float("clamp 0.25", lp_quickprefs_hover_clamp(0.25f),
                0.25f);
    check_float("snap 0.014", lp_quickprefs_hover_snap(0.014f),
                0.0f);
    check_float("snap -0.014", lp_quickprefs_hover_snap(-0.014f),
                0.0f);
    check_float("snap 0.015", lp_quickprefs_hover_snap(0.015f),
                0.015f);
    check_float("snap -0.015", lp_quickprefs_hover_snap(-0.015f),
                -0.015f);
    check_float("snap 0.5", lp_quickprefs_hover_snap(0.5f), 0.5f);
    check_int("reset off 0",
        lp_quickprefs_hover_reset_enabled(0.0f), 0);
    check_int("reset off 0.004",
        lp_quickprefs_hover_reset_enabled(0.004f), 0);
    check_int("reset on 0.005",
        lp_quickprefs_hover_reset_enabled(0.005f), 1);
    check_int("reset on -0.5",
        lp_quickprefs_hover_reset_enabled(-0.5f), 1);
    check_int("sync off 0.005",
        lp_quickprefs_hover_needs_sync(0.005f), 0);
    check_int("sync on 0.0051",
        lp_quickprefs_hover_needs_sync(0.0051f), 1);
    check_int("sync off 0", lp_quickprefs_hover_needs_sync(0.0f), 0);
    check_int("sync on -0.006",
        lp_quickprefs_hover_needs_sync(-0.006f), 1);
    check_status("hover key",
        lp_quickprefs_hover_key(
            "2d6daa51-3192-6794-8e2e-a15f8338ec30",
            buf, sizeof(buf)), LP_OK);
    check_str("hover key text", buf,
              "avatar_hover_z_2d6daa51-3192-6794-8e2e-a15f8338ec30");
    check_status("hover key NULL uuid",
        lp_quickprefs_hover_key(nullptr, buf, sizeof(buf)),
        LP_INVALID_ARGUMENT);
    check_status("hover key empty uuid",
        lp_quickprefs_hover_key("", buf, sizeof(buf)),
        LP_INVALID_ARGUMENT);
    check_status("hover key tiny",
        lp_quickprefs_hover_key(
            "2d6daa51-3192-6794-8e2e-a15f8338ec30", buf, 8),
        LP_INVALID_ARGUMENT);
    check_status("hover format +0.25",
        lp_quickprefs_hover_format(0.25f, buf, sizeof(buf)), LP_OK);
    check_str("hover format +0.25 text", buf, "+0.25 m");
    check_status("hover format -0.5",
        lp_quickprefs_hover_format(-0.5f, buf, sizeof(buf)), LP_OK);
    check_str("hover format -0.5 text", buf, "-0.50 m");
    check_status("hover format 0",
        lp_quickprefs_hover_format(0.0f, buf, sizeof(buf)), LP_OK);
    check_str("hover format 0 text", buf, "+0.00 m");
    check_status("hover format NULL",
        lp_quickprefs_hover_format(0.25f, nullptr, sizeof(buf)),
        LP_INVALID_ARGUMENT);

    std::printf("complexity\n");
    check_int("step 20000",
        lp_quickprefs_complexity_step(20000.0f), 20000);
    check_int("step 22500 half-up",
        lp_quickprefs_complexity_step(22500.0f), 25000);
    check_int("step 27500",
        lp_quickprefs_complexity_step(27500.0f), 30000);
    check_int("step 123456",
        lp_quickprefs_complexity_step(123456.0f), 125000);
    check_int("step 100 clamps",
        lp_quickprefs_complexity_step(100.0f), 20000);
    check_int("step 400000 clamps",
        lp_quickprefs_complexity_step(400000.0f), 350000);
    check_int("step 350000",
        lp_quickprefs_complexity_step(350000.0f), 350000);
    check_int("step 0 clamps",
        lp_quickprefs_complexity_step(0.0f), 20000);
    check_status("complexity label 120000",
        lp_quickprefs_complexity_label(120000, buf, sizeof(buf)),
        LP_OK);
    check_str("complexity label 120000 text", buf, "120k ARC");
    check_status("complexity label 20000",
        lp_quickprefs_complexity_label(20000, buf, sizeof(buf)),
        LP_OK);
    check_str("complexity label 20000 text", buf, "20k ARC");
    check_status("complexity label 350000",
        lp_quickprefs_complexity_label(350000, buf, sizeof(buf)),
        LP_OK);
    check_str("complexity label 350000 text", buf, "350k ARC");
    check_status("complexity label 2500 half-up",
        lp_quickprefs_complexity_label(2500, buf, sizeof(buf)),
        LP_OK);
    check_str("complexity label 2500 text", buf, "3k ARC");
    check_status("complexity label NULL",
        lp_quickprefs_complexity_label(120000, nullptr,
                                       sizeof(buf)),
        LP_INVALID_ARGUMENT);

    std::printf("draw ui range\n");
    check_int("draw ui 64", lp_quickprefs_draw_in_ui_range(64.0f), 1);
    check_int("draw ui 256",
        lp_quickprefs_draw_in_ui_range(256.0f), 1);
    check_int("draw ui 63.9",
        lp_quickprefs_draw_in_ui_range(63.9f), 0);
    check_int("draw ui 256.1",
        lp_quickprefs_draw_in_ui_range(256.1f), 0);

    std::printf("camera rig\n");
    check_status("rig defaults",
        lp_quickprefs_camera_rig_defaults(&rig), LP_OK);
    check_int("rig default mode", rig.mode, LP_CAMERA_ORBIT);
    check_float("rig default yaw", rig.yaw, 0.0f);
    check_float("rig default pitch", rig.pitch, 0.32f);
    check_float("rig default distance", rig.distance, 7.5f);
    check_status("rig defaults NULL",
        lp_quickprefs_camera_rig_defaults(nullptr),
        LP_INVALID_ARGUMENT);
    rig.mode = LP_CAMERA_MOUSELOOK;
    rig.yaw = 1.0f;
    rig.pitch = 1.0f;
    rig.distance = 20.0f;
    check_status("reset status",
        lp_quickprefs_camera_reset(&rig, &out), LP_OK);
    check_int("reset mode", out.mode, LP_CAMERA_ORBIT);
    check_float("reset yaw kept", out.yaw, 1.0f);
    check_float("reset pitch", out.pitch, 0.32f);
    check_float("reset distance", out.distance, 7.5f);
    check_status("reset NULL current",
        lp_quickprefs_camera_reset(nullptr, &out),
        LP_INVALID_ARGUMENT);
    check_status("reset NULL out",
        lp_quickprefs_camera_reset(&rig, nullptr),
        LP_INVALID_ARGUMENT);
    rig.mode = LP_CAMERA_ORBIT;
    rig.yaw = 0.3f;
    rig.pitch = 0.32f;
    rig.distance = 7.5f;
    check_status("preset Rear",
        lp_quickprefs_camera_preset_apply(
            &rig, LP_QUICKPREFS_CAM_REAR, &out), LP_OK);
    check_int("Rear mode", out.mode, LP_CAMERA_ORBIT);
    check_float("Rear yaw kept", out.yaw, 0.3f);
    check_float("Rear pitch", out.pitch, 0.28f);
    check_float("Rear distance", out.distance, 6.5f);
    check_status("preset Front",
        lp_quickprefs_camera_preset_apply(
            &rig, LP_QUICKPREFS_CAM_FRONT, &out), LP_OK);
    check_int("Front mode", out.mode, LP_CAMERA_ORBIT);
    check_float("Front yaw +PI", out.yaw, 0.3f + 3.141592653589793f);
    check_float("Front pitch", out.pitch, 0.14f);
    check_float("Front distance", out.distance, 3.8f);
    check_status("preset Side",
        lp_quickprefs_camera_preset_apply(
            &rig, LP_QUICKPREFS_CAM_SIDE, &out), LP_OK);
    check_int("Side mode", out.mode, LP_CAMERA_ORBIT);
    check_float("Side yaw +PI/2", out.yaw,
                0.3f + 3.141592653589793f / 2.0f);
    check_float("Side pitch", out.pitch, 0.18f);
    check_float("Side distance", out.distance, 4.6f);
    check_status("preset Overhead",
        lp_quickprefs_camera_preset_apply(
            &rig, LP_QUICKPREFS_CAM_OVERHEAD, &out), LP_OK);
    check_int("Overhead mode", out.mode, LP_CAMERA_ORBIT);
    check_float("Overhead yaw kept", out.yaw, 0.3f);
    check_float("Overhead pitch", out.pitch, 1.15f);
    check_float("Overhead distance", out.distance, 12.0f);
    check_status("preset Mouselook enter",
        lp_quickprefs_camera_preset_apply(
            &rig, LP_QUICKPREFS_CAM_MOUSELOOK, &out), LP_OK);
    check_int("Mouselook enter mode", out.mode, LP_CAMERA_MOUSELOOK);
    check_float("Mouselook enter pitch", out.pitch, 0.32f);
    check_float("Mouselook enter distance", out.distance, 7.5f);
    rig.mode = LP_CAMERA_MOUSELOOK;
    rig.yaw = 0.3f;
    rig.pitch = 1.3f;
    rig.distance = 2.0f;
    check_status("preset Mouselook leave",
        lp_quickprefs_camera_preset_apply(
            &rig, LP_QUICKPREFS_CAM_MOUSELOOK, &out), LP_OK);
    check_int("Mouselook leave mode", out.mode, LP_CAMERA_ORBIT);
    check_float("Mouselook leave pitch kept", out.pitch, 1.3f);
    check_float("Mouselook leave distance floor", out.distance,
                4.5f);
    rig.pitch = 1.5f;
    check_status("preset Mouselook leave pitch clamp",
        lp_quickprefs_camera_preset_apply(
            &rig, LP_QUICKPREFS_CAM_MOUSELOOK, &out), LP_OK);
    check_float("Mouselook leave pitch clamped", out.pitch, 1.42f);
    rig.mode = LP_CAMERA_ORBIT;
    rig.pitch = 1.3f;
    check_status("preset Mouselook enter pitch clamp",
        lp_quickprefs_camera_preset_apply(
            &rig, LP_QUICKPREFS_CAM_MOUSELOOK, &out), LP_OK);
    check_float("Mouselook enter pitch clamped", out.pitch, 1.2f);
    check_status("preset unknown",
        lp_quickprefs_camera_preset_apply(
            &rig, (LpQuickPrefsCameraPreset)99, &out),
        LP_INVALID_ARGUMENT);
    check_status("preset NULL current",
        lp_quickprefs_camera_preset_apply(
            nullptr, LP_QUICKPREFS_CAM_REAR, &out),
        LP_INVALID_ARGUMENT);
    check_status("cam label Rear",
        lp_quickprefs_camera_preset_label(
            LP_QUICKPREFS_CAM_REAR, buf, sizeof(buf)), LP_OK);
    check_str("cam label Rear text", buf, "Rear");
    check_status("cam label Front",
        lp_quickprefs_camera_preset_label(
            LP_QUICKPREFS_CAM_FRONT, buf, sizeof(buf)), LP_OK);
    check_str("cam label Front text", buf, "Front");
    check_status("cam label Side",
        lp_quickprefs_camera_preset_label(
            LP_QUICKPREFS_CAM_SIDE, buf, sizeof(buf)), LP_OK);
    check_str("cam label Side text", buf, "Side");
    check_status("cam label Overhead",
        lp_quickprefs_camera_preset_label(
            LP_QUICKPREFS_CAM_OVERHEAD, buf, sizeof(buf)), LP_OK);
    check_str("cam label Overhead text", buf, "Overhead");
    check_status("cam label Mouselook",
        lp_quickprefs_camera_preset_label(
            LP_QUICKPREFS_CAM_MOUSELOOK, buf, sizeof(buf)), LP_OK);
    check_str("cam label Mouselook text", buf, "Mouselook");
    check_status("cam label unknown",
        lp_quickprefs_camera_preset_label(
            (LpQuickPrefsCameraPreset)99, buf, sizeof(buf)),
        LP_INVALID_ARGUMENT);

    std::printf("sky presets\n");
    check_int("sky Region not fixed",
        lp_quickprefs_sky_preset_is_fixed(
            LP_QUICKPREFS_SKY_REGION), 0);
    check_int("sky Midday fixed",
        lp_quickprefs_sky_preset_is_fixed(
            LP_QUICKPREFS_SKY_MIDDAY), 1);
    check_int("sky Portrait fixed",
        lp_quickprefs_sky_preset_is_fixed(
            LP_QUICKPREFS_SKY_PORTRAIT), 1);
    check_int("sky Sunset fixed",
        lp_quickprefs_sky_preset_is_fixed(
            LP_QUICKPREFS_SKY_SUNSET), 1);
    check_int("sky Midnight fixed",
        lp_quickprefs_sky_preset_is_fixed(
            LP_QUICKPREFS_SKY_MIDNIGHT), 1);
    check_int("sky unknown not fixed",
        lp_quickprefs_sky_preset_is_fixed(
            (LpQuickPrefsSkyPreset)99), 0);
    check_status("sky params Midday",
        lp_quickprefs_sky_preset_params(
            LP_QUICKPREFS_SKY_MIDDAY, &sky), LP_OK);
    check_double("Midday azimuth", sky.azimuth_deg, 20.0);
    check_double("Midday elevation", sky.elevation_deg, 76.0);
    check_double("Midday sun r", sky.sunlight[0], 0.95);
    check_double("Midday sun g", sky.sunlight[1], 0.96);
    check_double("Midday sun b", sky.sunlight[2], 1.0);
    check_double("Midday amb r", sky.ambient[0], 0.32);
    check_double("Midday blueH b", sky.blue_horizon[2], 0.78);
    check_double("Midday blueD g", sky.blue_density[1], 0.48);
    check_double("Midday haze", sky.haze_horizon, 0.14);
    check_double("Midday stars", sky.star_brightness, 0.0);
    check_status("sky params Portrait",
        lp_quickprefs_sky_preset_params(
            LP_QUICKPREFS_SKY_PORTRAIT, &sky), LP_OK);
    check_double("Portrait azimuth", sky.azimuth_deg, 42.0);
    check_double("Portrait elevation", sky.elevation_deg, 52.0);
    check_double("Portrait sun r", sky.sunlight[0], 0.92);
    check_double("Portrait amb g", sky.ambient[1], 0.56);
    check_double("Portrait blueH r", sky.blue_horizon[0], 0.62);
    check_double("Portrait blueD b", sky.blue_density[2], 0.72);
    check_double("Portrait haze", sky.haze_horizon, 0.12);
    check_double("Portrait stars", sky.star_brightness, 0.0);
    check_status("sky params Sunset",
        lp_quickprefs_sky_preset_params(
            LP_QUICKPREFS_SKY_SUNSET, &sky), LP_OK);
    check_double("Sunset azimuth", sky.azimuth_deg, 265.0);
    check_double("Sunset elevation", sky.elevation_deg, 6.0);
    check_double("Sunset sun g", sky.sunlight[1], 0.44);
    check_double("Sunset amb b", sky.ambient[2], 0.22);
    check_double("Sunset blueH r", sky.blue_horizon[0], 0.84);
    check_double("Sunset blueD r", sky.blue_density[0], 0.22);
    check_double("Sunset haze", sky.haze_horizon, 0.46);
    check_double("Sunset stars", sky.star_brightness, 120.0);
    check_status("sky params Midnight",
        lp_quickprefs_sky_preset_params(
            LP_QUICKPREFS_SKY_MIDNIGHT, &sky), LP_OK);
    check_double("Midnight azimuth", sky.azimuth_deg, 180.0);
    check_double("Midnight elevation", sky.elevation_deg, -28.0);
    check_double("Midnight sun b", sky.sunlight[2], 0.16);
    check_double("Midnight amb r", sky.ambient[0], 0.08);
    check_double("Midnight blueH g", sky.blue_horizon[1], 0.09);
    check_double("Midnight blueD g", sky.blue_density[1], 0.07);
    check_double("Midnight haze", sky.haze_horizon, 0.20);
    check_double("Midnight stars", sky.star_brightness, 500.0);
    check_status("sky params Region",
        lp_quickprefs_sky_preset_params(
            LP_QUICKPREFS_SKY_REGION, &sky), LP_INVALID_ARGUMENT);
    check_status("sky params NULL",
        lp_quickprefs_sky_preset_params(
            LP_QUICKPREFS_SKY_MIDDAY, nullptr),
        LP_INVALID_ARGUMENT);
    check_status("sky label Region",
        lp_quickprefs_sky_preset_label(
            LP_QUICKPREFS_SKY_REGION, buf, sizeof(buf)), LP_OK);
    check_str("sky label Region text", buf, "Region");
    check_status("sky label Midday",
        lp_quickprefs_sky_preset_label(
            LP_QUICKPREFS_SKY_MIDDAY, buf, sizeof(buf)), LP_OK);
    check_str("sky label Midday text", buf, "Midday");
    check_status("sky label Portrait",
        lp_quickprefs_sky_preset_label(
            LP_QUICKPREFS_SKY_PORTRAIT, buf, sizeof(buf)), LP_OK);
    check_str("sky label Portrait text", buf, "Portrait");
    check_status("sky label Sunset",
        lp_quickprefs_sky_preset_label(
            LP_QUICKPREFS_SKY_SUNSET, buf, sizeof(buf)), LP_OK);
    check_str("sky label Sunset text", buf, "Sunset");
    check_status("sky label Midnight",
        lp_quickprefs_sky_preset_label(
            LP_QUICKPREFS_SKY_MIDNIGHT, buf, sizeof(buf)), LP_OK);
    check_str("sky label Midnight text", buf, "Midnight");
    check_status("sky label unknown",
        lp_quickprefs_sky_preset_label(
            (LpQuickPrefsSkyPreset)99, buf, sizeof(buf)),
        LP_INVALID_ARGUMENT);

    std::printf("session verbs\n");
    check_status("get_state NOT_LINKED",
        lp_quickprefs_get_state(&st), LP_NOT_LINKED);
    check_int("get_state echoes closed", st.open, 0);
    check_int("get_state echoes ONLINE", st.presence_status,
              LP_PRESENCE_ONLINE);
    check_float("get_state echoes draw", st.draw_distance_meters,
                128.0f);
    check_status("get_state NULL",
        lp_quickprefs_get_state(nullptr), LP_INVALID_ARGUMENT);
    check_status("set_always_run 1 NOT_LINKED",
        lp_quickprefs_set_always_run(1), LP_NOT_LINKED);
    check_status("set_always_run 0 NOT_LINKED",
        lp_quickprefs_set_always_run(0), LP_NOT_LINKED);
    check_status("set_always_run 2",
        lp_quickprefs_set_always_run(2), LP_INVALID_ARGUMENT);
    check_status("set_hover 0.1/0 NOT_LINKED",
        lp_quickprefs_set_hover_height(0.1f, 0), LP_NOT_LINKED);
    check_status("set_hover -0.5/1 NOT_LINKED",
        lp_quickprefs_set_hover_height(-0.5f, 1), LP_NOT_LINKED);
    check_status("set_hover sync 2",
        lp_quickprefs_set_hover_height(0.1f, 2),
        LP_INVALID_ARGUMENT);
    check_status("apply_sky Region NOT_LINKED",
        lp_quickprefs_apply_sky_preset(LP_QUICKPREFS_SKY_REGION),
        LP_NOT_LINKED);
    check_status("apply_sky Midnight NOT_LINKED",
        lp_quickprefs_apply_sky_preset(LP_QUICKPREFS_SKY_MIDNIGHT),
        LP_NOT_LINKED);
    check_status("apply_sky unknown",
        lp_quickprefs_apply_sky_preset((LpQuickPrefsSkyPreset)99),
        LP_INVALID_ARGUMENT);
    check_status("clear_fixed NOT_LINKED",
        lp_quickprefs_clear_fixed_environment(), LP_NOT_LINKED);

    (void)buf2;
    std::printf("quickprefs: %d checks, %d failures\n", checks,
                failures);
    return failures == 0 ? 0 : 1;
}
