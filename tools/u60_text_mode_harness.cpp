/*
 * u60_text_mode_harness — non-Qt check of the linkpoint-base C ABI
 * U-60 text-only client mode surface (design §14, base f6c88047).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls the U-60 verbs against the labelled stub and reports what
 * they return. Against the stub every call must fail honestly
 * (settings rc=1 with the viewer default echoed, gate state -1,
 * verbs rc=1 / 0 / -1 as documented) — that is the expected result
 * and proves the header, the LpTextModeSettings / LpGrabSurface /
 * LpLandmark structs and the call shapes compile, link and run.
 * The stub echoes viewer defaults, never the caller's set values,
 * so no caller mistakes the stub for the core.
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) the same binary shape exercises the real verbs; run it
 * then against a live session on the local OpenSim
 * (http://127.0.0.1:9000/), checking:
 *   - settings round-trip: set no_asset_fetch=1, get reads 1 back;
 *     a corrupt per-account file fails safe to false (assets fetch);
 *   - gate on: Animation/Material/Mesh/Gesture/Asset/Sound
 *     fetchers make no request at all (no cache entry), while
 *     ObjectUpdate -> SceneStore -> nearby keeps flowing (D60.4);
 *   - touch: ObjectGrab 117 + ObjectDeGrab 119, 50 ms apart, one
 *     zeroed surface entry (libomv ClickObject shape);
 *   - grab/move/release: 117 held, 118 updates with the full id,
 *     119 with the identical surface entry;
 *   - landmark: createLandmark sends CreateInventoryItem 305 with
 *     Type/InvType 3, zero transaction id; the item id is
 *     sim-assigned (arrives via UpdateCreateInventoryItem); a
 *     blank name / unknown folder sends nothing (returns 0);
 *   - teleport: TeleportLandmarkRequest 65 with the item id;
 *   - animations: AgentAnimation High 5 toggles; stop-all sends
 *     one batched off-toggle set (a pulse, not an AO disable);
 *   - gesture: playGesture by item id resolves to the asset id
 *     and plays the v2 steps in order (Animation/Sound/Chat/Wait);
 *     with the gate on the fetch refuses before any request and
 *     play returns 0; a gesture animation the sim never re-signals
 *     as ended does not hang the play past the 30_000 ms cap.
 *
 * Traps this harness pins (do not "fix" them): the gate gates
 * DOWNLOADS ONLY — nearby must keep flowing with the gate on;
 * the created landmark's id is never invented by the shell; a
 * touch is grab + de-grab, never a bare grab; the move verb
 * takes the FULL id, not the local id; stop-all is a pulse, the
 * AO re-asserts on the next motion signal.
 */
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

