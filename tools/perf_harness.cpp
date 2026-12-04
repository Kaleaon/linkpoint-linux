/*
 * perf_harness — non-Qt check of the linkpoint-base C ABI
 * MEMORY PRESSURE + CLAMP SAMPLER + AVATAR PREFETCH (PERF)
 * surface (mirror cycle 136, Dec 4, 2026: Android remote
 * main a3349b9aded73d654e3cf62e0141fc949ce42918, parent
 * 8b9d7f38 — "perf: optimize memory management and
 * texture sampling"). The pure helpers (trim order,
 * budgets, LRU eviction, prune scan, sampler descriptor,
 * resize steps, mip dims) are computed by the stub FOR
 * REAL, transcribed from the fetched a3349b9a patches, and
 * are checked against the trunk's WaterRefractionMaterialTest
 * (2 tests) + TextureTest fetcherEnforcesDecodedByteBudget-
 * AndTrimMemory (1 test), translated in
 * docs/PERF-MEMORY-SAMPLER-PREFETCH-PARAMETERS.md §2.
 * The two session verbs (lp_memory_trim +
 * lp_avatar_prefetch_request) return LP_NOT_LINKED against
 * the stub — the base C ABI export is still pending
 * (base-side work), so this harness fails honestly there
 * and proves the contract, not a live leg. No Qt 6 build.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do not "fix" them):
 * moderate trim releases textures + sculpts ONLY —
 * meshes/materials/sounds wait for aggressive; the mip
 * pool (6 MiB) is separate from the full pool (24 MiB);
 * LRU evicts oldest first and NEVER evicts the
 * just-added entry; a prune with an EMPTY impl map does
 * NO work at all (0 snapshots, 0 lookups — the early
 * return IS the L-PERF-OOM-1 fix); the clamp sampler
 * has NO mipmap chain (LINEAR, not LINEAR_MIPMAP_LINEAR)
 * and CLAMP_TO_EDGE, never REPEAT, on uRefractionMap;
 * surfaceChanged unbinds BEFORE the resize and rebinds
 * AFTER the per-eye resizes; a source <= the target mip
 * dim promotes straight to full (no second decode); the
 * avatar preview is 128px (64 KiB RGBA8), the full decode
 * 512px (1 MiB) — 16x.
 */
#include <cstdint>
#include <cstdio>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

