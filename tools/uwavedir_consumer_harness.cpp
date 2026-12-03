/*
 * uwavedir_consumer_harness — non-Qt check of the linkpoint-base
 * C ABI W/O CONSUMER surface (mirror cycle 95, Dec 3, 2026:
 * Android remote main 1e424b26ef6464395488f6e66650c417434cf5bc,
 * parent 84017d51 — the SAME trunk commit cycle 94 mirrored;
 * this cycle mirrors the CONSUMER half of that landing: the
 * lit-program uWaveDir uniforms + normal-map scroll. water.mat
 * is UNCHANGED in 1e424b26 (blob 293ad0ba, 17,743 B); the
 * full commit + all 4 blobs were read via the GitHub API this
 * cycle and the blob SHA-1s recomputed — see
 * docs/UWAVEDIR-CONSUMER-PARAMETERS.md and the header comment
 * in include/linkpoint_base.h).
 *
 * SPDX-License-Identifier: MIT
 *
 * The three pure helpers (lp_water_prim_normal_scroll /
 * lp_water_prim_combine_waves /
 * lp_water_prim_build_uniform_feed) are computed by the stub
 * FOR REAL and are checked against the trunk's water.mat
 * :164-183 recipe and WaterPrimRenderer.updateUniforms
 * :422-443 lines verbatim. The per-sync application (the
 * feed riding every sync inside lp_water_prim_draw_sync,
 * the normal-map bind's applied-id gate) is checked through
 * HARNESS-LOCAL reference models of the trunk lines —
 * labelled as models, not live calls: the sync itself is a
 * session verb and fails honestly as LP_NOT_LINKED until
 * the base exports the ABI.
 *
 * Traps this harness pins (do not "fix" them): the 0.5 in
 * t = uTime * 0.5 is the shader's half, not S — S scales
 * uTime first, the .mat halves it again; bigWave and
 * littleB scroll on uWaveDir1 (large) while littleA
 * scrolls on uWaveDir2 (small) — swapping them is the easy
 * mistake; the three layers have DIFFERENT world scales
 * and DIFFERENT scroll coefficients; uWaterBlend is 0
 * always (one map in both slots, no cross-fade);
 * uUseNormalMap is an exact 0/1 flag gated on > 0.5 in
 * the shader; W/O are NORMAL-MAP-PATH ONLY — the analytic
 * fallback uses the fixed uDirection01/23 tables and its
 * phase moves only through uTime (S); S = 0 freezes the
 * scroll but not the sync; the combine's waveIbl z-doubling
 * happens AFTER the normal-scale multiply and the main
 * normal is the UNSCALED field.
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

static int nearf(float got, float want, float tol) {
    return std::fabs(got - want) <= tol;
}

static int near_dir2(const float got[2], const float want[2]) {
    return nearf(got[0], want[0], 1e-5f) && nearf(got[1], want[1], 1e-5f);
}

static int near_dir3(const float got[3], const float want[3]) {
    return nearf(got[0], want[0], 1e-5f) &&
           nearf(got[1], want[1], 1e-5f) &&
           nearf(got[2], want[2], 1e-5f);
}

/* Quaternions [x, y, z, w]: identity, and yaw +90 about Z
 * (the trunk test's Quat.aroundZ(PI / 2)). */
static const float kIdentityQuat[4] = {0.0f, 0.0f, 0.0f, 1.0f};

/* Harness-local reference of the water.mat :176-183 combine,
 * computed in double from the same formula — an independent
 * recomputation of what the stub's float helper must produce,
 * not a copy of the stub's code. */
static void combine_reference(const double wave1[3], const double wave2[3],
                              const double wave3[3],
                              const double scale_map[3],
                              double normal_out[3], double normal_ibl_out[3]) {
    double wavef[3];
    for (int i = 0; i < 3; i++) {
        wavef[i] = (wave1[i] + wave2[i] * 0.4 + wave3[i] * 0.6) * 0.5;
    }
    double wave_ibl[3];
    for (int i = 0; i < 3; i++) wave_ibl[i] = wavef[i] * scale_map[i];
    wave_ibl[2] *= 2.0;
    double len = std::sqrt(wavef[0] * wavef[0] + wavef[1] * wavef[1] +
                           wavef[2] * wavef[2]);
    double len_ibl = std::sqrt(wave_ibl[0] * wave_ibl[0] +
                               wave_ibl[1] * wave_ibl[1] +
                               wave_ibl[2] * wave_ibl[2]);
    for (int i = 0; i < 3; i++) {
        normal_out[i] = len > 0.0 ? wavef[i] / len : 0.0;
        normal_ibl_out[i] = len_ibl > 0.0 ? wave_ibl[i] / len_ibl : 0.0;
    }
}