int main() {
    std::printf("U-60 text-mode surface: base_not_linked (stub) — "
                "header/structs/call shapes proven, no live verbs claimed\n");

    /* ---- Text-mode settings -------------------------------------- */
    LpTextModeSettings settings;
    std::memset(&settings, 0, sizeof(settings));
    int rc = lp_text_mode_get_settings(&settings);
    check("get_settings rc=1 (base_not_linked)", rc == 1);
    check("get_settings echoes viewer default no_asset_fetch=0",
          settings.no_asset_fetch == 0);

    LpTextModeSettings want;
    want.no_asset_fetch = 1;
    rc = lp_text_mode_set_settings(&want);
    check("set_settings rc=1 (base_not_linked, never stores caller value)",
          rc == 1);
    /* The stub must not have stored the caller's value: a second
     * get still echoes the viewer default. */
    std::memset(&settings, 0, sizeof(settings));
    rc = lp_text_mode_get_settings(&settings);
    check("get_settings after set still echoes default (stub stores nothing)",
          rc == 1 && settings.no_asset_fetch == 0);

    /* ---- No-asset-fetch gate state -------------------------------- */
    /* The stub answers -1 (unknown): it must not claim downloads
     * are gated (they are not — there is no base) nor that they
     * flow. Against the real .so this is 1 with the gate on, 0
     * with it off. */
    check("no_asset_fetch state is -1 vs stub (unknown, never 0/1)",
          lp_text_mode_no_asset_fetch() == -1);

    /* ---- Format facts (compile-time pins, checked at runtime) ----- */
    check("gesture format version is 2", LP_GESTURE_FORMAT_VERSION == 2);
    check("gesture step types are Animation 0 / Sound 1 / Chat 2 / Wait 3 / EOF 4",
          LP_GESTURE_STEP_ANIMATION == 0 && LP_GESTURE_STEP_SOUND == 1 &&
              LP_GESTURE_STEP_CHAT == 2 && LP_GESTURE_STEP_WAIT == 3 &&
              LP_GESTURE_STEP_EOF == 4);
    check("gesture wait cap is 30_000 ms, poll 100 ms",
          LP_GESTURE_WAIT_CAP_MS == 30000L && LP_GESTURE_WAIT_POLL_MS == 100L);
    check("wire numbers: ObjectGrab 117 / GrabUpdate 118 / DeGrab 119",
          LP_MSG_OBJECT_GRAB == 117 && LP_MSG_OBJECT_GRAB_UPDATE == 118 &&
              LP_MSG_OBJECT_DEGRAB == 119);
    check("wire numbers: TeleportLandmarkRequest 65 / CreateInventoryItem 305 / AgentAnimation High 5",
          LP_MSG_TELEPORT_LANDMARK_REQUEST == 65 &&
              LP_MSG_CREATE_INVENTORY_ITEM == 305 &&
              LP_MSG_AGENT_ANIMATION == 5);
    check("landmark types are AT/IT_LANDMARK 3; gesture asset type 21",
          LP_ASSET_TYPE_LANDMARK == 3 && LP_INV_TYPE_LANDMARK == 3 &&
              LP_ASSET_TYPE_GESTURE == 21);

    /* ---- Touch / grab verbs ---------------------------------------- */
    /* The zeroed surface is GrabSurfaceInfo.ZERO — the no-pick
     * click, exactly libomv's ClickObject(localID). */
    LpGrabSurface zero_surface;
    std::memset(&zero_surface, 0, sizeof(zero_surface));
    const int64_t local_id = 1234;
    check("touch_object rc=1 (base_not_linked, zero surface)",
          lp_touch_object(local_id, &zero_surface) == 1);
    check("touch_object rc=1 (base_not_linked, NULL surface)",
          lp_touch_object(local_id, nullptr) == 1);

    const float zero_offset[3] = {0.0f, 0.0f, 0.0f};
    check("grab_object rc=1 (base_not_linked)",
          lp_grab_object(local_id, zero_offset, &zero_surface) == 1);
    check("grab_object rc=1 (base_not_linked, NULL offset/surface)",
          lp_grab_object(local_id, nullptr, nullptr) == 1);

    /* Move takes the FULL id (per the template), not the local id. */
    const float grab_pos[3] = {128.0f, 128.0f, 30.0f};
    check("move_grabbed_object rc=1 (base_not_linked, full id)",
          lp_move_grabbed_object("00000000-0000-0000-0000-000000000001",
                                 zero_offset, grab_pos, 50,
                                 &zero_surface) == 1);
    check("release_grab rc=1 (base_not_linked)",
          lp_release_grab(local_id, &zero_surface) == 1);
    check("release_grab rc=1 (base_not_linked, NULL surface)",
          lp_release_grab(local_id, nullptr) == 1);

    /* ---- Landmarks -------------------------------------------------- */
    char folder_buf[64];
    check("landmarks_folder_id rc=1 (unknown / base not linked)",
          lp_landmarks_folder_id(folder_buf, sizeof(folder_buf)) == 1);
    /* Not sent vs the stub: -1 is the honest "base not linked"
     * answer (0 would mean "not sent because the folder/name was
     * bad" — a different fact, reserved for the real .so). */
    check("create_landmark returns -1 vs stub (base not linked)",
          lp_create_landmark("Home base", "Created from the text shell") == -1);
    check("create_landmark blank name returns -1 vs stub (base not linked)",
          lp_create_landmark("   ", "") == -1);
    check("landmarks_count is -1 vs stub (unknown / base not linked)",
          lp_landmarks_count() == -1);
    LpLandmark landmark;
    check("landmark_at rc=1 (unknown / base not linked)",
          lp_landmark_at(0, &landmark) == 1);
    check("teleport_to_landmark rc=1 (base_not_linked)",
          lp_teleport_to_landmark("00000000-0000-0000-0000-000000000002") == 1);

    /* ---- Animation verbs -------------------------------------------- */
    const char* anim_id = "00000000-0000-0000-0000-000000000003";
    check("start_animation rc=1 (base_not_linked)",
          lp_start_animation(anim_id) == 1);
    check("stop_animation rc=1 (base_not_linked)",
          lp_stop_animation(anim_id) == 1);
    check("stop_all_animations rc=1 (base_not_linked)",
          lp_stop_all_animations() == 1);

    /* ---- Gesture playback ------------------------------------------- */
    /* 0 would mean "did not start" (item unknown / gate on / no
     * cap); -1 is the honest "base not linked" answer vs the stub. */
    check("play_gesture returns -1 vs stub (base not linked)",
          lp_play_gesture("00000000-0000-0000-0000-000000000004") == -1);
    check("play_gesture_asset returns -1 vs stub (base not linked)",
          lp_play_gesture_asset("00000000-0000-0000-0000-000000000005") == -1);

    std::printf("U-60 text-mode surface: base_not_linked (stub) — "
                "header/structs/call shapes proven, no live verbs claimed\n");
    if (failures != 0) {
        std::printf("u60_text_mode_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    std::printf("u60_text_mode_harness: all stub checks passed\n");
    return 0;
}
