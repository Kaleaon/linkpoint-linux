/*
 * camera_harness — non-Qt check of the linkpoint-base C ABI
 * camera presets + LEAP-style camera API surface (U-61, design §14).
 *
 * SPDX-License-Identifier: MIT
 *
 * Mirrors the base landing (Kaleaon/linkpoint-base remote main
 * fe95aaba, Nov 30, 2026): core/scene/Camera.kt (six pinned
 * presets, resolve math, `# linkpoint-camera-presets v1` format),
 * core/scene/LeapCamera.kt (LLAgent/getCamera reply map),
 * core/ViewerSession.kt camera verbs (:2097-2210), and
 * core/mode/ViewerMode.kt (first-person default D56.4). Pinned
 * field-for-field against remote fe95aaba — NOT from the stale
 * local base-seed clone.
 *
 * Against the stub every session call must fail honestly (rc 1 /
 * -1) — that is the expected result and proves the header, the
 * structs and the call shapes compile, link and run. The ONE
 * exception is lp_camera_builtin_preset: the six preset values
 * are pinned constants of the contract itself (viewer preset
 * files at cf586871 + Penny Patton table), so the stub answers
 * them from the same table the header documents — the harness
 * checks all six against the pinned values, and those checks
 * PASS against the stub by design.
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) each check below states what the real .so must return,
 * taken from the base's own tests (CameraTest 20 +
 * CameraSessionTest 9, suite 1218) and the resolve math:
 *   Rear View resolved at the origin facing +X (identity
 *   rotation): focus = (1, 0, 1); camera offset
 *   (-3, 0, 0.75) x 0.90322577953338623 = (-2.70967734, 0,
 *   0.67741933); position = (-1.70967734, 0, 1.67741933);
 *   mode ThirdPerson; fov 1.047197551 rad.
 *   Front View at the origin facing +X: focus (0, 0, 0);
 *   camera offset (2.2, 0, 0) x 0.90322577953338623 =
 *   (1.98709672, 0, 0); position (1.98709672, 0, 0).
 *   Side View at the origin facing +X: focus (1.5, 0.7, 1.0);
 *   camera offset (-0.90322578, 0.63225805, 0.45161289);
 *   position (0.59677422, 1.33225805, 1.45161289).
 *   Penny Patton Left at the origin facing +X: focus
 *   (0.9, 0.7, 0.2); camera offset (-2, 0.4, -0.2) x 0.90322578
 *   x 1.5 = (-2.70967734, 0.54193547, -0.27096774); position
 *   (-1.80967734, 1.24193547, -0.07096774).
 *   getCamera reply for the default state (Rear View at the
 *   origin, facing +X): position (-1.70967734, 0, 1.67741933),
 *   rotation the lookAt quaternion from that eye to focus
 *   (1, 0, 1), fov 1.047197551, focus_position (1, 0, 1).
 *   apply "Rear View" -> 1; apply unknown name -> 0 + notice;
 *   save a named custom -> 1; save a blank-named custom -> 0;
 *   delete a custom -> 1 (active falls back to "Rear View");
 *   delete a built-in -> 0; reset -> 0 (Rear View, no customs).
 *   dispatch "LLAgent"/"getCamera" -> 1 with the reply;
 *   any other api/op -> 0.
 *
 * Traps this harness pins (do not "fix" them): the preset-file
 * zoomFraction is 0.90322577953338623 — the survey's 0.9 is the
 * rounded settings default, NOT the file value; the focus offset
 * is UNSCALED on resolve (no scale key exists for it); the
 * file-level PresetCameraActive "Default" is a leftover — the
 * default active preset is "Rear View"; getCamera exists at
 * cf586871 too (26.5's note announced it, it is not 26.5-new in
 * code); Kokua's five extra presets (Left/Right/Top/FPS/Nearer)
 * are UNPINNED — no values are invented and no symbol for them
 * exists; there is NO LEAP transport symbol (child process /
 * stdin/stdout LLSD pumps do not exist in core); no orbit
 * controller symbol (U-66); no follow-cam symbols
 * (setCameraParams / removeCameraParams); the viewer's live
 * camera adds mThirdPersonHeadOffset on top of the frame centre,
 * which the core does not model — resolve starts from the avatar
 * root position and the shell refines with head height.
 */
#include <cmath>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int feq(float a, float b) {
    return std::fabs(a - b) < 1e-6f;
}

static int veq3(const float a[3], float x, float y, float z) {
    return feq(a[0], x) && feq(a[1], y) && feq(a[2], z);
}