/* Harness-local model of the analytic fallback's phase arg
 * (water.mat :218): arg = dot(direction[i], vWorld.xy) *
 * frequency[i] + uTime * phase[i], with the FIXED tables —
 * the description's resolved wave dirs never enter it. */
static double analytic_arg(const LpWaterPrimWaveTables* tables, int wave,
                           double world_x, double world_y, double u_time) {
    double dir_x, dir_y;
    if (wave == 0) { dir_x = tables->direction01[0]; dir_y = tables->direction01[1]; }
    else if (wave == 1) { dir_x = tables->direction01[2]; dir_y = tables->direction01[3]; }
    else if (wave == 2) { dir_x = tables->direction23[0]; dir_y = tables->direction23[1]; }
    else { dir_x = tables->direction23[2]; dir_y = tables->direction23[3]; }
    return (dir_x * world_x + dir_y * world_y) *
               (double)tables->frequency[wave] +
           u_time * (double)tables->phase[wave];
}

/* Harness-local model of WaterPrimRenderer.updateUniforms'
 * consumer lines (1e424b26 :422-443): build the feed from the
 * resolved wind + frame, then run the applied-id bind state
 * machine. A MODEL of the trunk lines, not a live call.
 * applied_map is the PrimWater's appliedNormalMap (empty =
 * none bound); map_id is this sync's params.normal_map_id
 * (empty = no map). bind_out / use_out report the sync's
 * decisions: bind_out is 1 when the texture is (re)bound
 * into both slots this sync. */
struct ConsumerSyncOut {
    LpWaterPrimUniformFeed feed;
    int bind_happened;
    char applied_map[37];
};

