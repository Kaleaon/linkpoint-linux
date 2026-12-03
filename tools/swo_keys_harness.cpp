/*
 * swo_keys_harness — non-Qt check of the linkpoint-base C ABI
 * S/W/O RENDERER KEYS surface (mirror cycle 94, Dec 3, 2026:
 * Android remote main 1e424b26ef6464395488f6e66650c417434cf5bc,
 * parent 84017d51; the :core WaterPrimWind resolver +
 * WaterPrimWindTest, applied per sync by WaterPrimRenderer.
 * The full commit + all 4 blobs were read via the GitHub API
 * this cycle and the blob SHA-1s recomputed — see
 * docs/SWO-RENDERER-KEYS-PARAMETERS.md and the header comment
 * in include/linkpoint_base.h).
 *
 * SPDX-License-Identifier: MIT
 *
 * The four pure helpers (lp_water_prim_wind_clamp_speed /
 * lp_water_prim_wind_clamp_time_scale /
 * lp_water_prim_wind_resolve /
 * lp_water_prim_wind_scaled_time) are computed by the stub
 * FOR REAL and are checked against the trunk's
 * WaterPrimWindTest vectors verbatim — all 10 test methods
 * (the commit message says "11/11" but the file at 1e424b26
 * holds exactly 10 @Test methods; the discrepancy is the
 * trunk's, recorded in the header, not reconciled here).
 * The per-sync application (uTime = scaledTime, uWaveDir1/2
 * = the resolved directions, inside lp_water_prim_draw_sync)
 * is checked through a HARNESS-LOCAL reference model of
 * WaterPrimRenderer.updateUniforms' S/W/O lines — labelled
 * as a model, not a live call: the sync itself is a session
 * verb and fails honestly as LP_NOT_LINKED until the base
 * exports the ABI.
 *
 * Traps this harness pins (do not "fix" them): O is NOT
 * clamped in the resolver — only the parser normalises it
 * to [0, 360), so O = -90 turns and O = 720 is the
 * identity; W and O move ONLY the normal-mapped path (the
 * analytic fallback keeps the fixed web-renderer tables);
 * S = 0 freezes the water but does not stop the sync; the
 * yaw step is the FULL quaternion rotate, truncated to x/y;
 * float trig (cosf/sinf on (float) pi) lands O = 360 within
 * 1e-6 of the identity — the harness tolerance is 1e-5,
 * never exact equality on rotated vectors; a present W = 0
 * clamps to 0.1 (absent W means 1 — present-zero is not
 * absent); a present S = 0 really freezes (timeScale 0).
 */
#include <cmath>
#include <cstdio>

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

/* Quaternions [x, y, z, w]: identity, and yaw +90 about Z
 * (the trunk test's Quat.aroundZ(PI / 2)). */
static const float kIdentityQuat[4] = {0.0f, 0.0f, 0.0f, 1.0f};
static const float kYaw90Quat[4] = {0.0f, 0.0f, 0.7071067811865476f,
                                    0.7071067811865476f};

/* Harness-local reference model of WaterPrimRenderer.
 * updateUniforms' S/W/O lines (1e424b26): resolve the wind
 * from the entry's params + rotation, then uTime is the
 * S-scaled time and uWaveDir1/2 are the resolved
 * directions. A MODEL of the trunk lines, not a live call. */
struct SwoSyncOut {
    float u_time;
    float u_wave_dir1[2];
    float u_wave_dir2[2];
};

static LpStatus swo_sync_model(const float large_local[2],
                               const float small_local[2],
                               const float rotation[4],
                               int has_wind_speed, float wind_speed,
                               int has_wind_rotation, float wind_rotation,
                               int has_time_scale, float time_scale,
                               float time_seconds, SwoSyncOut* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    LpWaterPrimWindResolved wind;
    LpStatus rc = lp_water_prim_wind_resolve(
        large_local, small_local, rotation, has_wind_speed, wind_speed,
        has_wind_rotation, wind_rotation, has_time_scale, time_scale,
        &wind);
    if (rc != LP_OK) return rc;
    out->u_time = lp_water_prim_wind_scaled_time(time_seconds, has_time_scale,
                                                 time_scale);
    out->u_wave_dir1[0] = wind.large_direction[0];
    out->u_wave_dir1[1] = wind.large_direction[1];
    out->u_wave_dir2[0] = wind.small_direction[0];
    out->u_wave_dir2[1] = wind.small_direction[1];
    return LP_OK;
}

