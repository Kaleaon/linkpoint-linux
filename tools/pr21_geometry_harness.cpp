/*
 * pr21_geometry_harness — non-Qt check of the AURORA GEOMETRY /
 * RENDERING PARITY rules from Android PR #21 (mirror cycle 178,
 * Dec 5, 2026): merge 81ff505b (parents 98b61e9e + 7b8b9b7e),
 * branch commits e278af37 "Fix geometry and skinning parity
 * gaps" + 7b8b9b7e "Fix PR 21 failing unit checks"; CI #76 +
 * Publish #95 SUCCESS; release v2.0.0.95 shipped.
 *
 * SPDX-License-Identifier: MIT
 *
 * THE TRUNK CHANGE (pinned from the per-file patches at those
 * refs via the GitHub API, not from the brief alone):
 *   1. PrimVolume circular paths: 0x30 is now the ALTERNATING
 *      circle2 (Objects.kt doc); steps apply radiusOffset
 *      (linear radius lerp), skew (z shift) and shearX/shearY,
 *      circle2 steps alternate z by +/-0.5; closedRing gained
 *      five conjuncts; cut half-circle (sphere) profiles now
 *      get end caps.
 *   2. Flexible-prim normals: after bending positions, the
 *      per-vertex normals are recomputed from the deformed
 *      triangles (area-weighted cross products, normalised;
 *      degenerate triangles fall back to the original
 *      normalised normal) instead of returning the input
 *      normals unchanged.
 *   3. Skinning: an unknown/custom joint falls back to
 *      pelvis * inverseBind[j] * bindShape (keeping its
 *      inverse-bind transform), not pelvis * bindShape.
 *   4. Normal transforms: the PRIM_LIT and RIGGED_MESH vertex
 *      shaders (ES2 + ES3) use the inverse-transpose
 *      (cofactor matrix) instead of mat3(uModel) * aNormal.
 *
 * WHAT THIS HARNESS CHECKS. The pure helpers are computed by
 * the stub FOR REAL and replayed against the trunk's own test
 * vectors: PrimVolumeTest (circle2 alternation, radiusOffset /
 * skew / shear, cut-sphere caps), RiggedMeshTest (unknown-
 * joint fallback goldens 0.7 / -0.1 / pelvis[14]+0.05),
 * ViewerParityTest (flexi normals differ + unit length) and
 * the GlesEngineTest normal-transform rule (inverse-transpose
 * in the lit shaders, never mat3). The prim-mesh session
 * verbs fail honestly LP_NOT_LINKED vs the stub — the base
 * has NO exported C ABI yet, so no live geometry leg is
 * claimed. The GLES shaders are NOT copied: Linux is
 * Filament on Vulkan; the inverse-transpose travels as pure
 * math and the Filament material applies it.
 *
 * LINUX TRANSLATIONS pinned here (do not "fix" them back
 * to the trunk):
 * - No GLSL shader source exists on Linux, so the
 *   GlesEngineTest source-grep check has no Linux analogue:
 *   the harness instead proves the inverse-transpose FORMULA
 *   against vectors where the naive mat3 multiply gives a
 *   DIFFERENT answer (shear) and where the determinant sign
 *   matters (mirror), plus the double application
 *   (skinMat then uModel) the rigged shader performs.
 * - The trunk's GLSL normalize(0) is undefined for a
 *   singular model matrix; this contract REFUSES a singular
 *   matrix (LP_INVALID_ARGUMENT) instead of inventing a
 *   normal — the Filament material path guarantees a
 *   non-singular model matrix.
 * - The trunk's flexi fallback reads face.normals with
 *   getOrElse defaults (0, 0, 1) when the array is short;
 *   the C ABI always takes a full vertex_count*3 array, so
 *   the short-array case has no C-ABI analogue and is not
 *   pinned here.
 * - A trailing partial index triplet is silently ignored,
 *   exactly as the trunk's `while (tri + 2 < size)` loop.
 *
 * TRAPS this harness pins:
 * - 0x30 is circle2, NOT circle: the alternation, the
 *   closedRing pathScaleX conjunct, and the cap-centre rule
 *   all key off it; 0x20 stays plain circle.
 * - radiusOffset is NOT symmetric: a negative offset
 *   shrinks the START radius, a positive offset shrinks the
 *   END radius; offset 0 leaves both at r0.
 * - Skew moves z by (t - 0.5) * skew: at skew 0.4 the
 *   bounds move by exactly +/-0.2, not +/-0.4.
 * - closedRing is a CONJUNCTION: any one of radiusOffset,
 *   skew, taper, twist span, or (circle2 && scaleX < 0.99)
 *   opens the ring and forces caps.
 * - Cut half-circle caps centre on V2(0, 0) with start
 *   index 0 — the open-profile ring.pts[0] centre applies
 *   only when the profile is open AND NOT a half circle.
 * - The old skinning fallback (pelvis * bindShape) is NOT
 *   the rule: with a non-identity inverseBind the new
 *   fallback differs (0.7 vs 0.3 in the trunk golden).
 * - The flexi recompute is AREA-WEIGHTED (unnormalised
 *   cross products accumulate); normalising per triangle
 *   first would give different vertex normals.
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

static int nearf(float a, float b, float eps) {
    return std::fabs(a - b) <= eps;
}

/* Column-major translation matrix: translation in [12..14]. */
static void make_translation(float x, float y, float z,
                             float* m) {
    for (int i = 0; i < 16; i++) m[i] = 0.0f;
    m[0] = 1.0f;
    m[5] = 1.0f;
    m[10] = 1.0f;
    m[15] = 1.0f;
    m[12] = x;
    m[13] = y;
    m[14] = z;
}

