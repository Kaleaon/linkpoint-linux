/*
 * camera_floater_harness — non-Qt check of the linkpoint-base C ABI
 * camera floater + FoV slider surface (U-61 shell follow-up, design
 * §14; mirror cycle 11).
 *
 * SPDX-License-Identifier: MIT
 *
 * Translates the Windows session-160 UI spec
 * (hidden_files/u61-camera-presets-ui-spec.md — preset list,
 * SAVE/DELETE/RESET, zoom + FoV sliders as preset editors, Esc =
 * edit-cancel snap to saved values, current-pose readout, mode row,
 * LEAP read-only line) into Linux parameters: a Qt 6 child window,
 * resizable, keyboard-first (Tab/Enter/Esc), per-account
 * `# linkpoint-camera-presets v1` file under ~/.config/linkpoint/.
 * The base surface is pinned against linkpoint-base remote fe95aaba
 * (tree 9e63fb91): Camera.kt DEFAULT_FOV_RADIANS 1.047197551f,
 * DEFAULT_ZOOM_FRACTION 0.90322577953338623f, DEFAULT_ACTIVE_NAME
 * "Rear View", all six BUILT_INS values; LeapCamera.kt
 * API_NAME "LLAgent", OP_GET_CAMERA "getCamera";
 * ViewerSession.kt camera verbs :2111-2205 — NOT from the stale
 * local base-seed clone.
 *
 * Against the stub every floater call must fail honestly (rc 1 /
 * -1) — that is the expected result and proves the header, the
 * structs and the call shapes compile, link and run. Two contract
 * constants pass against the stub by design: the floater state's
 * Rear View echo (selected == draft == the pinned Rear View
 * preset, dirty 0, active "Rear View") and the pose JSON's
 * DEFINED EMPTY FORM (all nulls — the floater shows `—`, never
 * an invented pose). The stub never takes a caller value: after
 * any set_draft_* call the echoed draft still holds the pinned
 * Rear View values.
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) each check below states what the real .so must return,
 * taken from the Windows spec's vectors (T1-T10) and the base's
 * own session verbs:
 *   select "Rear View" -> 1 (selected == draft == Rear View,
 *   dirty 0); select unknown name -> 0.
 *   set_draft_zoom(0.5) then get_state -> draft.zoom_fraction
 *   0.5, selected.zoom_fraction still 0.90322577953338623,
 *   dirty 1; set_draft_fov(0.785398163) -> draft.fov_radians
 *   0.785398163, dirty 1.
 *   Esc-cancel (discard_draft) -> draft == selected again
 *   (zoom 0.90322577953338623, fov 1.047197551), dirty 0,
 *   nothing written to the file.
 *   commit_draft after a zoom edit -> 1; the file's
 *   [preset "Rear View"] block then carries
 *   zoom_fraction=0.5 and the other values unchanged; a
 *   blank-named draft -> 0 + notice.
 *   pose_json -> 0 with {"position":[...],"rotation":
 *   [x,y,z,w],"fov":radians,"focus":[x,y,z],
 *   "mode":"third_person"} for the default Rear View state at
 *   the origin facing +X: position (-1.70967734, 0,
 *   1.67741933), fov 1.047197551, focus (1, 0, 1).
 *   get_mode -> 0, ThirdPerson (the default state's mode);
 *   the first-person login default is still open (G1) — the
 *   getter never assumes Mouselook on login.
 *   LEAP getCamera (lp_camera_get_camera, cycle 9) -> 0 with
 *   the same pose; the floater displays it read-only.
 *
 * Traps this harness pins (do not "fix" them): the preset-file
 * zoomFraction is 0.90322577953338623 — the survey's 0.9 is the
 * rounded settings default, NOT the file value; the FoV slider
 * writes radians, the label renders degrees (no degree-round-
 * trip loss); the slider RANGE is open (O-U61-UI-3) — one named
 * constant, never invented bounds; selecting a preset does NOT
 * make it active; Esc snaps to the SELECTED preset's saved
 * values (edit-cancel), not to a render default; APPLY is
 * contract-only until the B8.11 claim lands the apply call
 * (the numbers-only apply is the claim's decision, O-U61-UI-1);
 * no preset name crosses the C-ABI, ever; Kokua's five extra
 * presets are UNPINNED — no values invented, no symbol; no
 * LEAP transport symbol; no orbit controller (U-66); no
 * follow-cam symbols (setCameraParams / removeCameraParams);
 * no near/far control (no near/far value exists); the viewer's
 * live camera adds mThirdPersonHeadOffset, which the core does
 * not model — the shell refines with head height.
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

static int preset_is_rear_view(const LpCameraPreset* p) {
    return std::strcmp(p->name, "Rear View") == 0 &&
           veq3(p->camera_offset, -3.0f, 0.0f, 0.75f) &&
           veq3(p->focus_offset, 1.0f, 0.0f, 1.0f) &&
           feq(p->fov_radians, LP_CAMERA_DEFAULT_FOV_RADIANS) &&
           feq(p->offset_scale, 1.0f) &&
           feq(p->zoom_fraction, LP_CAMERA_DEFAULT_ZOOM_FRACTION);
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* ---- Pinned constants ---------------------------------------- */
    check("slider range is the single OPEN constant (O-U61-UI-3)",
          LP_CAMERA_FLOATER_SLIDER_RANGE_UNPINNED == 1);
    check("pose JSON empty form is the all-nulls contract constant",
          std::strcmp(LP_CAMERA_FLOATER_POSE_JSON_EMPTY,
                      "{\"position\":null,\"rotation\":null,\"fov\":null,"
                      "\"focus\":null,\"mode\":null}") == 0);
    check("pose JSON mode string for ThirdPerson is third_person",
          std::strcmp(LP_CAMERA_MODE_STRING_THIRD_PERSON,
                      "third_person") == 0);
    check("pose JSON mode string for Mouselook is mouselook",
          std::strcmp(LP_CAMERA_MODE_STRING_MOUSELOOK, "mouselook") == 0);
    check("pose JSON mode string for Flycam is flycam",
          std::strcmp(LP_CAMERA_MODE_STRING_FLYCAM, "flycam") == 0);
    check("pose JSON mode string for Orbit is orbit",
          std::strcmp(LP_CAMERA_MODE_STRING_ORBIT, "orbit") == 0);

    /* ---- Floater state (stub echoes the Rear View defaults) ------ */
    LpCameraFloaterState floater;
    std::memset(&floater, 0, sizeof(floater));
    int rc = lp_camera_floater_get_state(&floater);
    std::printf("floater_get_state: rc=%d active=\"%s\" dirty=%d "
                "(expect rc 1 vs stub; stub echoes the Rear View "
                "defaults; real .so: 0)\n",
                rc, floater.active_name, (int)floater.dirty);
    check("floater_get_state is rc 1 vs stub", rc == 1);
    check("stub floater active name is \"Rear View\"",
          std::strcmp(floater.active_name, "Rear View") == 0);
    check("stub floater is not dirty", floater.dirty == 0);
    check("stub floater selected preset is the pinned Rear View",
          preset_is_rear_view(&floater.selected));
    check("stub floater draft equals the selected saved values",
          preset_is_rear_view(&floater.draft));

    /* ---- Select a preset ----------------------------------------- */
    rc = lp_camera_floater_select_preset("Rear View");
    std::printf("floater_select_preset(\"Rear View\"): rc=%d "
                "(expect -1 vs stub; real .so: 1)\n", rc);
    check("floater_select_preset is -1 vs stub", rc == -1);
    check("floater_select_preset(unknown) is -1 vs stub",
          lp_camera_floater_select_preset("No Such Preset") == -1);
    check("floater_select_preset(NULL) is -1 vs stub",
          lp_camera_floater_select_preset(nullptr) == -1);

    /* ---- Draft editors (zoom + FoV sliders) ---------------------- */
    /* Real .so: draft.zoom_fraction becomes 0.5, selected stays
     * 0.90322577953338623, dirty becomes 1. Against the stub the
     * setters fail honestly and the echoed draft never moves. */
    rc = lp_camera_floater_set_draft_zoom(0.5f);
    std::printf("floater_set_draft_zoom(0.5): rc=%d "
                "(expect 1 vs stub; real .so: 0, draft zoom 0.5, "
                "selected zoom still 0.90322577953338623, dirty 1)\n",
                rc);
    check("floater_set_draft_zoom is rc 1 vs stub", rc == 1);
    rc = lp_camera_floater_set_draft_fov(0.785398163f);
    std::printf("floater_set_draft_fov(0.785398163): rc=%d "
                "(expect 1 vs stub; real .so: 0, draft fov "
                "0.785398163 rad = 45.0 deg, dirty 1)\n", rc);
    check("floater_set_draft_fov is rc 1 vs stub", rc == 1);
    LpCameraPreset draft;
    std::memset(&draft, 0, sizeof(draft));
    std::strncpy(draft.name, "Rear View", sizeof(draft.name) - 1);
    draft.camera_offset[0] = -3.0f;
    draft.camera_offset[2] = 0.75f;
    draft.focus_offset[0] = 1.0f;
    draft.focus_offset[2] = 1.0f;
    draft.fov_radians = LP_CAMERA_DEFAULT_FOV_RADIANS;
    draft.offset_scale = 1.0f;
    draft.zoom_fraction = 0.5f;
    rc = lp_camera_floater_set_draft_preset(&draft);
    std::printf("floater_set_draft_preset(Rear View, zoom 0.5): "
                "rc=%d (expect 1 vs stub; real .so: 1)\n", rc);
    check("floater_set_draft_preset is rc 1 vs stub", rc == 1);
    check("floater_set_draft_preset(NULL) is rc 1 vs stub",
          lp_camera_floater_set_draft_preset(nullptr) == 1);

    /* The stub never took the caller values: re-read and the
     * draft still holds the pinned Rear View values. */
    std::memset(&floater, 0, sizeof(floater));
    rc = lp_camera_floater_get_state(&floater);
    check("floater_get_state is still rc 1 vs stub", rc == 1);
    check("stub draft zoom never moved off the file value",
          feq(floater.draft.zoom_fraction,
              LP_CAMERA_DEFAULT_ZOOM_FRACTION));
    check("stub draft FoV never moved off 60 deg in radians",
          feq(floater.draft.fov_radians,
              LP_CAMERA_DEFAULT_FOV_RADIANS));
    check("stub draft is still clean after failed edits",
          floater.dirty == 0);

    /* ---- Commit (SAVE) / discard (Esc-cancel) -------------------- */
    /* Real .so: commit after a zoom edit -> 1, the file's
     * [preset "Rear View"] block carries zoom_fraction=0.5,
     * draft == selected, dirty 0; blank-named draft -> 0.
     * Discard (Esc) -> 0, draft snaps back to the selected
     * saved values, nothing written to the file. */
    rc = lp_camera_floater_commit_draft();
    std::printf("floater_commit_draft: rc=%d "
                "(expect -1 vs stub; real .so: 1)\n", rc);
    check("floater_commit_draft is -1 vs stub", rc == -1);
    rc = lp_camera_floater_discard_draft();
    std::printf("floater_discard_draft (Esc-cancel): rc=%d "
                "(expect 1 vs stub; real .so: 0, draft snaps to "
                "the selected saved values, nothing written)\n",
                rc);
    check("floater_discard_draft is rc 1 vs stub", rc == 1);
    std::memset(&floater, 0, sizeof(floater));
    lp_camera_floater_get_state(&floater);
    check("stub draft still equals selected after discard",
          preset_is_rear_view(&floater.draft));
    check("stub floater still clean after discard",
          floater.dirty == 0);

    /* ---- Pose readout (JSON) ------------------------------------- */
    /* Real .so: 0 with the pose JSON for the default Rear View
     * state at the origin facing +X — position
     * (-1.70967734, 0, 1.67741933), fov 1.047197551, focus
     * (1, 0, 1), mode "third_person". Against the stub the
     * getter fills the DEFINED EMPTY FORM and fails honestly:
     * the floater shows `—` on every row, never an invented
     * pose. */
    char pose[1024];
    std::memset(pose, 0, sizeof(pose));
    rc = lp_camera_floater_pose_json(pose, sizeof(pose));
    std::printf("floater_pose_json: rc=%d json=%s "
                "(expect rc 1 vs stub with the empty form; "
                "real .so: 0, position (-1.70967734, 0, "
                "1.67741933), fov 1.047197551, focus (1, 0, 1), "
                "mode \"third_person\")\n", rc, pose);
    check("floater_pose_json is rc 1 vs stub", rc == 1);
    check("stub pose JSON is the defined empty form",
          std::strcmp(pose, LP_CAMERA_FLOATER_POSE_JSON_EMPTY) == 0);
    check("floater_pose_json(NULL) is rc 1 vs stub",
          lp_camera_floater_pose_json(nullptr, sizeof(pose)) == 1);
    check("floater_pose_json(0 len) is rc 1 vs stub",
          lp_camera_floater_pose_json(pose, 0) == 1);

    /* ---- Mode getter --------------------------------------------- */
    /* Real .so: 0, ThirdPerson for the default state; the
     * first-person login default is still open (G1) — the
     * getter never assumes Mouselook on login. */
    int32_t mode = -1;
    rc = lp_camera_floater_get_mode(&mode);
    std::printf("floater_get_mode: rc=%d mode=%d "
                "(expect rc 1 vs stub, mode ThirdPerson (0); "
                "real .so: 0)\n", rc, (int)mode);
    check("floater_get_mode is rc 1 vs stub", rc == 1);
    check("stub mode echoes ThirdPerson (the default state)",
          mode == LP_CAMERA_THIRD_PERSON);
    check("floater_get_mode(NULL) is rc 1 vs stub",
          lp_camera_floater_get_mode(nullptr) == 1);

    /* ---- LEAP getCamera read-out (read-only display) ------------- */
    /* The floater's LEAP line displays the cycle-9
     * lp_camera_get_camera reply — read-only, no transport.
     * Real .so: 0 with position (-1.70967734, 0, 1.67741933),
     * fov 1.047197551, focus_position (1, 0, 1). Two reads
     * must agree: the display never mutates state. */
    LpCameraGetCameraReply reply_a, reply_b;
    std::memset(&reply_a, 0, sizeof(reply_a));
    std::memset(&reply_b, 0, sizeof(reply_b));
    rc = lp_camera_get_camera(&reply_a);
    std::printf("camera_get_camera (floater LEAP display): rc=%d "
                "(expect 1 vs stub; real .so: 0)\n", rc);
    check("floater LEAP display read is rc 1 vs stub", rc == 1);
    rc = lp_camera_get_camera(&reply_b);
    check("second LEAP display read is rc 1 vs stub", rc == 1);
    check("LEAP display is read-only (both reads echo defaults)",
          std::memcmp(&reply_a, &reply_b, sizeof(reply_a)) == 0 &&
          feq(reply_a.fov_radians, LP_CAMERA_DEFAULT_FOV_RADIANS));

    std::printf("camera floater surface: base_not_linked (stub) — "
                "header/struct/call shapes proven, draft/dirty/"
                "Esc-cancel semantics pinned, pose empty form "
                "proven, no live floater claimed\n");
    if (failures == 0) {
        std::printf("camera_floater_harness: all stub checks passed\n");
    } else {
        std::printf("camera_floater_harness: %d check(s) FAILED\n",
                    failures);
    }
    return failures == 0 ? 0 : 1;
}
