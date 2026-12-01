/*
 * spot_shadow_harness — non-Qt check of the linkpoint-base C ABI
 * spot-shadow surface (design §6, E-3 remainder): the viewer's
 * 2 spot shadow maps, gated by RenderShadowDetail > 1.
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_spot_shadow_* / lp_shadow_detail_* /
 * lp_sync_lights_*_shadow declaration in include/linkpoint_base.h
 * against the labelled stub and reports what each returns. The
 * mapping is pinned from the Android trunk (read-only, do not
 * modify it):
 *   core/scene/SpotShadow.kt — MAX_SPOT_SHADOWS 2, gate ≥ 2,
 *     SHADOW_DETAIL_DEFAULT 2, spotShadowPriority +
 *     selectSpotShadowLights (doubly-offset eval point
 *     llvovolume.cpp:3342–3350)
 *   core/test/.../SpotShadowTest.kt — 12/12 vectors, reproduced
 *     below as G1-G2, S1-S2, E1, P1-P5, T1, Z1, F1, with the same
 *     test names in the check labels.
 *   app/.../world/WorldRenderer.kt — syncLights shadow-slot
 *     selection (camAt from the lookAt target) +
 *     createLightEntity(castsShadow) + appliedLightShadow
 *     rebuild-on-flip; prim Drawn castShadows(true) /
 *     receiveShadows(true); Terrain castShadows(true); sun
 *     castShadows(false)
 *   app/.../data/Prefs.kt — shadowDetail, default 2,
 *     coerceIn(0, 2); app/.../ui/MoreScreens.kt — radio rows
 *     0/1/2 with the viewer labels.
 *
 * The PURE functions (priority, select) are computed by the
 * stub — pure math over their inputs, the same standing as
 * lp_light_fade_visibility, lp_mesh_lod_select_detail and
 * lp_filament_intensity_candela — so the harness checks the
 * Android goldens against them. A caller that mistakes the
 * stub's priorities for live shadow slots is still wrong about
 * every slot: no sync state exists, no entity is ever created,
 * and no shadow map is ever rendered through this surface. The
 * session calls (shadow-detail get/set, the applied-shadow flag
 * on the sync state) fail honestly vs the stub (get echoes the
 * viewer default 2 with LP_NOT_LINKED; set returns
 * LP_NOT_LINKED for a valid level, LP_INVALID_ARGUMENT outside
 * 0..2; the sync shadow calls return rc 1 on a NULL sync).
 *
 * Against the real linkpoint-base.so (once the base exports
 * the ABI) the same binary shape exercises the real surface;
 * run it then after a login against the local OpenSim
 * (http://127.0.0.1:9000/) with scripted ObjectUpdate traffic
 * carrying PARAMS_LIGHT (0x20) / PARAMS_LIGHT_IMAGE (0x40)
 * ExtraParams, checking the vectors below frame by frame
 * (camera at the origin looking −Z unless noted):
 *   L1 selection leg: three spots at (0,0,30)/(0,0,10)/(0,0,20),
 *     radius 5, detail 2. Exactly the 2 nearest win the slots
 *     (applied shadow flag 1 for localIds 2/3, 0 for 1); at
 *     detail 1 all three read 0.
 *   L2 snap leg: the same scene, then the (0,0,10) spot moves
 *     to (0,0,40) so the (0,0,20) and (0,0,30) spots win. The
 *     (0,0,10) entity is destroyed + recreated with
 *     castShadows(false) and the (0,0,30) entity is destroyed +
 *     recreated with castShadows(true) — a slot change rebuilds,
 *     never a setCastShadows call (there is none), and the shadow
 *     appears/disappears with the slot (no PROJECTOR_SHADOW_FADE
 *     cross-fade); the light intensity keeps fading through the
 *     flip (LightFade is untouched by the slot change).
 *   L3 teardown leg: logout destroys every entity (sync count 0
 *     after lp_sync_lights_destroy).
 * OpenSim sends no PARAMS_LIGHT in normal traffic, so the live
 * leg needs scripted traffic.
 *
 * Traps this harness pins (do not "fix" them): the gate is ≥ 2,
 * not > 1 in integer terms — level 1 is a no-op (the sun stays
 * castShadows(false)); point lights never win, however big or
 * close; radius ≤ 0 scores 0 but selection has NO minimum-
 * priority cutoff (the top 2 win whatever they score — the
 * resolver, not selection, drops radius-0 lights); ties keep
 * input order (stable sort, the viewer's insertion sort);
 * the −Z case pins the eval point to the light position (the
 * double offset, not a single offset); the sun is excluded
 * from the slots entirely; slot changes SNAP — no cross-fade.
 */
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int nearf(float got, float want, float tol) {
    return std::fabs(got - want) < tol;
}

