/*
 * render_settings_harness — non-Qt check of the linkpoint-base
 * C ABI RENDER SETTINGS surface (mirror cycle 116, Dec 3, 2026:
 * Android remote main 6bb511b5 "feat: add asset upload workflow
 * and render settings", parent d7fb4747, tree c10fd43f — RENDER
 * SETTINGS HALF ONLY). The pure helpers (clamps, 7-step preset
 * table, snapshot clamp/match/nearest, codec, shadow-caster filter,
 * dyn-res profile, streaming tiers, GPU skinning gates, VSync mode
 * resolve + hysteresis + live frame gate, predictive tuning) are
 * computed by the stub FOR REAL from the trunk rules pinned in
 * include/linkpoint_base.h, and are checked against the trunk
 * files verified this cycle (Prefs.kt, WorldRenderOptimization.kt,
 * AdaptiveVSyncController.kt, DevicePowerDisplayMonitor.kt,
 * WorldRenderer.kt, PredictiveTexturePreloader.kt, TextureData.kt
 * and both committed test files at 6bb511b5, saved in goal
 * hidden_files/scratch-c116-linux/, plus the parent Prefs.kt diff
 * against d7fb4747). The session verbs (live settings, saved
 * presets JSON, live VSync decision, live power telemetry) fail
 * honestly (LP_NOT_LINKED) with the usual echoes — an echo, never
 * a live setting.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do not "fix" them): the brief's ranges
 * were WRONG — draw is 32..512 m default 128, objects 300..2500
 * default 1000, LOD 0.5..4.0x default 1.25 (the MID preset), not
 * 64..256/160, 300..2000/1200, 0.5..2.0/1.0; Ultra sits exactly at
 * the clamp maxima, so a shell capping draw at 256 m or LOD at
 * 2.0x cannot represent High-Ultra/Ultra; the Prefs LOD default
 * 1.25 differs from the cycle-13 MeshLod resolver default 1.0 BY
 * DESIGN; matchingPreset ignores shadowScale/VRAM/ARC; battery
 * saver forces 50..72% scale + 30 FPS in EVERY VSync mode even
 * with dyn-res off, and the Settings dyn-res toggle shows
 * checked-but-disabled while saver is on; the WRO Choreographer
 * 30 FPS gate is TEST-ONLY DEAD CODE (called nowhere in
 * production) — the live gate is lp_vsync_should_render_frame,
 * and this harness does NOT check a WRO gate as live; battery 0%
 * is NOT "low battery" (constrained range is 1..20%); unreadable
 * battery defaults to 100%; the 90 Hz unplugged-healthy surface
 * hint of 60 Hz is a VRR hint, NOT a 60 FPS cap (rendered rate
 * stays 90); 120/144 Hz unplugged-healthy halves to 60/72 FPS by
 * design; shadow detail 1 is a no-op in the trunk (MID/Mid-High
 * claim "sun shadows" they do not render); the codec is fail-open
 * and lossy (corrupt JSON -> empty list, decode defaults shadows
 * to 1 not the Prefs default 2, no name dedupe); save keeps the
 * LAST 12 while encode keeps the FIRST 12; haptic_feedback_enabled
 * is a pref key only — no haptics infra is declared; the cache
 * auto-purge prefs in the same Prefs diff belong to the asset/cache
 * half and are NOT mirrored here.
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

static int feq(float a, float b, float eps) {
    return std::fabs(a - b) < eps;
}

static LpDevicePowerState power_state(int charging, int pct, int os_saver,
                                      int thermal, int app_saver) {
    LpDevicePowerState p;
    p.is_charging = charging;
    p.battery_percent = pct;
    p.os_power_save_mode = os_saver;
    p.thermal_throttling = thermal;
    p.app_battery_saver = app_saver;
    return p;
}

int main() {
    /* R1 — clamps (trunk test V1). */
    {
        float f = -1.0f;
        int n = -1;
        check("R1 draw 8 -> 32",
              lp_render_clamp_draw_distance(8.0f, &f) == 0 &&
                  feq(f, 32.0f, 0.001f));
        check("R1 draw 1024 -> 512",
              lp_render_clamp_draw_distance(1024.0f, &f) == 0 &&
                  feq(f, 512.0f, 0.001f));
        check("R1 draw 256 -> 256",
              lp_render_clamp_draw_distance(256.0f, &f) == 0 &&
                  feq(f, 256.0f, 0.001f));
        check("R1 draw default 128 in range",
              lp_render_clamp_draw_distance(128.0f, &f) == 0 &&
                  feq(f, 128.0f, 0.001f));
        check("R1 objects 50 -> 300",
              lp_render_clamp_max_objects(50, &n) == 0 && n == 300);
        check("R1 objects 9999 -> 2500",
              lp_render_clamp_max_objects(9999, &n) == 0 && n == 2500);
        check("R1 objects 1200 -> 1200",
              lp_render_clamp_max_objects(1200, &n) == 0 && n == 1200);
        check("R1 objects default 1000 in range",
              lp_render_clamp_max_objects(1000, &n) == 0 && n == 1000);
        check("R1 lod 0.1 -> 0.5",
              lp_render_clamp_lod_factor(0.1f, &f) == 0 &&
                  feq(f, 0.5f, 0.001f));
        check("R1 lod 8.0 -> 4.0",
              lp_render_clamp_lod_factor(8.0f, &f) == 0 &&
                  feq(f, 4.0f, 0.001f));
        check("R1 lod 2.5 -> 2.5",
              lp_render_clamp_lod_factor(2.5f, &f) == 0 &&
                  feq(f, 2.5f, 0.001f));
        check("R1 lod default 1.25 in range",
              lp_render_clamp_lod_factor(1.25f, &f) == 0 &&
                  feq(f, 1.25f, 0.001f));
    }

    /* R2 — preset ladder (trunk test V2). */
    {
        LpGraphicsQualitySnapshot s;
        const float draws[7] = {64.0f, 96.0f, 128.0f, 160.0f, 224.0f,
                                320.0f, 512.0f};
        const int objs[7] = {500, 750, 1000, 1300, 1600, 2000, 2500};
        const float lods[7] = {0.75f, 1.0f, 1.25f, 1.5f, 2.0f, 2.5f,
                               4.0f};
        const int shadows[7] = {0, 0, 1, 1, 2, 2, 2};
        const int vrams[7] = {128, 192, 256, 320, 512, 768, 1024};
        const int arcs[7] = {50000, 80000, 120000, 160000, 200000, 260000,
                             350000};
        int all_ok = 1;
        for (int i = 0; i < 7; i++) {
            if (lp_render_preset_by_level(i, &s) != 0) all_ok = 0;
            if (!feq(s.draw_distance_meters, draws[i], 0.001f) ||
                s.max_drawn_objects != objs[i] ||
                !feq(s.lod_factor, lods[i], 0.001f) ||
                s.shadow_detail != shadows[i] ||
                s.vram_budget_mb != vrams[i] ||
                s.max_avatar_complexity != arcs[i])
                all_ok = 0;
            if (i > 0) {
                LpGraphicsQualitySnapshot prev;
                lp_render_preset_by_level(i - 1, &prev);
                if (!(s.draw_distance_meters >
                          prev.draw_distance_meters &&
                      s.max_drawn_objects > prev.max_drawn_objects &&
                      s.lod_factor > prev.lod_factor &&
                      s.shadow_detail >= prev.shadow_detail))
                    all_ok = 0;
            }
        }
        check("R2 all 7 presets match the trunk table", all_ok);
        check("R2 by_level(-1) clamps to LOW",
              lp_render_preset_by_level(-1, &s) == 0 &&
                  feq(s.draw_distance_meters, 64.0f, 0.001f));
        check("R2 by_level(99) clamps to ULTRA",
              lp_render_preset_by_level(99, &s) == 0 &&
                  feq(s.draw_distance_meters, 512.0f, 0.001f));
        check("R2 dynRes on Low..Mid-High, off above",
              [&] {
                  for (int i = 0; i < 7; i++) {
                      lp_render_preset_by_level(i, &s);
                      if (s.dynamic_resolution_enabled != (i <= 3 ? 1 : 0))
                          return 0;
                  }
                  return 1;
              }());
        check("R2 gpu skinning always on",
              [&] {
                  for (int i = 0; i < 7; i++) {
                      lp_render_preset_by_level(i, &s);
                      if (!s.gpu_skinning_enabled) return 0;
                  }
                  return 1;
              }());
        char key[16];
        char label[16];
        check("R2 key[0] low / label[0] Low",
              lp_render_preset_key(0, key, sizeof(key)) == 0 &&
                  std::strcmp(key, "low") == 0 &&
                  lp_render_preset_label(0, label, sizeof(label)) == 0 &&
                  std::strcmp(label, "Low") == 0);
        check("R2 key[5] high_ultra / label[5] High+",
              lp_render_preset_key(5, key, sizeof(key)) == 0 &&
                  std::strcmp(key, "high_ultra") == 0 &&
                  lp_render_preset_label(5, label, sizeof(label)) == 0 &&
                  std::strcmp(label, "High+") == 0);
        check("R2 key[6] ultra / label[6] Ultra",
              lp_render_preset_key(6, key, sizeof(key)) == 0 &&
                  std::strcmp(key, "ultra") == 0 &&
                  lp_render_preset_label(6, label, sizeof(label)) == 0 &&
                  std::strcmp(label, "Ultra") == 0);
        int level = -1;
        check("R2 by_key balanced -> MID",
              lp_render_preset_by_key("balanced", &level) == 0 &&
                  level == LP_GRAPHICS_PRESET_MID);
        check("R2 by_key ULTRA case-insensitive",
              lp_render_preset_by_key("ULTRA", &level) == 0 &&
                  level == LP_GRAPHICS_PRESET_ULTRA);
        check("R2 by_key unknown -> MID",
              lp_render_preset_by_key("nope", &level) == 0 &&
                  level == LP_GRAPHICS_PRESET_MID);
        check("R2 by_key NULL -> MID",
              lp_render_preset_by_key(nullptr, &level) == 0 &&
                  level == LP_GRAPHICS_PRESET_MID);
    }

    /* R3 — snapshot clamp + approxEquals. */
    {
        LpGraphicsQualitySnapshot s;
        lp_render_preset_by_level(LP_GRAPHICS_PRESET_ULTRA, &s);
        s.draw_distance_meters = 999.0f;
        s.lod_factor = 9.0f;
        s.shadow_detail = 5;
        s.shadow_resolution_scale = 0.1f;
        s.vram_budget_mb = 40;
        s.max_avatar_complexity = 10;
        LpGraphicsQualitySnapshot c;
        check("R3 clamped snapshot clamps every field",
              lp_render_snapshot_clamped(&s, &c) == 0 &&
                  feq(c.draw_distance_meters, 512.0f, 0.001f) &&
                  feq(c.lod_factor, 4.0f, 0.001f) &&
                  c.shadow_detail == 2 &&
                  feq(c.shadow_resolution_scale, 0.5f, 0.001f) &&
                  c.vram_budget_mb == 64 &&
                  c.max_avatar_complexity == 20000);
        LpGraphicsQualitySnapshot a, b;
        lp_render_preset_by_level(LP_GRAPHICS_PRESET_MID, &a);
        b = a;
        int eq = 0;
        check("R3 approxEquals identical",
              lp_render_snapshot_approx_equals(&a, &b, &eq) == 0 && eq);
        b.draw_distance_meters = a.draw_distance_meters + 0.5f;
        check("R3 approxEquals draw within 1 m",
              lp_render_snapshot_approx_equals(&a, &b, &eq) == 0 && eq);
        b.draw_distance_meters = a.draw_distance_meters + 2.0f;
        check("R3 approxEquals draw 2 m apart fails",
              lp_render_snapshot_approx_equals(&a, &b, &eq) == 0 && !eq);
        b = a;
        b.max_avatar_complexity = 99999;
        check("R3 approxEquals ARC differs fails",
              lp_render_snapshot_approx_equals(&a, &b, &eq) == 0 && !eq);
    }

    /* R4 — matchingPreset + nearestPresetLevel (trunk test V2). */
    {
        int level = -9;
        int all_match = 1;
        for (int i = 0; i < 7; i++) {
            LpGraphicsQualitySnapshot s;
            lp_render_preset_by_level(i, &s);
            if (lp_render_matching_preset(&s, &level) != 0 ||
                level != i)
                all_match = 0;
            if (lp_render_nearest_preset_level(&s, &level) != 0 ||
                level != i)
                all_match = 0;
        }
        check("R4 every preset round-trips through matching + nearest",
              all_match);
        LpGraphicsQualitySnapshot custom;
        lp_render_preset_by_level(LP_GRAPHICS_PRESET_MID, &custom);
        custom.draw_distance_meters = 192.0f;
        check("R4 custom MID+192m matches no preset",
              lp_render_matching_preset(&custom, &level) == 0 &&
                  level == -1);
        check("R4 custom nearest level in MID..HIGH",
              lp_render_nearest_preset_level(&custom, &level) == 0 &&
                  level >= LP_GRAPHICS_PRESET_MID &&
                  level <= LP_GRAPHICS_PRESET_HIGH);
        /* matchingPreset ignores shadowScale/VRAM/ARC. */
        LpGraphicsQualitySnapshot tweaked;
        lp_render_preset_by_level(LP_GRAPHICS_PRESET_MID, &tweaked);
        tweaked.shadow_resolution_scale = 1.5f;
        tweaked.vram_budget_mb = 1024;
        tweaked.max_avatar_complexity = 350000;
        check("R4 match ignores shadowScale/VRAM/ARC",
              lp_render_matching_preset(&tweaked, &level) == 0 &&
                  level == LP_GRAPHICS_PRESET_MID);
    }

    /* R5 — saved-preset codec (trunk test V3). */
    {
        LpSavedGraphicsPreset in[2];
        lp_render_preset_by_level(LP_GRAPHICS_PRESET_LOW_MID, &in[0].snapshot);
        in[0].snapshot.draw_distance_meters = 72.0f;
        in[0].snapshot.max_avatar_complexity = 45000;
        std::snprintf(in[0].name, sizeof(in[0].name),
                      "  Clubbing   Mode  ");
        lp_render_preset_by_level(LP_GRAPHICS_PRESET_ULTRA, &in[1].snapshot);
        in[1].snapshot.draw_distance_meters = 999.0f;
        in[1].snapshot.lod_factor = 9.0f;
        std::snprintf(in[1].name, sizeof(in[1].name), "Photography");
        char json[2048];
        check("R5 encode two presets",
              lp_render_preset_codec_encode(in, 2, json, sizeof(json)) == 0);
        LpSavedGraphicsPreset out[12];
        int count = -1;
        check("R5 decode round-trips 2 presets",
              lp_render_preset_codec_decode(json, out, 12, &count) == 0 &&
                  count == 2);
        check("R5 name sanitised to Clubbing Mode",
              std::strcmp(out[0].name, "Clubbing Mode") == 0);
        check("R5 draw 72 + ARC 45000 preserved",
              feq(out[0].snapshot.draw_distance_meters, 72.0f, 0.001f) &&
                  out[0].snapshot.max_avatar_complexity == 45000);
        check("R5 Photography clamped to 512 / 4.0",
              std::strcmp(out[1].name, "Photography") == 0 &&
                  feq(out[1].snapshot.draw_distance_meters, 512.0f,
                      0.001f) &&
                  feq(out[1].snapshot.lod_factor, 4.0f, 0.001f));
        check("R5 decode not-json -> empty",
              lp_render_preset_codec_decode("not-json", out, 12,
                                            &count) == 0 &&
                  count == 0);
        check("R5 decode NULL -> empty",
              lp_render_preset_codec_decode(nullptr, out, 12, &count) == 0 &&
                  count == 0);
        check("R5 decode blank -> empty",
              lp_render_preset_codec_decode("   ", out, 12, &count) == 0 &&
                  count == 0);
        check("R5 decode skips nameless entry",
              lp_render_preset_codec_decode(
                  "[{\"name\":\"\",\"draw\":64},{\"name\":\"Kept\"}]", out, 12,
                  &count) == 0 &&
                  count == 1 && std::strcmp(out[0].name, "Kept") == 0);
        check("R5 decode defaults shadows to 1 (not Prefs 2)",
              lp_render_preset_codec_decode("[{\"name\":\"D\"}]", out, 12,
                                            &count) == 0 &&
                  count == 1 && out[0].snapshot.shadow_detail == 1 &&
                  feq(out[0].snapshot.draw_distance_meters, 128.0f,
                      0.001f) &&
                  out[0].snapshot.max_drawn_objects == 1000 &&
                  feq(out[0].snapshot.lod_factor, 1.25f, 0.001f));
        /* Encode keeps the FIRST 12 of 13. */
        LpSavedGraphicsPreset many[13];
        for (int i = 0; i < 13; i++) {
            lp_render_preset_by_level(LP_GRAPHICS_PRESET_MID,
                                      &many[i].snapshot);
            std::snprintf(many[i].name, sizeof(many[i].name), "P%d", i);
        }
        check("R5 encode 13 keeps first 12",
              lp_render_preset_codec_encode(many, 13, json,
                                            sizeof(json)) == 0 &&
                  lp_render_preset_codec_decode(json, out, 12, &count) == 0 &&
                  count == 12 && std::strcmp(out[11].name, "P11") == 0);
        char name[64];
        check("R5 sanitize collapses whitespace + truncates to 32",
              lp_render_preset_name_sanitize("  a   b\tc  ", name,
                                             sizeof(name)) == 0 &&
                  std::strcmp(name, "a b c") == 0);
    }

    /* R6 — shadow-caster filter (trunk test V4). */
    {
        int v = -1;
        check("R6 HUD -> false",
              lp_render_should_cast_shadows(1, 0, 1.0f, 1.0f, 160.0f, 1,
                                            &v) == 0 &&
                  v == 0);
        check("R6 opaque prim 15m -> true",
              lp_render_should_cast_shadows(0, 0, 15.0f, 1.2f, 160.0f, 1,
                                            &v) == 0 &&
                  v == 1);
        check("R6 opaque prim 110m (draw 160) -> false",
              lp_render_should_cast_shadows(0, 0, 110.0f, 3.0f, 160.0f, 1,
                                            &v) == 0 &&
                  v == 0);
        check("R6 tiny prop 35m -> false",
              lp_render_should_cast_shadows(0, 0, 35.0f, 0.15f, 160.0f, 1,
                                            &v) == 0 &&
                  v == 0);
        check("R6 tiny prop 10m -> true",
              lp_render_should_cast_shadows(0, 0, 10.0f, 0.15f, 160.0f, 1,
                                            &v) == 0 &&
                  v == 1);
        check("R6 glass prim (no opaque face) -> false",
              lp_render_should_cast_shadows(0, 0, 8.0f, 2.0f, 160.0f, 0,
                                            &v) == 0 &&
                  v == 0);
        check("R6 mixed prim (one opaque face) -> true",
              lp_render_should_cast_shadows(0, 0, 8.0f, 2.0f, 160.0f, 1,
                                            &v) == 0 &&
                  v == 1);
        check("R6 avatar 40m -> true",
              lp_render_should_cast_shadows(0, 1, 40.0f, 1.0f, 160.0f, 0,
                                            &v) == 0 &&
                  v == 1);
        check("R6 avatar 120m -> false",
              lp_render_should_cast_shadows(0, 1, 120.0f, 1.0f, 160.0f, 1,
                                            &v) == 0 &&
                  v == 0);
        check("R6 avatar ignores draw distance (96m cap only)",
              lp_render_should_cast_shadows(0, 1, 90.0f, 1.0f, 32.0f, 0,
                                            &v) == 0 &&
                  v == 1);
    }

    /* R7 — dynamic-resolution min scale (trunk test V5). */
    {
        float s = -1.0f;
        check("R7 (64,500) -> 0.60",
              lp_render_dynamic_resolution_min_scale(64.0f, 500, &s) == 0 &&
                  feq(s, 0.60f, 0.001f));
        check("R7 (160,1300) -> 0.70",
              lp_render_dynamic_resolution_min_scale(160.0f, 1300, &s) == 0 &&
                  feq(s, 0.70f, 0.001f));
        check("R7 (320,2000) -> 0.80",
              lp_render_dynamic_resolution_min_scale(320.0f, 2000, &s) == 0 &&
                  feq(s, 0.80f, 0.001f));
        check("R7 boundary (104,750) -> 0.60",
              lp_render_dynamic_resolution_min_scale(104.0f, 750, &s) == 0 &&
                  feq(s, 0.60f, 0.001f));
        check("R7 boundary (220,1600) -> 0.80",
              lp_render_dynamic_resolution_min_scale(220.0f, 1600, &s) == 0 &&
                  feq(s, 0.80f, 0.001f));
        check("R7 (220,1599) stays 0.70 (AND gate)",
              lp_render_dynamic_resolution_min_scale(220.0f, 1599, &s) == 0 &&
                  feq(s, 0.70f, 0.001f));
    }

    /* R8 — resolution profile (trunk test V6). */
    {
        LpRenderResolutionProfile p;
        check("R8 battery saver forces 0.50..0.72, low upscaling",
              lp_render_resolve_resolution_profile(0, 512.0f, 2500, 1,
                                                   &p) == 0 &&
                  p.enabled && feq(p.min_scale, 0.50f, 0.001f) &&
                  feq(p.max_scale, 0.72f, 0.001f) &&
                  !p.high_quality_upscaling);
        check("R8 saver wins even with dynRes on + Ultra budget",
              lp_render_resolve_resolution_profile(1, 512.0f, 2500, 1,
                                                   &p) == 0 &&
                  p.enabled && feq(p.min_scale, 0.50f, 0.001f) &&
                  feq(p.max_scale, 0.72f, 0.001f));
        check("R8 saver off + dynRes off -> disabled, min 0.80, max 1.0",
              lp_render_resolve_resolution_profile(0, 320.0f, 2000, 0,
                                                   &p) == 0 &&
                  !p.enabled && feq(p.min_scale, 0.80f, 0.001f) &&
                  feq(p.max_scale, 1.0f, 0.001f) &&
                  p.high_quality_upscaling);
        check("R8 saver off + dynRes on -> enabled",
              lp_render_resolve_resolution_profile(1, 160.0f, 1300, 0,
                                                   &p) == 0 &&
                  p.enabled && feq(p.min_scale, 0.70f, 0.001f) &&
                  feq(p.max_scale, 1.0f, 0.001f));
    }

    /* R9 — streaming tiers + sync intervals (trunk tests V8/V9). */
    {
        int t = -1;
        check("R9 self avatar -> 0",
              lp_render_avatar_streaming_priority_tier(1, 1, 0, 0, 25.0f,
                                                       &t) == 0 &&
                  t == 0);
        check("R9 self attachment -> 0",
              lp_render_avatar_streaming_priority_tier(0, 0, 1, 1, 25.0f,
                                                       &t) == 0 &&
                  t == 0);
        check("R9 nearby other avatar 15m -> 1",
              lp_render_avatar_streaming_priority_tier(1, 0, 0, 0, 225.0f,
                                                       &t) == 0 &&
                  t == 1);
        check("R9 nearby other attachment 20m -> 1",
              lp_render_avatar_streaming_priority_tier(0, 0, 1, 0, 400.0f,
                                                       &t) == 0 &&
                  t == 1);
        check("R9 distant other avatar 60m -> 2",
              lp_render_avatar_streaming_priority_tier(1, 0, 0, 0, 3600.0f,
                                                       &t) == 0 &&
                  t == 2);
        check("R9 world prim 2m -> 2",
              lp_render_avatar_streaming_priority_tier(0, 0, 0, 0, 4.0f,
                                                       &t) == 0 &&
                  t == 2);
        check("R9 tier boundary 32m exactly -> 1",
              lp_render_avatar_streaming_priority_tier(1, 0, 0, 0, 1024.0f,
                                                       &t) == 0 &&
                  t == 1);
        int64_t ns = -1;
        check("R9 streaming interval 120ms",
              lp_render_sync_interval_ns(1, &ns) == 0 &&
                  ns == 120000000L);
        check("R9 idle interval 500ms",
              lp_render_sync_interval_ns(0, &ns) == 0 &&
                  ns == 500000000L);
    }

    /* R10 — GPU skinning gates (trunk test V10). */
    {
        int v = -1;
        check("R10 opaque face -> no CPU skin",
              lp_render_face_requires_cpu_skinning(0, 1.0f, 0, 0, 0, 0,
                                                   &v) == 0 &&
                  v == 0);
        check("R10 BoM fully-transparent alpha -> no CPU skin",
              lp_render_face_requires_cpu_skinning(0, 1.0f, 0, 1, 1, 1,
                                                   &v) == 0 &&
                  v == 0);
        check("R10 non-BoM alpha texture -> CPU skin",
              lp_render_face_requires_cpu_skinning(0, 1.0f, 0, 0, 1, 0,
                                                   &v) == 0 &&
                  v == 1);
        check("R10 BoM partial cutout -> CPU skin",
              lp_render_face_requires_cpu_skinning(0, 1.0f, 0, 1, 1, 0,
                                                   &v) == 0 &&
                  v == 1);
        check("R10 invisible -> CPU skin",
              lp_render_face_requires_cpu_skinning(0, 1.0f, 1, 1, 0, 0,
                                                   &v) == 0 &&
                  v == 1);
        check("R10 fullbright -> CPU skin",
              lp_render_face_requires_cpu_skinning(1, 1.0f, 0, 0, 0, 0,
                                                   &v) == 0 &&
                  v == 1);
        check("R10 alpha 0.5 -> CPU skin",
              lp_render_face_requires_cpu_skinning(0, 0.5f, 0, 0, 0, 0,
                                                   &v) == 0 &&
                  v == 1);
        check("R10 whole-mesh gate: 26 bones all rigged -> GPU ok",
              lp_render_can_use_opaque_gpu_skinning(1, 1, 0, 26, 1, 0,
                                                    &v) == 0 &&
                  v == 1);
        check("R10 whole-mesh gate: partially rigged -> not ok",
              lp_render_can_use_opaque_gpu_skinning(1, 1, 0, 26, 0, 0,
                                                    &v) == 0 &&
                  v == 0);
        check("R10 whole-mesh gate: cpuSkinRequired -> not ok",
              lp_render_can_use_opaque_gpu_skinning(1, 1, 1, 26, 1, 0,
                                                    &v) == 0 &&
                  v == 0);
        check("R10 whole-mesh gate: 0 bones -> not ok",
              lp_render_can_use_opaque_gpu_skinning(1, 1, 0, 0, 1, 0,
                                                    &v) == 0 &&
                  v == 0);
        check("R10 whole-mesh gate: 256 bones -> not ok",
              lp_render_can_use_opaque_gpu_skinning(1, 1, 0, 256, 1, 0,
                                                    &v) == 0 &&
                  v == 0);
    }

    /* V1 — VSync keys (trunk test V11). */
    {
        LpVSyncMode m = LP_VSYNC_STRICT;
        check("V1 byKey adaptive",
              lp_vsync_mode_by_key("adaptive", &m) == 0 &&
                  m == LP_VSYNC_ADAPTIVE);
        check("V1 byKey STRICT case-insensitive",
              lp_vsync_mode_by_key("STRICT", &m) == 0 &&
                  m == LP_VSYNC_STRICT);
        check("V1 byKey low_latency",
              lp_vsync_mode_by_key("low_latency", &m) == 0 &&
                  m == LP_VSYNC_LOW_LATENCY);
        check("V1 byKey unknown -> ADAPTIVE",
              lp_vsync_mode_by_key("unknown", &m) == 0 &&
                  m == LP_VSYNC_ADAPTIVE);
        check("V1 byKey NULL -> ADAPTIVE",
              lp_vsync_mode_by_key(nullptr, &m) == 0 &&
                  m == LP_VSYNC_ADAPTIVE);
        char key[16];
        check("V1 mode key strict",
              lp_vsync_mode_key(LP_VSYNC_STRICT, key, sizeof(key)) == 0 &&
                  std::strcmp(key, "strict") == 0);
        check("V1 mode key low_latency",
              lp_vsync_mode_key(LP_VSYNC_LOW_LATENCY, key, sizeof(key)) == 0 &&
                  std::strcmp(key, "low_latency") == 0);
    }

    /* V2 — refresh sanitise + divisor. */
    {
        float hz = -1.0f;
        check("V2 NaN -> 60",
              lp_vsync_sanitize_refresh_hz(NAN, &hz) == 0 &&
                  feq(hz, 60.0f, 0.001f));
        check("V2 0 -> 60",
              lp_vsync_sanitize_refresh_hz(0.0f, &hz) == 0 &&
                  feq(hz, 60.0f, 0.001f));
        check("V2 1000 -> 240",
              lp_vsync_sanitize_refresh_hz(1000.0f, &hz) == 0 &&
                  feq(hz, 240.0f, 0.001f));
        check("V2 10 -> 24",
              lp_vsync_sanitize_refresh_hz(10.0f, &hz) == 0 &&
                  feq(hz, 24.0f, 0.001f));
        check("V2 120 -> 120",
              lp_vsync_sanitize_refresh_hz(120.0f, &hz) == 0 &&
                  feq(hz, 120.0f, 0.001f));
        int d = -1;
        check("V2 divisor 120/30 -> 4",
              lp_vsync_divisor_for_target(120.0f, 30.0f, &d) == 0 && d == 4);
        check("V2 divisor 60/30 -> 2",
              lp_vsync_divisor_for_target(60.0f, 30.0f, &d) == 0 && d == 2);
        check("V2 divisor 90/30 -> 3",
              lp_vsync_divisor_for_target(90.0f, 30.0f, &d) == 0 && d == 3);
        check("V2 divisor 144/30 -> 5",
              lp_vsync_divisor_for_target(144.0f, 30.0f, &d) == 0 && d == 5);
        check("V2 divisor target 0 -> 1",
              lp_vsync_divisor_for_target(120.0f, 0.0f, &d) == 0 && d == 1);
    }

    /* V3 — power-state derivations. */
    {
        int v = -1;
        LpDevicePowerState p = power_state(0, 15, 0, 0, 0);
        check("V3 low battery 15% unplugged -> constrained",
              lp_device_power_is_constrained(&p, &v) == 0 && v == 1);
        p = power_state(0, 0, 0, 0, 0);
        check("V3 battery 0% is NOT low battery",
              lp_device_power_is_constrained(&p, &v) == 0 && v == 0);
        p = power_state(0, 21, 0, 0, 0);
        check("V3 battery 21% unplugged -> not constrained",
              lp_device_power_is_constrained(&p, &v) == 0 && v == 0);
        p = power_state(1, 80, 1, 0, 0);
        check("V3 OS saver charging -> constrained",
              lp_device_power_is_constrained(&p, &v) == 0 && v == 1);
        p = power_state(1, 90, 0, 1, 0);
        check("V3 thermal charging -> constrained",
              lp_device_power_is_constrained(&p, &v) == 0 && v == 1);
        p = power_state(1, 100, 0, 0, 1);
        check("V3 app saver -> constrained",
              lp_device_power_is_constrained(&p, &v) == 0 && v == 1);
        p = power_state(1, 80, 0, 0, 0);
        check("V3 charging 80% -> not constrained",
              lp_device_power_is_constrained(&p, &v) == 0 && v == 0);
        p = power_state(0, 75, 0, 0, 0);
        check("V3 unplugged 75% -> unplugged-normal",
              lp_device_power_is_unplugged_normal(&p, &v) == 0 && v == 1);
        p = power_state(0, 15, 0, 0, 0);
        check("V3 unplugged 15% -> NOT unplugged-normal",
              lp_device_power_is_unplugged_normal(&p, &v) == 0 && v == 0);
        p = power_state(1, 85, 0, 0, 0);
        check("V3 charging -> NOT unplugged-normal",
              lp_device_power_is_unplugged_normal(&p, &v) == 0 && v == 0);
    }

    /* V4 — adaptive decisions (trunk test V12). */
    {
        LpVSyncDecision d;
        LpDevicePowerState p = power_state(1, 85, 0, 0, 0);
        check("V4 charging 120Hz -> interval 1, 120 FPS, headRoom 0.06",
              lp_vsync_resolve(LP_VSYNC_ADAPTIVE, 120.0f, &p, 0, &d) == 0 &&
                  d.vsync_interval == 1 &&
                  feq(d.target_fps, 120.0f, 0.1f) &&
                  feq(d.head_room_ratio, 0.06f, 0.001f) &&
                  !d.fixed_source_compatibility &&
                  std::strcmp(d.status_badge, "Adapt 120Hz") == 0);
        p = power_state(0, 75, 0, 0, 0);
        check("V4 unplugged 75% 120Hz -> interval 2, 60 FPS, fixed",
              lp_vsync_resolve(LP_VSYNC_ADAPTIVE, 120.0f, &p, 0, &d) == 0 &&
                  d.vsync_interval == 2 &&
                  feq(d.target_fps, 60.0f, 0.1f) &&
                  d.fixed_source_compatibility &&
                  std::strcmp(d.status_badge, "Adapt 60Hz") == 0);
        p = power_state(0, 70, 0, 0, 0);
        check("V4 unplugged 70% 90Hz -> interval 1, hint 60 (VRR, still 90 FPS)",
              lp_vsync_resolve(LP_VSYNC_ADAPTIVE, 90.0f, &p, 0, &d) == 0 &&
                  d.vsync_interval == 1 &&
                  feq(d.target_fps, 90.0f, 0.1f) &&
                  feq(d.surface_frame_rate_hint, 60.0f, 0.1f));
        p = power_state(0, 35, 0, 0, 0);
        check("V4 unplugged 35% 90Hz -> interval 2, 45 FPS",
              lp_vsync_resolve(LP_VSYNC_ADAPTIVE, 90.0f, &p, 0, &d) == 0 &&
                  d.vsync_interval == 2 &&
                  feq(d.target_fps, 45.0f, 0.1f));
        const LpDevicePowerState constrained[3] = {
            power_state(0, 15, 0, 0, 0), power_state(1, 80, 1, 0, 0),
            power_state(1, 90, 0, 1, 0)};
        const char* badges[3] = {"Adapt 30Hz (low-bat)",
                                 "Adapt 30Hz (saver)",
                                 "Adapt 30Hz (thermal)"};
        int all_eco = 1;
        for (int i = 0; i < 3; i++) {
            if (lp_vsync_resolve(LP_VSYNC_ADAPTIVE, 120.0f,
                                 &constrained[i], 0, &d) != 0 ||
                d.vsync_interval != 4 ||
                !feq(d.target_fps, 30.0f, 0.1f) ||
                !d.fixed_source_compatibility ||
                std::strcmp(d.status_badge, badges[i]) != 0)
                all_eco = 0;
        }
        check("V4 low-bat / saver / thermal 120Hz -> 4, 30 FPS, reason badge",
              all_eco);
        p = power_state(0, 75, 0, 0, 0);
        check("V4 unplugged 75% 60Hz -> interval 1, 60 FPS",
              lp_vsync_resolve(LP_VSYNC_ADAPTIVE, 60.0f, &p, 0, &d) == 0 &&
                  d.vsync_interval == 1 &&
                  feq(d.target_fps, 60.0f, 0.1f));
        check("V4 unplugged 75% 60Hz stepped -> interval 2, 30 FPS (load)",
              lp_vsync_resolve(LP_VSYNC_ADAPTIVE, 60.0f, &p, 1, &d) == 0 &&
                  d.vsync_interval == 2 &&
                  feq(d.target_fps, 30.0f, 0.1f) &&
                  std::strcmp(d.status_badge, "Adapt 30Hz") == 0);
        check("V4 unplugged 75% 144Hz -> interval 2, 72 FPS",
              lp_vsync_resolve(LP_VSYNC_ADAPTIVE, 144.0f, &p, 0, &d) == 0 &&
                  d.vsync_interval == 2 &&
                  feq(d.target_fps, 72.0f, 0.1f));
    }

    /* V5 — battery saver caps all modes (trunk test V13). */
    {
        LpVSyncDecision d;
        LpDevicePowerState p = power_state(1, 100, 0, 0, 1);
        const LpVSyncMode modes[3] = {LP_VSYNC_ADAPTIVE, LP_VSYNC_STRICT,
                                      LP_VSYNC_LOW_LATENCY};
        int all_ok = 1;
        for (int i = 0; i < 3; i++) {
            if (lp_vsync_resolve(modes[i], 60.0f, &p, 0, &d) != 0 ||
                d.vsync_interval != 2 ||
                !feq(d.target_fps, 30.0f, 0.1f) ||
                std::strcmp(d.status_badge, "Eco 30Hz") != 0)
                all_ok = 0;
            if (lp_vsync_resolve(modes[i], 120.0f, &p, 0, &d) != 0 ||
                d.vsync_interval != 4 ||
                !feq(d.target_fps, 30.0f, 0.1f))
                all_ok = 0;
        }
        check("V5 app saver caps all 3 modes to 30 FPS (60->2, 120->4)",
              all_ok);
        check("V5 eco decision headRoom 0.12, history 12, fixed",
              lp_vsync_resolve(LP_VSYNC_LOW_LATENCY, 60.0f, &p, 0,
                               &d) == 0 &&
                  feq(d.head_room_ratio, 0.12f, 0.001f) &&
                  d.history_size == 12 && d.fixed_source_compatibility &&
                  feq(d.surface_frame_rate_hint, 30.0f, 0.001f));
    }

    /* V6 — strict vs low-latency (trunk test V14). */
    {
        LpVSyncDecision d;
        LpDevicePowerState p = power_state(0, 80, 0, 0, 0);
        check("V6 strict 60Hz: interval 1, headRoom 0.15, history 15, fixed",
              lp_vsync_resolve(LP_VSYNC_STRICT, 60.0f, &p, 0, &d) == 0 &&
                  d.vsync_interval == 1 &&
                  feq(d.head_room_ratio, 0.15f, 0.001f) &&
                  d.history_size == 15 && d.fixed_source_compatibility &&
                  feq(d.scale_rate, 0.125f, 0.001f) &&
                  std::strcmp(d.status_badge, "Strict 60Hz") == 0);
        check("V6 low-latency 120Hz: headRoom 0, history 5, hint 0, not fixed",
              lp_vsync_resolve(LP_VSYNC_LOW_LATENCY, 120.0f, &p, 0,
                               &d) == 0 &&
                  d.vsync_interval == 1 &&
                  feq(d.head_room_ratio, 0.0f, 0.001f) &&
                  d.history_size == 5 &&
                  feq(d.surface_frame_rate_hint, 0.0f, 0.001f) &&
                  !d.fixed_source_compatibility &&
                  feq(d.scale_rate, 0.20f, 0.001f) &&
                  std::strcmp(d.status_badge, "Low-Lat 120Hz") == 0);
    }

    /* V7 — hysteresis (trunk test V15, custom 4/6 thresholds). */
    {
        LpVSyncLoadState st;
        lp_vsync_load_init(&st);
        st.step_down_behind_frames = 4;
        st.step_up_healthy_frames = 6;
        int tr = -1;
        check("V7 single glitch does not flip",
              lp_vsync_load_record(&st, 1, &tr) == 0 && tr == 0 &&
                  !st.stepped_down &&
                  lp_vsync_load_record(&st, 0, &tr) == 0 && tr == 0 &&
                  !st.stepped_down);
        check("V7 3 behind frames do not flip",
              lp_vsync_load_record(&st, 1, &tr) == 0 && tr == 0 &&
                  lp_vsync_load_record(&st, 1, &tr) == 0 && tr == 0 &&
                  lp_vsync_load_record(&st, 1, &tr) == 0 && tr == 0 &&
                  !st.stepped_down);
        check("V7 4th behind frame flips stepped-down",
              lp_vsync_load_record(&st, 1, &tr) == 0 && tr == 1 &&
                  st.stepped_down);
        LpDevicePowerState p = power_state(1, 90, 0, 0, 0);
        LpVSyncDecision d;
        check("V7 stepped resolve 60Hz -> interval 2, 30 FPS, stepped flag",
              lp_vsync_resolve(LP_VSYNC_ADAPTIVE, 60.0f, &p, 1, &d) == 0 &&
                  d.vsync_interval == 2 &&
                  feq(d.target_fps, 30.0f, 0.1f) && d.stepped_down_for_load &&
                  d.fixed_source_compatibility);
        check("V7 5 healthy frames do not restore",
              [&] {
                  for (int i = 0; i < 5; i++) {
                      if (lp_vsync_load_record(&st, 0, &tr) != 0 ||
                          tr != 0 || !st.stepped_down)
                          return 0;
                  }
                  return 1;
              }());
        check("V7 6th healthy frame restores full 60 FPS",
              lp_vsync_load_record(&st, 0, &tr) == 0 && tr == 1 &&
                  !st.stepped_down);
        check("V7 recovered resolve 60Hz -> interval 1, 60 FPS",
              lp_vsync_resolve(LP_VSYNC_ADAPTIVE, 60.0f, &p, 0, &d) == 0 &&
                  d.vsync_interval == 1 &&
                  feq(d.target_fps, 60.0f, 0.1f) && !d.stepped_down_for_load);
        check("V7 reset clears state",
              lp_vsync_load_reset(&st) == 0 && !st.stepped_down &&
                  st.behind_frames == 0 && st.healthy_frames == 0);
        LpVSyncLoadState def;
        check("V7 init fills trunk defaults 6/90",
              lp_vsync_load_init(&def) == 0 &&
                  def.step_down_behind_frames == 6 &&
                  def.step_up_healthy_frames == 90);
    }

    /* V8 — live frame pacing (trunk test V16, the LIVE gate). */
    {
        LpVSyncDecision d60, d30;
        LpDevicePowerState battery70 = power_state(0, 70, 0, 0, 0);
        LpDevicePowerState thermal = power_state(1, 100, 0, 1, 0);
        lp_vsync_resolve(LP_VSYNC_ADAPTIVE, 120.0f, &battery70, 0, &d60);
        lp_vsync_resolve(LP_VSYNC_ADAPTIVE, 90.0f, &thermal, 0, &d30);
        const int64_t vsync120 = 1000000000L / 120L;
        int64_t last = 0;
        int count60 = 0;
        for (int tick = 1; tick <= 120; tick++) {
            int64_t t = tick * vsync120;
            int render = 0;
            lp_vsync_should_render_frame(t, last, &d60, 0, &render);
            if (render) {
                count60++;
                last = t;
            }
        }
        check("V8 120Hz adaptive battery -> exactly 60 rendered frames",
              count60 == 60);
        const int64_t vsync90 = 1000000000L / 90L;
        last = 0;
        int count30 = 0;
        for (int tick = 1; tick <= 90; tick++) {
            int64_t t = tick * vsync90;
            int render = 0;
            lp_vsync_should_render_frame(t, last, &d30, 0, &render);
            if (render) {
                count30++;
                last = t;
            }
        }
        check("V8 90Hz thermal -> exactly 30 rendered frames",
              count30 == 30);
        int render = 0;
        check("V8 cubemap capture bypasses the gate",
              lp_vsync_should_render_frame(10000000L, 1000000L, &d30, 1,
                                           &render) == 0 &&
                  render == 1);
        check("V8 first frame always renders",
              lp_vsync_should_render_frame(10000000L, 0, &d30, 0,
                                           &render) == 0 &&
                  render == 1);
        check("V8 clock rewind renders",
              lp_vsync_should_render_frame(1000000L, 2000000L, &d30, 0,
                                           &render) == 0 &&
                  render == 1);
        LpVSyncDecision strict;
        lp_vsync_resolve(LP_VSYNC_STRICT, 60.0f, &battery70, 0, &strict);
        check("V8 interval 1 decision renders every frame",
              lp_vsync_should_render_frame(16666666L, 1000000L, &strict, 0,
                                           &render) == 0 &&
                  render == 1);
    }

    /* P1 — predictive tuning. */
    {
        int n = -1;
        float f = -1.0f;
        int64_t ms = -1;
        check("P1 max requests 12 normal / 5 battery saver",
              lp_predictive_max_requests_per_pass(0, &n) == 0 && n == 12 &&
                  lp_predictive_max_requests_per_pass(1, &n) == 0 &&
                  n == 5);
        check("P1 near halo 18m normal / 10m battery saver",
              lp_predictive_near_halo_radius_meters(0, &f) == 0 &&
                  feq(f, 18.0f, 0.001f) &&
                  lp_predictive_near_halo_radius_meters(1, &f) == 0 &&
                  feq(f, 10.0f, 0.001f));
        check("P1 tick interval 240ms / 120ms on significant move",
              lp_predictive_effective_interval_ms(0, &ms) == 0 &&
                  ms == 240 &&
                  lp_predictive_effective_interval_ms(1, &ms) == 0 &&
                  ms == 120);
        check("P1 outer range 160m -> 188.8m (CORRECTED cycle 120: "
              "trunk takes min(draw*1.18, draw+36), not the sum)",
              lp_predictive_outer_range_meters(160.0f, &f) == 0 &&
                  feq(f, 188.8f, 0.01f));
        check("P1 mip: avatar <=28m -> 128",
              lp_predictive_select_target_mip_dimension(20.0f, 2.0f, 1, 0,
                                                        &n) == 0 &&
                  n == 128);
        check("P1 mip: avatar far -> 64",
              lp_predictive_select_target_mip_dimension(40.0f, 2.0f, 1, 0,
                                                        &n) == 0 &&
                  n == 64);
        check("P1 mip: near non-avatar -> 64",
              lp_predictive_select_target_mip_dimension(20.0f, 1.0f, 0, 0,
                                                        &n) == 0 &&
                  n == 64);
        check("P1 mip: far small non-avatar -> 32",
              lp_predictive_select_target_mip_dimension(100.0f, 1.0f, 0, 0,
                                                        &n) == 0 &&
                  n == 32);
        check("P1 mip: far big non-avatar (ratio >= 0.14) -> 64",
              lp_predictive_select_target_mip_dimension(100.0f, 20.0f, 0, 0,
                                                        &n) == 0 &&
                  n == 64);
        check("P1 mip: battery saver caps avatar to 64",
              lp_predictive_select_target_mip_dimension(20.0f, 2.0f, 1, 1,
                                                        &n) == 0 &&
                  n == 64);
        check("P1 mip: battery saver caps non-avatar to 32",
              lp_predictive_select_target_mip_dimension(20.0f, 1.0f, 0, 1,
                                                        &n) == 0 &&
                  n == 32);
    }

    /* S1 — session verbs fail honestly with the trunk defaults. */
    {
        LpRenderPrefs s;
        check("S1 get_settings echoes MID defaults + LP_NOT_LINKED",
              lp_render_get_prefs(&s) == LP_NOT_LINKED &&
                  feq(s.snapshot.draw_distance_meters, 128.0f, 0.001f) &&
                  s.snapshot.max_drawn_objects == 1000 &&
                  feq(s.snapshot.lod_factor, 1.25f, 0.001f) &&
                  s.vsync_mode == LP_VSYNC_ADAPTIVE &&
                  s.predictive_texture_preloading == 1 &&
                  s.battery_saver_enabled == 0 &&
                  s.haptic_feedback_enabled == 1);
        check("S1 set_settings LP_NOT_LINKED",
              lp_render_set_prefs(&s) == LP_NOT_LINKED);
        char json[64];
        check("S1 get_saved_presets echoes [] + LP_NOT_LINKED",
              lp_render_get_saved_presets(json, sizeof(json)) ==
                      LP_NOT_LINKED &&
                  std::strcmp(json, "[]") == 0);
        check("S1 set_saved_presets LP_NOT_LINKED",
              lp_render_set_saved_presets("[]") == LP_NOT_LINKED);
        LpVSyncDecision d;
        check("S1 get_vsync_decision LP_NOT_LINKED (never fabricated)",
              lp_render_get_vsync_decision(LP_VSYNC_ADAPTIVE, &d) ==
                  LP_NOT_LINKED);
        LpDisplayPowerTelemetry t;
        check("S1 get_display_power_telemetry LP_NOT_LINKED",
              lp_render_get_display_power_telemetry(&t) == LP_NOT_LINKED);
    }

    /* E1 — NULL-out errors. */
    {
        float f = 0.0f;
        int n = 0;
        int64_t ns = 0;
        LpGraphicsQualitySnapshot s;
        lp_render_preset_by_level(LP_GRAPHICS_PRESET_MID, &s);
        check("E1 clamp NULL out",
              lp_render_clamp_draw_distance(100.0f, nullptr) == 1 &&
                  lp_render_clamp_max_objects(1000, nullptr) == 1 &&
                  lp_render_clamp_lod_factor(1.0f, nullptr) == 1);
        check("E1 preset NULL out",
              lp_render_preset_by_level(0, nullptr) == 1 &&
                  lp_render_preset_by_key("mid", nullptr) == 1 &&
                  lp_render_preset_key(0, nullptr, 8) == 1 &&
                  lp_render_preset_label(0, nullptr, 8) == 1);
        check("E1 snapshot NULL",
              lp_render_snapshot_clamped(nullptr, &s) == 1 &&
                  lp_render_snapshot_clamped(&s, nullptr) == 1 &&
                  lp_render_snapshot_approx_equals(nullptr, &s, &n) == 1 &&
                  lp_render_matching_preset(nullptr, &n) == 1 &&
                  lp_render_nearest_preset_level(nullptr, &n) == 1);
        check("E1 dyn-res / profile / shadows NULL out",
              lp_render_dynamic_resolution_min_scale(100.0f, 1000,
                                                    nullptr) == 1 &&
                  lp_render_resolve_resolution_profile(1, 100.0f, 1000, 0,
                                                       nullptr) == 1 &&
                  lp_render_should_cast_shadows(0, 0, 10.0f, 1.0f, 100.0f,
                                                1, nullptr) == 1 &&
                  lp_render_avatar_streaming_priority_tier(0, 0, 0, 0, 1.0f,
                                                           nullptr) == 1 &&
                  lp_render_sync_interval_ns(1, nullptr) == 1);
        check("E1 skinning NULL out",
              lp_render_face_requires_cpu_skinning(0, 1.0f, 0, 0, 0, 0,
                                                   nullptr) == 1 &&
                  lp_render_can_use_opaque_gpu_skinning(1, 1, 0, 26, 1, 0,
                                                        nullptr) == 1);
        LpDevicePowerState p = power_state(1, 100, 0, 0, 0);
        LpVSyncDecision d;
        check("E1 vsync NULL out",
              lp_vsync_mode_by_key("adaptive", nullptr) == 1 &&
                  lp_vsync_mode_key(LP_VSYNC_ADAPTIVE, nullptr, 8) == 1 &&
                  lp_vsync_sanitize_refresh_hz(60.0f, nullptr) == 1 &&
                  lp_vsync_divisor_for_target(60.0f, 30.0f, nullptr) == 1 &&
                  lp_device_power_is_constrained(nullptr, &n) == 1 &&
                  lp_device_power_is_unplugged_normal(&p, nullptr) == 1 &&
                  lp_vsync_resolve(LP_VSYNC_ADAPTIVE, 60.0f, nullptr, 0,
                                   &d) == 1 &&
                  lp_vsync_resolve(LP_VSYNC_ADAPTIVE, 60.0f, &p, 0,
                                   nullptr) == 1 &&
                  lp_vsync_should_render_frame(1, 0, nullptr, 0, &n) == 1);
        check("E1 load-state NULL",
              lp_vsync_load_init(nullptr) == 1 &&
                  lp_vsync_load_record(nullptr, 1, &n) == 1 &&
                  lp_vsync_load_reset(nullptr) == 1);
        check("E1 predictive NULL out",
              lp_predictive_max_requests_per_pass(0, nullptr) == 1 &&
                  lp_predictive_near_halo_radius_meters(0, nullptr) == 1 &&
                  lp_predictive_effective_interval_ms(0, nullptr) == 1 &&
                  lp_predictive_outer_range_meters(100.0f, nullptr) == 1 &&
                  lp_predictive_select_target_mip_dimension(10.0f, 1.0f, 0,
                                                            0,
                                                            nullptr) == 1);
        check("E1 codec NULL out",
              lp_render_preset_name_sanitize("x", nullptr, 8) == 1 &&
                  lp_render_preset_codec_encode(nullptr, 1, nullptr, 8) == 1 &&
                  lp_render_preset_codec_decode("[]", nullptr, 0,
                                                nullptr) == 1);
        check("E1 session verbs NULL",
              lp_render_get_prefs(nullptr) == LP_INVALID_ARGUMENT &&
                  lp_render_set_prefs(nullptr) == LP_INVALID_ARGUMENT &&
                  lp_render_get_saved_presets(nullptr, 8) ==
                      LP_INVALID_ARGUMENT &&
                  lp_render_set_saved_presets(nullptr) ==
                      LP_INVALID_ARGUMENT &&
                  lp_render_get_vsync_decision(LP_VSYNC_ADAPTIVE,
                                               nullptr) ==
                      LP_INVALID_ARGUMENT &&
                  lp_render_get_display_power_telemetry(nullptr) ==
                      LP_INVALID_ARGUMENT);
        (void)f;
        (void)ns;
    }

    std::printf("render_settings: %d check(s) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
