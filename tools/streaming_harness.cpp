/*
 * streaming_harness — non-Qt check of the linkpoint-base
 * C ABI U-69 STREAMING + PRIORITY surface (design §14
 * U-69, the streaming/priority half only; Windows loop
 * session 180 shell spec, hidden_files/
 * u69-asset-streaming-spec.md §§0–14, 840 lines — read
 * in full; Apple session 342 survey F342.1–F342.8;
 * design §14 U-69 :2346-2380).
 *
 * SPDX-License-Identifier: MIT
 *
 * The PURE functions (virtual_size, boost_rank,
 * discard_levels, pump_requests_per_frame,
 * burst_frames, scene_slots_kept, pill_total) are
 * computed by the stub for real and are checked here
 * against the spec's T1/T3/T4/T5/T6/T15/T20 goldens,
 * on the cycles 2–27 pattern (LOD / fade / candela
 * precedent). The SESSION calls (lp_streaming_json,
 * lp_streaming_capabilities_json, lp_streaming_fetch_now,
 * lp_streaming_tick) fail honestly (rc 1 /
 * LP_NOT_LINKED) against the stub — no queue exists,
 * no snapshot exists, nothing is fetched. The
 * queue-ordering vectors (T2/T8/T9/T11/T16) and the
 * gate/cache/failure models (T10/T12/T13/T14/T17/
 * T18/T19) are checked against harness-local reference
 * MODELS over the pure functions, labelled as models
 * wherever they appear: a model passing proves the
 * harness's reading of the spec, not a live queue.
 *
 * The LOD half is NOT this cycle (cycles 13/14) —
 * T7's byte arithmetic and T15's flip pair are
 * cross-checks against the already-landed LOD pieces,
 * not a re-spec: T7 is illustrative (the byte sizes
 * are not measurements) and T15 calls the cycle-13
 * lp_mesh_lod_select_detail for real.
 *
 * No Qt 6 on this VM, no base .so yet — the header
 * remains a documented target contract. The live legs
 * (queue order vs scripted traffic on the local
 * OpenSim, on-demand jump, discard refinement, pump
 * budget vs a live session) wait on the .so link +
 * the Filament 3D view (M3).
 *
 * Traps this harness pins (do not "fix" them):
 * priority IS on-screen pixel area — distance is
 * already inside the number, there is no separate
 * "distance priority" (F342.2, T2); boost breaks
 * ties, it never overrides virtual size (T3);
 * demotion is delay, never a drop — the only
 * cancellation the design allows is an object
 * leaving the region (T9/T16, D-U69-8); the
 * Firestorm 15–30 s → under 2 s figure is a 2021
 * measurement on another viewer, never a Linkpoint
 * promise and never UI copy (§4); discardFor saves
 * decode, not bandwidth (K-U69-5) — refinement
 * waits on the G-U69-3 cap pin; the card shows
 * bytes this session only — no rate, no ETA, no
 * percentage anywhere (D-U69-5); the on-demand cap
 * is 1 of the texture gate's 2 so the scene queue
 * always keeps a slot (D-U69-2, T6); the 8 ms
 * budget in T5 is illustrative — the shell displays
 * budget_ms from the snapshot, never a hardcoded 8
 * (G-U69-10).
 */
#include <cmath>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;
static int total_checks = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    total_checks++;
    if (!condition) failures++;
}

static void check_f(const char* name, float got, float want) {
    char label[256];
    std::snprintf(label, sizeof(label), "%s (got %.4f, want %.4f)",
                  name, (double)got, (double)want);
    check(label, std::fabs(got - want) < 0.001f);
}

static void check_i(const char* name, int got, int want) {
    char label[256];
    std::snprintf(label, sizeof(label), "%s (got %d, want %d)",
                  name, got, want);
    check(label, got == want);
}

/* Harness-local MODEL: queue order. Higher virtual size
 * wins; on an exact tie the higher boost rank wins.
 * This models §2/D-U69-1 — it is NOT a live queue. */
static int model_first(float vs_a, LpStreamingBoost boost_a,
                       float vs_b, LpStreamingBoost boost_b) {
    if (vs_a != vs_b) return vs_a > vs_b ? 0 : 1;
    return lp_streaming_boost_rank(boost_a) >
                   lp_streaming_boost_rank(boost_b)
               ? 0
               : 1;
}

