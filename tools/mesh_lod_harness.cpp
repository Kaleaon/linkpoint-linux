/*
 * mesh_lod_harness — non-Qt check of the linkpoint-base C ABI
 * mesh LOD policy surface (design §6, Android sessions 234/235
 * — CLOSED session 235, landed Linkpoint-Android remote main
 * 122e8a05).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_mesh_lod_* / lp_mesh_fetcher_* declaration in
 * include/linkpoint_base.h against the labelled stub and reports
 * what each returns. The LOD model is pinned from the official
 * viewer at cf58687 (session 231 spec-capture,
 * browser-task:e1b3487a): LLVOVolume::calcLOD()
 * (llvovolume.cpp:~1525-1670) tan formula + ll_round(tan,
 * 0.01f); LLVolumeLODGroup::getDetailFromTan()
 * (llvolumemgr.cpp:328) thresholds {0.03, 0.06, 0.24, 3.0};
 * RenderVolumeLODFactor default 1.0 (settings.xml:10294),
 * clamped >= 0.01 (llappviewer.cpp:570); MAX_LOD_FACTOR
 * unpinned — no upper clamp. First implemented in any
 * Linkpoint shell by Android core/scene/MeshLod.kt +
 * MeshFetcher (AssetFetcher.kt) + WorldRenderer LOD
 * (app/.../world/WorldRenderer.kt); this harness ports the
 * Android MeshLodTest vectors (8/8) and the MeshFetcherTest
 * shape (4/4) to the Linux C ABI.
 *
 * Against the stub the pure resolver is COMPUTED (no base
 * state — same standing as lp_light_fade_visibility and the
 * camera presets) and the harness checks the pinned vectors
 * against it; every stateful fetcher call must report
 * base_not_linked. A caller that mistakes the stub's
 * resolver numbers for a live mesh is still wrong about
 * every mesh: no fetcher exists, so no mesh ever reaches
 * the renderer through this surface.
 *
 * Against the real linkpoint-base.so (once the base exports
 * the ABI) the same binary shape exercises the real surface;
 * run it then after a login against the local OpenSim
 * (http://127.0.0.1:9000/) with a mesh object in view, checking
 * the vectors below frame by frame (camera at origin, mesh
 * radius 1, lodFactor 1.0 unless noted):
 *   T1 closest is highest: detail(1, 1) = 3, detail(4, 1) = 3
 *     (tan 0.25 > 0.24); selectLodName(4, 1) = "high_lod".
 *   T2 thresholds step down: detail(4.2, 1) = 2 (tan 0.238 ->
 *     0.24), detail(15, 1) = 2 (tan 0.0667 -> 0.07),
 *     detail(16, 1) = 1 (tan 0.0625 -> 0.06), detail(16.7, 1)
 *     = 1 (tan 0.0599 -> 0.06), detail(100, 1) = 0 (tan
 *     0.01); selectLodName(100, 1) = "lowest_lod".
 *   T3 rounding moves the boundary: detail(29, 1) = 0 (tan
 *     0.0345 -> 0.03), detail(28, 1) = 1 (tan 0.0357 ->
 *     0.04); detail(16, 1) = 1 (tan 0.0625 -> 0.06, not
 *     0.07).
 *   T3b exact ties are half-up (cycle 15, viewer's ll_round
 *     floor(x + 0.5)): detail(200, 13) = 2 (tan 0.065 ->
 *     0.07), detail(200, 49) = 3 (tan 0.245 -> 0.25); the
 *     ties land exactly on .5 in float under the stub's
 *     evaluation order (probed) and distinguish half-up
 *     from half-even (which would give 1 / 2).
 *   T4 lodFactor scales the angle: detail(8, 1, 1) = 2 (tan
 *     0.125), detail(8, 1, 2) = 3 (tan 0.25), detail(8, 1,
 *     0.1) = 0 (tan 0.0125 -> 0.01).
 *   T5 radius scales the angle: detail(40, 10) = 3 (tan
 *     0.25), detail(40, 1) = 0.
 *   T6 degenerate inputs are safe: detail(0, 1) = 3, detail
 *     (-5, 1) = 3, detail(NaN, 1) = 3, detail(10, 0) = 0,
 *     detail(10, -1) = 0, detail(1, 1, 0) = 0 (factor
 *     clamped to 0.01: tan 0.01), detail(1, 1, -3) = 0.
 *   T7 names map detail to header keys: 0 -> "lowest_lod",
 *     1 -> "low_lod", 2 -> "medium_lod", 3 -> "high_lod",
 *     -1 -> "lowest_lod" (clamped), 99 -> "high_lod".
 *   T8 viewer defaults: DEFAULT_LOD_FACTOR 1.0, thresholds
 *     {0.03, 0.06, 0.24, 3.0}.
 *   F1 fetcher shape (real .so): request(id) starts/joins
 *     the single download; peek(id, "high_lod") decodes the
 *     requested LOD on first use from the same bytes (one
 *     GET for the asset, two decodes); a missing LOD falls
 *     back via LlMesh.decode's preferred-first order;
 *     peek-before-request is NULL; failure(id) reports a
 *     failed download AND a per-LOD decode failure.
 *   R1 radius: 0.5 * |scale| — scale (1,0,0) -> 0.5,
 *     (2,2,2) -> 1.7320508, (0,0,0) -> 0.
 *   S1 signature: the draw signature carries the selected
 *     LOD name, so approach rebuilds at a higher LOD and
 *     retreat drops it — no hysteresis, viewer-faithful
 *     (real-.so / Filament leg, specified in
 *     docs/MESH-LOD-PARAMETERS.md, not probed here).
 *
 * Traps this harness pins (do not "fix" them): the 0.01
 * rounding moves the effective boundaries (T3); lodFactor
 * clamps only at the bottom (>= 0.01, no upper clamp —
 * MAX_LOD_FACTOR unpinned); the 3.0 threshold never binds
 * (detail 3 is the else branch); radius is 0.5*|scale|, NOT
 * the viewer's mLODScaleBias form; sDistanceFactor /
 * rampDist / F_PI/3 distance shaping, the FOV factor, HUD
 * detail 3 and rigged avatar-distance are NOT modelled;
 * frustum culling stays a later chunk (distance-only cull,
 * MAX_DISTANCE 192).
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

static int nearf(float got, float want) {
    return std::fabs(got - want) < 0.001f;
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());
    std::printf("LP_MESH_LOD_FACTOR_DEFAULT: %.2f (expect 1.00)\n",
                static_cast<double>(LP_MESH_LOD_FACTOR_DEFAULT));
    std::printf("LP_MESH_LOD_FACTOR_MIN: %.2f (expect 0.01)\n",
                static_cast<double>(LP_MESH_LOD_FACTOR_MIN));

    /* ---- T8 viewer defaults (constants) -------------------------- */
    check("DEFAULT_LOD_FACTOR is 1.0",
          LP_MESH_LOD_FACTOR_DEFAULT == 1.0f);
    check("MIN_LOD_FACTOR is 0.01",
          LP_MESH_LOD_FACTOR_MIN == 0.01f);
    check("thresholds are {0.03, 0.06, 0.24, 3.0}",
          LP_MESH_LOD_THRESHOLD_LOWEST == 0.03f &&
              LP_MESH_LOD_THRESHOLD_LOW == 0.06f &&
              LP_MESH_LOD_THRESHOLD_MEDIUM == 0.24f &&
              LP_MESH_LOD_THRESHOLD_HIGHEST == 3.0f);
    check("detail levels are 0..3",
          LP_MESH_LOD_LOWEST == 0 && LP_MESH_LOD_LOW == 1 &&
              LP_MESH_LOD_MEDIUM == 2 && LP_MESH_LOD_HIGHEST == 3);

    /* ---- T1 closest is highest ----------------------------------- */
    check("T1: detail(1, 1) == 3",
          lp_mesh_lod_select_detail(1.0f, 1.0f, 1.0f) == 3);
    check("T1: detail(4, 1) == 3 (tan 0.25 > 0.24)",
          lp_mesh_lod_select_detail(4.0f, 1.0f, 1.0f) == 3);
    char name[32] = {};
    int rc = lp_mesh_lod_select_name(4.0f, 1.0f, 1.0f, name,
                                     sizeof(name));
    std::printf("selectLodName(4, 1) = \"%s\" (expect \"high_lod\")\n",
                name);
    check("T1: selectLodName(4, 1) == \"high_lod\"",
          rc == 0 && std::strcmp(name, "high_lod") == 0);

    /* ---- T2 thresholds step down with distance ------------------- */
    check("T2: detail(4.2, 1) == 2 (tan 0.238 -> 0.24)",
          lp_mesh_lod_select_detail(4.2f, 1.0f, 1.0f) == 2);
    check("T2: detail(15, 1) == 2 (tan 0.0667 -> 0.07)",
          lp_mesh_lod_select_detail(15.0f, 1.0f, 1.0f) == 2);
    check("T2: detail(16, 1) == 1 (tan 0.0625 -> 0.06)",
          lp_mesh_lod_select_detail(16.0f, 1.0f, 1.0f) == 1);
    check("T2: detail(16.7, 1) == 1 (tan 0.0599 -> 0.06)",
          lp_mesh_lod_select_detail(16.7f, 1.0f, 1.0f) == 1);
    check("T2: detail(100, 1) == 0 (tan 0.01)",
          lp_mesh_lod_select_detail(100.0f, 1.0f, 1.0f) == 0);
    rc = lp_mesh_lod_select_name(100.0f, 1.0f, 1.0f, name,
                                 sizeof(name));
    std::printf("selectLodName(100, 1) = \"%s\" (expect "
                "\"lowest_lod\")\n",
                name);
    check("T2: selectLodName(100, 1) == \"lowest_lod\"",
          rc == 0 && std::strcmp(name, "lowest_lod") == 0);

    /* ---- T3 rounding to hundredths moves the boundary ------------ */
    check("T3: detail(29, 1) == 0 (tan 0.0345 -> 0.03)",
          lp_mesh_lod_select_detail(29.0f, 1.0f, 1.0f) == 0);
    check("T3: detail(28, 1) == 1 (tan 0.0357 -> 0.04)",
          lp_mesh_lod_select_detail(28.0f, 1.0f, 1.0f) == 1);
    check("T3: detail(16, 1) == 1 (tan 0.0625 -> 0.06, not 0.07)",
          lp_mesh_lod_select_detail(16.0f, 1.0f, 1.0f) == 1);

    /* ---- T3b exact ties are half-up (cycle 15) ----------------- */
    /* The viewer's ll_round is floor(x + 0.5), half away from
     * zero. These two ties land exactly on .5 in float under
     * the stub's evaluation order — probed: (13/200)*100 ==
     * 6.5 and (49/200)*100 == 24.5 — and DISTINGUISH the
     * rules: half-even (the old rintf form) would round them
     * to 0.06 / 0.24 (detail 1 / 2); half-up rounds to 0.07 /
     * 0.25 (detail 2 / 3). */
    check("T3b: detail(200, 13) == 2 (tan 0.065 -> 0.07 half-up)",
          lp_mesh_lod_select_detail(200.0f, 13.0f, 1.0f) == 2);
    check("T3b: detail(200, 49) == 3 (tan 0.245 -> 0.25 half-up)",
          lp_mesh_lod_select_detail(200.0f, 49.0f, 1.0f) == 3);

    /* ---- T4 lodFactor scales the apparent angle ------------------ */
    check("T4: detail(8, 1, 1) == 2 (tan 0.125)",
          lp_mesh_lod_select_detail(8.0f, 1.0f, 1.0f) == 2);
    check("T4: detail(8, 1, 2) == 3 (tan 0.25)",
          lp_mesh_lod_select_detail(8.0f, 1.0f, 2.0f) == 3);
    check("T4: detail(8, 1, 0.1) == 0 (tan 0.0125 -> 0.01)",
          lp_mesh_lod_select_detail(8.0f, 1.0f, 0.1f) == 0);

    /* ---- T5 radius scales the apparent angle --------------------- */
    check("T5: detail(40, 10) == 3 (tan 0.25)",
          lp_mesh_lod_select_detail(40.0f, 10.0f, 1.0f) == 3);
    check("T5: detail(40, 1) == 0",
          lp_mesh_lod_select_detail(40.0f, 1.0f, 1.0f) == 0);

    /* ---- T6 degenerate inputs are safe --------------------------- */
    check("T6: detail(0, 1) == 3 (camera inside the object)",
          lp_mesh_lod_select_detail(0.0f, 1.0f, 1.0f) == 3);
    check("T6: detail(-5, 1) == 3",
          lp_mesh_lod_select_detail(-5.0f, 1.0f, 1.0f) == 3);
    check("T6: detail(NaN, 1) == 3",
          lp_mesh_lod_select_detail(NAN, 1.0f, 1.0f) == 3);
    check("T6: detail(10, 0) == 0 (zero radius subtends nothing)",
          lp_mesh_lod_select_detail(10.0f, 0.0f, 1.0f) == 0);
    check("T6: detail(10, -1) == 0",
          lp_mesh_lod_select_detail(10.0f, -1.0f, 1.0f) == 0);
    check("T6: detail(1, 1, 0) == 0 (factor clamped to 0.01)",
          lp_mesh_lod_select_detail(1.0f, 1.0f, 0.0f) == 0);
    check("T6: detail(1, 1, -3) == 0",
          lp_mesh_lod_select_detail(1.0f, 1.0f, -3.0f) == 0);

    /* ---- T7 lod names map detail to header keys ------------------ */
    rc = lp_mesh_lod_name(0, name, sizeof(name));
    check("T7: lodName(0) == \"lowest_lod\"",
          rc == 0 && std::strcmp(name, "lowest_lod") == 0);
    rc = lp_mesh_lod_name(1, name, sizeof(name));
    check("T7: lodName(1) == \"low_lod\"",
          rc == 0 && std::strcmp(name, "low_lod") == 0);
    rc = lp_mesh_lod_name(2, name, sizeof(name));
    check("T7: lodName(2) == \"medium_lod\"",
          rc == 0 && std::strcmp(name, "medium_lod") == 0);
    rc = lp_mesh_lod_name(3, name, sizeof(name));
    check("T7: lodName(3) == \"high_lod\"",
          rc == 0 && std::strcmp(name, "high_lod") == 0);
    rc = lp_mesh_lod_name(-1, name, sizeof(name));
    check("T7: lodName(-1) == \"lowest_lod\" (clamped)",
          rc == 0 && std::strcmp(name, "lowest_lod") == 0);
    rc = lp_mesh_lod_name(99, name, sizeof(name));
    check("T7: lodName(99) == \"high_lod\" (clamped)",
          rc == 0 && std::strcmp(name, "high_lod") == 0);
    /* A too-small buffer fails without writing past it. */
    char tiny[4] = {};
    rc = lp_mesh_lod_name(3, tiny, sizeof(tiny));
    check("T7: lodName into a 4-byte buffer fails", rc != 0);

    /* ---- R1 mesh radius: 0.5 * |scale| --------------------------- */
    float r = lp_mesh_lod_radius(1.0f, 0.0f, 0.0f);
    std::printf("radius(1, 0, 0) = %.4f (expect 0.5)\n",
                static_cast<double>(r));
    check("R1: radius(1, 0, 0) == 0.5", r == 0.5f);
    r = lp_mesh_lod_radius(2.0f, 2.0f, 2.0f);
    std::printf("radius(2, 2, 2) = %.7f (expect 1.7320508)\n",
                static_cast<double>(r));
    check("R1: radius(2, 2, 2) == 0.5*sqrt(12)",
          nearf(r, 1.7320508f));
    r = lp_mesh_lod_radius(0.0f, 0.0f, 0.0f);
    check("R1: radius(0, 0, 0) == 0", r == 0.0f);

    /* ---- F1 fetcher shape (stateful — fails vs stub) ------------- */
    LpMeshFetcher* fetcher = lp_mesh_fetcher_create();
    std::printf("lp_mesh_fetcher_create: %s (expect NULL vs stub)\n",
                fetcher == nullptr ? "NULL" : "non-NULL");
    check("F1: create returns NULL vs stub", fetcher == nullptr);

    const char* id = "00000000-0000-0000-0000-00000000002a";
    rc = lp_mesh_fetcher_request(fetcher, id);
    std::printf("lp_mesh_fetcher_request: rc=%d (expect -1)\n", rc);
    check("F1: request is -1 vs stub", rc == -1);

    /* peek-before-request is NULL (Android MeshFetcherTest:
     * peek with no download job returns null). */
    LpDecodedMesh* mesh = lp_mesh_fetcher_peek(
        fetcher, id, LP_MESH_LOD_NAME_HIGHEST);
    std::printf("lp_mesh_fetcher_peek(high_lod): %s (expect NULL)\n",
                mesh == nullptr ? "NULL" : "non-NULL");
    check("F1: peek(high_lod) is NULL vs stub", mesh == nullptr);
    mesh = lp_mesh_fetcher_peek(fetcher, id, nullptr);
    check("F1: peek(NULL lod) is NULL vs stub", mesh == nullptr);

    rc = lp_mesh_decoded_face_count(mesh);
    std::printf("lp_mesh_decoded_face_count(NULL): %d (expect -1)\n",
                rc);
    check("F1: face_count(NULL) is -1 vs stub", rc == -1);

    char err[256] = {};
    rc = lp_mesh_fetcher_failure(fetcher, id, err, sizeof(err));
    std::printf("lp_mesh_fetcher_failure: rc=%d (expect -1)\n", rc);
    check("F1: failure is -1 vs stub", rc == -1);

    /* clear / destroy on NULL are no-ops (must not crash). */
    lp_mesh_fetcher_clear(fetcher);
    lp_mesh_fetcher_destroy(fetcher);
    check("F1: clear/destroy on NULL do not crash", 1);

    std::printf("Mesh LOD surface: base_not_linked (stub) — "
                "pure resolver proven, no live link claimed\n");
    std::printf("  (F1 live shape + S1 signature rebuild are "
                "real-.so checks, recorded in the header comment "
                "above; the stub has no fetcher to run them on)\n");
    if (failures != 0) {
        std::printf("mesh_lod_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    std::printf("mesh_lod_harness: all stub checks passed\n");
    return 0;
}
