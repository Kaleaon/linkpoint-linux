/*
 * adaptive_quality_harness — non-Qt check of the linkpoint-base C ABI
 * adaptive-quality (DeltaFPS) contract (be19cf5b slice 5,
 * mirror cycle 142; linkpoint-pc remote main be19cf5b, local twin
 * c257520, tree ac5a4e02; PcRenderOptimization.kt +85 lines +
 * View3DPanel.kt onFpsSample hook (+3) + SelfTest.kt runPass2Checks
 * V-P2 adaptive-quality vectors + AppConfig.kt
 * adaptiveQualityEnabled (+4) + Main.kt arm/apply wiring).
 *
 * SPDX-License-Identifier: MIT
 *
 * ONLY slice 5 of the 13-file be19cf5b bundle: O7-a slice 1
 * (cycle 138), chat modernisation (cycle 139), inventory
 * favourites (cycle 140) and minimap rings/wedge (cycle 141)
 * are NOT re-tested here; font scaling (slice 6) and the O4
 * panels (slice 7) are NOT in this harness.
 *
 * The controller + preset ladder + sampler rule are pure
 * shell-side math computed FOR REAL by the stub — no session
 * verb exists in this section, so nothing here reports
 * base_not_linked. No live leg is claimed: the base has NO
 * exported C ABI yet (no @CName exports, no `.so`), there is
 * no Qt 6 on this VM, and the header remains a documented
 * target contract the base-side export must satisfy. The FPS
 * sampler stays UNWIRED until the Filament 3D view exists —
 * the controller takes fps as an input; no symbol here
 * invents a frame rate. The live legs (L-AQ-1–L-AQ-4 in
 * docs/ADAPTIVE-QUALITY-PARAMETERS.md) wait on the `.so`
 * link + a live session on the local OpenSim.
 *
 * Traps this harness pins (do not "fix" them): the middle
 * band (24..55 fps inclusive) clears BOTH counters — fps
 * exactly 24 and exactly 55 are "holding", never a step;
 * fps <= 0 is "no sample" and moves NO counter (not even
 * samples-since-change); counters keep growing DURING the
 * cooldown, so after a drop the next eligible sample drops
 * again at once (drops land at samples 6/16/26, restores
 * at 20/40 — hand-traced from the PC evaluate code, NOT
 * 6/21/36 or 20/49); a step down never goes below level 0
 * and a restore never goes above the ceiling; a manual
 * preset re-pins ceiling AND current and re-arms the
 * cooldown; byKey is case-insensitive and falls back to
 * RECOMMENDED (MID, level 2) for an unknown key; the
 * enabled flag defaults OFF — the user's preset is never
 * changed silently until they opt in; there is NO VRAM
 * counter anywhere (the preset ladder IS the texture/VRAM
 * discipline); the shout-ring question (K-MM-R1) is resolved
 * in the minimap section (100 m, cycle 146) and is unrelated
 * here.
 *
 * NOTE on the check count: this harness counts checks live
 * (the `checks` counter, printed at the end) instead of a
 * hardcoded literal — the hardcoded-literal form miscounted
 * twice in prior cycles, and a live counter cannot drift
 * from the checks actually run.
 */
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int feq(float a, float b) {
    float d = a - b;
    if (d < 0.0f) d = -d;
    return d < 0.001f ? 1 : 0;
}

