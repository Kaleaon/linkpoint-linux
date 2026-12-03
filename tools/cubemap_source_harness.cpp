/*
 * cubemap_source_harness — non-Qt check of the linkpoint-base C ABI
 * REFLECTIONS CUBEMAP SOURCE surface (mirror cycle 93, Dec 3, 2026:
 * Android remote main 84017d5186b488c86e1a2e8d1dc0f9f67353d60f,
 * tree 993924d9; the cubemap source is DynamicCubemap.kt +
 * ReflectionsManager.kt, consumed through WorldRenderer.
 * syncEnvironment and EnvironmentRenderer.bindEnvironmentMap —
 * the full diffs were read via the GitHub API this cycle and the
 * blobs SHA-verified, see docs/REFLECTIONS-CUBEMAP-SOURCE-
 * PARAMETERS.md and the header comment in
 * include/linkpoint_base.h).
 *
 * SPDX-License-Identifier: MIT
 *
 * The TEN pure helpers (lp_cubemap_levels_for / _level_size /
 * _face_bytes / _total_bytes / _face_offset / _face_direction /
 * _pack_channel / _pack_pixel / _unpack_pixel / _box_average)
 * are computed by the stub FOR REAL and are checked against the
 * trunk's DynamicCubemapTest vectors verbatim (face centres,
 * corner pin, packing round-trip, sizes + accounting, the 960
 * word, level-buffer offsets). The sky-dependent trunk tests
 * (determinism, day/night difference, texel-agrees-with-sky,
 * brightest-texel-near-sun) need the sky function and are
 * real-.so checks, NOT reproduced here — the harness pins the
 * format/mapping/accounting the stub can compute without it,
 * and the mip rule through lp_cubemap_box_average. The seven
 * session verbs (lp_env_reflections_texture / _installed /
 * _rebuilds / _destroy_retired / _uninstall / _destroy +
 * lp_region_water_bind_environment_map) fail honestly
 * (LP_NOT_LINKED) — an echo, never a live manager, skybox,
 * or Filament material instance. The syncEnvironment call
 * site is checked through a HARNESS-LOCAL reference model of
 * the two-branch sequencing (teardown-null vs rebuild, both
 * water kinds, one-sync lag, destroy-does-not-reset-applied)
 * — labelled as a model, not a live call. lp_env_reflections_-
 * update already stands in the amblit section and is covered
 * by amblit_wiring_harness; no check re-declares it.
 *
 * Traps this harness pins (do not "fix" them): a rebuild is a
 * FRESH texture object — re-upload in place silently never
 * rebinds (T91-2, the identity gate depends on it); the
 * retired texture dies only AFTER both binds + the
 * IndirectLight have switched (destroyRetired last in the
 * sync); the skybox is installed BEFORE the old skybox is
 * destroyed, and a Skybox does not own its texture; uninstall
 * RESETS the fingerprint, so the next update rebuilds from
 * scratch; the one-sync lag is BY DESIGN (binds run after
 * the rebuild in the same sync); destroy() clears the prims
 * but does NOT reset the prim renderer's applied state —
 * only a null bind resets it; the mip chain is a box-filtered
 * approximation, NOT a GGX prefilter; the V-flip is
 * device-pending; the cubemap is LINEAR (no sRGB decode on
 * the sample).
 */
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <limits>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int nearf(float got, float want, float tol) {
    return std::fabs(got - want) <= tol;
}

static int near_dir(const double got[3], const double want[3]) {
    for (int i = 0; i < 3; i++)
        if (std::fabs(got[i] - want[i]) > 1e-9) return 0;
    return 1;
}

/* Two distinct stand-in cubemap textures: their ADDRESSES are
 * the identities, the C ABI form of the trunk test's
 * "cubemap-A" / "cubemap-B" strings. Never dereferenced. */
static int cubemap_a_storage = 0;
static int cubemap_b_storage = 0;