static void expect_preset(int32_t index, const char* name,
                          float cx, float cy, float cz,
                          float fx, float fy, float fz,
                          float offset_scale) {
    LpCameraPreset p;
    std::memset(&p, 0, sizeof(p));
    int rc = lp_camera_builtin_preset(index, &p);
    std::printf("builtin_preset(%d): rc=%d name=\"%s\" "
                "cam=(%.8g,%.8g,%.8g) focus=(%.8g,%.8g,%.8g) "
                "fov=%.9g scale=%.8g zoom=%.14g\n",
                (int)index, rc, p.name,
                p.camera_offset[0], p.camera_offset[1], p.camera_offset[2],
                p.focus_offset[0], p.focus_offset[1], p.focus_offset[2],
                p.fov_radians, p.offset_scale, p.zoom_fraction);
    char label[160];
    std::snprintf(label, sizeof(label),
                  "builtin_preset(%d) rc 0", (int)index);
    check(label, rc == 0);
    std::snprintf(label, sizeof(label),
                  "builtin_preset(%d) name is \"%s\"", (int)index, name);
    check(label, std::strcmp(p.name, name) == 0);
    std::snprintf(label, sizeof(label),
                  "builtin_preset(%d) camera offset pinned", (int)index);
    check(label, veq3(p.camera_offset, cx, cy, cz));
    std::snprintf(label, sizeof(label),
                  "builtin_preset(%d) focus offset pinned", (int)index);
    check(label, veq3(p.focus_offset, fx, fy, fz));
    std::snprintf(label, sizeof(label),
                  "builtin_preset(%d) fov is 60 deg in radians",
                  (int)index);
    check(label, feq(p.fov_radians, LP_CAMERA_DEFAULT_FOV_RADIANS));
    std::snprintf(label, sizeof(label),
                  "builtin_preset(%d) offset scale pinned", (int)index);
    check(label, feq(p.offset_scale, offset_scale));
    std::snprintf(label, sizeof(label),
                  "builtin_preset(%d) zoom fraction is the file value",
                  (int)index);
    check(label, feq(p.zoom_fraction, LP_CAMERA_DEFAULT_ZOOM_FRACTION));
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* ---- Pinned constants ---------------------------------------- */
    check("six built-in presets in BUILT_INS order",
          LP_CAMERA_PRESET_COUNT == 6);
    check("default FoV is 60 deg in radians (1.047197551)",
          feq(LP_CAMERA_DEFAULT_FOV_RADIANS, 1.047197551f));
    check("default zoom fraction is the preset-file value, not 0.9",
          feq(LP_CAMERA_DEFAULT_ZOOM_FRACTION, 0.90322577953338623f));
    check("default offset scale is 1.0",
          feq(LP_CAMERA_DEFAULT_OFFSET_SCALE, 1.0f));
    check("default active preset is \"Rear View\" (not \"Default\")",
          std::strcmp(LP_CAMERA_DEFAULT_ACTIVE_NAME, "Rear View") == 0);
    check("settings file format header is v1",
          std::strcmp(LP_CAMERA_PRESETS_FILE_FORMAT,
                      "# linkpoint-camera-presets v1") == 0);
    check("LEAP API name is LLAgent",
          std::strcmp(LP_CAMERA_LEAP_API_NAME, "LLAgent") == 0);
    check("LEAP op is getCamera",
          std::strcmp(LP_CAMERA_LEAP_OP_GET_CAMERA, "getCamera") == 0);

    /* ---- The six pinned built-ins (stub answers these) ---------- */
    /* Official viewer preset files at cf586871. */
    expect_preset(LP_CAMERA_PRESET_FRONT, "Front View",
                  2.2f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    expect_preset(LP_CAMERA_PRESET_REAR, "Rear View",
                  -3.0f, 0.0f, 0.75f, 1.0f, 0.0f, 1.0f, 1.0f);
    expect_preset(LP_CAMERA_PRESET_SIDE, "Side View",
                  -1.0f, 0.7f, 0.5f, 1.5f, 0.7f, 1.0f, 1.0f);
    /* Penny Patton over-the-shoulder (Inara tutorial), scale 1.5. */
    expect_preset(LP_CAMERA_PRESET_OVER_SHOULDER_LEFT,
                  "Over the Shoulder — Left",
                  -2.0f, 0.4f, -0.2f, 0.9f, 0.7f, 0.2f, 1.5f);
    expect_preset(LP_CAMERA_PRESET_OVER_SHOULDER_CENTRE,
                  "Over the Shoulder — Centre",
                  -2.0f, 0.0f, -0.2f, 0.9f, 0.0f, 0.2f, 1.5f);
    expect_preset(LP_CAMERA_PRESET_OVER_SHOULDER_RIGHT,
                  "Over the Shoulder — Right",
                  -2.0f, -0.4f, -0.2f, 0.9f, -0.7f, 0.2f, 1.5f);

    /* ---- Out-of-range / NULL built-in lookups ------------------- */
    LpCameraPreset scratch;
    check("builtin_preset(-1) fails honestly",
          lp_camera_builtin_preset(-1, &scratch) != 0);
    check("builtin_preset(6) fails honestly",
          lp_camera_builtin_preset(6, &scratch) != 0);
    check("builtin_preset(NULL out) fails honestly",
          lp_camera_builtin_preset(1, nullptr) != 0);

    /* ---- lp_camera_preset_resolve -------------------------------- */
    /* Rear View at the origin facing +X: real .so position
     * (-1.70967734, 0, 1.67741933), focus (1, 0, 1), mode
     * ThirdPerson; -1 / rc 1 against the stub (the resolve math
     * lives in core, not in the contract). */
    LpCameraPreset rear;
    lp_camera_builtin_preset(LP_CAMERA_PRESET_REAR, &rear);
    LpCameraState state;
    std::memset(&state, 0, sizeof(state));
    float origin[3] = {0.0f, 0.0f, 0.0f};
    float identity[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    int rc = lp_camera_preset_resolve(&rear, origin, identity, &state);
    std::printf("preset_resolve(Rear, origin, identity): rc=%d "
                "(expect 1 vs stub; real .so: 0, pos "
                "(-1.70967734, 0, 1.67741933), focus (1, 0, 1))\n",
                rc);
    check("preset_resolve is rc 1 vs stub", rc == 1);

    /* ---- Settings (get / set / text / load) --------------------- */
    LpCameraPresetSettings settings;
    std::memset(&settings, 0, sizeof(settings));
    rc = lp_camera_get_settings(&settings);
    std::printf("camera_get_settings: rc=%d active=\"%s\" customs=%d "
                "(expect rc 1 vs stub; stub echoes the Rear View "
                "defaults; real .so: 0)\n",
                rc, settings.active_name, (int)settings.custom_count);
    check("camera_get_settings is rc 1 vs stub", rc == 1);
    check("stub get_settings echoes the Rear View default",
          std::strcmp(settings.active_name, "Rear View") == 0);
    check("stub get_settings echoes zero customs",
          settings.custom_count == 0);
    std::strncpy(settings.active_name, "Side View",
                 sizeof(settings.active_name) - 1);
    settings.active_name[sizeof(settings.active_name) - 1] = '\0';
    rc = lp_camera_set_settings(&settings);
    std::printf("camera_set_settings(Side View): rc=%d "
                "(expect 1 vs stub; real .so: 0)\n", rc);
    check("camera_set_settings is rc 1 vs stub", rc == 1);

    char text[4096];
    std::memset(text, 0, sizeof(text));
    rc = lp_camera_settings_text(text, sizeof(text));
    std::printf("camera_settings_text: rc=%d "
                "(expect 1 vs stub; real .so: 0, text starting "
                "\"# linkpoint-camera-presets v1\")\n", rc);
    check("camera_settings_text is rc 1 vs stub", rc == 1);
    rc = lp_camera_load_settings_text(
        "# linkpoint-camera-presets v1\nactive=Side View\n");
    std::printf("camera_load_settings_text: rc=%d "
                "(expect 1 vs stub; real .so: 0)\n", rc);
    check("camera_load_settings_text is rc 1 vs stub", rc == 1);
    check("camera_load_settings_text(NULL) is rc 1 vs stub",
          lp_camera_load_settings_text(nullptr) == 1);

    /* ---- apply / save / delete / reset -------------------------- */
    rc = lp_camera_apply_preset("Rear View");
    std::printf("camera_apply_preset(\"Rear View\"): rc=%d "
                "(expect -1 vs stub; real .so: 1)\n", rc);
    check("camera_apply_preset is -1 vs stub", rc == -1);
    check("camera_apply_preset(unknown) is -1 vs stub",
          lp_camera_apply_preset("No Such Preset") == -1);
    LpCameraPreset custom;
    std::memset(&custom, 0, sizeof(custom));
    std::strncpy(custom.name, "My Overlook",
                 sizeof(custom.name) - 1);
    custom.camera_offset[0] = -4.0f;
    custom.camera_offset[1] = 0.0f;
    custom.camera_offset[2] = 1.0f;
    custom.focus_offset[0] = 1.0f;
    custom.focus_offset[1] = 0.0f;
    custom.focus_offset[2] = 1.0f;
    custom.fov_radians = LP_CAMERA_DEFAULT_FOV_RADIANS;
    custom.offset_scale = 1.0f;
    custom.zoom_fraction = LP_CAMERA_DEFAULT_ZOOM_FRACTION;
    rc = lp_camera_save_preset(&custom);
    std::printf("camera_save_preset(\"My Overlook\"): rc=%d "
                "(expect -1 vs stub; real .so: 1)\n", rc);
    check("camera_save_preset is -1 vs stub", rc == -1);
    rc = lp_camera_delete_preset("My Overlook");
    std::printf("camera_delete_preset(\"My Overlook\"): rc=%d "
                "(expect -1 vs stub; real .so: 1)\n", rc);
    check("camera_delete_preset is -1 vs stub", rc == -1);
    check("camera_delete_preset(built-in) is -1 vs stub",
          lp_camera_delete_preset("Rear View") == -1);
    rc = lp_camera_reset_presets();
    std::printf("camera_reset_presets: rc=%d "
                "(expect 1 vs stub; real .so: 0)\n", rc);
    check("camera_reset_presets is rc 1 vs stub", rc == 1);

    /* ---- Live camera state -------------------------------------- */
    std::memset(&state, 0, sizeof(state));
    rc = lp_camera_get_state(&state);
    std::printf("camera_get_state: rc=%d "
                "(expect 1 vs stub; real .so: 0, default Rear View "
                "state at the origin)\n", rc);
    check("camera_get_state is rc 1 vs stub", rc == 1);
    LpCameraState live;
    std::memset(&live, 0, sizeof(live));
    live.position[0] = -1.70967734f;
    live.position[1] = 0.0f;
    live.position[2] = 1.67741933f;
    live.rotation[0] = 0.0f;
    live.rotation[1] = 0.0f;
    live.rotation[2] = 0.0f;
    live.rotation[3] = 1.0f;
    live.focus[0] = 1.0f;
    live.focus[1] = 0.0f;
    live.focus[2] = 1.0f;
    live.fov_radians = LP_CAMERA_DEFAULT_FOV_RADIANS;
    live.mode = LP_CAMERA_THIRD_PERSON;
    rc = lp_camera_update_state(&live);
    std::printf("camera_update_state: rc=%d "
                "(expect 1 vs stub; real .so: 0)\n", rc);
    check("camera_update_state is rc 1 vs stub", rc == 1);

    /* ---- LEAP getCamera read-out -------------------------------- */
    LpCameraGetCameraReply reply;
    std::memset(&reply, 0, sizeof(reply));
    rc = lp_camera_get_camera(&reply);
    std::printf("camera_get_camera: rc=%d "
                "(expect 1 vs stub; real .so: 0, position "
                "(-1.70967734, 0, 1.67741933), fov 1.047197551, "
                "focus_position (1, 0, 1))\n", rc);
    check("camera_get_camera is rc 1 vs stub", rc == 1);
    std::memset(&reply, 0, sizeof(reply));
    rc = lp_camera_dispatch_leap("LLAgent", "getCamera", &reply);
    std::printf("camera_dispatch_leap(LLAgent, getCamera): rc=%d "
                "(expect -1 vs stub; real .so: 1 with the reply)\n",
                rc);
    check("camera_dispatch_leap(getCamera) is -1 vs stub", rc == -1);
    check("camera_dispatch_leap(unknown op) is -1 vs stub",
          lp_camera_dispatch_leap("LLAgent", "setCameraParams",
                                  &reply) == -1);
    check("camera_dispatch_leap(unknown api) is -1 vs stub",
          lp_camera_dispatch_leap("LLLeap", "getCamera",
                                  &reply) == -1);

    std::printf("camera surface: base_not_linked (stub) — "
                "header/struct/call shapes proven, six preset "
                "values pinned, no live camera claimed\n");
    if (failures == 0) {
        std::printf("camera_harness: all stub checks passed\n");
    } else {
        std::printf("camera_harness: %d check(s) FAILED\n", failures);
    }
    return failures == 0 ? 0 : 1;
}