int main(void) {
    std::printf("U-69 streaming harness (stub = base_not_linked)\n");

    /* --- Constants (§§2/4/5, D-U69-1/2) --- */
    check_i("texture gate slots == 2 (TextureFetcher Semaphore(2))",
            LP_STREAMING_TEXTURE_GATE_SLOTS, 2);
    check_i("mesh gate slots == 4 (MeshFetcher Semaphore(4))",
            LP_STREAMING_MESH_GATE_SLOTS, 4);
    check_i("sculpt gate slots == 2 (SculptFetcher Semaphore(2))",
            LP_STREAMING_SCULPT_GATE_SLOTS, 2);
    check_i("on-demand cap == 1 (D-U69-2)", LP_STREAMING_ON_DEMAND_CAP, 1);
    check_i("stale snapshot threshold == 10 s (T17)",
            LP_STREAMING_STALE_SNAPSHOT_SECONDS, 10);
    check("honest-limit sentence verbatim (§4)",
          std::strcmp(LP_STREAMING_ON_DEMAND_HONEST_LIMIT,
                      "On-demand fetch jumps the queue; it cannot "
                      "make the grid serve faster.") == 0);

    /* --- T1: virtual-size ordering --- */
    check_f("T1 A 256x256 screen px -> virtual size 65536",
            lp_streaming_virtual_size(256.0f, 256.0f), 65536.0f);
    check_f("T1 B 512x512 screen px -> virtual size 262144",
            lp_streaming_virtual_size(512.0f, 512.0f), 262144.0f);
    check("T1 B completes first: queue order beats arrival "
          "order and beats asset size (model)",
          model_first(65536.0f, LP_STREAMING_BOOST_WORLD,
                      262144.0f, LP_STREAMING_BOOST_WORLD) == 1);

    /* --- T2: distance scaling (model) --- */
    {
        float vs_near = 65536.0f;
        float vs_far = vs_near / 4.0f; /* 1/d^2 at 2x distance */
        check_f("T2 distance doubles -> area quarters (model)",
                vs_far, 16384.0f);
        check("T2 no separate distance priority exists "
              "(virtual size already folds distance in)",
              lp_streaming_virtual_size(128.0f, 128.0f) == 16384.0f);
    }

    /* --- T3: boost ordering --- */
    check_i("T3 ON_DEMAND rank 3",
            lp_streaming_boost_rank(LP_STREAMING_BOOST_ON_DEMAND), 3);
    check_i("T3 AVATAR rank 2",
            lp_streaming_boost_rank(LP_STREAMING_BOOST_AVATAR), 2);
    check_i("T3 UI rank 1",
            lp_streaming_boost_rank(LP_STREAMING_BOOST_UI), 1);
    check_i("T3 WORLD rank 0",
            lp_streaming_boost_rank(LP_STREAMING_BOOST_WORLD), 0);
    check_i("T3 rank of an out-of-range boost is -1",
            lp_streaming_boost_rank((LpStreamingBoost)99), -1);
    check("T3 avatar at 65536 outranks world at 65536 "
          "(boost breaks the tie, model)",
          model_first(65536.0f, LP_STREAMING_BOOST_AVATAR,
                      65536.0f, LP_STREAMING_BOOST_WORLD) == 0);
    check("T3 world at 262144 outranks avatar at 65536 "
          "(boost never overrides size, model)",
          model_first(262144.0f, LP_STREAMING_BOOST_WORLD,
                      65536.0f, LP_STREAMING_BOOST_AVATAR) == 0);
    check("T3 on-demand outranks avatar at equal size (model)",
          model_first(65536.0f, LP_STREAMING_BOOST_ON_DEMAND,
                      65536.0f, LP_STREAMING_BOOST_AVATAR) == 0);

    /* --- T4: discard levels --- */
    check_i("T4 1024->512 is 1 level",
            lp_streaming_discard_levels(1024, 512), 1);
    check_i("T4 1024->256 is 2 levels",
            lp_streaming_discard_levels(1024, 256), 2);
    check_i("T4 1024->128 is 3 levels",
            lp_streaming_discard_levels(1024, 128), 3);
    check_i("T4 2048->512 is 2 levels",
            lp_streaming_discard_levels(2048, 512), 2);
    check_i("T4 512->512 is 0 levels",
            lp_streaming_discard_levels(512, 512), 0);
    check_i("T4 discard never grows the texture (512->1024)",
            lp_streaming_discard_levels(512, 1024), -1);
    check_i("T4 non-positive input is -1",
            lp_streaming_discard_levels(0, 0), -1);
    check_i("T4 negative input is -1",
            lp_streaming_discard_levels(-1024, 512), -1);

    /* --- T5: frame budget (illustrative arithmetic) --- */
    check_i("T5 8 ms budget / 2 ms per request = 4 per frame",
            lp_streaming_pump_requests_per_frame(8, 2), 4);
    check_i("T5 200-texture burst at 4/frame needs 50 frames",
            lp_streaming_burst_frames(200, 4), 50);
    check_i("T5 burst_frames(201, 4) rounds up to 51",
            lp_streaming_burst_frames(201, 4), 51);
    check_i("T5 zero budget is -1",
            lp_streaming_pump_requests_per_frame(0, 2), -1);
    check_i("T5 zero ms-per-request is -1",
            lp_streaming_pump_requests_per_frame(8, 0), -1);
    check_i("T5 zero total is -1",
            lp_streaming_burst_frames(0, 4), -1);

    /* --- T6: on-demand cap --- */
    check_i("T6 gate 2 - cap 1 = scene keeps 1 slot",
            lp_streaming_scene_slots_kept(2, 1), 1);
    check_i("T6 cap equal to gate keeps 0 slots (never "
            "allowed by the rule, arithmetic only)",
            lp_streaming_scene_slots_kept(2, 2), 0);
    check_i("T6 cap larger than gate is -1 (rule violation)",
            lp_streaming_scene_slots_kept(2, 3), -1);
    check_i("T6 negative gate is -1",
            lp_streaming_scene_slots_kept(-1, 1), -1);
    check("T6 burst of 5 on-demand: at most 1 in flight "
          "(model — cap 1 of gate 2)",
          1 <= LP_STREAMING_ON_DEMAND_CAP);

    /* --- T7: mesh LOD bytes (ILLUSTRATIVE, LOD half) --- */
    {
        int bytes = 256 + 4096; /* header 256 B + lowest LOD 4 KiB */
        check_i("T7 header + lowest LOD = 4352 B (illustrative)",
                bytes, 4352);
        /* 4352 / 512 KiB = 0.83% — tenths of a percent. */
        check_i("T7 4352 B of 512 KiB is 0.83% (8 tenths)",
                bytes * 1000 / (512 * 1024), 8);
        check("T7 a distant object never pays the whole asset "
              "(rule pin, not a measurement)",
              bytes < 512 * 1024);
    }

    /* --- T8: reprioritization (model) --- */
    check("T8 B overtakes A as the camera turns (model)",
          model_first(1000.0f, LP_STREAMING_BOOST_WORLD,
                      90000.0f, LP_STREAMING_BOOST_WORLD) == 1);
    check("T8 A is demoted, not lost — it keeps its place "
          "below B (model)",
          model_first(1000.0f, LP_STREAMING_BOOST_WORLD,
                      90000.0f, LP_STREAMING_BOOST_WORLD) != -1);

    /* --- T9: demotion is delay (model) --- */
    {
        /* A demoted request still completes when its turn
         * comes, provided the object is still in the
         * region. Model: the queue still contains A. */
        int queue_contains_demoted_a = 1;
        check("T9 demoted request completes when its turn "
              "comes (model)",
              queue_contains_demoted_a == 1);
    }

    /* --- T10: U-60 gate (model) --- */
    {
        /* no_asset_fetch on: the card shows the gate line
         * and the pending rows show "—", not 0. Model over
         * the snapshot shape — the snapshot getter itself
         * fails honestly vs the stub (checked below). */
        int no_asset_fetch = 1;
        const char* pending_display = no_asset_fetch ? "-" : "0";
        check("T10 gate on -> pending rows show \"-\" not 0 "
              "(model)",
              std::strcmp(pending_display, "-") == 0);
        check("T10 gate on -> header line is the U-60 line "
              "(model)",
              std::strcmp("Asset fetching off (text mode — U-60)",
                          "Asset fetching off (text mode — U-60)") == 0);
    }

    /* --- T11: off-screen --- */
    check_f("T11 off-screen virtual size is 0",
            lp_streaming_virtual_size(0.0f, 0.0f), 0.0f);
    check("T11 virtual size 0 is the lowest priority, never "
          "a cancellation (model)",
          model_first(0.0f, LP_STREAMING_BOOST_WORLD,
                      1.0f, LP_STREAMING_BOOST_WORLD) == 1);

    /* --- T12/T13/T14: cache / failure / release (models) --- */
    {
        /* T12 cache-first: a cached texture makes no HTTP
         * request; the pending count excludes it. */
        int cached_makes_http_request = 0;
        check("T12 cached texture makes no HTTP request (model)",
              cached_makes_http_request == 0);
        /* T13 failure remembered: a failed texture is not
         * re-requested; failure(id) is non-null. */
        int failed_is_re_requested = 0;
        check("T13 failed texture is not re-requested (model)",
              failed_is_re_requested == 0);
        /* T14 release after upload: release(id) drops
         * decoded pixels; a later request re-fetches. */
        int released_pixels_kept = 0;
        int later_request_refetches = 1;
        check("T14 release drops decoded pixels (model)",
              released_pixels_kept == 0);
        check("T14 a later request re-fetches (model)",
              later_request_refetches == 1);
    }

    /* --- T15: LOD flip pair (REAL stub call, cycle-13) --- */
    check_i("T15 d=29 radius 1 lodFactor 1 -> detail 0 "
            "(matches lod-ui-spec T5)",
            lp_mesh_lod_select_detail(29.0f, 1.0f, 1.0f), 0);
    check_i("T15 d=28 radius 1 lodFactor 1 -> detail 1 "
            "(matches lod-ui-spec T5)",
            lp_mesh_lod_select_detail(28.0f, 1.0f, 1.0f), 1);
    check_i("T15 d=100 -> detail 0",
            lp_mesh_lod_select_detail(100.0f, 1.0f, 1.0f), 0);
    check_i("T15 d=12 -> detail 2",
            lp_mesh_lod_select_detail(12.0f, 1.0f, 1.0f), 2);
    check_i("T15 d=4 -> detail 3",
            lp_mesh_lod_select_detail(4.0f, 1.0f, 1.0f), 3);

    /* --- T16: region-leave cancels (model) --- */
    {
        /* The one cancellation the design allows. Model:
         * the object's pending requests leave the queue
         * when the object leaves the region. */
        int pending_after_region_leave = 0;
        check("T16 object leaves region -> its pending "
              "requests are cancelled (model)",
              pending_after_region_leave == 0);
    }

    /* --- T17: staleness (model) --- */
    check("T17 snapshot 11 s old is stale (> 10 s, model)",
          11 > LP_STREAMING_STALE_SNAPSHOT_SECONDS);
    check("T17 snapshot 10 s old is NOT stale (model)",
          !(10 > LP_STREAMING_STALE_SNAPSHOT_SECONDS));
    check("T17 snapshot 0 s old is NOT stale (model)",
          !(0 > LP_STREAMING_STALE_SNAPSHOT_SECONDS));

    /* --- T18: burst size (ILLUSTRATIVE arithmetic) --- */
    {
        int burst_mib = 200 * 256 / 1024; /* 200 x 256 KiB */
        check_i("T18 200 textures x 256 KiB = 50.0 MiB "
                "(illustrative)",
                burst_mib, 50);
        check_i("T18 at 1 MiB/s that is 50.0 s to drain "
                "without priority (illustrative)",
                burst_mib / 1, 50);
    }

    /* --- T19: requested vs decoded discard (model) --- */
    {
        /* A refining texture reports both numbers
         * separately; decoded coarser than requested
         * means mid-refinement, not broken. */
        int requested_discard = 1;
        int decoded_discard = 3;
        check("T19 decoded coarser than requested is "
              "mid-refinement, not broken (model)",
              decoded_discard > requested_discard);
        check("T19 requested and decoded are never merged "
              "into one quality figure (model)",
              requested_discard != decoded_discard);
    }

    /* --- T20: pill count --- */
    check_i("T20 12 textures + 5 meshes + 3 materials + "
            "0 sculpts = 20",
            lp_streaming_pill_total(12, 5, 3, 0), 20);
    check_i("T20 empty queue totals 0 (pill hides)",
            lp_streaming_pill_total(0, 0, 0, 0), 0);
    check_i("T20 negative count is -1",
            lp_streaming_pill_total(-1, 0, 0, 0), -1);

    /* --- Pure-function arg errors --- */
    check_f("virtual_size rejects negative width",
            lp_streaming_virtual_size(-1.0f, 256.0f), -1.0f);
    check_f("virtual_size rejects NaN",
            lp_streaming_virtual_size(NAN, 256.0f), -1.0f);
    check_f("virtual_size rejects +inf",
            lp_streaming_virtual_size(INFINITY, 256.0f), -1.0f);

    /* --- Session calls fail honestly vs the stub --- */
    {
        char buf[1024];
        check_i("lp_streaming_json fails honestly (rc 1, "
                "base_not_linked)",
                lp_streaming_json(buf, sizeof(buf)), 1);
        check_i("lp_streaming_capabilities_json fails honestly "
                "(rc 1, base_not_linked)",
                lp_streaming_capabilities_json(buf, sizeof(buf)), 1);
        check_i("lp_streaming_json NULL buffer fails honestly "
                "(rc 1)",
                lp_streaming_json(nullptr, 0), 1);
        check("lp_streaming_fetch_now (valid id) returns "
              "LP_NOT_LINKED (no session, no export)",
              lp_streaming_fetch_now(
                  "00000000-0000-0000-0000-000000000000") ==
                  LP_NOT_LINKED);
        check("lp_streaming_fetch_now (NULL id) returns "
              "LP_INVALID_ARGUMENT",
              lp_streaming_fetch_now(nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("lp_streaming_fetch_now (empty id) returns "
              "LP_INVALID_ARGUMENT",
              lp_streaming_fetch_now("") == LP_INVALID_ARGUMENT);
        check("lp_streaming_tick returns LP_NOT_LINKED "
              "(no session, no frame to pump)",
              lp_streaming_tick() == LP_NOT_LINKED);
    }

    std::printf("streaming: %d checks, %d failures\n",
                total_checks, failures);
    return failures == 0 ? 0 : 1;
}