int main() {
    const LpTextureHandle cubemap_a = &cubemap_a_storage;
    const LpTextureHandle cubemap_b = &cubemap_b_storage;

    /* C1 — constants: the 64px default (DynamicCubemap). */
    check("C1: FACE_COUNT is 6",
          LP_REFLECTIONS_CUBEMAP_FACE_COUNT == 6);
    check("C1: BASE_SIZE is 64",
          LP_REFLECTIONS_CUBEMAP_BASE_SIZE == 64);
    check("C1: LEVELS is 7 for the 64px default",
          LP_REFLECTIONS_CUBEMAP_LEVELS == 7);
    check("C1: TOTAL_BYTES is 131064 (6 * 21844)",
          LP_REFLECTIONS_CUBEMAP_TOTAL_BYTES == 131064);
    check("C1: face indices are +X -X +Y -Y +Z -Z = 0..5",
          LP_CUBEMAP_FACE_POS_X == 0 && LP_CUBEMAP_FACE_NEG_X == 1 &&
          LP_CUBEMAP_FACE_POS_Y == 2 && LP_CUBEMAP_FACE_NEG_Y == 3 &&
          LP_CUBEMAP_FACE_POS_Z == 4 && LP_CUBEMAP_FACE_NEG_Z == 5);

    /* L1 — levelsFor: log2(size)+1; non-powers of two rejected. */
    check("L1: levels_for(64) == 7",
          lp_cubemap_levels_for(64) == 7);
    check("L1: levels_for(1) == 1",
          lp_cubemap_levels_for(1) == 1);
    check("L1: levels_for(2) == 2",
          lp_cubemap_levels_for(2) == 2);
    check("L1: levels_for(8) == 4",
          lp_cubemap_levels_for(8) == 4);
    check("L1: levels_for(3) is rejected",
          lp_cubemap_levels_for(3) == -1);
    check("L1: levels_for(0) is rejected",
          lp_cubemap_levels_for(0) == -1);
    check("L1: levels_for(-4) is rejected",
          lp_cubemap_levels_for(-4) == -1);

    /* L2 — levelSize: size >> level. */
    check("L2: level_size(64, 0) == 64",
          lp_cubemap_level_size(64, 0) == 64);
    check("L2: level_size(64, 1) == 32",
          lp_cubemap_level_size(64, 1) == 32);
    check("L2: level_size(64, 6) == 1",
          lp_cubemap_level_size(64, 6) == 1);
    check("L2: level_size(64, 7) is rejected",
          lp_cubemap_level_size(64, 7) == -1);
    check("L2: level_size(64, -1) is rejected",
          lp_cubemap_level_size(64, -1) == -1);
    check("L2: level_size(3, 0) is rejected",
          lp_cubemap_level_size(3, 0) == -1);

    /* L3 — faceBytes: s*s*4 (16,384 at level 0, 4 at level 6). */
    check("L3: face_bytes(64, 0) == 16384",
          lp_cubemap_face_bytes(64, 0) == 64 * 64 * 4);
    check("L3: face_bytes(64, 6) == 4",
          lp_cubemap_face_bytes(64, 6) == 4);
    check("L3: face_bytes(64, 7) is rejected",
          lp_cubemap_face_bytes(64, 7) == -1);

    /* L4 — totalBytes: 6 faces x the level sum. */
    check("L4: total_bytes(64) == 131064",
          lp_cubemap_total_bytes(64) == 6 * 21844);
    check("L4: total_bytes(1) == 24",
          lp_cubemap_total_bytes(1) == 24);
    check("L4: total_bytes(2) == 120",
          lp_cubemap_total_bytes(2) == 6 * (16 + 4));
    check("L4: total_bytes(3) is rejected",
          lp_cubemap_total_bytes(3) == -1);

    /* L5 — faceOffsets: face * faceBytes(level). */
    check("L5: face_offset(64, 0, 0) == 0",
          lp_cubemap_face_offset(64, 0, 0) == 0);
    check("L5: face_offset(64, 0, 5) == 81920",
          lp_cubemap_face_offset(64, 0, 5) == 5 * 16384);
    check("L5: face_offset(64, 1, 3) == 12288",
          lp_cubemap_face_offset(64, 1, 3) == 3 * 4096);
    check("L5: face_offset(64, 0, 6) is rejected",
          lp_cubemap_face_offset(64, 0, 6) == -1);
    check("L5: face_offset(64, 0, -1) is rejected",
          lp_cubemap_face_offset(64, 0, -1) == -1);

    /* D1 — faceDirection: the OpenGL cubemap convention.
     * Size 1: the single texel of each face is exactly its
     * axis (DynamicCubemapTest.faceCenterDirections). */
    {
        double dir[3];
        const double axes[6][3] = {
            {1.0, 0.0, 0.0}, {-1.0, 0.0, 0.0},
            {0.0, 1.0, 0.0}, {0.0, -1.0, 0.0},
            {0.0, 0.0, 1.0}, {0.0, 0.0, -1.0},
        };
        const char* names[6] = {"+X", "-X", "+Y", "-Y", "+Z", "-Z"};
        for (int face = 0; face < 6; face++) {
            char buf[64];
            std::snprintf(buf, sizeof(buf),
                          "D1: face %s centre is its axis", names[face]);
            check(buf, lp_cubemap_face_direction(face, 0.5, 0.5,
                                                 dir) == LP_OK &&
                      near_dir(dir, axes[face]));
        }
        /* Corner pin (DynamicCubemapTest.cornerDirection-
         * DocumentsMapping): +Z face, u = v = 0.25 → the
         * direction is (-0.5, 0.5, 1) normalised. */
        const double len = std::sqrt(0.25 + 0.25 + 1.0);
        const double corner[3] = {-0.5 / len, 0.5 / len, 1.0 / len};
        check("D1: +Z corner (0.25, 0.25) is (-0.5, 0.5, 1)/len",
              lp_cubemap_face_direction(LP_CUBEMAP_FACE_POS_Z, 0.25,
                                       0.25, dir) == LP_OK &&
              near_dir(dir, corner));
        check("D1: face 6 is LP_INVALID_ARGUMENT",
              lp_cubemap_face_direction(6, 0.5, 0.5, dir) ==
                  LP_INVALID_ARGUMENT);
        check("D1: NULL dir is LP_INVALID_ARGUMENT",
              lp_cubemap_face_direction(0, 0.5, 0.5, nullptr) ==
                  LP_INVALID_ARGUMENT);
    }

    /* P1 — packing round-trip (DynamicCubemapTest.
     * packingRoundTrip): 6-bit mantissa quantizes to ~0.8%,
     * 5-bit to ~1.6% — 2% relative covers both. */
    for (float v : {0.25f, 0.5f, 1.0f, 2.0f, 10.0f, 100.0f}) {
        char buf[64];
        std::snprintf(buf, sizeof(buf),
                      "P1: R11 round-trips %g within 2%%", (double)v);
        float back = 0.0f;
        {
            /* Unpack through packPixel on the red channel. */
            uint32_t packed = lp_cubemap_pack_pixel(v, 0.0f, 0.0f);
            float rgb[3] = {0.0f, 0.0f, 0.0f};
            lp_cubemap_unpack_pixel(packed, rgb);
            back = rgb[0];
        }
        check(buf, nearf(back, v, v * 0.02f));
    }
    for (float v : {0.25f, 0.5f, 1.0f, 2.0f, 10.0f}) {
        char buf[64];
        std::snprintf(buf, sizeof(buf),
                      "P1: B10 round-trips %g within 2%%", (double)v);
        float back = 0.0f;
        {
            uint32_t packed = lp_cubemap_pack_pixel(0.0f, 0.0f, v);
            float rgb[3] = {0.0f, 0.0f, 0.0f};
            lp_cubemap_unpack_pixel(packed, rgb);
            back = rgb[2];
        }
        check(buf, nearf(back, v, v * 0.02f));
    }
    check("P1: pack_channel(0) is 0",
          lp_cubemap_pack_channel(0.0f, 6) == 0);
    check("P1: pack_channel(-1) is 0",
          lp_cubemap_pack_channel(-1.0f, 6) == 0);
    check("P1: pack_channel(NaN) is 0",
          lp_cubemap_pack_channel(
              std::nanf(""), 6) == 0);
    check("P1: pack_pixel(0, 0, 0) is 0",
          lp_cubemap_pack_pixel(0.0f, 0.0f, 0.0f) == 0);
    /* A known pixel (packedBuffersAreLittleEndianWords):
     * pure 1.0 red packs R field 15<<6 = 960 in the low
     * 11 bits. */
    check("P1: pack_pixel(1, 0, 0) == 960",
          lp_cubemap_pack_pixel(1.0f, 0.0f, 0.0f) == 960);
    /* The largest finite field unpacks to the format
     * maximum (~65024 for R11). */
    {
        /* +inf clamps to the max field: (30 << 6) | 63. */
        const uint32_t max_word =
            lp_cubemap_pack_channel(
                std::numeric_limits<float>::infinity(), 6);
        check("P1: pack_channel(+inf) is the max field",
              max_word == 1983u);
        float rgb[3] = {0.0f, 0.0f, 0.0f};
        lp_cubemap_unpack_pixel(max_word, rgb);
        check("P1: max R11 field unpacks between 60000 and 66000",
              rgb[0] > 60000.0f && rgb[0] < 66000.0f);
    }

    /* P2 — unpack: the 960 word round-trips to (1, 0, 0). */
    {
        float rgb[3] = {0.0f, 0.0f, 0.0f};
        lp_cubemap_unpack_pixel(960u, rgb);
        check("P2: unpack_pixel(960) is (1, 0, 0)",
              rgb[0] == 1.0f && rgb[1] == 0.0f && rgb[2] == 0.0f);
        lp_cubemap_unpack_pixel(0u, rgb);
        check("P2: unpack_pixel(0) is (0, 0, 0)",
              rgb[0] == 0.0f && rgb[1] == 0.0f && rgb[2] == 0.0f);
    }

    /* M1 — the mip rule: level 1 is the 2x2 box average of
     * level 0, in linear space (DynamicCubemapTest.
     * mipChainAveragesParent, via the pure helper). */
    {
        const float a[3] = {1.0f, 2.0f, 3.0f};
        const float b[3] = {5.0f, 6.0f, 7.0f};
        const float c[3] = {9.0f, 10.0f, 11.0f};
        const float d[3] = {13.0f, 14.0f, 15.0f};
        float out[3] = {0.0f, 0.0f, 0.0f};
        lp_cubemap_box_average(a, b, c, d, out);
        check("M1: box average of (1,5,9,13) is 7 per channel",
              out[0] == 7.0f && out[1] == 8.0f && out[2] == 9.0f);
        float sentinel[3] = {42.0f, 42.0f, 42.0f};
        lp_cubemap_box_average(nullptr, b, c, d, sentinel);
        check("M1: NULL input is ignored, sentinel untouched",
              sentinel[0] == 42.0f && sentinel[1] == 42.0f &&
              sentinel[2] == 42.0f);
    }

    /* S1 — session verbs: the cubemap source + the region
     * bind fail honestly vs the stub. Both branches of the
     * syncEnvironment call site are exercised: a live
     * texture (rebuild branch) and NULL (teardown branch —
     * the cubemap is gone, the water falls back to the
     * analytic path), plus the rebuilt texture. */
    {
        LpTextureHandle tex = nullptr;
        int flag = -1;
        check("S1: texture getter with NULL out is LP_INVALID_ARGUMENT",
              lp_env_reflections_texture(nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("S1: texture getter returns LP_NOT_LINKED",
              lp_env_reflections_texture(&tex) == LP_NOT_LINKED);
        check("S1: installed getter with NULL out is LP_INVALID_ARGUMENT",
              lp_env_reflections_installed(nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("S1: installed getter returns LP_NOT_LINKED",
              lp_env_reflections_installed(&flag) == LP_NOT_LINKED);
        check("S1: rebuilds getter with NULL out is LP_INVALID_ARGUMENT",
              lp_env_reflections_rebuilds(nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("S1: rebuilds getter returns LP_NOT_LINKED",
              lp_env_reflections_rebuilds(&flag) == LP_NOT_LINKED);
        check("S1: destroy_retired returns LP_NOT_LINKED",
              lp_env_reflections_destroy_retired() == LP_NOT_LINKED);
        check("S1: uninstall returns LP_NOT_LINKED",
              lp_env_reflections_uninstall() == LP_NOT_LINKED);
        check("S1: destroy returns LP_NOT_LINKED",
              lp_env_reflections_destroy() == LP_NOT_LINKED);
        check("S1: region bind with a live texture returns LP_NOT_LINKED",
              lp_region_water_bind_environment_map(cubemap_a) ==
                  LP_NOT_LINKED);
        check("S1: region bind with NULL (teardown) returns LP_NOT_LINKED",
              lp_region_water_bind_environment_map(nullptr) ==
                  LP_NOT_LINKED);
        check("S1: region bind with the rebuilt texture returns LP_NOT_LINKED",
              lp_region_water_bind_environment_map(cubemap_b) ==
                  LP_NOT_LINKED);
    }

    /* S2 — syncEnvironment call-site model (HARNESS-LOCAL
     * reference model of the sequencing, NOT a live call):
     * the teardown branch feeds NULL to both water kinds,
     * the rebuild branch feeds the fresh texture to both,
     * the same texture every sync in between is a
     * no-change, and destroy() does NOT reset the prim
     * renderer's applied state — only a null bind does. */
    {
        LpEnvironmentMapBind bind;
        /* Teardown: resolve(NULL, A) unbinds both kinds. */
        check("S2: teardown resolve (NULL, A) changes, flag 0",
              lp_env_map_bind_resolve(nullptr, cubemap_a, &bind) ==
                      LP_OK &&
                  bind.changed == 1 &&
                  bind.use_environment_map == 0);
        /* Rebuild: the fresh texture rebinds both kinds. */
        check("S2: rebuild resolve (B, A) changes, flag 1",
              lp_env_map_bind_resolve(cubemap_b, cubemap_a, &bind) ==
                      LP_OK &&
                  bind.changed == 1 && bind.texture == cubemap_b &&
                  bind.use_environment_map == 1);
        /* Unchanged sync: the same texture is a no-change. */
        check("S2: unchanged sync resolve (B, B) is no change",
              lp_env_map_bind_resolve(cubemap_b, cubemap_b, &bind) ==
                      LP_OK &&
                  bind.changed == 0);
        /* One-sync lag: after the rebuild sync the applied
         * state is B, so the next sync's resolve is a
         * no-change even though the water showed the old
         * cubemap for one sync. */
        check("S2: next sync after rebuild is no change (lag)",
              lp_env_map_bind_resolve(cubemap_b, cubemap_b, &bind) ==
                      LP_OK &&
                  bind.changed == 0);
        /* Destroy does not reset applied: a prim created
         * after a destroy still resolves its initial bind
         * against the stored applied state and starts
         * bound. */
        check("S2: fresh prim after destroy resolves (A, NULL) bound",
              lp_env_map_bind_resolve(cubemap_a, nullptr, &bind) ==
                      LP_OK &&
                  bind.changed == 1 && bind.texture == cubemap_a &&
                  bind.use_environment_map == 1);
        /* Only a null bind resets applied: resolve(NULL, A)
         * after the destroy is still a change to analytic. */
        check("S2: null bind after destroy still unbinds",
              lp_env_map_bind_resolve(nullptr, cubemap_a, &bind) ==
                      LP_OK &&
                  bind.changed == 1 &&
                  bind.use_environment_map == 0);
    }

    if (failures == 0) {
        std::printf("cubemap_source_harness: all checks passed\n");
    } else {
        std::printf("cubemap_source_harness: %d check(s) FAILED\n",
                    failures);
    }
    return failures == 0 ? 0 : 1;
}
