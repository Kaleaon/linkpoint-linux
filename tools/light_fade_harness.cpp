/*
 * light_fade_harness — non-Qt check of the linkpoint-base C ABI
 * punctual-light fade hysteresis surface (E-3, design §6,
 * LIGHT_FADE_TIME = 0.2 s).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_light_fade_* declaration in
 * include/linkpoint_base.h against the labelled stub and reports
 * what each returns. The fade model is pinned from official
 * viewer main (lllightconstants.h:32 LIGHT_FADE_TIME = 0.2f;
 * pipeline.cpp blob 686638a0 calcNearbyLights :5565 +
 * setupHWLights fade :5876-5892; pipeline.h blob c0513063 Light
 * struct :836-859) and first implemented in any Linkpoint shell
 * by iOS NearbyLightFader (Linkpoint/LightFade.swift, Apple
 * cycle 6; vectors V1-V6 in docs/E3-PUNCTUAL-LIGHTS-IOS.md,
 * verified by transliteration). This harness ports those
 * vectors to the Linux C ABI.
 *
 * Against the stub every stateful call must report
 * base_not_linked — that is the expected result and proves the
 * header, the request shapes and the link all work. The ONE
 * exception is lp_light_fade_visibility: it is pure math (no
 * base state), so the stub computes it, and the harness checks
 * the V1-V3 numbers against it. A caller that mistakes the
 * stub's visibility numbers for a live fade is still wrong
 * about every light: no fade set exists, so no light ever
 * reaches the renderer through this surface.
 *
 * Against the real linkpoint-base.so (once the base exports
 * the ABI) the same binary shape exercises the real surface;
 * run it then after a login against the local OpenSim
 * (http://127.0.0.1:9000/) with scripted ObjectUpdate traffic
 * carrying PARAMS_LIGHT (0x20) / PARAMS_LIGHT_IMAGE (0x40)
 * ExtraParams, checking the vectors below frame by frame
 * (dt = 1/60, camera at origin, farClip 512 deferred unless
 * noted, light radius 10 / intensity 1):
 *   V1 fade-in: one light at x=15 (distance 5). Frame 1: not
 *     shown (visibility 0). Frame 2: 0.0833. Frame 12: 0.9167.
 *     Frame 13: 1.0 — fully visible 12 frames after arrival.
 *   V2 fade-out: light fully visible, then moves to x=600.
 *     Frame 1 out of range: visibility 0.9995 (fade -0.0001).
 *     Frame 12: 0.0828. Frame 13: dropped (fade -0.2001 <=
 *     -0.2). Twelve fading frames, dropped on the thirteenth.
 *   V3 reversal preserves visibility: a light at fade 0.15
 *     (visibility 0.75) leaving range flips to fade -0.05 —
 *     visibility 1 + (-0.05/0.2) = 0.75, unchanged, now
 *     falling. (The iOS check run confirms the mechanism at
 *     fade 0.1667 -> visibility 0.8333 preserved.)
 *   V4 non-deferred replacement: 6 settled lights (distances
 *     10..60), a 7th arrives at distance 15. Frame 1: the 7th
 *     is NOT inserted; the farthest (distance 60) is marked to
 *     fade out (fade -0.0001). Frames 2-12: the old 6 still
 *     shown, the 7th waiting. Frame 13: the farthest drops,
 *     the 7th joins at fade 0 (not shown — visibility 0).
 *     Frame 14: the 7th shown, closest first (visibility
 *     0.0833). First visible frame is 13 frames after arrival;
 *     full brightness 12 frames after that. The ~0.4 s swap
 *     IS the hysteresis — do not "fix" it into an instant
 *     replacement.
 *   V5 selected light at x=600 stays: distance 0, fades in
 *     and never fades out (fully visible after 13 frames).
 *   V6 intensity gate: a settled light dimmed to intensity
 *     0.0005 fades out exactly like an out-of-range light
 *     (first dim frame visibility 0.9995).
 * OpenSim sends no PARAMS_LIGHT in normal traffic, so the
 * live leg needs scripted traffic.
 *
 * Traps this harness pins (do not "fix" them): fade is a TIME
 * in seconds, not 0...1; a newcomer waits ~0.4 s for the
 * farthest to fade out (non-deferred swap); localLightCount
 * below 1 CLEARS the set in this contract (deliberate
 * deviation from the viewer's stale set — turning lights off
 * must turn them off, not freeze them); the stored fade may
 * overshoot 0.2 by one frame interval (no visible effect).
 */
#include <cmath>
#include <cstdint>
#include <cstdio>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