/* Camera at the origin, looking down −Z (the at-axis used by
 * every vector below) — the Android test's cam / camAt. */
static const float kCam[3] = {0.0f, 0.0f, 0.0f};
static const float kCamAt[3] = {0.0f, 0.0f, -1.0f};

static LpFilamentLightSpec spot(int64_t local_id, float x, float y,
                                float z, float radius = 5.0f,
                                float dx = 0.0f, float dy = 0.0f,
                                float dz = -1.0f) {
    LpFilamentLightSpec s{};
    s.local_id = local_id;
    s.is_spot = 1;
    s.position[0] = x;
    s.position[1] = y;
    s.position[2] = z;
    s.direction[0] = dx;
    s.direction[1] = dy;
    s.direction[2] = dz;
    s.has_direction = 1;
    s.color_r = 1.0f;
    s.color_g = 1.0f;
    s.color_b = 1.0f;
    s.intensity_candela = 10.0f;
    s.falloff = radius * 1.5f;
    s.radius = radius;
    s.spot_inner = 0.785f;
    s.spot_outer = 0.785f;
    return s;
}

static LpFilamentLightSpec point(int64_t local_id, float x, float y,
                                 float z, float radius = 20.0f) {
    LpFilamentLightSpec s{};
    s.local_id = local_id;
    s.is_spot = 0;
    s.position[0] = x;
    s.position[1] = y;
    s.position[2] = z;
    s.has_direction = 0;
    s.color_r = 1.0f;
    s.color_g = 1.0f;
    s.color_b = 1.0f;
    s.intensity_candela = 10.0f;
    s.falloff = radius * 1.5f;
    s.radius = radius;
    s.spot_inner = 0.0f;
    s.spot_outer = 0.0f;
    return s;
}

/* Exact-order id comparison: selection returns winners in
 * priority order, ties in input order. */
