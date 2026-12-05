/*
 * ci65_fix_harness — non-Qt check of the linkpoint-base C ABI
 * Android CI #65 fix contract (mirror cycle 151; Linkpoint-Android
 * remote main b5d51ec95146a749bc021709e31a1bc83cb2188a, tree
 * 28677c2c, parent 0f7a0472, 7 files +120/-31; Android loop
 * session 425).
 *
 * SPDX-License-Identifier: MIT
 *
 * Four parts, all pinned field-for-field from the b5d51ec9
 * commit record (fetched via the GitHub API; AvatarRig.kt +
 * AvatarAppearance.kt + SceneDiagnostics.kt read at that ref):
 *
 * (a) WORLD-TOOL WIRING — WorldScreen.kt: GESTURES added to
 *     ActiveWorldTool (8 tools, GESTURES == 7), the themed
 *     Gestures HUD chip (test tag "world_gestures_chip",
 *     48 dp min height, toggles the active tool and clears
 *     selectedPick), and the GESTURES -> WorldGesturesSheet
 *     branch (sheet max width 400 dp). The sheet + test existed
 *     but had NO UI entry point. The Linux mirror is the wiring
 *     contract only: tool identity, active-tool query/set, and
 *     the gestures-sheet open state (open iff active == GESTURES).
 *     The Gestures feature itself already has its base surface
 *     in the U-60 section (lp_play_gesture /
 *     lp_play_gesture_asset) — no engine is invented here.
 *     The WorldGesturesSheet.kt modifier-first lint reorder has
 *     NO Linux analogue (Qt has no such convention) — no symbol.
 *
 * (b) PROCEDURAL-POSE FACTORING — AvatarRig.kt: proceduralLocalRotations
 *     + proceduralPelvisOffsetZ factored out of computePose; the
 *     two halves must stay in sync (same motion spec, split by
 *     what they depend on: rotations are height-independent,
 *     the pelvis offset is the ONLY procedural term that depends
 *     on hScale). AvatarRenderer feeds the procedural pose to
 *     the player as evaluate's baseRotations at both
 *     stepAnimations call sites. computePose itself is NOT
 *     declared (only its factored halves); the evaluate feed
 *     is the renderer's call, not a symbol. Joint counts per
 *     motion: STAND 9, WALK/RUN 12, SIT/SIT_GROUND 11, FLY 11,
 *     HOVER/FALL/JUMP 8, CROUCH 11. The lookup is BY JOINT NAME
 *     (the trunk returns a Map<String, Quat> — Kotlin HashMap
 *     iteration order is unspecified, so no index accessor
 *     exists). euler is XYZ-order + normalizeQuat, exactly as
 *     the trunk; quat goldens below were computed from that
 *     construction in float32.
 *
 * (c) BUG-REPORT TOKEN SANITIZE — BugReportModels.kt:
 *     sanitizeFileToken collapses runs of "_" to one. Full
 *     chain in order: '/' -> '_'; ".." -> '_'; [^A-Za-z0-9._-]
 *     -> '_'; "_+" -> '_'; trim '.' and '_' from both ends;
 *     take(120); blank -> no token. Pinned vector:
 *     "../../unsafe/../../snap.jpg" -> "unsafe_snap.jpg".
 *
 * (d) DIAGNOSTICS HEADING / FACE LINE — SceneDiagnostics.kt:
 *     toFullSceneMarkdown heads the full-scene variant
 *     "## Full 3D Scene Inventory (All Objects: N)" (N is the
 *     TOTAL object count, not the detail-list size); the
 *     in-sight variant is unchanged and NOT re-tested here.
 *     The formatter's face line is "Face N:" (markdown:
 *     "  - Face 19: shader=`...` hidden=..."); the test probe
 *     aligns to it (was "f19:").
 *
 * The pure helpers are computed for real by the stub — no
 * session verb exists for them, so nothing here reports
 * base_not_linked except the stateful tool set (the stub
 * holds no session state: get echoes NONE, set returns
 * LP_NOT_LINKED, the sheet is closed). No live leg is
 * claimed: the base has NO exported C ABI yet (no @CName
 * exports, no `.so`), there is no Qt 6 on this VM, and the
 * header remains a documented target contract the base-side
 * export must satisfy. The live legs (L-CI65-1–L-CI65-6 in
 * docs/CI65-FIX-PARAMETERS.md) wait on the `.so` link + a
 * live session on the local OpenSim.
 *
 * Traps this harness pins (do not "fix" them): the tool enum
 * order is the trunk's ActiveWorldTool order (GESTURES last,
 * == 7) — do not reorder; the chip toggle clears
 * selectedPick (shell-side, not a symbol); the pelvis offset
 * is the ONLY hScale-dependent procedural term — rotations
 * never take hScale; the rotation lookup is by joint name,
 * never by index; a joint absent from a motion's map keeps
 * bind pose (return 0), it is NOT an error; the sanitize
 * trim runs BEFORE the 120-cut (a trailing "_" left by the
 * cut is NOT re-trimmed); the heading shows the TOTAL
 * object count; the face line is "Face N:", never "fN:".
 *
 * NOTE on the check count: this harness counts checks live
 * (the `checks` counter, printed at the end) instead of a
 * hardcoded literal — the hardcoded-literal form miscounted
 * twice in prior cycles, and a live counter cannot drift
 * from the checks actually run.
 */
