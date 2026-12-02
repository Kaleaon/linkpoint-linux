/*
 * cycle75_harness — non-Qt check of the linkpoint-base C ABI
 * mirror cycle-75 surface (Dec 2, 2026): streaming cache
 * infrastructure (Android remote main 5de41303), against the
 * labelled stub.
 *
 * SPDX-License-Identifier: MIT
 *
 * The pure helpers are computed for real by the stub,
 * transcribed function-for-function from the trunk blobs:
 * CachingHttp.kt (1e0033cb), DiskByteCache.kt (0ae17083),
 * StreamingCacheController.kt (7460de59),
 * CacheSettingsSection.kt (0c2370d5), Prefs.kt cache prefs
 * (dbdf331c), and the cache integration hunks of
 * StreamPlayer.kt, SoundFetcher.kt, AssetFetcher.kt,
 * TextureData.kt and ViewerSession.kt (gesture/notecard
 * hunks only). Sections C1–C10 pin the pure surface;
 * C11 pins that every session verb fails honestly as
 * LP_NOT_LINKED until the base exports the ABI.
 * Against the real linkpoint-base.so the same binary shape
 * exercises the real surface; the live legs are specified
 * in docs/CACHE-PARAMETERS.md.
 *
 * Vectors reproduced from the trunk's CacheAndCredentialsTest
 * (blob 61f1d1d8): the LRU eviction order (C8 — touch k1,
 * k2 evicted first), the 100 GiB scale + bucket-sum
 * tolerance (C2), the disabled-bucket reallocation (C2),
 * the CachingHttp bypass list (C5). The credentials half
 * of that test (passwordStorageKey scoping) is PR #1
 * custom-grid territory and is NOT mirrored here.
 *
 * Traps this harness pins (do not "fix" them): bucket
 * weights are the trunk's Float weights widened to
 * double — the limits are NOT the double-weight values
 * (sounds is 214748368, not 214748365, at the 2 GiB
 * default); the five limits sum to the total EXACTLY at
 * 2 GiB with float weights; CachingHttp caches GET only
 * and its bypass list is case-insensitive; a URL with
 * "parcel_id=" alone IS cacheable (the bypass needs
 * "environment" too); "voice" alone IS cacheable (the
 * bypass needs provision/signal/moderation too); the
 * hashed file name is lowercase hex only (uppercase
 * fails lp_cache_file_name_valid); trim evicts from the
 * ELDEST end; the slider snaps to 64 MiB below 4 GiB
 * and 512 MiB above (mb(0.5) is 22528, not 22490);
 * the downloads budget splits into thirds with the
 * third third unallocated headroom.
 */

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cmath>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int str_is(const char* got, const char* want) {
    return got != nullptr && std::strcmp(got, want) == 0;
}

static int float_near(float got, double want, double eps) {
    return std::fabs(static_cast<double>(got) - want) <= eps;
}