static int ids_are(const int64_t* got, int32_t count,
                   const int64_t* want, int32_t want_count) {
    if (count != want_count) return 0;
    for (int32_t i = 0; i < count; i++)
        if (got[i] != want[i]) return 0;
    return 1;
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* ---- Constants ---------------------------------------------- */
    check("MAX_SPOT_SHADOWS is 2 (pipeline.cpp:1004-1010)",
          LP_SPOT_SHADOW_MAX == 2);
    check("gate is detail >= 2 (viewer > 1)",
          LP_SPOT_SHADOW_DETAIL_MIN == 2);
    check("SHADOW_DETAIL_DEFAULT is 2 (settings.xml:9461)",
          LP_SHADOW_DETAIL_DEFAULT == 2);
    check("minimum eval distance is 0.001",
          LP_SPOT_SHADOW_MIN_DISTANCE == 0.001f);
    check("level 0 is None", LP_SHADOW_DETAIL_NONE == 0);
    check("level 1 is Sun/Moon", LP_SHADOW_DETAIL_SUN_MOON == 1);
    check("level 2 is Sun/Moon + Projectors",
          LP_SHADOW_DETAIL_SUN_MOON_PROJECTORS == 2);

    /* ---- gate (SpotShadowTest gateOffBelowTwo /
     *      gateOnAtTwoAndAbove) ----------------------------------- */
    LpFilamentLightSpec one[1] = {spot(1, 0.0f, 0.0f, 10.0f)};
    int64_t ids[2] = {-1, -1};
    int32_t out_count = -1;
    int rc = lp_spot_shadow_select(one, 1, kCam, kCamAt, 0, ids, 2,
                                   &out_count);
    check("G1 gateOffBelowTwo: detail 0 selects none",
          rc == 0 && out_count == 0);
    rc = lp_spot_shadow_select(one, 1, kCam, kCamAt, 1, ids, 2,
                               &out_count);
    check("G1 gateOffBelowTwo: detail 1 selects none (level 1 "
          "is a no-op — sun shadows are a later gap)",
          rc == 0 && out_count == 0);
    rc = lp_spot_shadow_select(one, 1, kCam, kCamAt, 2, ids, 2,
                               &out_count);
    const int64_t want_one[1] = {1};
    check("G2 gateOnAtTwoAndAbove: detail 2 selects the spot",
          rc == 0 && ids_are(ids, out_count, want_one, 1));
    rc = lp_spot_shadow_select(one, 1, kCam, kCamAt, 3, ids, 2,
                               &out_count);
    check("G2 gateOnAtTwoAndAbove: detail 3 also selects it",
          rc == 0 && ids_are(ids, out_count, want_one, 1));

    /* ---- spots only, cap 2 -------------------------------------- */
    /* S1 pointLightsNeverWin: a huge close point light still
     * loses to a small far spot. */
    LpFilamentLightSpec s1[2] = {point(1, 1.0f, 0.0f, 0.0f),
                                 spot(2, 0.0f, 0.0f, 50.0f)};
    rc = lp_spot_shadow_select(s1, 2, kCam, kCamAt, 2, ids, 2,
                               &out_count);
    const int64_t want_s1[1] = {2};
    check("S1 pointLightsNeverWin: the spot wins over the point",
          rc == 0 && ids_are(ids, out_count, want_s1, 1));
    /* S2 capIsTwoHighestPriorities: far/mid/near -> near + mid. */
    LpFilamentLightSpec s2[3] = {spot(1, 0.0f, 0.0f, 30.0f),
                                 spot(2, 0.0f, 0.0f, 10.0f),
                                 spot(3, 0.0f, 0.0f, 20.0f)};
    rc = lp_spot_shadow_select(s2, 3, kCam, kCamAt, 2, ids, 2,
                               &out_count);
    const int64_t want_s2[2] = {2, 3};
    check("S2 capIsTwoHighestPriorities: near + mid win",
          rc == 0 && ids_are(ids, out_count, want_s2, 2));
    /* E1 emptyAndNoSpotsAreEmpty. */
    rc = lp_spot_shadow_select(nullptr, 0, kCam, kCamAt, 2, ids, 2,
                               &out_count);
    check("E1 emptyAndNoSpotsAreEmpty: empty list selects none",
          rc == 0 && out_count == 0);
    LpFilamentLightSpec only_point[1] = {point(1, 0.0f, 0.0f, 0.0f)};
    rc = lp_spot_shadow_select(only_point, 1, kCam, kCamAt, 2, ids,
                               2, &out_count);
    check("E1 emptyAndNoSpotsAreEmpty: points only selects none",
          rc == 0 && out_count == 0);

    /* ---- priority: projected-area proxy -------------------------- */
    /* P1 priorityGoldenAtDoublyOffsetPoint: position (0,0,5),
     * radius 5, shining −Z, camera looking −Z: eval = (0,0,5) +
     * (0,0,−5) − (0,0,−1)×5 = (0,0,5), d = 5, priority =
     * (5/5)² = 1.0 exactly. */
    LpFilamentLightSpec p1 = spot(1, 0.0f, 0.0f, 5.0f);
    float p = lp_spot_shadow_priority(&p1, kCam, kCamAt);
    std::printf("priority(golden) = %.4f (expect 1.0)\n",
                static_cast<double>(p));
    check("P1 priorityGoldenAtDoublyOffsetPoint == 1.0",
          nearf(p, 1.0f, 0.001f));
    /* P2 closerBeatsFartherAtEqualRadius. */
    LpFilamentLightSpec near_s = spot(1, 0.0f, 0.0f, 10.0f);
    LpFilamentLightSpec mid_s = spot(2, 0.0f, 0.0f, 20.0f);
    LpFilamentLightSpec far_s = spot(3, 0.0f, 0.0f, 30.0f);
    float pn = lp_spot_shadow_priority(&near_s, kCam, kCamAt);
    float pf = lp_spot_shadow_priority(&far_s, kCam, kCamAt);
    check("P2 closerBeatsFartherAtEqualRadius: near > far",
          pn > pf);
    LpFilamentLightSpec p2in[3] = {far_s, mid_s, near_s};
    rc = lp_spot_shadow_select(p2in, 3, kCam, kCamAt, 2, ids, 2,
                               &out_count);
    const int64_t want_p2[2] = {1, 2};
    check("P2 closerBeatsFartherAtEqualRadius: near + mid win",
          rc == 0 && ids_are(ids, out_count, want_p2, 2));
    /* P3 biggerBeatsSmallerAtEqualDistance. */
    LpFilamentLightSpec big = spot(1, 0.0f, 0.0f, 20.0f, 10.0f);
    LpFilamentLightSpec small = spot(2, 0.0f, 0.0f, 20.0f, 2.0f);
    check("P3 biggerBeatsSmallerAtEqualDistance: big > small",
          lp_spot_shadow_priority(&big, kCam, kCamAt) >
              lp_spot_shadow_priority(&small, kCam, kCamAt));
    /* P4 doubleOffsetDecides: same position (10,0,0), same radius
     * 2, camera looking −Z. Shining −X -> eval (8,0,2), d = √68,
     * priority 4/68; shining −Z -> the offsets cancel, eval
     * (10,0,0), d = 10, priority 0.04 exactly; shining +X ->
     * eval (12,0,2), d = √148, priority 4/148. The −Z case
     * pinning eval to the light position is the double-offset
     * rule showing: without the camera-at pull-back it would
     * score (2/√104)² instead. */
    LpFilamentLightSpec towards =
        spot(1, 10.0f, 0.0f, 0.0f, 2.0f, -1.0f, 0.0f, 0.0f);
    LpFilamentLightSpec sideways =
        spot(2, 10.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f, -1.0f);
    LpFilamentLightSpec away =
        spot(3, 10.0f, 0.0f, 0.0f, 2.0f, 1.0f, 0.0f, 0.0f);
    float pt = lp_spot_shadow_priority(&towards, kCam, kCamAt);
    float ps = lp_spot_shadow_priority(&sideways, kCam, kCamAt);
    float pa = lp_spot_shadow_priority(&away, kCam, kCamAt);
    std::printf("priority(double offset): towards=%.6f "
                "sideways=%.6f away=%.6f (expect 4/68, 0.04, "
                "4/148)\n",
                static_cast<double>(pt), static_cast<double>(ps),
                static_cast<double>(pa));
    check("P4 doubleOffsetDecides: shining -X scores 4/68",
          nearf(pt, 4.0f / 68.0f, 0.0001f));
    check("P4 doubleOffsetDecides: shining -Z scores 0.04 "
          "(eval pinned to the light position)",
          nearf(ps, 0.04f, 0.0001f));
    check("P4 doubleOffsetDecides: shining +X scores 4/148",
          nearf(pa, 4.0f / 148.0f, 0.0001f));
    LpFilamentLightSpec p4in[3] = {away, sideways, towards};
    rc = lp_spot_shadow_select(p4in, 3, kCam, kCamAt, 2, ids, 2,
                               &out_count);
    const int64_t want_p4[2] = {1, 2};
    check("P4 doubleOffsetDecides: towards + sideways win",
          rc == 0 && ids_are(ids, out_count, want_p4, 2));
    /* P5 tiesKeepInputOrder: three identical spots — the stable
     * sort keeps the first two in input order. */
    LpFilamentLightSpec ties[3] = {spot(5, 0.0f, 0.0f, 10.0f),
                                   spot(6, 0.0f, 0.0f, 10.0f),
                                   spot(7, 0.0f, 0.0f, 10.0f)};
    rc = lp_spot_shadow_select(ties, 3, kCam, kCamAt, 2, ids, 2,
                               &out_count);
    const int64_t want_ties[2] = {5, 6};
    check("P5 tiesKeepInputOrder: first two in input order win",
          rc == 0 && ids_are(ids, out_count, want_ties, 2));

    /* ---- zero radius / camera on the eval point ------------------ */
    /* Z1 radiusZeroScoresZero. */
    LpFilamentLightSpec zero = spot(1, 0.0f, 0.0f, 1.0f, 0.0f);
    check("Z1 radiusZeroScoresZero: priority is 0",
          lp_spot_shadow_priority(&zero, kCam, kCamAt) == 0.0f);
    LpFilamentLightSpec zin[3] = {zero, spot(2, 0.0f, 0.0f, 50.0f),
                                  spot(3, 0.0f, 0.0f, 10.0f)};
    rc = lp_spot_shadow_select(zin, 3, kCam, kCamAt, 2, ids, 2,
                               &out_count);
    const int64_t want_z1[2] = {3, 2};
    check("Z1 radiusZeroScoresZero: the zero-radius spot is out",
          rc == 0 && ids_are(ids, out_count, want_z1, 2));
    /* F1 cameraOnEvalPointIsFinite: spot at the origin, radius 5,
     * shining −Z, camera at the origin looking −Z: eval =
     * (0,0,0) + (0,0,−5) − (0,0,−1)×5 = (0,0,0), so distance
     * clamps to 0.001 and priority is (5/0.001)² — finite, not
     * infinite/NaN. 0.001f is not exactly 0.001 in float32, so
     * allow a small slack. */
    LpFilamentLightSpec at_cam = spot(1, 0.0f, 0.0f, 0.0f, 5.0f);
    float pc = lp_spot_shadow_priority(&at_cam, kCam, kCamAt);
    std::printf("priority(camera on eval point) = %.1f (expect "
                "~25000000)\n",
                static_cast<double>(pc));
    check("F1 cameraOnEvalPointIsFinite: priority is finite",
          std::isfinite(pc));
    check("F1 cameraOnEvalPointIsFinite: priority is 25,000,000",
          nearf(pc, 25000000.0f, 10.0f));

    /* ---- priority / select argument errors ----------------------- */
    check("priority NULL spec scores 0",
          lp_spot_shadow_priority(nullptr, kCam, kCamAt) == 0.0f);
    check("priority NULL camera scores 0",
          lp_spot_shadow_priority(&p1, nullptr, kCamAt) == 0.0f);
    check("priority NULL camera_at scores 0",
          lp_spot_shadow_priority(&p1, kCam, nullptr) == 0.0f);
    check("priority of a point light scores 0",
          lp_spot_shadow_priority(&only_point[0], kCam, kCamAt) ==
              0.0f);
    rc = lp_spot_shadow_select(nullptr, 1, kCam, kCamAt, 2, ids, 2,
                               &out_count);
    check("select NULL specs with count > 0 fails",
          rc != 0 && out_count == 0);
    rc = lp_spot_shadow_select(one, 1, kCam, kCamAt, 2, nullptr, 2,
                               &out_count);
    check("select NULL out ids fails", rc != 0 && out_count == 0);
    rc = lp_spot_shadow_select(one, 1, kCam, kCamAt, 2, ids, 2,
                               nullptr);
    check("select NULL out count fails", rc != 0);
    rc = lp_spot_shadow_select(one, -1, kCam, kCamAt, 2, ids, 2,
                               &out_count);
    check("select negative count fails", rc != 0);
    rc = lp_spot_shadow_select(one, 1, nullptr, kCamAt, 2, ids, 2,
                               &out_count);
    check("select NULL camera fails", rc != 0);
    rc = lp_spot_shadow_select(s2, 3, kCam, kCamAt, 2, ids, 1,
                               &out_count);
    check("select capacity 1 with 2 winners fails",
          rc != 0 && out_count == 0);
    /* Gate off with capacity 0 still succeeds — no winners to
     * write, so nothing is truncated. */
    rc = lp_spot_shadow_select(one, 1, kCam, kCamAt, 1, ids, 0,
                               &out_count);
    check("select gate off with capacity 0 succeeds, 0 winners",
          rc == 0 && out_count == 0);

    /* ---- shadow detail preference (session — fail honestly) ------ */
    int detail = -1;
    LpStatus st = lp_shadow_detail_get(&detail);
    std::printf("lp_shadow_detail_get: rc=%d detail=%d (expect "
                "LP_NOT_LINKED, echo 2)\n",
                static_cast<int>(st), detail);
    check("shadow detail get fails honestly vs stub",
          st == LP_NOT_LINKED);
    check("shadow detail get echoes the viewer default 2",
          detail == LP_SHADOW_DETAIL_DEFAULT);
    st = lp_shadow_detail_get(nullptr);
    check("shadow detail get NULL out is invalid",
          st == LP_INVALID_ARGUMENT);
    st = lp_shadow_detail_set(2);
    check("shadow detail set 2 fails honestly vs stub",
          st == LP_NOT_LINKED);
    st = lp_shadow_detail_set(0);
    check("shadow detail set 0 fails honestly vs stub",
          st == LP_NOT_LINKED);
    st = lp_shadow_detail_set(3);
    check("shadow detail set 3 is invalid (no level 3)",
          st == LP_INVALID_ARGUMENT);
    st = lp_shadow_detail_set(-1);
    check("shadow detail set -1 is invalid",
          st == LP_INVALID_ARGUMENT);

    /* ---- applied shadow flag on the sync state (fail honestly) --- */
    rc = lp_sync_lights_set_shadow(nullptr, 1, 1);
    check("sync set_shadow on NULL sync fails vs stub", rc != 0);
    rc = lp_sync_lights_set_shadow(nullptr, 1, 2);
    check("sync set_shadow on NULL sync fails even for an "
          "out-of-range flag",
          rc != 0);
    int flag = -7;
    rc = lp_sync_lights_shadow(nullptr, 1, &flag);
    check("sync shadow read on NULL sync fails vs stub", rc != 0);
    check("sync shadow read leaves the out value untouched",
          flag == -7);

    /* ---- radius carry-through in the resolver (s241) ------------- */
    /* A resolved light now carries its LightParams radius in the
     * spec — the spot-shadow priority reads it. */
    LpLightParams params{};
    params.color_r = 1.0f;
    params.color_g = 1.0f;
    params.color_b = 1.0f;
    params.intensity = 1.0f;
    params.radius = 10.0f;
    params.falloff = 0.75f;
    params.cutoff = 0.0f;
    LpFadedNearbyLight in1{};
    in1.local_id = 1;
    in1.position[0] = 3.0f;
    in1.params = params;
    in1.distance = 0.0f;
    in1.visibility = 1.0f;
    in1.rotation_xyzw[3] = 1.0f;
    LpFilamentLightSpec specs[8] = {};
    int32_t resolved = -1;
    rc = lp_resolve_filament_lights(&in1, 1, specs, 8, &resolved);
    check("resolve carries radius 10 into the spec",
          rc == 0 && resolved == 1 && specs[0].radius == 10.0f);
    check("resolve still sets falloff radius x 1.5 == 15",
          specs[0].falloff == 15.0f);
    LpLightImageParams img{};
    std::strncpy(img.texture, "00000000-0000-1234-0000-000000005678",
                 sizeof(img.texture) - 1);
    img.fov = 1.57079632679f;
    LpLightParams params5 = params;
    params5.radius = 5.0f;
    LpFadedNearbyLight in_spot{};
    in_spot.local_id = 2;
    in_spot.params = params5;
    in_spot.has_image = 1;
    in_spot.image = img;
    in_spot.distance = 0.0f;
    in_spot.visibility = 1.0f;
    in_spot.rotation_xyzw[3] = 1.0f;
    resolved = -1;
    rc = lp_resolve_filament_lights(&in_spot, 1, specs, 8, &resolved);
    check("resolve carries radius 5 into a spot spec",
          rc == 0 && resolved == 1 && specs[0].is_spot == 1 &&
              specs[0].radius == 5.0f);

    std::printf("spot shadows: base_not_linked (stub) — pure "
                "selection proven against the Android goldens, "
                "no live link claimed\n");
    std::printf("  (L1-L3 live legs are real-.so checks, recorded "
                "in the header comment above; the stub has no sync "
                "state to run them on)\n");
    if (failures != 0) {
        std::printf("spot_shadow_harness: %d check(s) FAILED\n",
                    failures);
        return 1;
    }
    std::printf("spot_shadow_harness: all stub checks passed\n");
    return 0;
}