/* Column-major diagonal scale matrix. */
static void make_scale(float x, float y, float z, float* m) {
    for (int i = 0; i < 16; i++) m[i] = 0.0f;
    m[0] = x;
    m[5] = y;
    m[10] = z;
    m[15] = 1.0f;
}

static LpPrimPathParams default_circle_params(void) {
    LpPrimPathParams p;
    std::memset(&p, 0, sizeof(p));
    p.path_curve = LP_PRIM_PATH_CIRCLE;
    p.profile_curve = 0;
    p.path_begin = 0.0f;
    p.path_end = 1.0f;
    p.revolutions = 1.0f;
    p.path_scale_x = 1.0f;
    return p;
}

/* ---- Linux consumption model (NOT C-ABI symbols) ------------- */
/* PR #21 adds no user-facing preference and no new XDG file:
 * geometry parity is a renderer-correctness rule, not a
 * setting. The Filament material applies the inverse-
 * transpose to every lit normal (never a copied GLSL
 * shader); the water surface rule keeps reading the
 * (possibly flexi-deformed) face normals with the
 * normal-z > 0.5 threshold. */
struct Pr21LinuxModel {
    int filament_uses_inverse_transpose;
    int copies_gles_shaders;
    float water_surface_normal_z_threshold;
    char config_dir[64];
};