int main() {
    char buf[256];
    char big[LP_CACHE_KEY_MAX_LEN];
    int64_t v64 = 0;
    int32_t v32 = 0;
    float vf = 0.0f;

    /* ---- C1: bucket names + weights --------------------------- */
    std::printf("C1 bucket identity\n");
    check("sounds dir", lp_cache_bucket_dir_name(LP_CACHE_BUCKET_SOUNDS, buf, sizeof(buf)) == 1 && str_is(buf, "sounds"));
    check("streaming dir", lp_cache_bucket_dir_name(LP_CACHE_BUCKET_STREAMING, buf, sizeof(buf)) == 1 && str_is(buf, "streaming"));
    check("textures dir", lp_cache_bucket_dir_name(LP_CACHE_BUCKET_TEXTURES, buf, sizeof(buf)) == 1 && str_is(buf, "textures"));
    check("meshes_assets dir", lp_cache_bucket_dir_name(LP_CACHE_BUCKET_MESHES_ASSETS, buf, sizeof(buf)) == 1 && str_is(buf, "meshes_assets"));
    check("downloads dir", lp_cache_bucket_dir_name(LP_CACHE_BUCKET_DOWNLOADS, buf, sizeof(buf)) == 1 && str_is(buf, "downloads"));
    check("sounds weight 0.10", lp_cache_bucket_weight(LP_CACHE_BUCKET_SOUNDS, &vf) == 1 && float_near(vf, 0.10, 1e-6));
    check("streaming weight 0.25", lp_cache_bucket_weight(LP_CACHE_BUCKET_STREAMING, &vf) == 1 && float_near(vf, 0.25, 1e-6));
    check("textures weight 0.35", lp_cache_bucket_weight(LP_CACHE_BUCKET_TEXTURES, &vf) == 1 && float_near(vf, 0.35, 1e-6));
    check("meshes weight 0.20", lp_cache_bucket_weight(LP_CACHE_BUCKET_MESHES_ASSETS, &vf) == 1 && float_near(vf, 0.20, 1e-6));
    check("downloads weight 0.10", lp_cache_bucket_weight(LP_CACHE_BUCKET_DOWNLOADS, &vf) == 1 && float_near(vf, 0.10, 1e-6));
    {
        double sum = 0.0;
        for (int i = 0; i < LP_CACHE_BUCKET_COUNT; ++i) {
            float w = 0.0f;
            lp_cache_bucket_weight(static_cast<LpCacheBucket>(i), &w);
            sum += static_cast<double>(w);
        }
        check("weights sum to 1.0", std::fabs(sum - 1.0) < 1e-6);
    }
    buf[0] = 'X';
    check("unknown bucket dir rejects + empties", lp_cache_bucket_dir_name(static_cast<LpCacheBucket>(9), buf, sizeof(buf)) == 0 && buf[0] == '\0');
    check("unknown bucket weight rejects", lp_cache_bucket_weight(static_cast<LpCacheBucket>(-1), &vf) == 0);

    /* ---- C2: bucket limits ------------------------------------ */
    std::printf("C2 bucket limits\n");
    const int64_t total_default = 2048LL * LP_CACHE_BYTES_PER_MIB;
    check("sounds limit at 2 GiB", lp_cache_bucket_limit(total_default, LP_CACHE_BUCKET_SOUNDS, nullptr, &v64) == LP_OK && v64 == 214748368LL);
    check("streaming limit at 2 GiB", lp_cache_bucket_limit(total_default, LP_CACHE_BUCKET_STREAMING, nullptr, &v64) == LP_OK && v64 == 536870912LL);
    check("textures limit at 2 GiB", lp_cache_bucket_limit(total_default, LP_CACHE_BUCKET_TEXTURES, nullptr, &v64) == LP_OK && v64 == 751619264LL);
    check("meshes limit at 2 GiB", lp_cache_bucket_limit(total_default, LP_CACHE_BUCKET_MESHES_ASSETS, nullptr, &v64) == LP_OK && v64 == 429496736LL);
    check("downloads limit at 2 GiB", lp_cache_bucket_limit(total_default, LP_CACHE_BUCKET_DOWNLOADS, nullptr, &v64) == LP_OK && v64 == 214748368LL);
    {
        int64_t sum = 0;
        for (int i = 0; i < LP_CACHE_BUCKET_COUNT; ++i) {
            int64_t lim = 0;
            lp_cache_bucket_limit(total_default, static_cast<LpCacheBucket>(i), nullptr, &lim);
            sum += lim;
        }
        check("limits sum to total exactly", sum == total_default);
    }
    {
        int32_t enabled[LP_CACHE_BUCKET_COUNT] = {1, 0, 1, 1, 1};
        int64_t before = 0, after = 0, disabled = 0;
        lp_cache_bucket_limit(total_default, LP_CACHE_BUCKET_TEXTURES, nullptr, &before);
        check("disabled streaming bucket is 0", lp_cache_bucket_limit(total_default, LP_CACHE_BUCKET_STREAMING, enabled, &disabled) == LP_OK && disabled == 0);
        check("textures grows when streaming disabled", lp_cache_bucket_limit(total_default, LP_CACHE_BUCKET_TEXTURES, enabled, &after) == LP_OK && after == 1002159019LL && after > before);
    }
    {
        int32_t none[LP_CACHE_BUCKET_COUNT] = {0, 0, 0, 0, 0};
        check("all disabled -> 0", lp_cache_bucket_limit(total_default, LP_CACHE_BUCKET_TEXTURES, none, &v64) == LP_OK && v64 == 0);
    }
    check("zero total -> 0", lp_cache_bucket_limit(0, LP_CACHE_BUCKET_SOUNDS, nullptr, &v64) == LP_OK && v64 == 0);
    check("textures limit at 100 GiB > INT32_MAX", lp_cache_bucket_limit(LP_CACHE_MAX_TOTAL_BYTES, LP_CACHE_BUCKET_TEXTURES, nullptr, &v64) == LP_OK && v64 == 37580963200LL && v64 > 2147483647LL);
    {
        int64_t sum = 0;
        for (int i = 0; i < LP_CACHE_BUCKET_COUNT; ++i) {
            int64_t lim = 0;
            lp_cache_bucket_limit(LP_CACHE_MAX_TOTAL_BYTES, static_cast<LpCacheBucket>(i), nullptr, &lim);
            sum += lim;
        }
        check("limits sum to 100 GiB exactly", sum == LP_CACHE_MAX_TOTAL_BYTES);
    }
    check("negative total rejects", lp_cache_bucket_limit(-1, LP_CACHE_BUCKET_SOUNDS, nullptr, &v64) == LP_INVALID_ARGUMENT);
    check("unknown bucket rejects", lp_cache_bucket_limit(total_default, static_cast<LpCacheBucket>(7), nullptr, &v64) == LP_INVALID_ARGUMENT);
    check("NULL out rejects", lp_cache_bucket_limit(total_default, LP_CACHE_BUCKET_SOUNDS, nullptr, nullptr) == LP_INVALID_ARGUMENT);

    /* ---- C3: formatBytes -------------------------------------- */
    std::printf("C3 formatBytes\n");
    check("0 B", lp_cache_format_bytes(0, buf, sizeof(buf)) == LP_OK && str_is(buf, "0 B"));
    check("512 B", lp_cache_format_bytes(512, buf, sizeof(buf)) == LP_OK && str_is(buf, "512 B"));
    check("1023 B", lp_cache_format_bytes(1023, buf, sizeof(buf)) == LP_OK && str_is(buf, "1023 B"));
    check("1024 -> 1 KB", lp_cache_format_bytes(1024, buf, sizeof(buf)) == LP_OK && str_is(buf, "1 KB"));
    check("2048 -> 2 KB", lp_cache_format_bytes(2048, buf, sizeof(buf)) == LP_OK && str_is(buf, "2 KB"));
    check("1536 -> 2 KB", lp_cache_format_bytes(1536, buf, sizeof(buf)) == LP_OK && str_is(buf, "2 KB"));
    check("1 MiB -> 1.0 MB", lp_cache_format_bytes(LP_CACHE_BYTES_PER_MIB, buf, sizeof(buf)) == LP_OK && str_is(buf, "1.0 MB"));
    check("1.5 MiB -> 1.5 MB", lp_cache_format_bytes(1572864, buf, sizeof(buf)) == LP_OK && str_is(buf, "1.5 MB"));
    check("1 GiB -> 1.00 GB", lp_cache_format_bytes(LP_CACHE_BYTES_PER_GIB, buf, sizeof(buf)) == LP_OK && str_is(buf, "1.00 GB"));
    check("2 GiB -> 2.00 GB", lp_cache_format_bytes(2147483648LL, buf, sizeof(buf)) == LP_OK && str_is(buf, "2.00 GB"));
    check("100 GiB -> 100.00 GB", lp_cache_format_bytes(LP_CACHE_MAX_TOTAL_BYTES, buf, sizeof(buf)) == LP_OK && str_is(buf, "100.00 GB"));
    check("negative coerces to 0 B", lp_cache_format_bytes(-5, buf, sizeof(buf)) == LP_OK && str_is(buf, "0 B"));
    check("NULL out rejects", lp_cache_format_bytes(10, nullptr, sizeof(buf)) == LP_INVALID_ARGUMENT);
    {
        char tiny[4];
        check("too-small buffer rejects", lp_cache_format_bytes(1024, tiny, sizeof(tiny)) == LP_INVALID_ARGUMENT);
    }

    /* ---- C4: formatMbBudget ----------------------------------- */
    std::printf("C4 formatMbBudget\n");
    check("256 MB", lp_cache_format_mb_budget(256, buf, sizeof(buf)) == LP_OK && str_is(buf, "256 MB"));
    check("512 MB", lp_cache_format_mb_budget(512, buf, sizeof(buf)) == LP_OK && str_is(buf, "512 MB"));
    check("1024 -> 1 GB", lp_cache_format_mb_budget(1024, buf, sizeof(buf)) == LP_OK && str_is(buf, "1 GB"));
    check("2048 -> 2 GB", lp_cache_format_mb_budget(2048, buf, sizeof(buf)) == LP_OK && str_is(buf, "2 GB"));
    check("1536 -> 1.5 GB", lp_cache_format_mb_budget(1536, buf, sizeof(buf)) == LP_OK && str_is(buf, "1.5 GB"));
    check("10240 -> 10 GB", lp_cache_format_mb_budget(10240, buf, sizeof(buf)) == LP_OK && str_is(buf, "10 GB"));
    check("25600 -> 25 GB", lp_cache_format_mb_budget(25600, buf, sizeof(buf)) == LP_OK && str_is(buf, "25 GB"));
    check("51200 -> 50 GB", lp_cache_format_mb_budget(51200, buf, sizeof(buf)) == LP_OK && str_is(buf, "50 GB"));
    check("102400 -> 100 GB", lp_cache_format_mb_budget(102400, buf, sizeof(buf)) == LP_OK && str_is(buf, "100 GB"));
    check("NULL out rejects", lp_cache_format_mb_budget(512, nullptr, sizeof(buf)) == LP_INVALID_ARGUMENT);
    {
        char tiny[4];
        check("too-small buffer rejects", lp_cache_format_mb_budget(512, tiny, sizeof(tiny)) == LP_INVALID_ARGUMENT);
    }

    /* ---- C5: CachingHttp bypass rules ------------------------- */
    std::printf("C5 http cacheable\n");
    check("map tile cacheable", lp_cache_http_cacheable("https://map.secondlife.com/map-1-1000-1000-objects.jpg", nullptr) == 1);
    check("eventqueue bypasses", lp_cache_http_cacheable("https://sim.example/cap/eventqueue", nullptr) == 0);
    check("ExtEnvironment bypasses (mixed case)", lp_cache_http_cacheable("https://sim.example/cap/ExtEnvironment", nullptr) == 0);
    check("parcel_id + environment bypasses", lp_cache_http_cacheable("https://sim.example/cap/x?parcel_id=1&environment=2", nullptr) == 0);
    check("parcel_id alone cacheable", lp_cache_http_cacheable("https://sim.example/cap/x?parcel_id=1", nullptr) == 1);
    check("environment alone cacheable", lp_cache_http_cacheable("https://sim.example/cap/x?environment=2", nullptr) == 1);
    check("get_grid_info bypasses", lp_cache_http_cacheable("https://grid.example/get_grid_info", nullptr) == 0);
    check("voice provision bypasses", lp_cache_http_cacheable("https://voice.example/cap/provision", nullptr) == 0);
    check("voice signal bypasses", lp_cache_http_cacheable("https://voice.example/cap/signal", nullptr) == 0);
    check("voice moderation bypasses", lp_cache_http_cacheable("https://voice.example/cap/moderation", nullptr) == 0);
    check("voice alone cacheable", lp_cache_http_cacheable("https://voice.example/cap/other", nullptr) == 1);
    check("no-store bypasses", lp_cache_http_cacheable("https://example.com/a.jpg", "no-store") == 0);
    check("NO-STORE bypasses (case-insensitive)", lp_cache_http_cacheable("https://example.com/a.jpg", "NO-STORE, max-age=0") == 0);
    check("ftp not cacheable", lp_cache_http_cacheable("ftp://example.com/a.jpg", nullptr) == 0);
    check("uppercase HTTPS cacheable", lp_cache_http_cacheable("HTTPS://map.secondlife.com/x.jpg", nullptr) == 1);
    check("uppercase EVENTQUEUE bypasses", lp_cache_http_cacheable("https://sim.example/cap/EVENTQUEUE", nullptr) == 0);
    check("NULL url -> -1", lp_cache_http_cacheable(nullptr, nullptr) == -1);
    check("empty url not cacheable", lp_cache_http_cacheable("", nullptr) == 0);

    /* ---- C6: cache keys --------------------------------------- */
    std::printf("C6 cache keys\n");
    check("http key", lp_cache_http_key("https://map.secondlife.com/map-1-1000-1000-objects.jpg", big, sizeof(big)) == LP_OK &&
          str_is(big, "http_get:https://map.secondlife.com/map-1-1000-1000-objects.jpg"));
    check("http key NULL url rejects", lp_cache_http_key(nullptr, big, sizeof(big)) == LP_INVALID_ARGUMENT);
    check("http key too-small rejects", lp_cache_http_key("https://example.com/a", buf, 10) == LP_INVALID_ARGUMENT);
    const char* uuid = "123e4567-e89b-12d3-a456-426614174000";
    check("sound key", lp_cache_asset_key(LP_CACHE_ASSET_SOUND, uuid, big, sizeof(big)) == LP_OK && str_is(big, "sound_123e4567-e89b-12d3-a456-426614174000"));
    check("tex key", lp_cache_asset_key(LP_CACHE_ASSET_TEXTURE, uuid, big, sizeof(big)) == LP_OK && str_is(big, "tex_123e4567-e89b-12d3-a456-426614174000"));
    check("mesh key", lp_cache_asset_key(LP_CACHE_ASSET_MESH, uuid, big, sizeof(big)) == LP_OK && str_is(big, "mesh_123e4567-e89b-12d3-a456-426614174000"));
    check("mat key", lp_cache_asset_key(LP_CACHE_ASSET_MATERIAL, uuid, big, sizeof(big)) == LP_OK && str_is(big, "mat_123e4567-e89b-12d3-a456-426614174000"));
    check("sculpt key", lp_cache_asset_key(LP_CACHE_ASSET_SCULPT, uuid, big, sizeof(big)) == LP_OK && str_is(big, "sculpt_123e4567-e89b-12d3-a456-426614174000"));
    check("gesture key", lp_cache_asset_key(LP_CACHE_ASSET_GESTURE, uuid, big, sizeof(big)) == LP_OK && str_is(big, "gesture_123e4567-e89b-12d3-a456-426614174000"));
    check("notecard key", lp_cache_asset_key(LP_CACHE_ASSET_NOTECARD, uuid, big, sizeof(big)) == LP_OK && str_is(big, "notecard_123e4567-e89b-12d3-a456-426614174000"));
    check("unknown kind rejects", lp_cache_asset_key(static_cast<LpCacheAssetKind>(7), uuid, big, sizeof(big)) == LP_INVALID_ARGUMENT);
    check("NULL id rejects", lp_cache_asset_key(LP_CACHE_ASSET_SOUND, nullptr, big, sizeof(big)) == LP_INVALID_ARGUMENT);

    /* ---- C7: hashed file-name format -------------------------- */
    std::printf("C7 hashed file-name format\n");
    {
        char name[LP_CACHE_HASHED_NAME_LEN + 1];
        std::memset(name, 'a', 64);
        std::strcpy(name + 64, ".dat");
        check("64 lowercase hex + .dat valid", lp_cache_file_name_valid(name) == 1);
        std::memset(name, '0', 64);
        std::strcpy(name + 64, ".dat");
        check("64 digits + .dat valid", lp_cache_file_name_valid(name) == 1);
        std::memset(name, 'A', 64);
        std::strcpy(name + 64, ".dat");
        check("uppercase hex invalid", lp_cache_file_name_valid(name) == 0);
        std::memset(name, 'a', 63);
        name[63] = '\0';
        std::strcat(name, ".dat");
        check("63 hex invalid", lp_cache_file_name_valid(name) == 0);
        std::memset(name, 'a', 64);
        std::strcpy(name + 64, ".tmp");
        check(".tmp suffix invalid", lp_cache_file_name_valid(name) == 0);
        std::memset(name, 'a', 64);
        name[64] = '\0';
        check("no suffix invalid", lp_cache_file_name_valid(name) == 0);
        check("NULL invalid", lp_cache_file_name_valid(nullptr) == 0);
        check("empty invalid", lp_cache_file_name_valid("") == 0);
    }

    /* ---- C8: LRU trim plan ------------------------------------ */
    std::printf("C8 trim plan\n");
    {
        int64_t sizes[3] = {40, 40, 40};
        int32_t evict[3] = {-1, -1, -1};
        int32_t count = -1;
        check("trim 120->100 evicts eldest only", lp_cache_trim_plan(sizes, 3, 100, evict, &count) == LP_OK && count == 1 && evict[0] == 1 && evict[1] == 0 && evict[2] == 0);
        check("trim 120->80 evicts eldest only", lp_cache_trim_plan(sizes, 3, 80, evict, &count) == LP_OK && count == 1 && evict[0] == 1 && evict[1] == 0 && evict[2] == 0);
        check("trim 120->79 evicts two eldest", lp_cache_trim_plan(sizes, 3, 79, evict, &count) == LP_OK && count == 2 && evict[0] == 1 && evict[1] == 1 && evict[2] == 0);
        check("trim 120->120 evicts none", lp_cache_trim_plan(sizes, 3, 120, evict, &count) == LP_OK && count == 0 && evict[0] == 0);
        check("trim 120->0 evicts all", lp_cache_trim_plan(sizes, 3, 0, evict, &count) == LP_OK && count == 3 && evict[0] == 1 && evict[1] == 1 && evict[2] == 1);
        int64_t empty_sizes[1] = {0};
        check("empty plan is OK", lp_cache_trim_plan(empty_sizes, 0, 100, evict, &count) == LP_OK && count == 0);
        int64_t bad[2] = {40, -1};
        check("negative size rejects", lp_cache_trim_plan(bad, 2, 100, evict, &count) == LP_INVALID_ARGUMENT);
        check("NULL sizes rejects", lp_cache_trim_plan(nullptr, 3, 100, evict, &count) == LP_INVALID_ARGUMENT);
        check("negative limit rejects", lp_cache_trim_plan(sizes, 3, -1, evict, &count) == LP_INVALID_ARGUMENT);
    }

    /* ---- C9: budget slider ------------------------------------ */
    std::printf("C9 budget slider\n");
    check("slider 256 -> 0.0", lp_cache_slider_position(256, &vf) == 1 && vf == 0.0f);
    check("slider 102400 -> 1.0", lp_cache_slider_position(102400, &vf) == 1 && vf == 1.0f);
    check("slider 2048 ~= 0.1592", lp_cache_slider_position(2048, &vf) == 1 && float_near(vf, 0.159175, 1e-4));
    check("slider 512 ~= 0.0657", lp_cache_slider_position(512, &vf) == 1 && float_near(vf, 0.065726, 1e-4));
    check("mb 0.0 -> 256", lp_cache_slider_mb(0.0f, &v32) == 1 && v32 == 256);
    check("mb 1.0 -> 102400", lp_cache_slider_mb(1.0f, &v32) == 1 && v32 == 102400);
    check("mb 0.5 -> 22528 (512 snap)", lp_cache_slider_mb(0.5f, &v32) == 1 && v32 == 22528);
    check("mb -0.5 clamps to 256", lp_cache_slider_mb(-0.5f, &v32) == 1 && v32 == 256);
    check("mb 2.0 clamps to 102400", lp_cache_slider_mb(2.0f, &v32) == 1 && v32 == 102400);
    {
        float p = 0.0f;
        int32_t m = 0;
        lp_cache_slider_position(512, &p);
        lp_cache_slider_mb(p, &m);
        check("round-trip 512", m == 512);
        lp_cache_slider_position(2048, &p);
        lp_cache_slider_mb(p, &m);
        check("round-trip 2048", m == 2048);
        lp_cache_slider_position(10240, &p);
        lp_cache_slider_mb(p, &m);
        check("round-trip 10240", m == 10240);
    }
    check("slider position NULL rejects", lp_cache_slider_position(2048, nullptr) == 0);
    check("slider mb NULL rejects", lp_cache_slider_mb(0.5f, nullptr) == 0);

    /* ---- C10: clamp + streaming/downloads gates --------------- */
    std::printf("C10 clamp + streaming/downloads gates\n");
    check("clamp 0 -> 256", lp_cache_clamp_total_mb(0) == 256);
    check("clamp 100 -> 256", lp_cache_clamp_total_mb(100) == 256);
    check("clamp 256 -> 256", lp_cache_clamp_total_mb(256) == 256);
    check("clamp 2048 -> 2048", lp_cache_clamp_total_mb(2048) == 2048);
    check("clamp 102400 -> 102400", lp_cache_clamp_total_mb(102400) == 102400);
    check("clamp 200000 -> 102400", lp_cache_clamp_total_mb(200000) == 102400);
    check("streaming active when enabled + limit", lp_cache_streaming_cache_active(1, LP_CACHE_BYTES_PER_MIB) == 1);
    check("streaming inactive at limit 0", lp_cache_streaming_cache_active(1, 0) == 0);
    check("streaming inactive when disabled", lp_cache_streaming_cache_active(0, LP_CACHE_BYTES_PER_MIB) == 0);
    check("streaming inactive at negative limit", lp_cache_streaming_cache_active(1, -5) == 0);
    {
        int64_t http = -1, coil = -1;
        check("split 3 MiB -> 1 MiB each", lp_cache_download_split(3 * LP_CACHE_BYTES_PER_MIB, &http, &coil) == LP_OK && http == LP_CACHE_BYTES_PER_MIB && coil == LP_CACHE_BYTES_PER_MIB);
        check("split 0 -> 0 each", lp_cache_download_split(0, &http, &coil) == LP_OK && http == 0 && coil == 0);
        check("split 2 MiB truncates to 699050", lp_cache_download_split(2 * LP_CACHE_BYTES_PER_MIB, &http, &coil) == LP_OK && http == 699050 && coil == 699050);
        check("split 6 MiB -> 2 MiB each", lp_cache_download_split(6 * LP_CACHE_BYTES_PER_MIB, &http, &coil) == LP_OK && http == 2 * LP_CACHE_BYTES_PER_MIB && coil == 2 * LP_CACHE_BYTES_PER_MIB);
        check("split negative rejects", lp_cache_download_split(-1, &http, &coil) == LP_INVALID_ARGUMENT);
    }
    check("download cache active at 3 MiB", lp_cache_download_cache_active(1, 3 * LP_CACHE_BYTES_PER_MIB) == 1);
    check("download cache inactive at 2 MiB", lp_cache_download_cache_active(1, 2 * LP_CACHE_BYTES_PER_MIB) == 0);
    check("download cache inactive when disabled", lp_cache_download_cache_active(0, 3 * LP_CACHE_BYTES_PER_MIB) == 0);
    check("download cache inactive at 0", lp_cache_download_cache_active(1, 0) == 0);

    /* ---- C11: session verbs fail honestly --------------------- */
    std::printf("C11 session verbs\n");
    {
        LpCacheOverview ov;
        ov.total_bytes_used = -77;
        check("overview NOT_LINKED + untouched", lp_cache_overview(&ov) == LP_NOT_LINKED && ov.total_bytes_used == -77);
    }
    check("set_total_limit NOT_LINKED", lp_cache_set_total_limit_mb(2048) == LP_NOT_LINKED);
    check("set_bucket_enabled NOT_LINKED", lp_cache_set_bucket_enabled(LP_CACHE_BUCKET_TEXTURES, 0) == LP_NOT_LINKED);
    check("clear_bucket NOT_LINKED", lp_cache_clear_bucket(LP_CACHE_BUCKET_SOUNDS) == LP_NOT_LINKED);
    check("clear_all NOT_LINKED", lp_cache_clear_all() == LP_NOT_LINKED);
    check("configure_location NOT_LINKED", lp_cache_configure_location("/home/u/.cache/linkpoint", 1) == LP_NOT_LINKED);
    check("controller_reconfigure NOT_LINKED", lp_cache_controller_reconfigure("/home/u/.cache/linkpoint", 512 * LP_CACHE_BYTES_PER_MIB, 512 * LP_CACHE_BYTES_PER_MIB, 1, 1) == LP_NOT_LINKED);
    {
        int64_t out = -77;
        check("streaming_bytes_used NOT_LINKED + untouched", lp_cache_streaming_bytes_used(&out) == LP_NOT_LINKED && out == -77);
        check("downloads_bytes_used NOT_LINKED", lp_cache_downloads_bytes_used(&out) == LP_NOT_LINKED);
    }
    check("clear_streaming NOT_LINKED", lp_cache_clear_streaming() == LP_NOT_LINKED);
    check("clear_downloads NOT_LINKED", lp_cache_clear_downloads() == LP_NOT_LINKED);
    check("hashed_file_name NOT_LINKED (no SHA-256 in stub)", lp_cache_hashed_file_name("sound_x", big, sizeof(big)) == LP_NOT_LINKED);

    std::printf("cycle75: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