#include <cmath>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int feq(float a, float b, float eps) {
    float d = a - b;
    if (d < 0.0f) d = -d;
    return d < eps ? 1 : 0;
}

static int quat_eq(const LpQuat& q, float x, float y, float z, float w) {
    return feq(q.x, x, 1e-4f) && feq(q.y, y, 1e-4f) &&
           feq(q.z, z, 1e-4f) && feq(q.w, w, 1e-4f);
}

int main() {
    LpQuat q{};
    char buf[256];
    int rc = 0;

    std::printf("CI #65 fix mirror (b5d51ec9)\n");

    /* V-CI65-T1 — the world-tool table (WorldScreen.kt
     * ActiveWorldTool, in trunk order). */
    check("V-CI65-T1a GESTURES is tool 7 (last, trunk order)",
          LP_WORLD_TOOL_GESTURES == 7);
    check("V-CI65-T1b the tool table has exactly 8 entries",
          LP_WORLD_TOOL_COUNT == 8);
    check("V-CI65-T1c NONE is 0, DIAGNOSTICS is 6",
          LP_WORLD_TOOL_NONE == 0 &&
              LP_WORLD_TOOL_DIAGNOSTICS == 6);
    check("V-CI65-T1d Gestures chip test tag is world_gestures_chip",
          std::strcmp(LP_WORLD_GESTURES_CHIP_TEST_TAG,
                      "world_gestures_chip") == 0);
    check("V-CI65-T1e Gestures sheet max width is 400 dp",
          LP_WORLD_GESTURES_SHEET_MAX_WIDTH_DP == 400);
    check("V-CI65-T1f HUD chip min height is 48 dp",
          LP_WORLD_HUD_CHIP_MIN_HEIGHT_DP == 48);

    /* V-CI65-T2 — the active-tool state (stub: no session). */
    check("V-CI65-T2a active tool echoes NONE (fresh shell state)",
          lp_world_tool_active_get() == LP_WORLD_TOOL_NONE);
    check("V-CI65-T2b setting GESTURES fails honestly vs the stub "
          "(LP_NOT_LINKED)",
          lp_world_tool_active_set(LP_WORLD_TOOL_GESTURES) ==
              LP_NOT_LINKED);
    check("V-CI65-T2c active tool is still NONE after the failed set",
          lp_world_tool_active_get() == LP_WORLD_TOOL_NONE);
    check("V-CI65-T2d gestures sheet is closed while active is NONE",
          lp_world_tool_gestures_sheet_open() == 0);
    check("V-CI65-T2e setting NONE also fails honestly vs the stub",
          lp_world_tool_active_set(LP_WORLD_TOOL_NONE) ==
              LP_NOT_LINKED);
    check("V-CI65-T2f setting an out-of-range tool is invalid",
          lp_world_tool_active_set(
              static_cast<LpWorldTool>(99)) == LP_INVALID_ARGUMENT);

    /* V-CI65-P1 — procedural pelvis offset Z (pure, per motion).
     * WALK freq 6.2 amp 0.025, RUN freq 9.5 amp 0.05. */
    check("V-CI65-P1a STAND offset is 0 at any phase",
          feq(lp_avatar_procedural_pelvis_offset_z(
                  LP_AVATAR_MOTION_STAND, 0.0f, 1.0f),
              0.0f, 1e-9f) &&
              feq(lp_avatar_procedural_pelvis_offset_z(
                      LP_AVATAR_MOTION_STAND, 5.0f, 1.0f),
                  0.0f, 1e-9f));
    check("V-CI65-P1b WALK offset at phase 0, hScale 1 is 0.025",
          feq(lp_avatar_procedural_pelvis_offset_z(
                  LP_AVATAR_MOTION_WALK, 0.0f, 1.0f),
              0.025f, 1e-6f));
    check("V-CI65-P1c WALK offset at the quarter period is 0 "
          "(|cos| == 0)",
          feq(lp_avatar_procedural_pelvis_offset_z(
                  LP_AVATAR_MOTION_WALK,
                  static_cast<float>(3.14159265358979323846 / 12.4),
                  1.0f),
              0.0f, 1e-6f));
    check("V-CI65-P1d WALK offset doubles at hScale 2",
          feq(lp_avatar_procedural_pelvis_offset_z(
                  LP_AVATAR_MOTION_WALK, 0.0f, 2.0f),
              0.05f, 1e-6f));
    check("V-CI65-P1e RUN offset at phase 0, hScale 1 is 0.05",
          feq(lp_avatar_procedural_pelvis_offset_z(
                  LP_AVATAR_MOTION_RUN, 0.0f, 1.0f),
              0.05f, 1e-6f));
    check("V-CI65-P1f RUN offset halves at hScale 0.5",
          feq(lp_avatar_procedural_pelvis_offset_z(
                  LP_AVATAR_MOTION_RUN, 0.0f, 0.5f),
              0.025f, 1e-6f));
    check("V-CI65-P1g SIT offset is -0.30 * hScale",
          feq(lp_avatar_procedural_pelvis_offset_z(
                  LP_AVATAR_MOTION_SIT, 0.0f, 1.0f),
              -0.30f, 1e-6f) &&
              feq(lp_avatar_procedural_pelvis_offset_z(
                      LP_AVATAR_MOTION_SIT, 3.0f, 2.0f),
                  -0.60f, 1e-6f));
    check("V-CI65-P1h SIT_GROUND offset is -0.58 * hScale",
          feq(lp_avatar_procedural_pelvis_offset_z(
                  LP_AVATAR_MOTION_SIT_GROUND, 0.0f, 1.0f),
              -0.58f, 1e-6f));
    check("V-CI65-P1i FLY offset at phase 0 is 0",
          feq(lp_avatar_procedural_pelvis_offset_z(
                  LP_AVATAR_MOTION_FLY, 0.0f, 1.0f),
              0.0f, 1e-6f));
    check("V-CI65-P1j FLY offset at the quarter period is 0.05",
          feq(lp_avatar_procedural_pelvis_offset_z(
                  LP_AVATAR_MOTION_FLY,
                  static_cast<float>(3.14159265358979323846 / 4.2),
                  1.0f),
              0.05f, 1e-6f));
    check("V-CI65-P1k HOVER/FALL/JUMP offset at the quarter period "
          "is 0.04",
          feq(lp_avatar_procedural_pelvis_offset_z(
                  LP_AVATAR_MOTION_HOVER,
                  static_cast<float>(3.14159265358979323846 / 4.4),
                  1.0f),
              0.04f, 1e-6f) &&
              feq(lp_avatar_procedural_pelvis_offset_z(
                      LP_AVATAR_MOTION_FALL,
                      static_cast<float>(3.14159265358979323846 / 4.4),
                      1.0f),
                  0.04f, 1e-6f) &&
              feq(lp_avatar_procedural_pelvis_offset_z(
                      LP_AVATAR_MOTION_JUMP, 0.0f, 1.0f),
                  0.0f, 1e-6f));
    check("V-CI65-P1l CROUCH offset is -0.32 * hScale",
          feq(lp_avatar_procedural_pelvis_offset_z(
                  LP_AVATAR_MOTION_CROUCH, 0.0f, 1.0f),
              -0.32f, 1e-6f) &&
              feq(lp_avatar_procedural_pelvis_offset_z(
                      LP_AVATAR_MOTION_CROUCH, 0.0f, 3.0f),
                  -0.96f, 1e-6f));
    check("V-CI65-P1m out-of-range motion offset is NaN",
          std::isnan(lp_avatar_procedural_pelvis_offset_z(
              static_cast<LpAvatarMotion>(99), 0.0f, 1.0f)));
    check("V-CI65-P1n REST_HEIGHT is 1.90, SOLE_TO_PELVIS is 1.09",
          feq(LP_AVATAR_REST_HEIGHT, 1.90f, 1e-6f) &&
              feq(LP_AVATAR_SOLE_TO_PELVIS, 1.09f, 1e-6f));

    /* V-CI65-P2 — procedural rotation counts per motion. */
    check("V-CI65-P2a STAND has 9 joints",
          lp_avatar_procedural_rotations_count(
              LP_AVATAR_MOTION_STAND, 0.0f) == 9);
    check("V-CI65-P2b WALK and RUN have 12 joints",
          lp_avatar_procedural_rotations_count(
              LP_AVATAR_MOTION_WALK, 0.0f) == 12 &&
              lp_avatar_procedural_rotations_count(
                  LP_AVATAR_MOTION_RUN, 0.0f) == 12);
    check("V-CI65-P2c SIT and SIT_GROUND have 11 joints",
          lp_avatar_procedural_rotations_count(
              LP_AVATAR_MOTION_SIT, 0.0f) == 11 &&
              lp_avatar_procedural_rotations_count(
                  LP_AVATAR_MOTION_SIT_GROUND, 0.0f) == 11);
    check("V-CI65-P2d FLY has 11 joints",
          lp_avatar_procedural_rotations_count(
              LP_AVATAR_MOTION_FLY, 0.0f) == 11);
    check("V-CI65-P2e HOVER, FALL and JUMP have 8 joints",
          lp_avatar_procedural_rotations_count(
              LP_AVATAR_MOTION_HOVER, 0.0f) == 8 &&
              lp_avatar_procedural_rotations_count(
                  LP_AVATAR_MOTION_FALL, 0.0f) == 8 &&
              lp_avatar_procedural_rotations_count(
                  LP_AVATAR_MOTION_JUMP, 0.0f) == 8);
    check("V-CI65-P2f CROUCH has 11 joints",
          lp_avatar_procedural_rotations_count(
              LP_AVATAR_MOTION_CROUCH, 0.0f) == 11);
    check("V-CI65-P2g the count is phase-independent",
          lp_avatar_procedural_rotations_count(
              LP_AVATAR_MOTION_WALK, 3.7f) == 12);
    check("V-CI65-P2h out-of-range motion count is -1",
          lp_avatar_procedural_rotations_count(
              static_cast<LpAvatarMotion>(99), 0.0f) == -1);
    check("V-CI65-P2i motion count is 10 (trunk enum order)",
          LP_AVATAR_MOTION_COUNT == 10 &&
              LP_AVATAR_MOTION_JUMP == 9);

    /* V-CI65-P3 — procedural rotations by joint name (quat
     * goldens computed from the trunk euler, float32). */
    rc = lp_avatar_procedural_rotation(LP_AVATAR_MOTION_STAND, 0.0f,
                                       "mTorso", &q);
    check("V-CI65-P3a STAND mTorso at phase 0 is identity "
          "(breath 0)",
          rc == 1 && quat_eq(q, 0.0f, 0.0f, 0.0f, 1.0f));
    rc = lp_avatar_procedural_rotation(LP_AVATAR_MOTION_STAND, 0.0f,
                                       "mHead", &q);
    check("V-CI65-P3b STAND mHead at phase 0 is identity",
          rc == 1 && quat_eq(q, 0.0f, 0.0f, 0.0f, 1.0f));
    rc = lp_avatar_procedural_rotation(LP_AVATAR_MOTION_STAND, 0.0f,
                                       "mShoulderLeft", &q);
    check("V-CI65-P3c STAND mShoulderLeft is euler(-1.14, -0.04, "
          "-0.05)",
          rc == 1 &&
              quat_eq(q, -0.5397764f, -0.0033449f, -0.0318297f,
                      0.8411998f));
    check("V-CI65-P3d STAND has no mPelvis entry (bind pose, rc 0)",
          lp_avatar_procedural_rotation(LP_AVATAR_MOTION_STAND, 0.0f,
                                        "mPelvis", &q) == 0);
    rc = lp_avatar_procedural_rotation(LP_AVATAR_MOTION_WALK, 0.0f,
                                       "mPelvis", &q);
    check("V-CI65-P3e WALK mPelvis at phase 0 is euler(0, 0.04, 0)",
          rc == 1 && quat_eq(q, 0.0f, 0.0199987f, 0.0f, 0.9998f));
    rc = lp_avatar_procedural_rotation(
        LP_AVATAR_MOTION_WALK,
        static_cast<float>(3.14159265358979323846 / 12.4), "mHipLeft",
        &q);
    check("V-CI65-P3f WALK mHipLeft at s == 1 is euler(0, -0.38, 0)",
          rc == 1 && quat_eq(q, 0.0f, -0.1888589f, 0.0f, 0.9820042f));
    rc = lp_avatar_procedural_rotation(
        LP_AVATAR_MOTION_WALK,
        static_cast<float>(3.14159265358979323846 / 12.4), "mKneeLeft",
        &q);
    check("V-CI65-P3g WALK mKneeLeft at s == 1 is euler(0, 0.08, 0) "
          "(the (-s) clamp zeroes the swing term)",
          rc == 1 && quat_eq(q, 0.0f, 0.0399893f, 0.0f, 0.9992001f));
    rc = lp_avatar_procedural_rotation(LP_AVATAR_MOTION_SIT, 0.0f,
                                       "mHipLeft", &q);
    check("V-CI65-P3h SIT mHipLeft is euler(0.06, -1.48, 0.08)",
          rc == 1 &&
              quat_eq(q, 0.0490852f, -0.6725596f, 0.0497270f,
                      0.7367370f));
    rc = lp_avatar_procedural_rotation(LP_AVATAR_MOTION_SIT_GROUND,
                                       0.0f, "mKneeLeft", &q);
    check("V-CI65-P3i SIT_GROUND mKneeLeft is euler(0, 1.85, 0) "
          "(SIT is 1.45)",
          rc == 1 && quat_eq(q, 0.0f, 0.7986208f, 0.0f, 0.6018346f));
    rc = lp_avatar_procedural_rotation(LP_AVATAR_MOTION_FLY, 0.0f,
                                       "mPelvis", &q);
    check("V-CI65-P3j FLY mPelvis is euler(0, 0.52, 0)",
          rc == 1 && quat_eq(q, 0.0f, 0.2570806f, 0.0f, 0.9663900f));
    rc = lp_avatar_procedural_rotation(LP_AVATAR_MOTION_HOVER, 0.0f,
                                       "mHipLeft", &q);
    check("V-CI65-P3k HOVER mHipLeft is euler(0, -0.22, 0)",
          rc == 1 && quat_eq(q, 0.0f, -0.1097783f, 0.0f, 0.9939561f));
    rc = lp_avatar_procedural_rotation(LP_AVATAR_MOTION_CROUCH, 0.0f,
                                       "mAnkleLeft", &q);
    check("V-CI65-P3l CROUCH mAnkleLeft is euler(0, -0.58, 0)",
          rc == 1 && quat_eq(q, 0.0f, -0.2859522f, 0.0f, 0.9582439f));
    check("V-CI65-P3m unknown joint is bind pose (rc 0), not an "
          "error",
          lp_avatar_procedural_rotation(LP_AVATAR_MOTION_WALK, 0.0f,
                                        "mWristLeft", &q) == 0);
    check("V-CI65-P3n NULL joint name is invalid (-1)",
          lp_avatar_procedural_rotation(LP_AVATAR_MOTION_WALK, 0.0f,
                                        nullptr, &q) == -1);
    check("V-CI65-P3o NULL out is invalid (-1)",
          lp_avatar_procedural_rotation(LP_AVATAR_MOTION_WALK, 0.0f,
                                        "mPelvis", nullptr) == -1);
    check("V-CI65-P3p out-of-range motion is invalid (-1)",
          lp_avatar_procedural_rotation(
              static_cast<LpAvatarMotion>(99), 0.0f, "mPelvis", &q) ==
              -1);

    /* V-CI65-S1 — bug-report token sanitize (BugReportModels.kt). */
    rc = lp_bugreport_sanitize_token("../../unsafe/../../snap.jpg",
                                     buf, sizeof(buf));
    check("V-CI65-S1a pinned vector: ../../unsafe/../../snap.jpg -> "
          "unsafe_snap.jpg",
          rc == 1 && std::strcmp(buf, "unsafe_snap.jpg") == 0);
    rc = lp_bugreport_sanitize_token("snap.jpg", buf, sizeof(buf));
    check("V-CI65-S1b a clean name passes through",
          rc == 1 && std::strcmp(buf, "snap.jpg") == 0);
    rc = lp_bugreport_sanitize_token("a//b", buf, sizeof(buf));
    check("V-CI65-S1c slashes become single underscores",
          rc == 1 && std::strcmp(buf, "a_b") == 0);
    rc = lp_bugreport_sanitize_token("a...b", buf, sizeof(buf));
    check("V-CI65-S1d triple dots collapse to a_ . b (\"..\" -> "
          "\"_\" once, left to right)",
          rc == 1 && std::strcmp(buf, "a_.b") == 0);
    rc = lp_bugreport_sanitize_token("my file (1).jpg", buf,
                                     sizeof(buf));
    check("V-CI65-S1e spaces and parens become underscores",
          rc == 1 && std::strcmp(buf, "my_file_1_.jpg") == 0);
    rc = lp_bugreport_sanitize_token("/etc/passwd", buf, sizeof(buf));
    check("V-CI65-S1f a leading slash is trimmed away",
          rc == 1 && std::strcmp(buf, "etc_passwd") == 0);
    rc = lp_bugreport_sanitize_token("___", buf, sizeof(buf));
    check("V-CI65-S1g an all-underscore input sanitizes to blank "
          "(rc 0)",
          rc == 0 && std::strcmp(buf, "") == 0);
    rc = lp_bugreport_sanitize_token("", buf, sizeof(buf));
    check("V-CI65-S1h an empty input sanitizes to blank (rc 0)",
          rc == 0 && std::strcmp(buf, "") == 0);
    {
        char long_in[201];
        std::memset(long_in, 'a', 200);
        long_in[200] = '\0';
        rc = lp_bugreport_sanitize_token(long_in, buf, sizeof(buf));
        check("V-CI65-S1i a 200-char token is cut to 120",
              rc == 1 && std::strlen(buf) == 120);
    }
    check("V-CI65-S1j NULL input is invalid (-1)",
          lp_bugreport_sanitize_token(nullptr, buf, sizeof(buf)) ==
              -1);
    check("V-CI65-S1k NULL out is invalid (-1)",
          lp_bugreport_sanitize_token("snap.jpg", nullptr,
                                      sizeof(buf)) == -1);

    /* V-CI65-D1 — the full-scene heading (SceneDiagnostics.kt). */
    rc = lp_diagnostics_full_scene_heading(200, buf, sizeof(buf));
    check("V-CI65-D1a 200 objects: \"## Full 3D Scene Inventory "
          "(All Objects: 200)\"",
          rc == LP_OK &&
              std::strcmp(
                  buf,
                  "## Full 3D Scene Inventory (All Objects: 200)") == 0);
    rc = lp_diagnostics_full_scene_heading(0, buf, sizeof(buf));
    check("V-CI65-D1b 0 objects still shows the All-Objects form",
          rc == LP_OK &&
              std::strcmp(
                  buf,
                  "## Full 3D Scene Inventory (All Objects: 0)") == 0);
    rc = lp_diagnostics_full_scene_heading(1, buf, sizeof(buf));
    check("V-CI65-D1c 1 object: \"(All Objects: 1)\"",
          rc == LP_OK &&
              std::strcmp(
                  buf,
                  "## Full 3D Scene Inventory (All Objects: 1)") == 0);
    check("V-CI65-D1d a negative count is invalid",
          lp_diagnostics_full_scene_heading(-1, buf, sizeof(buf)) ==
              LP_INVALID_ARGUMENT);
    check("V-CI65-D1e NULL out is invalid",
          lp_diagnostics_full_scene_heading(200, nullptr,
                                            sizeof(buf)) ==
              LP_INVALID_ARGUMENT);
    check("V-CI65-D1f a too-small buffer is invalid",
          lp_diagnostics_full_scene_heading(200, buf, 10) ==
              LP_INVALID_ARGUMENT);

    /* V-CI65-D2 — the face-line prefix (SceneDiagnostics.kt). */
    rc = lp_diagnostics_face_line_prefix(19, buf, sizeof(buf));
    check("V-CI65-D2a face 19: \"Face 19:\" (the test probe form)",
          rc == LP_OK && std::strcmp(buf, "Face 19:") == 0);
    rc = lp_diagnostics_face_line_prefix(0, buf, sizeof(buf));
    check("V-CI65-D2b face 0: \"Face 0:\"",
          rc == LP_OK && std::strcmp(buf, "Face 0:") == 0);
    check("V-CI65-D2c a negative face index is invalid",
          lp_diagnostics_face_line_prefix(-1, buf, sizeof(buf)) ==
              LP_INVALID_ARGUMENT);
    check("V-CI65-D2d NULL out is invalid",
          lp_diagnostics_face_line_prefix(19, nullptr, sizeof(buf)) ==
              LP_INVALID_ARGUMENT);

    std::printf("ci65_fix: %d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