static LpStatus consumer_sync_model(
    const LpWaterPrimWindResolved* resolved, float time_seconds,
    const char* map_id, const float normal_scale_map[3],
    float water_height, float pixel_angle,
    char applied_map[37], ConsumerSyncOut* out) {
    if (resolved == nullptr || normal_scale_map == nullptr ||
        applied_map == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    const int has_map = (map_id != nullptr && map_id[0] != '\0') ? 1 : 0;
    LpStatus rc = lp_water_prim_build_uniform_feed(
        resolved, time_seconds, has_map, normal_scale_map, water_height,
        pixel_angle, &out->feed);
    if (rc != LP_OK) return rc;
    out->bind_happened = 0;
    if (has_map) {
        if (std::strcmp(applied_map, map_id) != 0) {
            /* Bind the single map into BOTH slots, blend stays 0. */
            std::strncpy(applied_map, map_id, 36);
            applied_map[36] = '\0';
            out->bind_happened = 1;
        }
    } else if (applied_map[0] != '\0') {
        /* The map left: uUseNormalMap drops to 0, applied clears. */
        applied_map[0] = '\0';
    }
    std::strncpy(out->applied_map, applied_map, 36);
    out->applied_map[36] = '\0';
    return LP_OK;
}

int main() {
    /* C1 — constants: the water.mat :164-183 literals,
     * transcribed verbatim. */
    check("C1: SCROLL_TIME_HALF is 0.5",
          LP_WATER_PRIM_SCROLL_TIME_HALF == 0.5f);
    check("C1: BIG scale is (0.04, 0.04), coeff 0.055",
          LP_WATER_PRIM_SCROLL_BIG_SCALE_X == 0.04f &&
          LP_WATER_PRIM_SCROLL_BIG_SCALE_Y == 0.04f &&
          LP_WATER_PRIM_SCROLL_BIG_COEFF == 0.055f);
    check("C1: LITTLE_A scale is (0.45, 0.9), coeff 0.13",
          LP_WATER_PRIM_SCROLL_LITTLE_A_SCALE_X == 0.45f &&
          LP_WATER_PRIM_SCROLL_LITTLE_A_SCALE_Y == 0.9f &&
          LP_WATER_PRIM_SCROLL_LITTLE_A_COEFF == 0.13f);
    check("C1: LITTLE_B scale is (0.1, 0.2), coeff 0.1",
          LP_WATER_PRIM_SCROLL_LITTLE_B_SCALE_X == 0.1f &&
          LP_WATER_PRIM_SCROLL_LITTLE_B_SCALE_Y == 0.2f &&
          LP_WATER_PRIM_SCROLL_LITTLE_B_COEFF == 0.1f);
    check("C1: WAVE_MIX weights are 0.4 / 0.6 / 0.5",
          LP_WATER_PRIM_WAVE_MIX_SMALL == 0.4f &&
          LP_WATER_PRIM_WAVE_MIX_TINY == 0.6f &&
          LP_WATER_PRIM_WAVE_MIX_HALF == 0.5f);
    check("C1: NORMAL_MAP_GATE is 0.5",
          LP_WATER_PRIM_NORMAL_MAP_GATE == 0.5f);
    check("C1: WATER_BLEND_DEFAULT is 0",
          LP_WATER_PRIM_WATER_BLEND_DEFAULT == 0.0f);
    check("C1: NORMAL_SCALE_MAP_IBL_Z is 2.0",
          LP_WATER_PRIM_NORMAL_SCALE_MAP_IBL_Z == 2.0f);

    /* S1 — scroll basics: world (10, 20), dirs (1, 0.3) /
     * (0.4, 0.75), uTime 10 -> t = 5. bigWave = (0.675,
     * 0.8825); littleA = (4.76, 18.4875); littleB =
     * (1.5, 4.15). */
    {
        const float dir1[2] = {1.0f, 0.3f};
        const float dir2[2] = {0.4f, 0.75f};
        const float want_big[2] = {0.675f, 0.8825f};
        const float want_a[2] = {4.76f, 18.4875f};
        const float want_b[2] = {1.5f, 4.15f};
        LpWaterPrimNormalScroll s;
        check("S1: bigWave is (0.675, 0.8825)",
              lp_water_prim_normal_scroll(10.0f, 20.0f, 10.0f, dir1, dir2,
                                          &s) == LP_OK &&
                  near_dir2(s.big_wave, want_big));
        check("S1: littleA is (4.76, 18.4875)",
              near_dir2(s.little_a, want_a));
        check("S1: littleB is (1.5, 4.15)",
              near_dir2(s.little_b, want_b));
    }

    /* S2 — frozen time: uTime 0 -> t = 0, coords are the
     * world point scaled only. */
    {
        const float dir1[2] = {1.0f, 0.3f};
        const float dir2[2] = {0.4f, 0.75f};
        const float want_big[2] = {0.4f, 0.8f};
        const float want_a[2] = {4.5f, 18.0f};
        const float want_b[2] = {1.0f, 4.0f};
        LpWaterPrimNormalScroll s;
        check("S2: uTime 0 leaves bigWave at world*scale",
              lp_water_prim_normal_scroll(10.0f, 20.0f, 0.0f, dir1, dir2,
                                          &s) == LP_OK &&
                  near_dir2(s.big_wave, want_big));
        check("S2: uTime 0 leaves littleA at world*scale",
              near_dir2(s.little_a, want_a));
        check("S2: uTime 0 leaves littleB at world*scale",
              near_dir2(s.little_b, want_b));
    }

    /* S3 — layer/direction assignment: bigWave and littleB
     * move on dir1 (large) only; littleA moves on dir2
     * (small) only. World (0, 0) isolates the scroll term. */
    {
        LpWaterPrimNormalScroll s;
        const float dir1[2] = {1.0f, 0.0f};
        const float zero[2] = {0.0f, 0.0f};
        check("S3: dir1 (1,0) moves bigWave to (0.275, 0)",
              lp_water_prim_normal_scroll(0.0f, 0.0f, 10.0f, dir1, zero,
                                          &s) == LP_OK &&
                  nearf(s.big_wave[0], 0.275f, 1e-5f) &&
                  nearf(s.big_wave[1], 0.0f, 1e-5f));
        check("S3: dir1 leaves littleA at zero",
              nearf(s.little_a[0], 0.0f, 1e-6f) &&
              nearf(s.little_a[1], 0.0f, 1e-6f));
        check("S3: dir1 (1,0) moves littleB to (0.5, 0)",
              nearf(s.little_b[0], 0.5f, 1e-5f) &&
              nearf(s.little_b[1], 0.0f, 1e-5f));
        const float dir2[2] = {0.0f, 1.0f};
        check("S3: dir2 (0,1) moves littleA to (0, 0.65)",
              lp_water_prim_normal_scroll(0.0f, 0.0f, 10.0f, zero, dir2,
                                          &s) == LP_OK &&
                  nearf(s.little_a[0], 0.0f, 1e-5f) &&
                  nearf(s.little_a[1], 0.65f, 1e-5f));
        check("S3: dir2 leaves bigWave at zero",
              nearf(s.big_wave[0], 0.0f, 1e-6f) &&
              nearf(s.big_wave[1], 0.0f, 1e-6f));
    }

    /* S4 — W/O move the scroll through the resolved dirs:
     * W = 2 doubles the scroll offset; O = 90 rotates it. */
    {
        const float large[2] = {1.0f, 0.0f};
        const float small[2] = {0.0f, 1.0f};
        LpWaterPrimWindResolved r;
        LpWaterPrimNormalScroll s;
        check("S4: W=2 doubles the bigWave scroll offset",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         1, 2.0f, 0, 0.0f, 0, 0.0f,
                                         &r) == LP_OK &&
                  lp_water_prim_normal_scroll(0.0f, 0.0f, 10.0f,
                                              r.large_direction,
                                              r.small_direction,
                                              &s) == LP_OK &&
                  nearf(s.big_wave[0], 0.55f, 1e-5f) &&
                  nearf(s.big_wave[1], 0.0f, 1e-5f));
        check("S4: O=90 rotates the scroll offset to (0, 0.275)",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         0, 0.0f, 1, 90.0f, 0, 0.0f,
                                         &r) == LP_OK &&
                  lp_water_prim_normal_scroll(0.0f, 0.0f, 10.0f,
                                              r.large_direction,
                                              r.small_direction,
                                              &s) == LP_OK &&
                  nearf(s.big_wave[0], 0.0f, 1e-5f) &&
                  nearf(s.big_wave[1], 0.275f, 1e-5f));
    }

    /* W1 — combine, unit scale map: wavef = (0.21, 0.09,
     * 0.82); normal and normal_ibl against the independent
     * double recomputation. */
    {
        const float w1[3] = {0.2f, 0.1f, 0.9f};
        const float w2[3] = {0.1f, 0.2f, 0.8f};
        const float w3[3] = {0.3f, 0.0f, 0.7f};
        const float scale[3] = {1.0f, 1.0f, 1.0f};
        const double dw1[3] = {0.2, 0.1, 0.9};
        const double dw2[3] = {0.1, 0.2, 0.8};
        const double dw3[3] = {0.3, 0.0, 0.7};
        const double dscale[3] = {1.0, 1.0, 1.0};
        double want_n[3], want_ibl[3];
        combine_reference(dw1, dw2, dw3, dscale, want_n, want_ibl);
        float n[3], nibl[3];
        const float want_nf[3] = {(float)want_n[0], (float)want_n[1],
                                  (float)want_n[2]};
        const float want_iblf[3] = {(float)want_ibl[0], (float)want_ibl[1],
                                    (float)want_ibl[2]};
        check("W1: combine normal matches the reference",
              lp_water_prim_combine_waves(w1, w2, w3, scale, n, nibl) ==
                      LP_OK &&
                  near_dir3(n, want_nf));
        check("W1: combine normal_ibl matches the reference",
              near_dir3(nibl, want_iblf));
    }

    /* W2 — combine, non-unit scale map (2, 1, 0.5): the
     * main normal is the UNSCALED field (same as W1); the
     * IBL normal takes the scale, z doubled after. */
    {
        const float w1[3] = {0.2f, 0.1f, 0.9f};
        const float w2[3] = {0.1f, 0.2f, 0.8f};
        const float w3[3] = {0.3f, 0.0f, 0.7f};
        const float scale[3] = {2.0f, 1.0f, 0.5f};
        const double dw1[3] = {0.2, 0.1, 0.9};
        const double dw2[3] = {0.1, 0.2, 0.8};
        const double dw3[3] = {0.3, 0.0, 0.7};
        const double dscale[3] = {2.0, 1.0, 0.5};
        const double dunit[3] = {1.0, 1.0, 1.0};
        double scratch_n[3], want_ibl[3], unit_n[3], unit_ibl[3];
        combine_reference(dw1, dw2, dw3, dscale, scratch_n, want_ibl);
        combine_reference(dw1, dw2, dw3, dunit, unit_n, unit_ibl);
        float n[3], nibl[3];
        const float want_iblf[3] = {(float)want_ibl[0], (float)want_ibl[1],
                                    (float)want_ibl[2]};
        const float unit_nf[3] = {(float)unit_n[0], (float)unit_n[1],
                                  (float)unit_n[2]};
        const float unit_iblf[3] = {(float)unit_ibl[0], (float)unit_ibl[1],
                                    (float)unit_ibl[2]};
        check("W2: scaled map leaves the main normal unscaled",
              lp_water_prim_combine_waves(w1, w2, w3, scale, n, nibl) ==
                      LP_OK &&
                  near_dir3(n, unit_nf));
        check("W2: scaled map moves normal_ibl (z doubled after)",
              near_dir3(nibl, want_iblf));
        check("W2: scaled normal_ibl differs from the unit one",
              !near_dir3(nibl, unit_iblf));
    }

    /* W3 — degenerate all-zero field yields (0, 0, 0),
     * not NaN (documented harness guard). */
    {
        const float z[3] = {0.0f, 0.0f, 0.0f};
        const float scale[3] = {1.0f, 1.0f, 1.0f};
        float n[3] = {9.0f, 9.0f, 9.0f};
        float nibl[3] = {9.0f, 9.0f, 9.0f};
        check("W3: zero field combines to zero normals, not NaN",
              lp_water_prim_combine_waves(z, z, z, scale, n, nibl) ==
                      LP_OK &&
                  n[0] == 0.0f && n[1] == 0.0f && n[2] == 0.0f &&
                  nibl[0] == 0.0f && nibl[1] == 0.0f && nibl[2] == 0.0f);
    }

    /* F1 — feed builder: resolved dirs (1, 0.3) / (0.4,
     * 0.75), S = 2, time 10 -> u_time 20; map present. */
    {
        const float large[2] = {1.0f, 0.3f};
        const float small[2] = {0.4f, 0.75f};
        const float scale[3] = {0.06f, 0.06f, 0.06f};
        LpWaterPrimWindResolved r;
        LpWaterPrimUniformFeed f;
        check("F1: feed u_time is the S-scaled time (20)",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         0, 0.0f, 0, 0.0f, 1, 2.0f,
                                         &r) == LP_OK &&
                  lp_water_prim_build_uniform_feed(&r, 10.0f, 1, scale,
                                                   30.0f, 0.001f,
                                                   &f) == LP_OK &&
                  nearf(f.u_time, 20.0f, 1e-6f));
        check("F1: feed carries u_wave_dir1",
              near_dir2(f.u_wave_dir1, large));
        check("F1: feed carries u_wave_dir2",
              near_dir2(f.u_wave_dir2, small));
        check("F1: feed use_normal_map is 1, blend is 0",
              f.u_use_normal_map == 1.0f &&
              f.u_water_blend == 0.0f);
        check("F1: feed carries u_normal_scale_map",
              near_dir3(f.u_normal_scale_map, scale));
        check("F1: feed carries height + pixel angle",
              nearf(f.u_water_height, 30.0f, 1e-6f) &&
              nearf(f.u_pixel_angle, 0.001f, 1e-6f));
    }

    /* F2 — feed builder without a map: use is 0; S = 0
     * freezes u_time at 0. */
    {
        const float large[2] = {1.0f, 0.0f};
        const float small[2] = {0.0f, 1.0f};
        const float scale[3] = {0.06f, 0.06f, 0.06f};
        LpWaterPrimWindResolved r;
        LpWaterPrimUniformFeed f;
        check("F2: feed without a map has use_normal_map 0",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         0, 0.0f, 0, 0.0f, 1, 0.0f,
                                         &r) == LP_OK &&
                  lp_water_prim_build_uniform_feed(&r, 10.0f, 0, scale,
                                                   30.0f, 0.001f,
                                                   &f) == LP_OK &&
                  f.u_use_normal_map == 0.0f);
        check("F2: feed with S=0 has u_time 0 (frozen)",
              nearf(f.u_time, 0.0f, 1e-6f));
    }

    /* E1 — NULL arguments fail honestly. */
    {
        const float dir1[2] = {1.0f, 0.0f};
        const float dir2[2] = {0.0f, 1.0f};
        const float w[3] = {0.2f, 0.1f, 0.9f};
        const float scale[3] = {1.0f, 1.0f, 1.0f};
        LpWaterPrimNormalScroll s;
        float n[3], nibl[3];
        LpWaterPrimWindResolved r;
        LpWaterPrimUniformFeed f;
        r.large_direction[0] = 1.0f;
        r.large_direction[1] = 0.0f;
        r.small_direction[0] = 0.0f;
        r.small_direction[1] = 1.0f;
        r.time_scale = 1.0f;
        check("E1: scroll rejects NULL wave_dir1",
              lp_water_prim_normal_scroll(0.0f, 0.0f, 1.0f, nullptr, dir2,
                                          &s) == LP_INVALID_ARGUMENT);
        check("E1: scroll rejects NULL wave_dir2",
              lp_water_prim_normal_scroll(0.0f, 0.0f, 1.0f, dir1, nullptr,
                                          &s) == LP_INVALID_ARGUMENT);
        check("E1: scroll rejects NULL out",
              lp_water_prim_normal_scroll(0.0f, 0.0f, 1.0f, dir1, dir2,
                                          nullptr) == LP_INVALID_ARGUMENT);
        check("E1: combine rejects NULL wave1",
              lp_water_prim_combine_waves(nullptr, w, w, scale, n,
                                          nibl) == LP_INVALID_ARGUMENT);
        check("E1: combine rejects NULL normal_scale_map",
              lp_water_prim_combine_waves(w, w, w, nullptr, n,
                                          nibl) == LP_INVALID_ARGUMENT);
        check("E1: combine rejects NULL normal_out",
              lp_water_prim_combine_waves(w, w, w, scale, nullptr,
                                          nibl) == LP_INVALID_ARGUMENT);
        check("E1: feed rejects NULL resolved",
              lp_water_prim_build_uniform_feed(nullptr, 1.0f, 1, scale,
                                               1.0f, 0.001f,
                                               &f) == LP_INVALID_ARGUMENT);
        check("E1: feed rejects NULL normal_scale_map",
              lp_water_prim_build_uniform_feed(&r, 1.0f, 1, nullptr, 1.0f,
                                               0.001f,
                                               &f) == LP_INVALID_ARGUMENT);
        check("E1: feed rejects NULL out",
              lp_water_prim_build_uniform_feed(&r, 1.0f, 1, scale, 1.0f,
                                               0.001f,
                                               nullptr) == LP_INVALID_ARGUMENT);
    }

    /* A1 — analytic-fallback boundary: the phase arg uses
     * the FIXED tables + uTime only. S moves it; W/O do
     * not. (Harness-local model of water.mat :218.) */
    {
        LpWaterPrimWaveTables tables;
        check("A1: wave tables load (cycle-85 helper)",
              lp_water_prim_wave_tables(&tables) == LP_OK);
        const double arg_s1 = analytic_arg(&tables, 0, 10.0, 20.0, 10.0);
        const double arg_s2 = analytic_arg(&tables, 0, 10.0, 20.0, 20.0);
        check("A1: S moves the analytic arg (uTime 10 -> 20)",
              std::fabs(arg_s2 - arg_s1 - 10.0 * 1.73) < 1e-6);
        /* The resolved dirs under W=2/O=90 differ from the
         * defaults — the arg must not care. */
        const float large[2] = {1.0f, 0.0f};
        const float small[2] = {0.0f, 1.0f};
        LpWaterPrimWindResolved plain, windy;
        lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                   0, 0.0f, 0, 0.0f, 0, 0.0f, &plain);
        lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                   1, 2.0f, 1, 90.0f, 0, 0.0f, &windy);
        check("A1: W=2/O=90 change the resolved dirs",
              !near_dir2(plain.large_direction, windy.large_direction));
        check("A1: the analytic arg is the fixed tables, not the dirs",
              std::fabs(analytic_arg(&tables, 0, 10.0, 20.0, 10.0) -
                        ((1.0 * 10.0 + 0.3 * 20.0) * 17.951958 +
                         10.0 * 1.73)) < 1e-4);
    }

    /* M1 — sync-application model: the feed rides every
     * sync; the normal-map bind is applied-id gated
     * (updateUniforms :435-443). Map ids are short UUID
     * stand-ins, not real assets. */
    {
        const float large[2] = {1.0f, 0.3f};
        const float small[2] = {0.4f, 0.75f};
        const float scale[3] = {0.06f, 0.06f, 0.06f};
        LpWaterPrimWindResolved r;
        lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                   0, 0.0f, 0, 0.0f, 1, 2.0f, &r);
        char applied[37] = "";
        ConsumerSyncOut out;
        check("M1: first sync with map A binds it, use 1",
              consumer_sync_model(&r, 10.0f, "map-a-uuid", scale, 30.0f,
                                  0.001f, applied, &out) == LP_OK &&
                  out.bind_happened == 1 &&
                  nearf(out.feed.u_use_normal_map, 1.0f, 1e-6f) &&
                  nearf(out.feed.u_time, 20.0f, 1e-6f));
        check("M1: second sync with map A does NOT rebind",
              consumer_sync_model(&r, 11.0f, "map-a-uuid", scale, 30.0f,
                                  0.001f, applied, &out) == LP_OK &&
                  out.bind_happened == 0 &&
                  nearf(out.feed.u_time, 22.0f, 1e-6f));
        check("M1: map change to B rebinds, use stays 1",
              consumer_sync_model(&r, 12.0f, "map-b-uuid", scale, 30.0f,
                                  0.001f, applied, &out) == LP_OK &&
                  out.bind_happened == 1 &&
                  nearf(out.feed.u_use_normal_map, 1.0f, 1e-6f) &&
                  std::strcmp(out.applied_map, "map-b-uuid") == 0);
        check("M1: map leaving drops use to 0, clears applied",
              consumer_sync_model(&r, 13.0f, "", scale, 30.0f, 0.001f,
                                  applied, &out) == LP_OK &&
                  out.bind_happened == 0 &&
                  nearf(out.feed.u_use_normal_map, 0.0f, 1e-6f) &&
                  out.applied_map[0] == '\0');
        check("M1: blend stays 0 and height/pixel ride every sync",
              nearf(out.feed.u_water_blend, 0.0f, 1e-6f) &&
              nearf(out.feed.u_water_height, 30.0f, 1e-6f) &&
              nearf(out.feed.u_pixel_angle, 0.001f, 1e-6f));
        check("M1: sync model rejects NULL resolved",
              consumer_sync_model(nullptr, 10.0f, "map-a-uuid", scale,
                                  30.0f, 0.001f, applied,
                                  &out) == LP_INVALID_ARGUMENT);
        check("M1: sync model rejects NULL applied state",
              consumer_sync_model(&r, 10.0f, "map-a-uuid", scale, 30.0f,
                                  0.001f, nullptr,
                                  &out) == LP_INVALID_ARGUMENT);
        check("M1: sync model rejects NULL out",
              consumer_sync_model(&r, 10.0f, "map-a-uuid", scale, 30.0f,
                                  0.001f, applied,
                                  nullptr) == LP_INVALID_ARGUMENT);
        check("M1: sync model rejects NULL scale map",
              consumer_sync_model(&r, 10.0f, "map-a-uuid", nullptr, 30.0f,
                                  0.001f, applied,
                                  &out) == LP_INVALID_ARGUMENT);
    }

    if (failures == 0) {
        std::printf("uwavedir_consumer_harness: all checks passed\n");
    } else {
        std::printf("uwavedir_consumer_harness: %d check(s) FAILED\n",
                    failures);
    }
    return failures == 0 ? 0 : 1;
}
