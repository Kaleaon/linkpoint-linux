/*
 * eviction_harness — non-Qt check of the linkpoint-base C ABI
 * GPU texture memory eviction surface (design §6).
 *
 * SPDX-License-Identifier: MIT
 *
 * Mirrors the Android trunk landing (Kaleaon/Linkpoint-Android
 * remote main 158606e0, sessions 231/232/233): core
 * image/TextureEviction.kt (DEFAULT_BUDGET_BYTES 256 MiB,
 * selectVictims oldest-first never-used-this-frame, gpuBytes
 * exact mip-chain sum) + the GpuTextures integration (frame
 * counter, lastUsed/bytes accounting, evictFor on upload,
 * textureCount/textureBytesUsed diagnostics).
 *
 * Calls the eviction surface against the labelled stub and
 * reports what it returns. Against the stub every call must
 * fail honestly (-1 / rc 1 / count -1) — that is the expected
 * result and proves the header, the LpTextureEntry struct and
 * the call shapes compile, link and run. The stub echoes
 * nothing, so no caller mistakes the stub for the core.
 *
 * Against the real linkpoint-base.so (once the base exports
 * the ABI) the same binary shape exercises the real policy;
 * each check below states what the real .so must return, taken
 * from the Android TextureEvictionTest 12/12 (the vectors are
 * reproduced here, not invented):
 *   gpu_bytes {64,16,4}            -> 84 (4x4 RGBA8 64 + 2x2 16 + 1x1 4)
 *   budget_for(vram 0, max 0)      -> 1024 (autodetect floor)
 *   budget_for(vram 4096, max 0)   -> 2048 (VRAM/2)
 *   budget_for(vram 4096, max 2048)-> 2048 (explicit budget wins)
 *   target_for(2048)               -> 1536 (min(1536, 1638.4) = 1536)
 *   target_for(1024)               -> 768  (floor)
 *   select_victims, entries (id, bytes, frame):
 *     under budget: (1,100,1),(2,100,2) incoming 100 budget 1000
 *       -> no victims
 *     exactly at budget: (1,400,1),(2,400,2) incoming 200 budget 1000
 *       -> no victims
 *     oldest first: (1,400,1),(2,400,5),(3,400,3) incoming 200 budget 1000
 *       -> [1]
 *     several oldest: (1,300,1),(2,300,2),(3,300,3),(4,300,4)
 *       incoming 300 budget 1000 -> [1,2]
 *     never used this frame: (1,400,1),(2,400,5),(3,400,3)
 *       incoming 200 budget 1000, used {1} -> [3]
 *     all used this frame: (1,400,1),(2,400,2) incoming 500
 *       budget 1000, used {1,2} -> no victims
 *     oversize incoming: (1,400,1),(2,400,2) incoming 2000
 *       budget 1000 -> [1,2] (still admitted)
 *     oversize, one used: same, used {1} -> [2]
 *     empty entries: incoming 100 budget 1000 -> no victims
 *     equal lastUsedFrame: (1,300,7),(2,300,7),(3,300,7)
 *       incoming 300 budget 600 -> [1,2] (insertion order)
 *   evict_for_upload(1 MiB)       -> 0 evicted (empty store)
 *   texture_count / texture_bytes_used on the empty store -> 0 / 0
 *   begin_frame                   -> 1 (first frame)
 *
 * Traps this harness pins (do not "fix" them): there is NO
 * discard-level / mip-shedding symbol — the viewer sheds mips
 * (scaleDown) where the trunk evicts whole textures, a
 * deliberate recorded deviation, not a missing call; the
 * budget default is 256 MiB (trunk), NOT the viewer's
 * autodetect formula (the formula lives in budget_for /
 * target_for, the eviction runs on the trunk default until a
 * Prefs key makes it tunable); last-used timestamps are NOT
 * eviction keys in the viewer — the trunk sorts by them
 * because whole-texture eviction has no virtual-size signal;
 * llviewertexturemanager.cpp does NOT exist; setCachedRawImage
 * does not exist at cf58687; no LOD symbol exists in this
 * contract (next chunk); no lazy-flush 30 s symbol exists
 * (follow-up).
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

static void make_entry(LpTextureEntry* e, int n, int64_t bytes,
                       int64_t frame) {
    std::snprintf(e->id, sizeof(e->id),
                  "00000000-0000-0000-0000-%012d", n);
    e->bytes = bytes;
    e->last_used_frame = frame;
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* ---- Default budget constant --------------------------------- */
    std::printf("LP_TEXTURE_EVICTION_DEFAULT_BUDGET_BYTES: %lld\n",
                (long long)LP_TEXTURE_EVICTION_DEFAULT_BUDGET_BYTES);
    check("default budget is 256 MiB (trunk, not a viewer value)",
          LP_TEXTURE_EVICTION_DEFAULT_BUDGET_BYTES ==
              256LL * 1024 * 1024);
    check("viewer min budget floor is 768 MB",
          LP_TEXTURE_EVICTION_VIEWER_MIN_BUDGET_MB == 768);
    check("max uploads per frame is 2 (GpuTextures gate)",
          LP_TEXTURE_EVICTION_MAX_UPLOADS_PER_FRAME == 2);

    /* ---- lp_texture_eviction_gpu_bytes --------------------------- */
    /* 4x4 RGBA8 base (64) + 2x2 (16) + 1x1 (4) = 84 against the
     * real .so; -1 against the stub (no data). */
    int64_t levels[] = {64, 16, 4};
    int64_t b = lp_texture_eviction_gpu_bytes(levels, 3);
    std::printf("gpu_bytes{64,16,4}: %lld "
                "(expect -1 vs stub; real .so: 84)\n", (long long)b);
    check("gpu_bytes{64,16,4} is -1 vs stub", b == -1);
    check("gpu_bytes NULL sizes is -1",
          lp_texture_eviction_gpu_bytes(nullptr, 3) == -1);
    check("gpu_bytes negative count is -1",
          lp_texture_eviction_gpu_bytes(levels, -1) == -1);

    /* ---- lp_texture_eviction_budget_for -------------------------- */
    /* Viewer formula: max==0 -> max(1024, VRAM/2), else max.
     * Real .so: (0,0)->1024, (4096,0)->2048, (4096,2048)->2048. */
    std::printf("budget_for(0,0): %lld (real .so: 1024)\n",
                (long long)lp_texture_eviction_budget_for(0, 0));
    check("budget_for(0,0) is -1 vs stub",
          lp_texture_eviction_budget_for(0, 0) == -1);
    check("budget_for(4096,0) is -1 vs stub",
          lp_texture_eviction_budget_for(4096, 0) == -1);
    check("budget_for(4096,2048) is -1 vs stub",
          lp_texture_eviction_budget_for(4096, 2048) == -1);
    check("budget_for(-1,0) is -1",
          lp_texture_eviction_budget_for(-1, 0) == -1);

    /* ---- lp_texture_eviction_target_for -------------------------- */
    /* Viewer formula: max(min(budget-512, budget*0.8), 768).
     * Real .so: target_for(2048)->1536, target_for(1024)->768. */
    std::printf("target_for(2048): %lld (real .so: 1536)\n",
                (long long)lp_texture_eviction_target_for(2048));
    check("target_for(2048) is -1 vs stub",
          lp_texture_eviction_target_for(2048) == -1);
    check("target_for(1024) is -1 vs stub",
          lp_texture_eviction_target_for(1024) == -1);
    check("target_for(0) is -1",
          lp_texture_eviction_target_for(0) == -1);

    /* ---- lp_texture_eviction_select_victims ---------------------- */
    /* The eight Android selectVictims vectors, run against the
     * stub: every call must return rc 1 with out_count 0. The
     * comment on each vector states the real .so's victims. */
    struct VictimCase {
        const char* name;
        LpTextureEntry entries[4];
        int32_t count;
        int64_t incoming;
        int64_t budget;
        const char* used[2];
        int32_t used_count;
        const char* real_victims;
    };
    VictimCase cases[8];
    std::memset(cases, 0, sizeof(cases));

    cases[0].name = "under budget evicts nothing";
    make_entry(&cases[0].entries[0], 1, 100, 1);
    make_entry(&cases[0].entries[1], 2, 100, 2);
    cases[0].count = 2; cases[0].incoming = 100; cases[0].budget = 1000;
    cases[0].real_victims = "none";

    cases[1].name = "exactly at budget evicts nothing";
    make_entry(&cases[1].entries[0], 1, 400, 1);
    make_entry(&cases[1].entries[1], 2, 400, 2);
    cases[1].count = 2; cases[1].incoming = 200; cases[1].budget = 1000;
    cases[1].real_victims = "none";

    cases[2].name = "evicts oldest first until under budget";
    make_entry(&cases[2].entries[0], 1, 400, 1);
    make_entry(&cases[2].entries[1], 2, 400, 5);
    make_entry(&cases[2].entries[2], 3, 400, 3);
    cases[2].count = 3; cases[2].incoming = 200; cases[2].budget = 1000;
    cases[2].real_victims = "[1]";

    cases[3].name = "evicts several oldest in order";
    make_entry(&cases[3].entries[0], 1, 300, 1);
    make_entry(&cases[3].entries[1], 2, 300, 2);
    make_entry(&cases[3].entries[2], 3, 300, 3);
    make_entry(&cases[3].entries[3], 4, 300, 4);
    cases[3].count = 4; cases[3].incoming = 300; cases[3].budget = 1000;
    cases[3].real_victims = "[1,2]";

    cases[4].name = "never evicts used this frame";
    make_entry(&cases[4].entries[0], 1, 400, 1);
    make_entry(&cases[4].entries[1], 2, 400, 5);
    make_entry(&cases[4].entries[2], 3, 400, 3);
    cases[4].count = 3; cases[4].incoming = 200; cases[4].budget = 1000;
    cases[4].used[0] = cases[4].entries[0].id;
    cases[4].used_count = 1;
    cases[4].real_victims = "[3]";

    cases[5].name = "all used this frame means nothing can be evicted";
    make_entry(&cases[5].entries[0], 1, 400, 1);
    make_entry(&cases[5].entries[1], 2, 400, 2);
    cases[5].count = 2; cases[5].incoming = 500; cases[5].budget = 1000;
    cases[5].used[0] = cases[5].entries[0].id;
    cases[5].used[1] = cases[5].entries[1].id;
    cases[5].used_count = 2;
    cases[5].real_victims = "none";

    cases[6].name = "oversize incoming still admitted after evicting all";
    make_entry(&cases[6].entries[0], 1, 400, 1);
    make_entry(&cases[6].entries[1], 2, 400, 2);
    cases[6].count = 2; cases[6].incoming = 2000; cases[6].budget = 1000;
    cases[6].real_victims = "[1,2]";

    cases[7].name = "equal lastUsedFrame keeps insertion order";
    make_entry(&cases[7].entries[0], 1, 300, 7);
    make_entry(&cases[7].entries[1], 2, 300, 7);
    make_entry(&cases[7].entries[2], 3, 300, 7);
    cases[7].count = 3; cases[7].incoming = 300; cases[7].budget = 600;
    cases[7].real_victims = "[1,2]";

    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        char victims[4][37];
        int32_t out_count = -1;
        int32_t rc = lp_texture_eviction_select_victims(
            cases[i].entries, cases[i].count, cases[i].incoming,
            cases[i].budget, cases[i].used, cases[i].used_count,
            victims, 4, &out_count);
        std::printf("select_victims(%s): rc=%d out_count=%d "
                    "(expect rc 1, 0 vs stub; real .so: %s)\n",
                    cases[i].name, rc, out_count,
                    cases[i].real_victims);
        char name[160];
        std::snprintf(name, sizeof(name),
                      "select_victims(%s) fails honestly vs stub",
                      cases[i].name);
        check(name, rc != 0 && out_count == 0);
    }

    /* Empty entries: nothing to evict, and the stub still fails
     * honestly (real .so returns rc 0, out_count 0). */
    {
        char victims[1][37];
        int32_t out_count = -1;
        int32_t rc = lp_texture_eviction_select_victims(
            nullptr, 0, 100, 1000, nullptr, 0, victims, 1, &out_count);
        std::printf("select_victims(empty): rc=%d out_count=%d "
                    "(real .so: rc 0, 0)\n", rc, out_count);
        check("select_victims(empty) fails honestly vs stub",
              rc != 0 && out_count == 0);
    }

    /* ---- Store: frame tick, upload accounting, eviction, diagnostics */
    /* Real .so on the empty store: begin_frame -> 1,
     * evict_for_upload(1 MiB) -> 0, texture_count -> 0,
     * texture_bytes_used -> 0, note_upload / mark_used -> 0. */
    int64_t frame = lp_texture_eviction_begin_frame();
    std::printf("begin_frame: %lld (real .so: 1)\n", (long long)frame);
    check("begin_frame is -1 vs stub", frame == -1);
    check("note_upload fails honestly vs stub",
          lp_texture_eviction_note_upload(
              "00000000-0000-0000-0000-000000000001", 84) != 0);
    check("mark_used fails honestly vs stub",
          lp_texture_eviction_mark_used(
              "00000000-0000-0000-0000-000000000001") != 0);
    int evicted = lp_texture_eviction_evict_for_upload(1024 * 1024);
    std::printf("evict_for_upload(1 MiB): %d (real .so: 0)\n", evicted);
    check("evict_for_upload is -1 vs stub", evicted == -1);
    int count = lp_texture_count();
    std::printf("texture_count: %d (real .so: 0)\n", count);
    check("texture_count is -1 vs stub", count == -1);
    int64_t used = lp_texture_bytes_used();
    std::printf("texture_bytes_used: %lld (real .so: 0)\n",
                (long long)used);
    check("texture_bytes_used is -1 vs stub", used == -1);

    std::printf("Eviction surface: base_not_linked (stub) — "
                "header/struct/call shapes proven, no live eviction claimed\n");
    if (failures != 0) {
        std::printf("eviction_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    std::printf("eviction_harness: all stub checks passed\n");
    return 0;
}