int main() {
    LpAdaptiveQualityDecision d{};
    LpAdaptiveQualityPreset p{};
    int rc = 0;

    std::printf("adaptive quality (DeltaFPS, be19cf5b slice 5)\n");

    /* V-AQ-1 — PC SelfTest golden 1: sustained low FPS steps
     * down one level at a time and never below LOW.
     * Ceiling 3, 60 samples at 10 fps. Hand-traced from the
     * PC evaluate code: counters keep growing during the
     * cooldown, so drops land at samples 6, 16 and 26
     * (NOT 6/21/36 — that spacing wrongly assumes the low
     * counter resets during cooldown; it does not). */
    {
        LpAdaptiveQualityController* c = lp_adaptive_quality_create(3);
        int drops = 0;
        int drop_samples[4] = {-1, -1, -1, -1};
        int i = 0;
        check("V-AQ-1a controller creates with ceiling 3, current 3",
              c != nullptr &&
                  lp_adaptive_quality_ceiling_level(c) == 3 &&
                  lp_adaptive_quality_current_level(c) == 3);
        for (i = 0; i < 60; i++) {
            rc = lp_adaptive_quality_evaluate(c, 10, &d);
            if (rc != LP_OK) break;
            if (d.has_target) {
                if (drops < 4) drop_samples[drops] = i + 1;
                drops++;
            }
        }
        check("V-AQ-1b 60 samples at 10 fps from ceiling 3: 3 drops",
              rc == LP_OK && drops == 3);
        check("V-AQ-1c drops land at samples 6, 16, 26",
              drop_samples[0] == 6 && drop_samples[1] == 16 &&
                  drop_samples[2] == 26);
        check("V-AQ-1d controller ends at level 0 (never below LOW)",
              lp_adaptive_quality_current_level(c) == 0);
        check("V-AQ-1e after the floor is reached the reason is \"holding\"",
              std::strcmp(d.reason, "holding") == 0);
        lp_adaptive_quality_destroy(c);
    }

    /* V-AQ-2 — PC SelfTest golden 2: restores toward the
     * ceiling on sustained headroom but never above it; a
     * manual preset re-pins ceiling+current.
     * Ceiling 4, current driven down to 2 by the low phase
     * (21 samples at 10 fps: drops at 6 and 16), then 80
     * samples at 60 fps. Hand-traced: restores at restore-
     * phase samples 20 and 40 (the first 5 restore samples
     * finish the cooldown left over from the drop phase). */
    {
        LpAdaptiveQualityController* c = lp_adaptive_quality_create(4);
        int restored = 0;
        int restore_samples[4] = {-1, -1, -1, -1};
        int i = 0;
        for (i = 0; i < 21; i++) {
            rc = lp_adaptive_quality_evaluate(c, 10, &d);
            if (rc != LP_OK) break;
        }
        check("V-AQ-2a low phase drives ceiling-4 controller to level 2",
              rc == LP_OK &&
                  lp_adaptive_quality_current_level(c) == 2);
        for (i = 0; i < 80; i++) {
            rc = lp_adaptive_quality_evaluate(c, 60, &d);
            if (rc != LP_OK) break;
            if (d.has_target) {
                if (restored < 4) restore_samples[restored] = i + 1;
                restored++;
            }
        }
        check("V-AQ-2b 80 samples at 60 fps: exactly 2 restores",
              rc == LP_OK && restored == 2);
        check("V-AQ-2c restores land at samples 20 and 40",
              restore_samples[0] == 20 && restore_samples[1] == 40);
        check("V-AQ-2d controller ends at the ceiling 4 (never above)",
              lp_adaptive_quality_current_level(c) == 4);
        rc = lp_adaptive_quality_on_user_preset(c, 1);
        check("V-AQ-2e manual preset re-pins ceiling+current to 1",
              rc == LP_OK &&
                  lp_adaptive_quality_ceiling_level(c) == 1 &&
                  lp_adaptive_quality_current_level(c) == 1);
        lp_adaptive_quality_destroy(c);
        {
            LpAdaptiveQualityController* c2 =
                lp_adaptive_quality_create(2);
            rc = lp_adaptive_quality_evaluate(c2, 0, &d);
            check("V-AQ-2f evaluate(0) is a null decision (PC golden)",
                  rc == LP_OK && d.has_target == 0 &&
                      std::strcmp(d.reason, "no sample") == 0);
            lp_adaptive_quality_destroy(c2);
        }
    }

    /* V-AQ-3 — the middle band and the no-sample rule. */
    {
        LpAdaptiveQualityController* c = lp_adaptive_quality_create(3);
        rc = lp_adaptive_quality_evaluate(c, 24, &d);
        check("V-AQ-3a fps 24 is middle band: holding, no step",
              rc == LP_OK && d.has_target == 0 &&
                  std::strcmp(d.reason, "holding") == 0);
        rc = lp_adaptive_quality_evaluate(c, 55, &d);
        check("V-AQ-3b fps 55 is middle band: holding, no step",
              rc == LP_OK && d.has_target == 0 &&
                  std::strcmp(d.reason, "holding") == 0);
        rc = lp_adaptive_quality_evaluate(c, -5, &d);
        check("V-AQ-3c negative fps is no sample",
              rc == LP_OK && d.has_target == 0 &&
                  std::strcmp(d.reason, "no sample") == 0);
        check("V-AQ-3d no sample moves no counter (level still 3)",
              lp_adaptive_quality_current_level(c) == 3);
        lp_adaptive_quality_destroy(c);
    }

    /* V-AQ-4 — the cooldown: after a drop, the next 9
     * samples are "cooldown" even at 10 fps, and the 10th
     * eligible sample drops again (the low counter kept
     * growing through the cooldown). */
    {
        LpAdaptiveQualityController* c = lp_adaptive_quality_create(3);
        int i = 0;
        int cooldowns = 0;
        for (i = 0; i < 6; i++) {
            rc = lp_adaptive_quality_evaluate(c, 10, &d);
            if (rc != LP_OK) break;
        }
        check("V-AQ-4a 6th low sample drops to level 2",
              rc == LP_OK && d.has_target == 1 &&
                  d.target_level == 2 &&
                  std::strcmp(d.reason, "sustained low fps (10)") == 0);
        for (i = 0; i < 9; i++) {
            rc = lp_adaptive_quality_evaluate(c, 10, &d);
            if (rc == LP_OK && d.has_target == 0 &&
                std::strcmp(d.reason, "cooldown") == 0)
                cooldowns++;
        }
        check("V-AQ-4b the next 9 low samples are all cooldown",
              cooldowns == 9);
        rc = lp_adaptive_quality_evaluate(c, 10, &d);
        check("V-AQ-4c the 10th sample after the drop drops again",
              rc == LP_OK && d.has_target == 1 &&
                  d.target_level == 1);
        lp_adaptive_quality_destroy(c);
    }

    /* V-AQ-5 — floor and ceiling: no step past the ends. */
    {
        LpAdaptiveQualityController* c0 = lp_adaptive_quality_create(0);
        LpAdaptiveQualityController* c6 = lp_adaptive_quality_create(6);
        LpAdaptiveQualityController* c3 = lp_adaptive_quality_create(3);
        int i = 0;
        int steps = 0;
        for (i = 0; i < 60; i++) {
            rc = lp_adaptive_quality_evaluate(c0, 10, &d);
            if (d.has_target) steps++;
        }
        check("V-AQ-5a ceiling 0: 60 low samples, zero drops",
              steps == 0 &&
                  lp_adaptive_quality_current_level(c0) == 0);
        steps = 0;
        for (i = 0; i < 80; i++) {
            rc = lp_adaptive_quality_evaluate(c6, 60, &d);
            if (d.has_target) steps++;
        }
        check("V-AQ-5b ceiling 6 at level 6: 80 high samples, zero restores",
              steps == 0 &&
                  lp_adaptive_quality_current_level(c6) == 6);
        steps = 0;
        for (i = 0; i < 80; i++) {
            rc = lp_adaptive_quality_evaluate(c3, 60, &d);
            if (d.has_target) steps++;
        }
        check("V-AQ-5c already at the ceiling: 80 high samples, zero restores",
              steps == 0 &&
                  lp_adaptive_quality_current_level(c3) == 3);
        lp_adaptive_quality_destroy(c0);
        lp_adaptive_quality_destroy(c6);
        lp_adaptive_quality_destroy(c3);
    }

    /* V-AQ-6 — a middle-band sample resets both counters. */
    {
        LpAdaptiveQualityController* c = lp_adaptive_quality_create(3);
        int i = 0;
        int dropped = 0;
        for (i = 0; i < 5; i++) {
            rc = lp_adaptive_quality_evaluate(c, 23, &d);
            if (d.has_target) dropped++;
        }
        rc = lp_adaptive_quality_evaluate(c, 30, &d);
        check("V-AQ-6a 5 low + 1 middle: no drop yet",
              dropped == 0 && d.has_target == 0);
        for (i = 0; i < 5; i++) {
            rc = lp_adaptive_quality_evaluate(c, 23, &d);
            if (d.has_target) dropped++;
        }
        check("V-AQ-6b middle reset the counter: 5 more low, still no drop",
              dropped == 0);
        rc = lp_adaptive_quality_evaluate(c, 23, &d);
        check("V-AQ-6c the 6th consecutive low sample drops to 2",
              rc == LP_OK && d.has_target == 1 &&
                  d.target_level == 2);
        /* High side: 19 high, 1 middle, 19 high, 1 high. */
        for (i = 0; i < 19; i++) {
            rc = lp_adaptive_quality_evaluate(c, 56, &d);
        }
        rc = lp_adaptive_quality_evaluate(c, 30, &d);
        check("V-AQ-6d 19 high + 1 middle: no restore yet",
              d.has_target == 0);
        for (i = 0; i < 19; i++) {
            rc = lp_adaptive_quality_evaluate(c, 56, &d);
        }
        check("V-AQ-6e middle reset the counter: 19 more high, still no restore",
              d.has_target == 0);
        rc = lp_adaptive_quality_evaluate(c, 56, &d);
        check("V-AQ-6f the 20th consecutive high sample restores to 3",
              rc == LP_OK && d.has_target == 1 &&
                  d.target_level == 3 &&
                  std::strcmp(d.reason, "sustained headroom (56)") == 0);
        lp_adaptive_quality_destroy(c);
    }

    /* V-AQ-7 — the preset ladder (PC PcGraphicsPreset). */
    {
        static const struct {
            int32_t level;
            const char* key;
            const char* label;
            float draw;
            int32_t objs;
            float lod;
        } want[LP_ADAPTIVE_QUALITY_PRESET_COUNT] = {
            {0, "low", "Low", 64.0f, 500, 0.75f},
            {1, "low_mid", "Low-Mid", 96.0f, 750, 1.0f},
            {2, "mid", "Mid", 128.0f, 1000, 1.25f},
            {3, "mid_high", "Mid-High", 160.0f, 1300, 1.5f},
            {4, "high", "High", 224.0f, 1600, 2.0f},
            {5, "high_ultra", "High+", 320.0f, 2000, 2.5f},
            {6, "ultra", "Ultra", 512.0f, 2500, 4.0f},
        };
        int i = 0;
        for (i = 0; i < LP_ADAPTIVE_QUALITY_PRESET_COUNT; i++) {
            char name[64];
            std::snprintf(name, sizeof(name),
                          "V-AQ-7%c level %d is %s %g/%d/%.2f",
                          static_cast<char>('a' + i), want[i].level,
                          want[i].label, static_cast<double>(want[i].draw),
                          want[i].objs, static_cast<double>(want[i].lod));
            rc = lp_adaptive_quality_preset(want[i].level, &p);
            check(name, rc == 1 && p.level == want[i].level &&
                          std::strcmp(p.key, want[i].key) == 0 &&
                          std::strcmp(p.label, want[i].label) == 0 &&
                          feq(p.draw_distance_m, want[i].draw) &&
                          p.max_drawn_objects == want[i].objs &&
                          feq(p.lod_factor, want[i].lod));
        }
        check("V-AQ-7h preset(-1) is out of range (rc 0)",
              lp_adaptive_quality_preset(-1, &p) == 0);
        check("V-AQ-7i preset(7) is out of range (rc 0)",
              lp_adaptive_quality_preset(7, &p) == 0);
        check("V-AQ-7j preset with NULL out is invalid (rc -1)",
              lp_adaptive_quality_preset(0, nullptr) == -1);
        rc = lp_adaptive_quality_preset_by_key("ultra", &p);
        check("V-AQ-7k by_key(\"ultra\") is level 6",
              rc == 1 && p.level == 6);
        rc = lp_adaptive_quality_preset_by_key("ULTRA", &p);
        check("V-AQ-7l by_key is case-insensitive (\"ULTRA\" is level 6)",
              rc == 1 && p.level == 6);
        rc = lp_adaptive_quality_preset_by_key("Low_Mid", &p);
        check("V-AQ-7m by_key(\"Low_Mid\") is level 1",
              rc == 1 && p.level == 1);
        rc = lp_adaptive_quality_preset_by_key("bogus", &p);
        check("V-AQ-7n unknown key falls back to RECOMMENDED (level 2)",
              rc == 1 && p.level ==
                             LP_ADAPTIVE_QUALITY_RECOMMENDED_LEVEL);
        check("V-AQ-7o by_key(NULL) is invalid (rc -1)",
              lp_adaptive_quality_preset_by_key(nullptr, &p) == -1);
        check("V-AQ-7p by_key with NULL out is invalid (rc -1)",
              lp_adaptive_quality_preset_by_key("mid", nullptr) == -1);
    }

    /* V-AQ-8 — the View3DPanel sampler rule. */
    check("V-AQ-8a fps(30 frames, 500 ms) == 60",
          lp_adaptive_quality_fps_from_frames(30, 500) == 60);
    check("V-AQ-8b fps(0 frames, 500 ms) == 0",
          lp_adaptive_quality_fps_from_frames(0, 500) == 0);
    check("V-AQ-8c fps(15 frames, 500 ms) == 30",
          lp_adaptive_quality_fps_from_frames(15, 500) == 30);
    check("V-AQ-8d fps(10 frames, 0 ms) == 10000 (elapsed coerced to 1)",
          lp_adaptive_quality_fps_from_frames(10, 0) == 10000);
    check("V-AQ-8e fps(5 frames, 250 ms) == 20",
          lp_adaptive_quality_fps_from_frames(5, 250) == 20);
    check("V-AQ-8f fps(120 frames, 1000 ms) == 120",
          lp_adaptive_quality_fps_from_frames(120, 1000) == 120);
    check("V-AQ-8g negative frames is invalid (-1)",
          lp_adaptive_quality_fps_from_frames(-1, 500) == -1);
    check("V-AQ-8h negative elapsed is invalid (-1)",
          lp_adaptive_quality_fps_from_frames(10, -5) == -1);
    check("V-AQ-8i fps(0 frames, 0 ms) == 0",
          lp_adaptive_quality_fps_from_frames(0, 0) == 0);

    /* V-AQ-9 — create/destroy/validation. */
    {
        LpAdaptiveQualityController* c = lp_adaptive_quality_create(3);
        check("V-AQ-9a create(3) is non-NULL",
              c != nullptr);
        {
            LpAdaptiveQualityController* chigh =
                lp_adaptive_quality_create(99);
            check("V-AQ-9b create(99) coerces the ceiling to 6",
                  chigh != nullptr &&
                      lp_adaptive_quality_ceiling_level(chigh) == 6 &&
                      lp_adaptive_quality_current_level(chigh) == 6);
            lp_adaptive_quality_destroy(chigh);
        }
        {
            LpAdaptiveQualityController* cneg =
                lp_adaptive_quality_create(-2);
            check("V-AQ-9c create(-2) coerces the ceiling to 0",
                  cneg != nullptr &&
                      lp_adaptive_quality_ceiling_level(cneg) == 0 &&
                      lp_adaptive_quality_current_level(cneg) == 0);
            lp_adaptive_quality_destroy(cneg);
        }
        check("V-AQ-9d evaluate(NULL) is LP_INVALID_ARGUMENT",
              lp_adaptive_quality_evaluate(nullptr, 10, &d) ==
                  LP_INVALID_ARGUMENT);
        check("V-AQ-9e evaluate with NULL out is LP_INVALID_ARGUMENT",
              lp_adaptive_quality_evaluate(c, 10, nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("V-AQ-9f on_user_preset(NULL) is LP_INVALID_ARGUMENT",
              lp_adaptive_quality_on_user_preset(nullptr, 1) ==
                  LP_INVALID_ARGUMENT);
        check("V-AQ-9g ceiling_level(NULL) is -1",
              lp_adaptive_quality_ceiling_level(nullptr) == -1);
        check("V-AQ-9h current_level(NULL) is -1",
              lp_adaptive_quality_current_level(nullptr) == -1);
        lp_adaptive_quality_destroy(nullptr); /* no-op, must not crash */
        check("V-AQ-9i destroy(NULL) is a safe no-op",
              c != nullptr);
        lp_adaptive_quality_destroy(c);
    }

    /* V-AQ-10 — on_user_preset clears counters and re-arms. */
    {
        LpAdaptiveQualityController* c = lp_adaptive_quality_create(4);
        int i = 0;
        int dropped = 0;
        for (i = 0; i < 5; i++) {
            rc = lp_adaptive_quality_evaluate(c, 10, &d);
            if (d.has_target) dropped++;
        }
        rc = lp_adaptive_quality_on_user_preset(c, 3);
        check("V-AQ-10a on_user_preset(3) re-pins ceiling+current to 3",
              rc == LP_OK &&
                  lp_adaptive_quality_ceiling_level(c) == 3 &&
                  lp_adaptive_quality_current_level(c) == 3);
        for (i = 0; i < 5; i++) {
            rc = lp_adaptive_quality_evaluate(c, 10, &d);
            if (d.has_target) dropped++;
        }
        check("V-AQ-10b counters were cleared: 5 low after re-pin, no drop",
              dropped == 0);
        rc = lp_adaptive_quality_evaluate(c, 10, &d);
        check("V-AQ-10c the 6th low sample after re-pin drops to 2",
              rc == LP_OK && d.has_target == 1 &&
                  d.target_level == 2);
        rc = lp_adaptive_quality_on_user_preset(c, 99);
        check("V-AQ-10d on_user_preset(99) coerces to level 6",
              rc == LP_OK &&
                  lp_adaptive_quality_ceiling_level(c) == 6 &&
                  lp_adaptive_quality_current_level(c) == 6);
        rc = lp_adaptive_quality_on_user_preset(c, -1);
        check("V-AQ-10e on_user_preset(-1) coerces to level 0",
              rc == LP_OK &&
                  lp_adaptive_quality_ceiling_level(c) == 0 &&
                  lp_adaptive_quality_current_level(c) == 0);
        lp_adaptive_quality_destroy(c);
    }

    /* V-AQ-11 — the enable flag + the pinned constants. */
    check("V-AQ-11a adaptive quality defaults OFF (never silent)",
          LP_ADAPTIVE_QUALITY_ENABLED_DEFAULT == 0);
    check("V-AQ-11b the enable key is \"adaptive_quality_enabled\"",
          std::strcmp(LP_ADAPTIVE_QUALITY_ENABLED_KEY,
                      "adaptive_quality_enabled") == 0);
    check("V-AQ-11c thresholds pinned: LOW 24 / HIGH 55 / drop 6 / restore 20 / cooldown 10",
          LP_ADAPTIVE_QUALITY_LOW_FPS == 24 &&
              LP_ADAPTIVE_QUALITY_HIGH_FPS == 55 &&
              LP_ADAPTIVE_QUALITY_LOW_SAMPLES_TO_DROP == 6 &&
              LP_ADAPTIVE_QUALITY_HIGH_SAMPLES_TO_RESTORE == 20 &&
              LP_ADAPTIVE_QUALITY_COOLDOWN_SAMPLES == 10);
    check("V-AQ-11d levels pinned: MIN 0 / MAX 6 / RECOMMENDED 2 / count 7 / sample 500 ms",
          LP_ADAPTIVE_QUALITY_MIN_LEVEL == 0 &&
              LP_ADAPTIVE_QUALITY_MAX_LEVEL == 6 &&
              LP_ADAPTIVE_QUALITY_RECOMMENDED_LEVEL == 2 &&
              LP_ADAPTIVE_QUALITY_PRESET_COUNT == 7 &&
              LP_ADAPTIVE_QUALITY_FPS_SAMPLE_MS == 500);

    /* V-AQ-12 — the reason strings (status line / log text). */
    {
        LpAdaptiveQualityController* c = lp_adaptive_quality_create(3);
        int i = 0;
        for (i = 0; i < 6; i++) {
            rc = lp_adaptive_quality_evaluate(c, 10, &d);
        }
        check("V-AQ-12a drop reason is \"sustained low fps (10)\"",
              std::strcmp(d.reason, "sustained low fps (10)") == 0);
        lp_adaptive_quality_destroy(c);
        c = lp_adaptive_quality_create(4);
        for (i = 0; i < 21; i++) {
            rc = lp_adaptive_quality_evaluate(c, 10, &d);
        }
        for (i = 0; i < 20; i++) {
            rc = lp_adaptive_quality_evaluate(c, 60, &d);
        }
        check("V-AQ-12b restore reason is \"sustained headroom (60)\"",
              d.has_target == 1 &&
                  std::strcmp(d.reason, "sustained headroom (60)") == 0);
        /* The sample right after a restore is still in
         * cooldown, not holding: drain the 10-sample
         * cooldown with middle-band samples first. */
        for (i = 0; i < 10; i++) {
            rc = lp_adaptive_quality_evaluate(c, 30, &d);
        }
        check("V-AQ-12c middle band reason is \"holding\" (after cooldown)",
              rc == LP_OK && d.has_target == 0 &&
                  std::strcmp(d.reason, "holding") == 0);
        rc = lp_adaptive_quality_evaluate(c, 0, &d);
        check("V-AQ-12d zero fps reason is \"no sample\"",
              d.has_target == 0 &&
                  std::strcmp(d.reason, "no sample") == 0);
        lp_adaptive_quality_destroy(c);
    }

    /* V-AQ-13 — end to end at the RECOMMENDED ceiling: a busy
     * scene steps down to LOW, headroom steps back to MID. */
    {
        LpAdaptiveQualityController* c = lp_adaptive_quality_create(
            LP_ADAPTIVE_QUALITY_RECOMMENDED_LEVEL);
        int i = 0;
        for (i = 0; i < 60; i++) {
            rc = lp_adaptive_quality_evaluate(c, 10, &d);
        }
        check("V-AQ-13a RECOMMENDED ceiling steps down to LOW (0) under load",
              lp_adaptive_quality_current_level(c) == 0);
        rc = lp_adaptive_quality_preset(
            lp_adaptive_quality_current_level(c), &p);
        check("V-AQ-13b level 0 is the Low preset (64 m / 500 / 0.75)",
              rc == 1 && std::strcmp(p.key, "low") == 0 &&
                  feq(p.draw_distance_m, 64.0f) &&
                  p.max_drawn_objects == 500 && feq(p.lod_factor, 0.75f));
        for (i = 0; i < 80; i++) {
            rc = lp_adaptive_quality_evaluate(c, 60, &d);
        }
        check("V-AQ-13c headroom restores to the RECOMMENDED ceiling (2)",
              lp_adaptive_quality_current_level(c) == 2);
        rc = lp_adaptive_quality_preset(
            lp_adaptive_quality_current_level(c), &p);
        check("V-AQ-13d level 2 is the Mid preset (128 m / 1000 / 1.25)",
              rc == 1 && std::strcmp(p.key, "mid") == 0 &&
                  feq(p.draw_distance_m, 128.0f) &&
                  p.max_drawn_objects == 1000 && feq(p.lod_factor, 1.25f));
        lp_adaptive_quality_destroy(c);
    }

    std::printf("adaptive_quality: %d checks, %d failures\n", checks,
                failures);
    return failures == 0 ? 0 : 1;
}