int main() {
    /* C1 — constants: the spec §3 ranges (WaterPrimWind /
     * WaterPrim.kt parser ranges). */
    check("C1: TIME_SCALE default is 1", LP_WATER_PRIM_TIME_SCALE_DEFAULT == 1.0f);
    check("C1: TIME_SCALE range is [0, 4]",
          LP_WATER_PRIM_TIME_SCALE_MIN == 0.0f &&
          LP_WATER_PRIM_TIME_SCALE_MAX == 4.0f);
    check("C1: WIND_SPEED default is 1", LP_WATER_PRIM_WIND_SPEED_DEFAULT == 1.0f);
    check("C1: WIND_SPEED range is [0.1, 50]",
          LP_WATER_PRIM_WIND_SPEED_MIN == 0.1f &&
          LP_WATER_PRIM_WIND_SPEED_MAX == 50.0f);
    check("C1: WIND_ROTATION default is 0",
          LP_WATER_PRIM_WIND_ROTATION_DEFAULT == 0.0f);

    LpWaterPrimWindResolved r;

    /* T1 — defaultsPassThrough: no keys, no change. */
    {
        const float large[2] = {1.0f, 0.3f};
        const float small[2] = {0.4f, 0.75f};
        check("T1: defaults pass large through",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         0, 0.0f, 0, 0.0f, 0, 0.0f,
                                         &r) == LP_OK &&
                  near_dir2(r.large_direction, large));
        check("T1: defaults pass small through",
              near_dir2(r.small_direction, small));
        check("T1: defaults timeScale is 1",
              nearf(r.time_scale, 1.0f, 1e-6f));
        check("T1: scaledTime(10, absent) is 10",
              nearf(lp_water_prim_wind_scaled_time(10.0f, 0, 0.0f), 10.0f,
                    1e-6f));
    }

    /* S1 — timeScaleScalesTime. */
    check("S1: scaledTime(10, S=2) is 20",
          nearf(lp_water_prim_wind_scaled_time(10.0f, 1, 2.0f), 20.0f, 1e-6f));
    check("S1: scaledTime(10, S=0) is 0 (frozen)",
          nearf(lp_water_prim_wind_scaled_time(10.0f, 1, 0.0f), 0.0f, 1e-6f));
    check("S1: scaledTime(10, S=4) is 40",
          nearf(lp_water_prim_wind_scaled_time(10.0f, 1, 4.0f), 40.0f, 1e-6f));
    check("S1: scaledTime(10, S=0.5) is 5",
          nearf(lp_water_prim_wind_scaled_time(10.0f, 1, 0.5f), 5.0f, 1e-6f));

    /* S2 — timeScaleClampedToSpecRange. */
    check("S2: scaledTime(10, S=9) clamps to 40",
          nearf(lp_water_prim_wind_scaled_time(10.0f, 1, 9.0f), 40.0f, 1e-6f));
    check("S2: scaledTime(10, S=-1) clamps to 0",
          nearf(lp_water_prim_wind_scaled_time(10.0f, 1, -1.0f), 0.0f, 1e-6f));
    {
        const float large[2] = {1.0f, 0.0f};
        const float small[2] = {0.0f, 1.0f};
        check("S2: resolve(S=9) timeScale clamps to 4",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         0, 0.0f, 0, 0.0f, 1, 9.0f,
                                         &r) == LP_OK &&
                  nearf(r.time_scale, 4.0f, 1e-6f));
    }

    /* O1 — windRotationTurnsDirections: O=90, identity yaw. */
    {
        const float large[2] = {1.0f, 0.0f};
        const float small[2] = {0.0f, 1.0f};
        const float want_large[2] = {0.0f, 1.0f};
        const float want_small[2] = {-1.0f, 0.0f};
        check("O1: O=90 turns (1,0) into (0,1)",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         0, 0.0f, 1, 90.0f, 0, 0.0f,
                                         &r) == LP_OK &&
                  near_dir2(r.large_direction, want_large));
        check("O1: O=90 turns (0,1) into (-1,0)",
              near_dir2(r.small_direction, want_small));
    }

    /* O2 — windRotationFullTurnIsIdentity: O=360. */
    {
        const float large[2] = {1.0f, 0.3f};
        const float small[2] = {0.4f, 0.75f};
        check("O2: O=360 leaves large unchanged",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         0, 0.0f, 1, 360.0f, 0, 0.0f,
                                         &r) == LP_OK &&
                  near_dir2(r.large_direction, large));
        check("O2: O=360 leaves small unchanged",
              near_dir2(r.small_direction, small));
    }

    /* O3 — windRotationHalfTurnFlips: O=180. */
    {
        const float large[2] = {1.0f, 0.0f};
        const float small[2] = {0.0f, 1.0f};
        const float want_large[2] = {-1.0f, 0.0f};
        const float want_small[2] = {0.0f, -1.0f};
        check("O3: O=180 flips (1,0) to (-1,0)",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         0, 0.0f, 1, 180.0f, 0, 0.0f,
                                         &r) == LP_OK &&
                  near_dir2(r.large_direction, want_large));
        check("O3: O=180 flips (0,1) to (0,-1)",
              near_dir2(r.small_direction, want_small));
    }

    /* W1 — windSpeedScalesMagnitude. */
    {
        const float large[2] = {1.0f, 0.0f};
        const float small[2] = {0.0f, 1.0f};
        const float want_large[2] = {2.0f, 0.0f};
        const float want_small[2] = {0.0f, 2.0f};
        check("W1: W=2 doubles large to (2,0)",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         1, 2.0f, 0, 0.0f, 0, 0.0f,
                                         &r) == LP_OK &&
                  near_dir2(r.large_direction, want_large));
        check("W1: W=2 doubles small to (0,2)",
              near_dir2(r.small_direction, want_small));
        const float want_half[2] = {0.5f, 0.0f};
        check("W1: W=0.5 halves large to (0.5,0)",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         1, 0.5f, 0, 0.0f, 0, 0.0f,
                                         &r) == LP_OK &&
                  near_dir2(r.large_direction, want_half));
    }

    /* W2 — windSpeedClampedToSpecRange. */
    {
        const float large[2] = {1.0f, 0.0f};
        const float small[2] = {0.0f, 1.0f};
        const float want_fast[2] = {50.0f, 0.0f};
        const float want_slow[2] = {0.1f, 0.0f};
        check("W2: W=100 clamps to (50,0)",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         1, 100.0f, 0, 0.0f, 0, 0.0f,
                                         &r) == LP_OK &&
                  near_dir2(r.large_direction, want_fast));
        check("W2: W=0 clamps to (0.1,0)",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         1, 0.0f, 0, 0.0f, 0, 0.0f,
                                         &r) == LP_OK &&
                  near_dir2(r.large_direction, want_slow));
    }

    /* C1 — yawThenWindComposes: local (1,0), yaw 90, W 2,
     * O 90 -> (-2, 0) for both dirs. */
    {
        const float large[2] = {1.0f, 0.0f};
        const float small[2] = {1.0f, 0.0f};
        const float want[2] = {-2.0f, 0.0f};
        check("C1: yaw-then-wind large is (-2,0)",
              lp_water_prim_wind_resolve(large, small, kYaw90Quat,
                                         1, 2.0f, 1, 90.0f, 0, 0.0f,
                                         &r) == LP_OK &&
                  near_dir2(r.large_direction, want));
        check("C1: yaw-then-wind small is (-2,0)",
              near_dir2(r.small_direction, want));
    }

    /* C2 — yawAloneStillRotates: yaw 90, no keys. */
    {
        const float large[2] = {1.0f, 0.0f};
        const float small[2] = {0.0f, 1.0f};
        const float want_large[2] = {0.0f, 1.0f};
        const float want_small[2] = {-1.0f, 0.0f};
        check("C2: yaw 90 alone turns (1,0) into (0,1)",
              lp_water_prim_wind_resolve(large, small, kYaw90Quat,
                                         0, 0.0f, 0, 0.0f, 0, 0.0f,
                                         &r) == LP_OK &&
                  near_dir2(r.large_direction, want_large));
        check("C2: yaw 90 alone turns (0,1) into (-1,0)",
              near_dir2(r.small_direction, want_small));
    }

    /* E1 — error cases: NULL inputs are LP_INVALID_ARGUMENT. */
    {
        const float large[2] = {1.0f, 0.0f};
        const float small[2] = {0.0f, 1.0f};
        check("E1: resolve NULL large is INVALID_ARGUMENT",
              lp_water_prim_wind_resolve(nullptr, small, kIdentityQuat,
                                         0, 0.0f, 0, 0.0f, 0, 0.0f,
                                         &r) == LP_INVALID_ARGUMENT);
        check("E1: resolve NULL small is INVALID_ARGUMENT",
              lp_water_prim_wind_resolve(large, nullptr, kIdentityQuat,
                                         0, 0.0f, 0, 0.0f, 0, 0.0f,
                                         &r) == LP_INVALID_ARGUMENT);
        check("E1: resolve NULL rotation is INVALID_ARGUMENT",
              lp_water_prim_wind_resolve(large, small, nullptr,
                                         0, 0.0f, 0, 0.0f, 0, 0.0f,
                                         &r) == LP_INVALID_ARGUMENT);
        check("E1: resolve NULL out is INVALID_ARGUMENT",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         0, 0.0f, 0, 0.0f, 0, 0.0f,
                                         nullptr) == LP_INVALID_ARGUMENT);
    }

    /* E2 — the clamp helpers directly. */
    check("E2: clamp_speed(100) is 50",
          nearf(lp_water_prim_wind_clamp_speed(100.0f), 50.0f, 1e-6f));
    check("E2: clamp_speed(0) is 0.1",
          nearf(lp_water_prim_wind_clamp_speed(0.0f), 0.1f, 1e-6f));
    check("E2: clamp_speed(1) is 1 (no change)",
          nearf(lp_water_prim_wind_clamp_speed(1.0f), 1.0f, 1e-6f));
    check("E2: clamp_time_scale(9) is 4",
          nearf(lp_water_prim_wind_clamp_time_scale(9.0f), 4.0f, 1e-6f));
    check("E2: clamp_time_scale(-1) is 0",
          nearf(lp_water_prim_wind_clamp_time_scale(-1.0f), 0.0f, 1e-6f));
    check("E2: clamp_time_scale(2) is 2 (no change)",
          nearf(lp_water_prim_wind_clamp_time_scale(2.0f), 2.0f, 1e-6f));

    /* X1 — O beyond the trunk vectors: the resolver does
     * NOT clamp O (only the parser normalises it). */
    {
        const float large[2] = {1.0f, 0.0f};
        const float small[2] = {0.0f, 1.0f};
        const float want_neg90[2] = {0.0f, -1.0f};
        check("X1: O=-90 turns (1,0) into (0,-1) (no clamp)",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         0, 0.0f, 1, -90.0f, 0, 0.0f,
                                         &r) == LP_OK &&
                  near_dir2(r.large_direction, want_neg90));
        check("X1: O=720 is the identity (periodic)",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         0, 0.0f, 1, 720.0f, 0, 0.0f,
                                         &r) == LP_OK &&
                  near_dir2(r.large_direction, large));
        const float want_450[2] = {0.0f, 1.0f};
        check("X1: O=450 behaves as O=90",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         0, 0.0f, 1, 450.0f, 0, 0.0f,
                                         &r) == LP_OK &&
                  near_dir2(r.large_direction, want_450));
    }

    /* X2 — present-zero is not absent: has_* flags decide. */
    {
        const float large[2] = {1.0f, 0.0f};
        const float small[2] = {0.0f, 1.0f};
        const float want_slow[2] = {0.1f, 0.0f};
        check("X2: present W=0 clamps to 0.1 (not absent=1)",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         1, 0.0f, 0, 0.0f, 0, 0.0f,
                                         &r) == LP_OK &&
                  near_dir2(r.large_direction, want_slow));
        check("X2: present S=0 really freezes (timeScale 0)",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         0, 0.0f, 0, 0.0f, 1, 0.0f,
                                         &r) == LP_OK &&
                  nearf(r.time_scale, 0.0f, 1e-6f));
        check("X2: present O=0 equals absent O",
              lp_water_prim_wind_resolve(large, small, kIdentityQuat,
                                         0, 0.0f, 1, 0.0f, 0, 0.0f,
                                         &r) == LP_OK &&
                  near_dir2(r.large_direction, large));
    }

    /* M1 — per-sync application model: the S/W/O lines of
     * WaterPrimRenderer.updateUniforms, via the pure
     * helpers (a model, not a live sync — the sync is
     * LP_NOT_LINKED until the base exports the ABI). */
    {
        const float large[2] = {1.0f, 0.0f};
        const float small[2] = {0.0f, 1.0f};
        SwoSyncOut out;
        /* Missing keys reproduce today's values exactly:
         * uTime is the raw elapsed time and the wave dirs
         * are the yaw-rotated prim-local dirs — checked
         * against lp_water_prim_rotate_wave_direction. */
        float yaw_large[2];
        float yaw_small[2];
        check("M1: model runs with no keys",
              swo_sync_model(large, small, kYaw90Quat,
                             0, 0.0f, 0, 0.0f, 0, 0.0f, 10.0f,
                             &out) == LP_OK);
        check("M1: no keys, uTime is the raw elapsed time",
              nearf(out.u_time, 10.0f, 1e-6f));
        check("M1: no keys, uWaveDir1 is the yaw-rotated dir",
              lp_water_prim_rotate_wave_direction(large, kYaw90Quat,
                                                  yaw_large) == LP_OK &&
                  near_dir2(out.u_wave_dir1, yaw_large));
        check("M1: no keys, uWaveDir2 is the yaw-rotated dir",
              lp_water_prim_rotate_wave_direction(small, kYaw90Quat,
                                                  yaw_small) == LP_OK &&
                  near_dir2(out.u_wave_dir2, yaw_small));
        /* S=2 doubles uTime; W=2, O=90 on the dirs. */
        const float want_large[2] = {-2.0f, 0.0f};
        const float want_small[2] = {-2.0f, 0.0f};
        check("M1: S=2/W=2/O=90 sync (uTime 20, dirs (-2,0))",
              swo_sync_model(large, large, kYaw90Quat,
                             1, 2.0f, 1, 90.0f, 1, 2.0f, 10.0f,
                             &out) == LP_OK &&
                  nearf(out.u_time, 20.0f, 1e-6f) &&
                  near_dir2(out.u_wave_dir1, want_large) &&
                  near_dir2(out.u_wave_dir2, want_small));
        /* S=0 freezes uTime at 0 while the dirs still move. */
        check("M1: S=0 freezes uTime at 0, dirs still resolve",
              swo_sync_model(large, small, kIdentityQuat,
                             0, 0.0f, 1, 90.0f, 1, 0.0f, 10.0f,
                             &out) == LP_OK &&
                  nearf(out.u_time, 0.0f, 1e-6f) &&
                  nearf(out.u_wave_dir1[1], 1.0f, 1e-5f));
    }

    if (failures == 0) {
        std::printf("swo_keys_harness: all checks passed\n");
    } else {
        std::printf("swo_keys_harness: %d check(s) FAILED\n", failures);
    }
    return failures == 0 ? 0 : 1;
}