/* Absolute tolerance for the visibility numbers (float math). */
static int near(float got, float want) {
    return std::fabs(got - want) < 0.001f;
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());
    std::printf("LP_LIGHT_FADE_TIME: %.2f (expect 0.20)\n",
                static_cast<double>(LP_LIGHT_FADE_TIME));
    check("LIGHT_FADE_TIME is 0.2 s",
          LP_LIGHT_FADE_TIME == 0.2f);
    check("fade start-out flip is -0.0001",
          LP_LIGHT_FADE_START_OUT == -0.0001f);

    /* ---- lp_light_fade_visibility (pure — computed by stub) ----- */
    /* V1 fade-in numbers: fade 0 -> 0; one frame (1/60) -> 0.0833;
     * eleven frames -> 0.9167; 0.2 -> 1.0. */
    float v = lp_light_fade_visibility(0.0f);
    std::printf("visibility(0.0) = %.4f (V1 frame 1: 0)\n",
                static_cast<double>(v));
    check("V1: visibility(0) == 0", v == 0.0f);
    v = lp_light_fade_visibility(1.0f / 60.0f);
    std::printf("visibility(1/60) = %.4f (V1 frame 2: 0.0833)\n",
                static_cast<double>(v));
    check("V1: visibility(1/60) == 0.0833", near(v, 0.0833f));
    v = lp_light_fade_visibility(11.0f / 60.0f);
    std::printf("visibility(11/60) = %.4f (V1 frame 12: 0.9167)\n",
                static_cast<double>(v));
    check("V1: visibility(11/60) == 0.9167", near(v, 0.9167f));
    v = lp_light_fade_visibility(0.2f);
    std::printf("visibility(0.2) = %.4f (V1 frame 13: 1.0)\n",
                static_cast<double>(v));
    check("V1: visibility(0.2) == 1.0", v == 1.0f);
    /* Overshoot clamps: fade past 0.2 stays fully visible. */
    v = lp_light_fade_visibility(0.2167f);
    std::printf("visibility(0.2167) = %.4f (overshoot: 1.0)\n",
                static_cast<double>(v));
    check("overshoot past 0.2 clamps to 1.0", v == 1.0f);
    v = lp_light_fade_visibility(0.3f);
    check("visibility(0.3) clamps to 1.0", v == 1.0f);

    /* V2 fade-out numbers: -0.0001 -> 0.9995; -0.1834 -> 0.0828;
     * -0.2 -> 0 (drop boundary). */
    v = lp_light_fade_visibility(-0.0001f);
    std::printf("visibility(-0.0001) = %.4f (V2 frame 1: 0.9995)\n",
                static_cast<double>(v));
    check("V2: visibility(-0.0001) == 0.9995", near(v, 0.9995f));
    v = lp_light_fade_visibility(-0.1834f);
    std::printf("visibility(-0.1834) = %.4f (V2 frame 12: 0.0828)\n",
                static_cast<double>(v));
    check("V2: visibility(-0.1834) == 0.0828", near(v, 0.0828f));
    v = lp_light_fade_visibility(-0.2f);
    std::printf("visibility(-0.2) = %.4f (drop boundary: 0)\n",
                static_cast<double>(v));
    check("visibility(-0.2) == 0", v == 0.0f);
    v = lp_light_fade_visibility(-0.3f);
    check("visibility(-0.3) clamps to 0", v == 0.0f);

    /* V3 reversal preserves visibility: 0.15 in == -0.05 out. */
    float v_in = lp_light_fade_visibility(0.15f);
    float v_out = lp_light_fade_visibility(-0.05f);
    std::printf("visibility(0.15) = %.4f, visibility(-0.05) = %.4f "
                "(V3: both 0.75)\n",
                static_cast<double>(v_in), static_cast<double>(v_out));
    check("V3: visibility(0.15) == 0.75", near(v_in, 0.75f));
    check("V3: visibility(-0.05) == 0.75", near(v_out, 0.75f));
    check("V3: reversal preserves visibility", near(v_in, v_out));

    /* ---- lp_light_fade_create (stateful — fails vs stub) -------- */
    LpLightFadeSet* set = lp_light_fade_create();
    std::printf("lp_light_fade_create: %s (expect NULL vs stub)\n",
                set == nullptr ? "NULL" : "non-NULL");
    check("create returns NULL vs stub", set == nullptr);

    /* count / fade_for on the NULL set fail honestly. */
    int rc = lp_light_fade_count(set);
    std::printf("lp_light_fade_count(NULL): rc=%d (expect -1)\n", rc);
    check("count is -1 vs stub", rc == -1);
    LpLightFadeEntry entry{};
    entry.fade = -9.0f;
    rc = lp_light_fade_for(set, 101, &entry);
    std::printf("lp_light_fade_for(NULL, 101): rc=%d fade=%.2f "
                "(expect rc 1, fade untouched)\n",
                rc, static_cast<double>(entry.fade));
    check("fade_for fails vs stub", rc != 0);
    check("fade_for leaves the out value untouched", entry.fade == -9.0f);

    /* reset / forget / destroy on NULL are no-ops (must not crash). */
    lp_light_fade_reset(set);
    lp_light_fade_forget(set, 101);
    lp_light_fade_destroy(set);
    check("reset/forget/destroy on NULL do not crash", 1);

    /* ---- lp_light_fade_update / tick / nearby ------------------- */
    /* One candidate, chosen so the real-.so V1 rule is pinned by
     * the request shape: a bright light 5 m from the camera (the
     * V1 light at x=15, camera at origin, radius 10). Against
     * the stub every call fails and writes nothing; against the
     * real .so frame 1 must show nothing (visibility 0), frame
     * 2 must show it at 0.0833, frame 13 at 1.0. */
    LpLightCandidate cands[1] = {};
    cands[0].local_id = 101;
    cands[0].position[0] = 15.0f;
    cands[0].position[1] = 0.0f;
    cands[0].position[2] = 0.0f;
    cands[0].params.color_r = 1.0f;
    cands[0].params.color_g = 1.0f;
    cands[0].params.color_b = 1.0f;
    cands[0].params.intensity = 1.0f;
    cands[0].params.radius = 10.0f;
    cands[0].params.falloff = 0.75f;
    cands[0].params.cutoff = 0.0f;

    float camera[3] = {0.0f, 0.0f, 0.0f};
    LpFadedNearbyLight shown[8] = {};
    int32_t out_count = -1;

    rc = lp_light_fade_update(set, cands, 1, camera, 512.0f, 1,
                              LP_LIGHT_LOCAL_COUNT_DEFAULT);
    std::printf("lp_light_fade_update: rc=%d (expect 1 vs stub)\n", rc);
    check("update rc is failure vs stub", rc != 0);

    rc = lp_light_fade_tick(set, 1.0f / 60.0f, shown, 8, &out_count);
    std::printf("lp_light_fade_tick: rc=%d out_count=%d "
                "(expect rc 1, count 0 vs stub)\n", rc, out_count);
    check("tick rc is failure vs stub", rc != 0);
    check("tick writes no lights vs stub", out_count == 0);

    out_count = -1;
    rc = lp_light_fade_nearby(set, cands, 1, camera, 512.0f, 1,
                              1.0f / 60.0f,
                              LP_LIGHT_LOCAL_COUNT_DEFAULT,
                              shown, 8, &out_count);
    std::printf("lp_light_fade_nearby (deferred): rc=%d out_count=%d "
                "(expect rc 1, count 0 vs stub)\n", rc, out_count);
    check("nearby rc is failure vs stub", rc != 0);
    check("nearby writes no lights vs stub", out_count == 0);

    /* Non-deferred mode, same candidate: the stub still fails
     * honestly; the real .so applies the 6-cap + the V4 swap
     * rule (a closer newcomer marks the farthest to fade out
     * and waits ~0.4 s — never an instant replacement). */
    out_count = -1;
    rc = lp_light_fade_nearby(set, cands, 1, camera, 256.0f, 0,
                              1.0f / 60.0f,
                              LP_LIGHT_LOCAL_COUNT_DEFAULT,
                              shown, 8, &out_count);
    std::printf("lp_light_fade_nearby (non-deferred): rc=%d out_count=%d "
                "(expect rc 1, count 0 vs stub)\n", rc, out_count);
    check("non-deferred nearby rc is failure vs stub", rc != 0);
    check("non-deferred nearby writes no lights vs stub",
          out_count == 0);

    /* localLightCount below 1: this contract CLEARS the set and
     * returns no lights — the deliberate deviation from the
     * viewer's stale set (turning lights off must turn them
     * off, not freeze them). The stub fails the same way; the
     * real .so must return rc 0 with out_count 0 AND an empty
     * set (lp_light_fade_count == 0 after the call). */
    out_count = -1;
    rc = lp_light_fade_nearby(set, cands, 1, camera, 512.0f, 1,
                              1.0f / 60.0f, 0,
                              shown, 8, &out_count);
    std::printf("lp_light_fade_nearby (count 0): rc=%d out_count=%d "
                "(expect rc 1, count 0 vs stub; real .so: rc 0, "
                "count 0, set cleared)\n", rc, out_count);
    check("zero local_light_count nearby fails vs stub", rc != 0);
    check("zero local_light_count writes no lights", out_count == 0);

    std::printf("E-3 fade surface: base_not_linked (stub) — "
                "header/request shape proven, no live link claimed\n");
    std::printf("  (V4 swap, V5 selected-light, V6 intensity-gate "
                "are real-.so checks, recorded in the header comment "
                "above; the stub has no fade set to run them on)\n");
    if (failures != 0) {
        std::printf("light_fade_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    std::printf("light_fade_harness: all stub checks passed\n");
    return 0;
}