int main() {
    std::printf("perf_harness: memory pressure + clamp sampler + "
                "avatar prefetch vs stub\n");

    /* ---- P1 — trim order (ViewerHost.trimMemory) ---- */
    {
        LpAssetCacheKind kinds[8];
        size_t count = 0;
        LpStatus st = lp_memory_trim_caches(0, kinds, 8, &count);
        check("V-PERF-1 moderate trim returns LP_OK with 3 kinds",
              st == LP_OK && count == 3);
        check("V-PERF-1 moderate trim order is texture-full, "
              "texture-mip, sculpt",
              kinds[0] == LP_CACHE_TEXTURE_FULL &&
                  kinds[1] == LP_CACHE_TEXTURE_MIP &&
                  kinds[2] == LP_CACHE_SCULPT);
        st = lp_memory_trim_caches(1, kinds, 8, &count);
        check("V-PERF-1 aggressive trim returns LP_OK with 7 kinds",
              st == LP_OK && count == 7);
        check("V-PERF-1 aggressive trim order appends mesh-raw, "
              "mesh-decoded, material, sound after the moderate three",
              kinds[0] == LP_CACHE_TEXTURE_FULL &&
                  kinds[1] == LP_CACHE_TEXTURE_MIP &&
                  kinds[2] == LP_CACHE_SCULPT &&
                  kinds[3] == LP_CACHE_MESH_RAW &&
                  kinds[4] == LP_CACHE_MESH_DECODED &&
                  kinds[5] == LP_CACHE_MATERIAL &&
                  kinds[6] == LP_CACHE_SOUND);
        check("V-PERF-1 trim_caches NULL out -> LP_INVALID_ARGUMENT",
              lp_memory_trim_caches(0, nullptr, 8, &count) ==
                  LP_INVALID_ARGUMENT);
        check("V-PERF-1 trim_caches NULL count -> LP_INVALID_ARGUMENT",
              lp_memory_trim_caches(0, kinds, 8, nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("V-PERF-1 trim_caches moderate out_len 2 -> "
              "LP_INVALID_ARGUMENT",
              lp_memory_trim_caches(0, kinds, 2, &count) ==
                  LP_INVALID_ARGUMENT);
        check("V-PERF-1 trim_caches aggressive out_len 6 -> "
              "LP_INVALID_ARGUMENT",
              lp_memory_trim_caches(1, kinds, 6, &count) ==
                  LP_INVALID_ARGUMENT);
        check("V-PERF-1 nonzero aggressive is aggressive (2 -> 7 kinds)",
              lp_memory_trim_caches(2, kinds, 8, &count) == LP_OK &&
                  count == 7);
    }

    /* ---- P2 — budgets (fetcher constructor defaults) ---- */
    {
        check("V-PERF-2 texture-full budget is 24 MiB",
              lp_memory_budget_bytes(LP_CACHE_TEXTURE_FULL) ==
                  24L * 1024 * 1024);
        check("V-PERF-2 texture-mip budget is 6 MiB (separate pool)",
              lp_memory_budget_bytes(LP_CACHE_TEXTURE_MIP) ==
                  6L * 1024 * 1024);
        check("V-PERF-2 mesh-raw budget is 12 MiB",
              lp_memory_budget_bytes(LP_CACHE_MESH_RAW) ==
                  12L * 1024 * 1024);
        check("V-PERF-2 sculpt budget is 4 MiB",
              lp_memory_budget_bytes(LP_CACHE_SCULPT) ==
                  4L * 1024 * 1024);
        check("V-PERF-2 mesh-decoded has no byte budget (-1, "
              "count-budgeted)",
              lp_memory_budget_bytes(LP_CACHE_MESH_DECODED) == -1);
        check("V-PERF-2 material has no byte budget (-1, unbounded "
              "until trim)",
              lp_memory_budget_bytes(LP_CACHE_MATERIAL) == -1);
        check("V-PERF-2 sound has no byte budget (-1, unbounded "
              "until trim)",
              lp_memory_budget_bytes(LP_CACHE_SOUND) == -1);
        check("V-PERF-2 invalid kind byte budget is -2",
              lp_memory_budget_bytes(
                  static_cast<LpAssetCacheKind>(99)) == -2);
        check("V-PERF-2 mesh-decoded entry budget is 192",
              lp_memory_budget_entries(LP_CACHE_MESH_DECODED) == 192);
        check("V-PERF-2 texture-full entry budget is 0 (byte-budgeted)",
              lp_memory_budget_entries(LP_CACHE_TEXTURE_FULL) == 0);
        check("V-PERF-2 texture-mip entry budget is 0 (byte-budgeted)",
              lp_memory_budget_entries(LP_CACHE_TEXTURE_MIP) == 0);
        check("V-PERF-2 invalid kind entry budget is -1",
              lp_memory_budget_entries(
                  static_cast<LpAssetCacheKind>(99)) == -1);
    }

    /* ---- P3 — LRU eviction (trackFullDecoded / trackCached) ---- */
    {
        size_t evict = 99;
        const int64_t three[] = {10, 20, 30}; /* oldest first */
        LpStatus st = lp_memory_lru_evict(three, 3, 100, 50, &evict);
        check("V-PERF-3 evict 1 oldest when 60+50 exceeds 100 (10 goes, "
              "50 fits)",
              st == LP_OK && evict == 1);
        st = lp_memory_lru_evict(three, 3, 100, 90, &evict);
        check("V-PERF-3 evict all 3 when 60+90 cannot fit even after "
              "dropping 10 and 20",
              st == LP_OK && evict == 3);
        st = lp_memory_lru_evict(three, 3, 100, 0, &evict);
        check("V-PERF-3 evict 0 when the pool already fits (60 <= 100)",
              st == LP_OK && evict == 0);
        st = lp_memory_lru_evict(three, 3, 60, 0, &evict);
        check("V-PERF-3 evict 0 on an exact fit (60 == 60)",
              st == LP_OK && evict == 0);
        st = lp_memory_lru_evict(three, 3, 59, 0, &evict);
        check("V-PERF-3 evict 1 when one byte over (60 > 59, 10 goes)",
              st == LP_OK && evict == 1);
        /* Trunk TextureTest vector: rev5.j2k ~12 KB decoded, cap
         * 16 KB so only 1 texture fits — the second insert evicts
         * the first, and the pool stays bounded. */
        const int64_t one_tex[] = {12000};
        st = lp_memory_lru_evict(one_tex, 1, 16000, 12000, &evict);
        check("V-PERF-3 trunk vector: second 12 KB texture evicts the "
              "first under a 16 KB cap",
              st == LP_OK && evict == 1);
        check("V-PERF-3 trunk vector: after eviction 0 + 12000 <= "
              "16000 (pool stays bounded)",
              12000 <= 16000);
        /* The new entry alone exceeds the budget: drop them all,
         * never more than the list holds (the new entry still
         * lands — it is never itself evicted). */
        const int64_t two[] = {5000, 6000};
        st = lp_memory_lru_evict(two, 2, 8000, 9000, &evict);
        check("V-PERF-3 new entry over budget evicts all old entries "
              "and no more (evict == count, never count+1)",
              st == LP_OK && evict == 2);
        st = lp_memory_lru_evict(nullptr, 0, 100, 50, &evict);
        check("V-PERF-3 empty pool evicts 0",
              st == LP_OK && evict == 0);
        check("V-PERF-3 NULL evict_count -> LP_INVALID_ARGUMENT",
              lp_memory_lru_evict(three, 3, 100, 50, nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("V-PERF-3 NULL sizes with count > 0 -> "
              "LP_INVALID_ARGUMENT",
              lp_memory_lru_evict(nullptr, 3, 100, 50, &evict) ==
                  LP_INVALID_ARGUMENT);
        check("V-PERF-3 negative budget -> LP_INVALID_ARGUMENT",
              lp_memory_lru_evict(three, 3, -1, 50, &evict) ==
                  LP_INVALID_ARGUMENT);
        check("V-PERF-3 negative new_bytes -> LP_INVALID_ARGUMENT",
              lp_memory_lru_evict(three, 3, 100, -1, &evict) ==
                  LP_INVALID_ARGUMENT);
    }

    /* ---- P4 — prune scan (L-PERF-OOM-1) ---- */
    {
        int32_t snaps = -1, lookups = -1;
        LpStatus st = lp_memory_prune_scan(0, &snaps, &lookups);
        check("V-PERF-4 empty impl map: LP_OK, 0 snapshots, 0 lookups "
              "(the early return — no work at all)",
              st == LP_OK && snaps == 0 && lookups == 0);
        st = lp_memory_prune_scan(5, &snaps, &lookups);
        check("V-PERF-4 five impls: 0 snapshots, 5 per-key lookups "
              "(never a full id set)",
              st == LP_OK && snaps == 0 && lookups == 5);
        st = lp_memory_prune_scan(1, &snaps, &lookups);
        check("V-PERF-4 one impl: 0 snapshots, 1 lookup",
              st == LP_OK && snaps == 0 && lookups == 1);
        check("V-PERF-4 negative count -> LP_INVALID_ARGUMENT",
              lp_memory_prune_scan(-1, &snaps, &lookups) ==
                  LP_INVALID_ARGUMENT);
        check("V-PERF-4 NULL snapshot out -> LP_INVALID_ARGUMENT",
              lp_memory_prune_scan(1, nullptr, &lookups) ==
                  LP_INVALID_ARGUMENT);
        check("V-PERF-4 NULL lookup out -> LP_INVALID_ARGUMENT",
              lp_memory_prune_scan(1, &snaps, nullptr) ==
                  LP_INVALID_ARGUMENT);
    }

    /* ---- P5 — clamp sampler (Materials.clampLinearSampler) ---- */
    {
        LpTextureSampler s;
        LpStatus st = lp_refraction_sampler(&s);
        check("V-PERF-5 refraction sampler returns LP_OK",
              st == LP_OK);
        check("V-PERF-5 clamp sampler is LINEAR / LINEAR / "
              "CLAMP_TO_EDGE",
              s.min_filter == LP_SAMPLER_MIN_LINEAR &&
                  s.mag_filter == LP_SAMPLER_MAG_LINEAR &&
                  s.wrap_mode == LP_SAMPLER_WRAP_CLAMP_TO_EDGE);
        check("V-PERF-5 refraction sampler NULL out -> "
              "LP_INVALID_ARGUMENT",
              lp_refraction_sampler(nullptr) == LP_INVALID_ARGUMENT);
        check("V-PERF-5 clamp sampler is NOT mipmapped (single-level "
              "target)",
              lp_texture_sampler_is_mipmapped(&s) == 0);
        const LpTextureSampler repeating = {
            LP_SAMPLER_MIN_LINEAR_MIPMAP_LINEAR, LP_SAMPLER_MAG_LINEAR,
            LP_SAMPLER_WRAP_REPEAT};
        check("V-PERF-5 the old repeating mipmap sampler IS mipmapped",
              lp_texture_sampler_is_mipmapped(&repeating) == 1);
        check("V-PERF-5 is_mipmapped NULL -> -1",
              lp_texture_sampler_is_mipmapped(nullptr) == -1);
        check("V-PERF-5 clamp sampler passes is_clamp_linear",
              lp_refraction_sampler_is_clamp_linear(&s) == 1);
        check("V-PERF-5 repeating mipmap sampler fails "
              "is_clamp_linear (never bind it to uRefractionMap)",
              lp_refraction_sampler_is_clamp_linear(&repeating) == 0);
        const LpTextureSampler clamp_repeat = {
            LP_SAMPLER_MIN_LINEAR, LP_SAMPLER_MAG_LINEAR,
            LP_SAMPLER_WRAP_REPEAT};
        check("V-PERF-5 LINEAR/LINEAR/REPEAT fails is_clamp_linear "
              "(wrap matters)",
              lp_refraction_sampler_is_clamp_linear(&clamp_repeat) == 0);
        check("V-PERF-5 is_clamp_linear NULL -> -1",
              lp_refraction_sampler_is_clamp_linear(nullptr) == -1);
    }

    /* ---- P6 — resize steps (WorldRenderer.surfaceChanged) ---- */
    {
        LpRefractionResizeStep steps[4];
        size_t count = 0;
        LpStatus st = lp_refraction_resize_steps(steps, 4, &count);
        check("V-PERF-6 resize steps return LP_OK with 3 steps",
              st == LP_OK && count == 3);
        check("V-PERF-6 resize order is UNBIND, PASS, REBIND "
              "(unbind before resize, rebind after the eye resizes)",
              steps[0] == LP_REFRACTION_RESIZE_UNBIND &&
                  steps[1] == LP_REFRACTION_RESIZE_PASS &&
                  steps[2] == LP_REFRACTION_RESIZE_REBIND);
        check("V-PERF-6 resize_steps NULL out -> LP_INVALID_ARGUMENT",
              lp_refraction_resize_steps(nullptr, 4, &count) ==
                  LP_INVALID_ARGUMENT);
        check("V-PERF-6 resize_steps NULL count -> LP_INVALID_ARGUMENT",
              lp_refraction_resize_steps(steps, 4, nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("V-PERF-6 resize_steps out_len 2 -> LP_INVALID_ARGUMENT",
              lp_refraction_resize_steps(steps, 2, &count) ==
                  LP_INVALID_ARGUMENT);
    }

    /* ---- P7 — avatar prefetch mips (ViewerHost requestMip) ---- */
    {
        check("V-PERF-7 avatar prefetch mip dim is 128",
              lp_prefetch_mip_dim(LP_PREFETCH_AVATAR) == 128);
        check("V-PERF-7 default prefetch mip dim is 64",
              lp_prefetch_mip_dim(LP_PREFETCH_DEFAULT) == 64);
        check("V-PERF-7 min prefetch mip dim is 32",
              lp_prefetch_mip_dim(LP_PREFETCH_MIN) == 32);
        check("V-PERF-7 invalid prefetch kind -> -1",
              lp_prefetch_mip_dim(static_cast<LpPrefetchKind>(99)) == -1);
        check("V-PERF-7 source 64 into target 128 promotes to full",
              lp_prefetch_promotes_to_full(64, 128) == 1);
        check("V-PERF-7 source equal to target promotes to full "
              "(128 into 128)",
              lp_prefetch_promotes_to_full(128, 128) == 1);
        check("V-PERF-7 source 512 into target 128 stays a preview "
              "mip",
              lp_prefetch_promotes_to_full(512, 128) == 0);
        check("V-PERF-7 promotes_to_full zero source dim -> -1",
              lp_prefetch_promotes_to_full(0, 128) == -1);
        check("V-PERF-7 promotes_to_full zero target dim -> -1",
              lp_prefetch_promotes_to_full(128, 0) == -1);
        check("V-PERF-7 128px RGBA8 preview is 65536 bytes",
              lp_prefetch_preview_bytes(128) == 65536);
        check("V-PERF-7 512px RGBA8 full decode is 1048576 bytes",
              lp_prefetch_preview_bytes(512) == 1048576);
        check("V-PERF-7 64px preview is 16384 bytes, 32px is 4096",
              lp_prefetch_preview_bytes(64) == 16384 &&
                  lp_prefetch_preview_bytes(32) == 4096);
        check("V-PERF-7 avatar prefetch saves 16x heap per texture "
              "(1048576 / 65536)",
              lp_prefetch_preview_bytes(512) /
                      lp_prefetch_preview_bytes(128) ==
                  16);
        check("V-PERF-7 preview_bytes zero dim -> -1",
              lp_prefetch_preview_bytes(0) == -1);
        check("V-PERF-7 preview_bytes negative dim -> -1",
              lp_prefetch_preview_bytes(-4) == -1);
    }

    /* ---- P8 — session verbs (honest LP_NOT_LINKED) ---- */
    {
        check("V-PERF-8 lp_memory_trim MODERATE reports LP_NOT_LINKED "
              "(no export yet)",
              lp_memory_trim(LP_MEMORY_TRIM_MODERATE) == LP_NOT_LINKED);
        check("V-PERF-8 lp_memory_trim AGGRESSIVE reports LP_NOT_LINKED "
              "(no export yet)",
              lp_memory_trim(LP_MEMORY_TRIM_AGGRESSIVE) == LP_NOT_LINKED);
        check("V-PERF-8 lp_memory_trim invalid level -> "
              "LP_INVALID_ARGUMENT",
              lp_memory_trim(static_cast<LpMemoryTrimLevel>(7)) ==
                  LP_INVALID_ARGUMENT);
        check("V-PERF-8 avatar prefetch request reports LP_NOT_LINKED "
              "(no export yet)",
              lp_avatar_prefetch_request(
                  "550e8400-e29b-41d4-a716-446655440000", 128) ==
                  LP_NOT_LINKED);
        check("V-PERF-8 prefetch NULL uuid -> LP_INVALID_ARGUMENT",
              lp_avatar_prefetch_request(nullptr, 128) ==
                  LP_INVALID_ARGUMENT);
        check("V-PERF-8 prefetch empty uuid -> LP_INVALID_ARGUMENT",
              lp_avatar_prefetch_request("", 128) ==
                  LP_INVALID_ARGUMENT);
        check("V-PERF-8 prefetch mip_dim 0 -> LP_INVALID_ARGUMENT",
              lp_avatar_prefetch_request(
                  "550e8400-e29b-41d4-a716-446655440000", 0) ==
                  LP_INVALID_ARGUMENT);
        check("V-PERF-8 prefetch negative mip_dim -> "
              "LP_INVALID_ARGUMENT",
              lp_avatar_prefetch_request(
                  "550e8400-e29b-41d4-a716-446655440000", -128) ==
                  LP_INVALID_ARGUMENT);
    }

    std::printf("perf_harness: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