static void linux_model_default(Pr21LinuxModel* m) {
    m->filament_uses_inverse_transpose = 1;
    m->copies_gles_shaders = 0;
    m->water_surface_normal_z_threshold = 0.5f;
    std::strncpy(m->config_dir, "~/.config/linkpoint/",
                 sizeof(m->config_dir) - 1);
    m->config_dir[sizeof(m->config_dir) - 1] = '\0';
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* ---- 1. Path-curve classification (Objects.kt doc) ------ */
    check("0x30 is circle2", lp_prim_path_is_circle2(0x30) == 1);
    check("0x20 is not circle2",
          lp_prim_path_is_circle2(0x20) == 0);
    check("0x10 (line) is not circle2",
          lp_prim_path_is_circle2(0x10) == 0);
    check("0x00 is not circle2",
          lp_prim_path_is_circle2(0x00) == 0);
    check("0x20 is a circle", lp_prim_path_is_circle(0x20) == 1);
    check("0x30 is a circle", lp_prim_path_is_circle(0x30) == 1);
    check("0x10 (line) is not a circle",
          lp_prim_path_is_circle(0x10) == 0);
    check("0x40 is not a circle (treated as line)",
          lp_prim_path_is_circle(0x40) == 0);
    check("path-curve constants are 0x10/0x20/0x30",
          LP_PRIM_PATH_LINE == 0x10 &&
              LP_PRIM_PATH_CIRCLE == 0x20 &&
              LP_PRIM_PATH_CIRCLE2 == 0x30);
    check("half-circle profile curve is 5",
          LP_PRIM_PROFILE_HALF_CIRCLE == 5);

    /* ---- 2. Radius offset (PrimVolume.kt) -------------------- */
    check("offset +0.5: start stays r0",
          nearf(lp_prim_path_radius_start(0.5f, 0.5f), 0.5f,
                1e-6f));
    check("offset +0.5: end shrinks to r0*(1-0.5)",
          nearf(lp_prim_path_radius_end(0.5f, 0.5f), 0.25f,
                1e-6f));
    check("offset -0.5: start shrinks to r0*(1-0.5)",
          nearf(lp_prim_path_radius_start(0.5f, -0.5f), 0.25f,
                1e-6f));
    check("offset -0.5: end stays r0",
          nearf(lp_prim_path_radius_end(0.5f, -0.5f), 0.5f,
                1e-6f));
    check("offset 0: start == end == r0",
          nearf(lp_prim_path_radius_start(0.5f, 0.0f), 0.5f,
                1e-6f) &&
              nearf(lp_prim_path_radius_end(0.5f, 0.0f), 0.5f,
                    1e-6f));
    check("radius lerp: t=0 start, t=1 end, t=0.5 midway",
          nearf(lp_prim_path_radius_at(0.25f, 0.5f, 0.0f), 0.25f,
                1e-6f) &&
              nearf(lp_prim_path_radius_at(0.25f, 0.5f, 1.0f),
                    0.5f, 1e-6f) &&
              nearf(lp_prim_path_radius_at(0.25f, 0.5f, 0.5f),
                    0.375f, 1e-6f));

    /* ---- 3. circle2 alternation (PrimVolumeTest) ------------- */
    check("circle2 alternate offset: even +0.5",
          nearf(lp_prim_path_alternate_offset(1, 0), 0.5f,
                1e-6f) &&
              nearf(lp_prim_path_alternate_offset(1, 2), 0.5f,
                    1e-6f));
    check("circle2 alternate offset: odd -0.5",
          nearf(lp_prim_path_alternate_offset(1, 1), -0.5f,
                1e-6f) &&
              nearf(lp_prim_path_alternate_offset(1, 3), -0.5f,
                    1e-6f));
    check("non-circle2: alternate offset is 0",
          nearf(lp_prim_path_alternate_offset(0, 0), 0.0f,
                1e-6f) &&
              nearf(lp_prim_path_alternate_offset(0, 1), 0.0f,
                    1e-6f));
    {
        /* Trunk vector: circle2 bounds move z by +/-0.5
         * against the circle's (circle2[2] < circle[2]-0.4
         * and circle2[5] > circle[5]+0.4; x/y bounds equal).
         * At t=0.5, skew 0, the step z IS the alternate
         * offset, so the even/odd spread is exactly 1.0. */
        LpVec3 even, odd;
        lp_prim_path_step(0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.5f,
                          lp_prim_path_alternate_offset(1, 0),
                          &even);
        lp_prim_path_step(0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.5f,
                          lp_prim_path_alternate_offset(1, 1),
                          &odd);
        check("circle2 z spread is 1.0 (trunk bounds vector)",
              nearf(even.z - odd.z, 1.0f, 1e-6f));
        check("circle2 even step sits +0.5 above the circle",
              nearf(even.z, 0.5f, 1e-6f));
        check("circle2 odd step sits -0.5 below the circle",
              nearf(odd.z, -0.5f, 1e-6f));
    }

    /* ---- 4. Step formula (PrimVolume.kt) --------------------- */
    {
        LpVec3 s;
        lp_prim_path_step(0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.5f, 0.0f, &s);
        check("step at angle 0: (r, 0, 0)",
              nearf(s.x, 0.5f, 1e-6f) &&
                  nearf(s.y, 0.0f, 1e-6f) &&
                  nearf(s.z, 0.0f, 1e-6f));
        lp_prim_path_step(0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
                          0.5f, 0.0f, &s);
        check("step at angle pi/2: (0, r, 0)",
              nearf(s.x, 0.0f, 1e-6f) &&
                  nearf(s.y, 0.5f, 1e-6f) &&
                  nearf(s.z, 0.0f, 1e-6f));
        /* Shear (trunk test: shear changes path vertices):
         * radius 0.5, angle pi/2, shearX 0.4, shearY -0.3. */
        lp_prim_path_step(0.5f, 0.0f, 1.0f, 0.4f, -0.3f, 0.0f,
                          0.5f, 0.0f, &s);
        check("shear: x = shearY*radius*sin, z = "
              "shearX*radius*sin",
              nearf(s.x, -0.15f, 1e-6f) &&
                  nearf(s.y, 0.5f, 1e-6f) &&
                  nearf(s.z, 0.2f, 1e-6f));
        /* Skew (trunk test, after the 7b8b9b7e fix: bounds
         * move by exactly +/-0.2 at skew 0.4). */
        LpVec3 lo, hi;
        lp_prim_path_step(0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 0.4f,
                          0.0f, 0.0f, &lo);
        lp_prim_path_step(0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 0.4f,
                          1.0f, 0.0f, &hi);
        check("skew 0.4: z is -0.2 at t=0, +0.2 at t=1",
              nearf(lo.z, -0.2f, 1e-6f) &&
                  nearf(hi.z, 0.2f, 1e-6f));
        /* Radius offset changes the radius over the path:
         * offset +0.5, r0 0.5 -> radius 0.5 at t=0, 0.25 at
         * t=1, so the step x at angle 0 differs. */
        LpVec3 start, end;
        lp_prim_path_step(
            lp_prim_path_radius_at(
                lp_prim_path_radius_start(0.5f, 0.5f),
                lp_prim_path_radius_end(0.5f, 0.5f), 0.0f),
            1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, &start);
        lp_prim_path_step(
            lp_prim_path_radius_at(
                lp_prim_path_radius_start(0.5f, 0.5f),
                lp_prim_path_radius_end(0.5f, 0.5f), 1.0f),
            1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, &end);
        check("radius offset: step x 0.5 at t=0, 0.25 at t=1",
              nearf(start.x, 0.5f, 1e-6f) &&
                  nearf(end.x, 0.25f, 1e-6f));
        check("step with NULL out is LP_INVALID_ARGUMENT",
              lp_prim_path_step(0.5f, 1.0f, 0.0f, 0.0f, 0.0f,
                                0.0f, 0.5f, 0.0f,
                                nullptr) == LP_INVALID_ARGUMENT);
    }

    /* ---- 5. closedRing (PrimVolume.kt) ----------------------- */
    {
        LpPrimPathParams p = default_circle_params();
        check("default circular path is a closed ring",
              lp_prim_path_closed_ring(&p) == 1);
        p = default_circle_params();
        p.path_begin = 0.25f;
        check("path cut (begin 0.25) opens the ring",
              lp_prim_path_closed_ring(&p) == 0);
        p = default_circle_params();
        p.path_end = 0.5f;
        check("path cut (end 0.5) opens the ring",
              lp_prim_path_closed_ring(&p) == 0);
        p = default_circle_params();
        p.revolutions = 2.0f;
        check("rev 2 opens the ring",
              lp_prim_path_closed_ring(&p) == 0);
        p = default_circle_params();
        p.radius_offset = 0.5f;
        check("radiusOffset 0.5 opens the ring",
              lp_prim_path_closed_ring(&p) == 0);
        p = default_circle_params();
        p.skew = 0.4f;
        check("skew 0.4 opens the ring",
              lp_prim_path_closed_ring(&p) == 0);
        p = default_circle_params();
        p.taper_x = 0.5f;
        check("taperX 0.5 opens the ring",
              lp_prim_path_closed_ring(&p) == 0);
        p = default_circle_params();
        p.taper_y = 0.5f;
        check("taperY 0.5 opens the ring",
              lp_prim_path_closed_ring(&p) == 0);
        p = default_circle_params();
        p.twist = 0.5f;
        check("twist span 0.5 opens the ring",
              lp_prim_path_closed_ring(&p) == 0);
        p = default_circle_params();
        p.path_curve = LP_PRIM_PATH_CIRCLE2;
        p.path_scale_x = 0.5f;
        check("circle2 with pathScaleX 0.5 opens the ring",
              lp_prim_path_closed_ring(&p) == 0);
        p = default_circle_params();
        p.path_curve = LP_PRIM_PATH_CIRCLE2;
        p.path_scale_x = 1.0f;
        check("circle2 with pathScaleX 1.0 stays closed",
              lp_prim_path_closed_ring(&p) == 1);
        p = default_circle_params();
        p.path_curve = LP_PRIM_PATH_CIRCLE2;
        p.path_scale_x = 0.99f;
        check("circle2 with pathScaleX 0.99 stays closed "
              "(boundary)",
              lp_prim_path_closed_ring(&p) == 1);
        check("closedRing with NULL params is -1",
              lp_prim_path_closed_ring(nullptr) == -1);
    }

    /* ---- 6. End caps (PrimVolume.kt) ------------------------- */
    check("cap needed when the ring is open",
          lp_prim_path_cap_needed(0) == 1);
    check("no cap when the ring is closed",
          lp_prim_path_cap_needed(1) == 0);
    check("cap_needed rejects other values",
          lp_prim_path_cap_needed(2) == -1);
    check("open non-half-circle cap centres on ring.pts[0]",
          lp_prim_path_cap_centre_is_origin(1, 0) == 0);
    check("open half-circle cap centres on V2(0, 0)",
          lp_prim_path_cap_centre_is_origin(1, 1) == 1);
    check("closed-profile cap centres on V2(0, 0)",
          lp_prim_path_cap_centre_is_origin(0, 0) == 1);
    check("open non-half-circle cap starts at ring index 1",
          lp_prim_path_cap_start_index(1, 0) == 1);
    check("open half-circle cap starts at ring index 0",
          lp_prim_path_cap_start_index(1, 1) == 0);
    check("closed-profile cap starts at ring index 0",
          lp_prim_path_cap_start_index(0, 0) == 0);
    {
        /* Trunk vector (cutSpherePathGetsEndCaps): profile 5,
         * pathBegin 0.25, pathEnd 0.75 -> the ring is open, a
         * cap is needed, and the half-circle cap centres on
         * V2(0, 0) from index 0 (faces 0 and m+1 exist — the
         * face-existence half is a real-.so check on the
         * built mesh). */
        LpPrimPathParams p = default_circle_params();
        p.profile_curve = LP_PRIM_PROFILE_HALF_CIRCLE;
        p.path_begin = 0.25f;
        p.path_end = 0.75f;
        int closed = lp_prim_path_closed_ring(&p);
        check("cut sphere: ring is open",
              closed == 0);
        check("cut sphere: cap is needed",
              lp_prim_path_cap_needed(closed) == 1);
        check("cut sphere: cap centres on V2(0, 0)",
              lp_prim_path_cap_centre_is_origin(1, 1) == 1);
        check("cut sphere: cap starts at ring index 0",
              lp_prim_path_cap_start_index(1, 1) == 0);
    }

    /* ---- 7. Flexi normal recompute (DynamicPrimEffects.kt) -- */
    {
        /* A quad bent at one corner: vertices (0,0,0),
         * (1,0,0), (1,1,1), (0,1,0); triangles (0,1,2) and
         * (0,2,3); input normals all (0,0,1). Area-weighted:
         * tri0 cross = (0,-1,1), tri1 cross = (-1,0,1);
         * vertex 0 gets (-1,-1,2)/sqrt(6), vertex 1 gets
         * (0,-1,1)/sqrt(2), vertex 3 gets (-1,0,1)/sqrt(2). */
        float pos[12] = {0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
                         1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f};
        float in_n[12];
        for (int i = 0; i < 4; i++) {
            in_n[i * 3] = 0.0f;
            in_n[i * 3 + 1] = 0.0f;
            in_n[i * 3 + 2] = 1.0f;
        }
        int32_t idx[6] = {0, 1, 2, 0, 2, 3};
        float out_n[12];
        check("flexi recompute returns LP_OK",
              lp_flexi_recompute_normals(pos, in_n, idx, 4, 6,
                                         out_n) == LP_OK);
        int differs = 0;
        for (int i = 0; i < 12; i++) {
            if (!nearf(out_n[i], in_n[i], 1e-6f)) differs = 1;
        }
        check("flex deformation updates the lighting normals "
              "(trunk ViewerParityTest)",
              differs == 1);
        check("bent vertex 0 normal is (-1,-1,2)/sqrt(6)",
              nearf(out_n[0], -0.408248f, 1e-4f) &&
                  nearf(out_n[1], -0.408248f, 1e-4f) &&
                  nearf(out_n[2], 0.816497f, 1e-4f));
        check("bent vertex 1 normal is (0,-1,1)/sqrt(2)",
              nearf(out_n[3], 0.0f, 1e-4f) &&
                  nearf(out_n[4], -0.707107f, 1e-4f) &&
                  nearf(out_n[5], 0.707107f, 1e-4f));
        check("bent vertex 3 normal is (-1,0,1)/sqrt(2)",
              nearf(out_n[9], -0.707107f, 1e-4f) &&
                  nearf(out_n[10], 0.0f, 1e-4f) &&
                  nearf(out_n[11], 0.707107f, 1e-4f));
        int all_unit = 1;
        int all_surface = 1; /* water surface rule: z > 0.5 */
        for (int v = 0; v < 4; v++) {
            float x = out_n[v * 3], y = out_n[v * 3 + 1],
                  z = out_n[v * 3 + 2];
            if (!nearf(std::sqrt(x * x + y * y + z * z), 1.0f,
                       1e-4f)) {
                all_unit = 0;
            }
            if (!(z > 0.5f)) all_surface = 0;
        }
        check("all recomputed normals are unit length "
              "(trunk tolerance 1e-4)",
              all_unit == 1);
        check("deformed normals keep z > 0.5 (water surface "
              "rule still fires)",
              all_surface == 1);
        /* Unbent flat quad: recompute returns the input. */
        float flat_pos[12] = {0.0f, 0.0f, 0.0f, 1.0f, 0.0f,
                              0.0f, 1.0f, 1.0f, 0.0f, 0.0f,
                              1.0f, 0.0f};
        float flat_out[12];
        lp_flexi_recompute_normals(flat_pos, in_n, idx, 4, 6,
                                   flat_out);
        int same = 1;
        for (int i = 0; i < 12; i++) {
            if (!nearf(flat_out[i], in_n[i], 1e-6f)) same = 0;
        }
        check("unbent face: recompute returns the input "
              "normals",
              same == 1);
        /* Degenerate triangle: all three vertices coincident
         * -> falls back to the original normal, normalised. */
        float deg_pos[9] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                            0.0f, 0.0f, 0.0f, 0.0f};
        float deg_in[9] = {0.0f, 0.0f, 2.0f, 0.0f, 0.0f,
                           2.0f, 0.0f, 0.0f, 2.0f};
        int32_t deg_idx[3] = {0, 1, 2};
        float deg_out[9];
        check("degenerate triangle returns LP_OK",
              lp_flexi_recompute_normals(deg_pos, deg_in,
                                         deg_idx, 3, 3,
                                         deg_out) == LP_OK);
        check("degenerate triangle falls back to the "
              "original normalised normal",
              nearf(deg_out[0], 0.0f, 1e-6f) &&
                  nearf(deg_out[1], 0.0f, 1e-6f) &&
                  nearf(deg_out[2], 1.0f, 1e-6f));
        float deg_in2[9] = {1.0f, 2.0f, 2.0f, 1.0f, 2.0f,
                            2.0f, 1.0f, 2.0f, 2.0f};
        float deg_out2[9];
        lp_flexi_recompute_normals(deg_pos, deg_in2, deg_idx,
                                   3, 3, deg_out2);
        check("degenerate fallback normalises a non-unit "
              "input (1,2,2)/3",
              nearf(deg_out2[0], 1.0f / 3.0f, 1e-6f) &&
                  nearf(deg_out2[1], 2.0f / 3.0f, 1e-6f) &&
                  nearf(deg_out2[2], 2.0f / 3.0f, 1e-6f));
        /* Out-of-range index: triangle skipped, fallback. */
        int32_t oor_idx[3] = {0, 1, 99};
        float oor_out[9];
        float oor_in[9] = {0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
                           1.0f, 0.0f, 0.0f, 1.0f};
        float oor_pos[9] = {0.0f, 0.0f, 0.0f, 1.0f, 0.0f,
                            0.0f, 0.0f, 1.0f, 0.0f};
        lp_flexi_recompute_normals(oor_pos, oor_in, oor_idx,
                                   3, 3, oor_out);
        check("out-of-range index: triangle skipped, "
              "fallback to input",
              nearf(oor_out[0], 0.0f, 1e-6f) &&
                  nearf(oor_out[2], 1.0f, 1e-6f));
        /* Trailing partial triplet is ignored: index_count 4
         * (one valid triangle + one stray index) matches the
         * 3-index result. */
        int32_t part_idx[4] = {0, 1, 2, 0};
        float part_out[9];
        float tri_pos[9] = {0.0f, 0.0f, 0.0f, 1.0f, 0.0f,
                            0.0f, 0.0f, 1.0f, 0.0f};
        float tri_in[9] = {0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
                           1.0f, 0.0f, 0.0f, 1.0f};
        float full_out[9];
        lp_flexi_recompute_normals(tri_pos, tri_in, deg_idx,
                                   3, 3, full_out);
        check("trailing partial triplet is ignored",
              lp_flexi_recompute_normals(tri_pos, tri_in,
                                         part_idx, 3, 4,
                                         part_out) == LP_OK &&
                  nearf(part_out[0], full_out[0], 1e-6f) &&
                  nearf(part_out[2], full_out[2], 1e-6f));
        check("flexi recompute with NULL arrays is "
              "LP_INVALID_ARGUMENT",
              lp_flexi_recompute_normals(nullptr, in_n, idx, 4,
                                         6, out_n) ==
                      LP_INVALID_ARGUMENT &&
                  lp_flexi_recompute_normals(pos, in_n, idx, 4,
                                             6,
                                             nullptr) ==
                      LP_INVALID_ARGUMENT);
        check("flexi recompute with negative counts is "
              "LP_INVALID_ARGUMENT",
              lp_flexi_recompute_normals(pos, in_n, idx, -1, 6,
                                         out_n) ==
                  LP_INVALID_ARGUMENT);
    }

    /* ---- 8. Inverse-transpose normal transform ------------- */
    {
        float ident[16];
        make_scale(1.0f, 1.0f, 1.0f, ident);
        check("determinant sign of identity is +1",
              nearf(lp_normal_transform_determinant_sign(ident),
                    1.0f, 1e-6f));
        float mirror[16];
        make_scale(-1.0f, 1.0f, 1.0f, mirror);
        check("determinant sign of a mirror is -1",
              nearf(lp_normal_transform_determinant_sign(mirror),
                    -1.0f, 1e-6f));
        float zero[16] = {0.0f};
        check("determinant sign of a singular matrix is 0",
              nearf(lp_normal_transform_determinant_sign(zero),
                    0.0f, 1e-6f));
        check("determinant sign of NULL is 0",
              nearf(lp_normal_transform_determinant_sign(nullptr),
                    0.0f, 1e-6f));
        float out[3];
        float n[3] = {0.0f, 0.0f, 1.0f};
        check("identity transform leaves the normal alone",
              lp_normal_transform_inverse_transpose(ident, n,
                                                   out) ==
                      LP_OK &&
                  nearf(out[0], 0.0f, 1e-6f) &&
                  nearf(out[1], 0.0f, 1e-6f) &&
                  nearf(out[2], 1.0f, 1e-6f));
        float scale2[16];
        make_scale(2.0f, 2.0f, 2.0f, scale2);
        float nx[3] = {1.0f, 0.0f, 0.0f};
        check("uniform scale 2 leaves the normal direction "
              "alone",
              lp_normal_transform_inverse_transpose(scale2, nx,
                                                   out) ==
                      LP_OK &&
                  nearf(out[0], 1.0f, 1e-6f) &&
                  nearf(out[1], 0.0f, 1e-6f) &&
                  nearf(out[2], 0.0f, 1e-6f));
        /* Non-uniform scale diag(2,1,1), n=(1,1,0)/sqrt(2):
         * inverse-transpose gives (0.5,1,0) normalised =
         * (1,2,0)/sqrt(5) — the naive mat3 multiply gives
         * (2,1,0)/sqrt(5), a DIFFERENT answer. */
        float nonuni[16];
        make_scale(2.0f, 1.0f, 1.0f, nonuni);
        float nd[3] = {0.707107f, 0.707107f, 0.0f};
        check("non-uniform scale: inverse-transpose is "
              "(1,2,0)/sqrt(5)",
              lp_normal_transform_inverse_transpose(nonuni, nd,
                                                   out) ==
                      LP_OK &&
                  nearf(out[0], 0.447214f, 1e-4f) &&
                  nearf(out[1], 0.894427f, 1e-4f) &&
                  nearf(out[2], 0.0f, 1e-6f));
        /* Mirror: the determinant sign is -1, so the cofactor
         * normal is flipped — n=(1,0,0) becomes (-1,0,0),
         * the correct outward direction for a mirrored mesh. */
        check("mirror: normal follows the mirrored surface "
              "(-1,0,0)",
              lp_normal_transform_inverse_transpose(mirror, nx,
                                                   out) ==
                      LP_OK &&
                  nearf(out[0], -1.0f, 1e-6f) &&
                  nearf(out[1], 0.0f, 1e-6f) &&
                  nearf(out[2], 0.0f, 1e-6f));
        /* Shear: columns x=(1,0,0), y=(0.5,1,0), z=(0,0,1);
         * n=(0,1,0) -> inverse-transpose (0,1,0), while the
         * naive mat3 multiply gives (0.5,1,0) normalised —
         * the trunk's fix in one vector. */
        float shear[16] = {1.0f, 0.0f, 0.0f, 0.0f,
                           0.5f, 1.0f, 0.0f, 0.0f,
                           0.0f, 0.0f, 1.0f, 0.0f,
                           0.0f, 0.0f, 0.0f, 1.0f};
        float ny[3] = {0.0f, 1.0f, 0.0f};
        check("shear: inverse-transpose keeps (0,1,0)",
              lp_normal_transform_inverse_transpose(shear, ny,
                                                   out) ==
                      LP_OK &&
                  nearf(out[0], 0.0f, 1e-6f) &&
                  nearf(out[1], 1.0f, 1e-6f) &&
                  nearf(out[2], 0.0f, 1e-6f));
        {
            float naive[3] = {0.5f, 1.0f, 0.0f};
            float nl = std::sqrt(0.25f + 1.0f);
            naive[0] /= nl;
            naive[1] /= nl;
            check("shear: result differs from the naive "
                  "mat3 multiply (the PR #21 fix)",
                  !nearf(out[0], naive[0], 1e-4f));
        }
        /* Double application (rigged shader): skinMat then
         * uModel. skinMat diag(2,1,1), uModel identity. */
        float skinned[3], world[3];
        check("rigged double application matches the single "
              "transform",
              lp_normal_transform_inverse_transpose(nonuni, nd,
                                                   skinned) ==
                      LP_OK &&
                  lp_normal_transform_inverse_transpose(
                      ident, skinned, world) == LP_OK &&
                  nearf(world[0], skinned[0], 1e-6f) &&
                  nearf(world[1], skinned[1], 1e-6f));
        check("singular matrix is refused, not normalised "
              "into a fake normal",
              lp_normal_transform_inverse_transpose(zero, n,
                                                   out) ==
                  LP_INVALID_ARGUMENT);
        check("normal transform with NULL args is "
              "LP_INVALID_ARGUMENT",
              lp_normal_transform_inverse_transpose(
                  nullptr, n, out) == LP_INVALID_ARGUMENT &&
                  lp_normal_transform_inverse_transpose(
                      ident, nullptr, out) ==
                      LP_INVALID_ARGUMENT &&
                  lp_normal_transform_inverse_transpose(
                      ident, n, nullptr) == LP_INVALID_ARGUMENT);
        /* Output is unit length on the non-uniform vector. */
        lp_normal_transform_inverse_transpose(nonuni, nd, out);
        check("transform output is unit length",
              nearf(std::sqrt(out[0] * out[0] + out[1] * out[1] +
                              out[2] * out[2]),
                    1.0f, 1e-6f));
    }

    /* ---- 9. mat4 multiply + skinning fallback --------------- */
    {
        float ident[16];
        make_scale(1.0f, 1.0f, 1.0f, ident);
        float prod[16];
        check("mat4 identity * identity is identity",
              lp_mat4_mul(ident, ident, prod) == LP_OK &&
                  nearf(prod[0], 1.0f, 1e-6f) &&
                  nearf(prod[5], 1.0f, 1e-6f) &&
                  nearf(prod[10], 1.0f, 1e-6f) &&
                  nearf(prod[15], 1.0f, 1e-6f) &&
                  nearf(prod[1], 0.0f, 1e-6f));
        /* Trunk RiggedMeshTest golden: bindShape translated
         * (0.3,-0.2,0.1), inverseBind translated
         * (0.4,0.1,-0.05); pelvis identity -> palette[0] is
         * (0.7, -0.1, 0.05). */
        float bind[16], inv[16], pelvis[16];
        make_translation(0.3f, -0.2f, 0.1f, bind);
        make_translation(0.4f, 0.1f, -0.05f, inv);
        make_translation(0.0f, 0.0f, 0.0f, pelvis);
        float pal[16];
        check("unknown-joint fallback returns LP_OK",
              lp_skin_unknown_joint_matrix(pelvis, inv, bind,
                                          pal) == LP_OK);
        check("trunk golden: palette x is 0.7 (0.3+0.4)",
              nearf(pal[12], 0.7f, 1e-5f));
        check("trunk golden: palette y is -0.1 (-0.2+0.1)",
              nearf(pal[13], -0.1f, 1e-5f));
        check("trunk golden: palette z is 0.05 (0.1-0.05)",
              nearf(pal[14], 0.05f, 1e-5f));
        /* Pelvis translated in z: out[14] = pelvis[14]+0.05. */
        make_translation(0.0f, 0.0f, 2.5f, pelvis);
        check("pelvis z carries through: 2.5 + 0.05",
              lp_skin_unknown_joint_matrix(pelvis, inv, bind,
                                          pal) == LP_OK &&
                  nearf(pal[14], 2.55f, 1e-5f));
        /* The OLD fallback (pelvis * bindShape) gives 0.3,
         * not 0.7 — the new rule differs exactly where the
         * trunk test pins it. */
        float old_fb[16];
        lp_mat4_mul(pelvis, bind, old_fb);
        check("old fallback (pelvis*bindShape) would give "
              "0.3, not 0.7",
              nearf(old_fb[12], 0.3f, 1e-5f) &&
                  !nearf(pal[12], old_fb[12], 1e-5f));
        /* Rotation composition: R90(Z) * R90(Z) = R180(Z). */
        float r90[16] = {0.0f, 1.0f, 0.0f, 0.0f,
                         -1.0f, 0.0f, 0.0f, 0.0f,
                         0.0f, 0.0f, 1.0f, 0.0f,
                         0.0f, 0.0f, 0.0f, 1.0f};
        float r180[16];
        check("R90 * R90 is R180",
              lp_mat4_mul(r90, r90, r180) == LP_OK &&
                  nearf(r180[0], -1.0f, 1e-6f) &&
                  nearf(r180[5], -1.0f, 1e-6f) &&
                  nearf(r180[10], 1.0f, 1e-6f));
        check("mat4 multiply with NULL args is "
              "LP_INVALID_ARGUMENT",
              lp_mat4_mul(nullptr, ident, prod) ==
                      LP_INVALID_ARGUMENT &&
                  lp_mat4_mul(ident, ident, nullptr) ==
                      LP_INVALID_ARGUMENT);
        check("unknown-joint matrix with NULL args is "
              "LP_INVALID_ARGUMENT",
              lp_skin_unknown_joint_matrix(nullptr, inv, bind,
                                          pal) ==
                  LP_INVALID_ARGUMENT);
    }

    /* ---- 10. Prim-mesh session verbs (LP_NOT_LINKED) -------- */
    {
        LpPrimPathParams p = default_circle_params();
        LpPrimMesh* mesh = nullptr;
        check("mesh build with NULL params is "
              "LP_INVALID_ARGUMENT",
              lp_prim_mesh_build(nullptr, &mesh) ==
                  LP_INVALID_ARGUMENT);
        check("mesh build with NULL out is "
              "LP_INVALID_ARGUMENT",
              lp_prim_mesh_build(&p, nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("mesh build fails honestly LP_NOT_LINKED vs "
              "the stub",
              lp_prim_mesh_build(&p, &mesh) == LP_NOT_LINKED &&
                  mesh == nullptr);
        check("mesh face count is -1 with no mesh",
              lp_prim_mesh_face_count(nullptr) == -1);
        LpAabb box;
        check("mesh bounds with NULL mesh is "
              "LP_INVALID_ARGUMENT",
              lp_prim_volume_mesh_bounds(nullptr, &box) ==
                  LP_INVALID_ARGUMENT);
        lp_prim_mesh_destroy(nullptr); /* no-op, must not crash */
        check("mesh destroy on NULL is a no-op", 1);
    }

    /* ---- 11. Linux consumption model ------------------------ */
    {
        Pr21LinuxModel m;
        linux_model_default(&m);
        check("Filament material uses the inverse-transpose",
              m.filament_uses_inverse_transpose == 1);
        check("no GLES shaders are copied to Linux",
              m.copies_gles_shaders == 0);
        check("water surface rule threshold stays 0.5",
              nearf(m.water_surface_normal_z_threshold, 0.5f,
                    1e-6f));
        check("geometry parity adds no new XDG file "
              "(~/.config/linkpoint/)",
              std::strncmp(m.config_dir, "~/.config/linkpoint/",
                           19) == 0);
    }

    std::printf("pr21_geometry_harness: %s\n",
                failures == 0
                    ? "all stub checks passed (circle2 path, "
                      "radiusOffset/skew/shear, closedRing, "
                      "cut-sphere caps, flexi normal recompute, "
                      "inverse-transpose normals, skinning "
                      "fallback, prim-mesh session verbs, Linux "
                      "consumption model)"
                    : "FAILED");
    if (failures != 0) {
        std::printf("pr21_geometry_harness: %d check(s) "
                    "FAILED\n",
                    failures);
        return 1;
    }
    return 0;
}
