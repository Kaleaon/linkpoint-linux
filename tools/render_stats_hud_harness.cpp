/*
 * render_stats_hud_harness — non-Qt check of the
 * mirror-cycle-416 compact render-stats HUD toggle
 * contract (Dec 10, 2026: Android
 * b3e3f113104f62e5b53bcc1937bfb9afa1f5defe, parent
 * 087c87c7; commit diff read via gh.py). Vectors
 * transcribe the trunk diff + its two test files
 * (DeclutterUiContractTest, DeveloperSettingsTest).
 * Pure resolvers computed FOR REAL by the stub; no
 * persistence/session verb (D-C416-1).
 */
#include <cstdio>
#include <cstring>
#include <cstdint>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check_int(const char* name, long long got,
                      long long want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %lld\n      want: %lld\n",
                    got, want);
        failures++;
    }
}
static void check_true(const char* name, int cond) {
    check_int(name, cond ? 1 : 0, 1);
}
static void check_str(const char* name, const char* got,
                      const char* want) {
    checks++;
    const int ok = got && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %s\n      want: %s\n",
                    got ? got : "(null)", want);
        failures++;
    }
}

int main() {
    /* Preference keys + defaults (Prefs.kt +5;
     * DeveloperSettingsTest: compact strip defaults OFF,
     * round-trips through Prefs). */
    check_str("prefs key show_render_stats",
              LP_RENDER_STATS_PREFS_KEY, "show_render_stats");
    check_int("showRenderStats default false",
              LP_RENDER_STATS_DEFAULT, 0);
    check_str("prefs key performance_monitor_enabled",
              LP_PERF_MONITOR_PREFS_KEY,
              "performance_monitor_enabled");
    check_int("perf monitor default false",
              LP_PERF_MONITOR_DEFAULT, 0);

    /* Ids (DeclutterUiContractTest pins both testTags). */
    check_str("overlay id", LP_RENDER_STATS_OVERLAY_ID,
              "world_render_stats_overlay");
    check_str("chip id", LP_RENDER_STATS_TOGGLE_CHIP_ID,
              "world_stats_toggle_chip");
    check_str("chip icon Speed", LP_RENDER_STATS_CHIP_ICON,
              "Speed");
    check_str("world tools subtitle", LP_WORLD_TOOLS_SUBTITLE,
              "Photo, Stats, Gestures, Search, Camera & "
              "Tap Mode");

    /* Strip/chip geometry. */
    check_true("strip alpha 0.78",
               LP_RENDER_STATS_STRIP_ALPHA > 0.779f &&
               LP_RENDER_STATS_STRIP_ALPHA < 0.781f);
    check_int("strip padding h 8",
              LP_RENDER_STATS_STRIP_PADDING_H, 8);
    check_int("strip padding v 5",
              LP_RENDER_STATS_STRIP_PADDING_V, 5);
    check_int("chip min height 48",
              LP_RENDER_STATS_CHIP_MIN_HEIGHT, 48);

    /* Default + prefs-seeded host state (ViewerHost
     * MutableStateFlow(prefs.showRenderStats)). */
    LpRenderStatsState st;
    check_int("default state ok",
              lp_render_stats_default_state(&st), LP_OK);
    check_int("default show off", st.show_render_stats, 0);
    check_int("default perf off",
              st.performance_monitor_enabled, 0);
    check_int("default NULL invalid",
              lp_render_stats_default_state(nullptr),
              LP_INVALID_ARGUMENT);
    check_int("from prefs ok",
              lp_render_stats_state_from_prefs(1, 0, &st),
              LP_OK);
    check_int("from prefs show on", st.show_render_stats, 1);
    check_int("from prefs perf off",
              st.performance_monitor_enabled, 0);
    check_int("from prefs nonzero normalizes",
              lp_render_stats_state_from_prefs(7, -3, &st),
              LP_OK);
    check_int("normalized show 1", st.show_render_stats, 1);
    check_int("normalized perf 1",
              st.performance_monitor_enabled, 1);
    check_int("from prefs NULL invalid",
              lp_render_stats_state_from_prefs(0, 0, nullptr),
              LP_INVALID_ARGUMENT);

    /* HUD precedence: if(perf) overlay else-if(show)
     * compact strip, else nothing (D-C416-2). */
    check_int("hud none when both off",
              lp_render_stats_hud_mode(0, 0),
              LP_RENDER_STATS_HUD_NONE);
    check_int("hud compact when show only",
              lp_render_stats_hud_mode(1, 0),
              LP_RENDER_STATS_HUD_COMPACT);
    check_int("hud perf when perf only",
              lp_render_stats_hud_mode(0, 1),
              LP_RENDER_STATS_HUD_PERF_MONITOR);
    check_int("hud perf wins over compact",
              lp_render_stats_hud_mode(1, 1),
              LP_RENDER_STATS_HUD_PERF_MONITOR);
    check_int("hud enum none 0", LP_RENDER_STATS_HUD_NONE, 0);
    check_int("hud enum compact 1",
              LP_RENDER_STATS_HUD_COMPACT, 1);
    check_int("hud enum perf 2",
              LP_RENDER_STATS_HUD_PERF_MONITOR, 2);

    /* statsVisible = show || perf (chip active + the
     * active-tools indicator term). */
    check_int("visible 0/0", lp_render_stats_visible(0, 0), 0);
    check_int("visible 1/0", lp_render_stats_visible(1, 0), 1);
    check_int("visible 0/1", lp_render_stats_visible(0, 1), 1);
    check_int("visible 1/1", lp_render_stats_visible(1, 1), 1);

    /* Chip label + content description. */
    check_str("chip label hidden",
              lp_render_stats_chip_label(0), "Stats");
    check_str("chip label visible",
              lp_render_stats_chip_label(1),
              "Stats \xC2\xB7 ON");
    check_str("chip cd hidden",
              lp_render_stats_chip_content_description(0),
              "Show Filament and OpenGL ES render stats");
    check_str("chip cd visible",
              lp_render_stats_chip_content_description(1),
              "Hide Filament and OpenGL ES render stats");

    /* Toggle action, all four states (D-C416-3). */
    LpRenderStatsToggleAction a;
    check_int("toggle hidden ok",
              lp_render_stats_toggle_action(0, 0, &a), LP_OK);
    check_int("hidden->show on", a.next_show_render_stats, 1);
    check_int("hidden->write show",
              a.write_show_render_stats, 1);
    check_int("hidden->perf stays off",
              a.next_performance_monitor_enabled, 0);
    check_int("hidden->no perf write",
              a.write_performance_monitor_enabled, 0);
    check_int("toggle compact ok",
              lp_render_stats_toggle_action(1, 0, &a), LP_OK);
    check_int("compact->show off", a.next_show_render_stats, 0);
    check_int("compact->write show",
              a.write_show_render_stats, 1);
    check_int("compact->perf off",
              a.next_performance_monitor_enabled, 0);
    check_int("compact->no perf write (was off)",
              a.write_performance_monitor_enabled, 0);
    check_int("toggle perf-only ok",
              lp_render_stats_toggle_action(0, 1, &a), LP_OK);
    check_int("perf-only->show off (setter still called)",
              a.next_show_render_stats, 0);
    check_int("perf-only->write show",
              a.write_show_render_stats, 1);
    check_int("perf-only->perf cleared",
              a.next_performance_monitor_enabled, 0);
    check_int("perf-only->write perf",
              a.write_performance_monitor_enabled, 1);
    check_int("toggle both ok",
              lp_render_stats_toggle_action(1, 1, &a), LP_OK);
    check_int("both->show off", a.next_show_render_stats, 0);
    check_int("both->write show", a.write_show_render_stats, 1);
    check_int("both->perf cleared",
              a.next_performance_monitor_enabled, 0);
    check_int("both->write perf",
              a.write_performance_monitor_enabled, 1);
    check_int("toggle NULL invalid",
              lp_render_stats_toggle_action(0, 0, nullptr),
              LP_INVALID_ARGUMENT);
    /* Round trip: hidden -> compact -> hidden. */
    lp_render_stats_toggle_action(0, 0, &a);
    check_int("roundtrip hud compact",
              lp_render_stats_hud_mode(
                  a.next_show_render_stats,
                  a.next_performance_monitor_enabled),
              LP_RENDER_STATS_HUD_COMPACT);
    lp_render_stats_toggle_action(
        a.next_show_render_stats,
        a.next_performance_monitor_enabled, &a);
    check_int("roundtrip hud none",
              lp_render_stats_hud_mode(
                  a.next_show_render_stats,
                  a.next_performance_monitor_enabled),
              LP_RENDER_STATS_HUD_NONE);

    /* Breadcrumb (ViewerHost.setShowRenderStats). */
    check_str("breadcrumb category",
              LP_RENDER_STATS_BREADCRUMB_CATEGORY, "settings");
    check_str("breadcrumb shown",
              lp_render_stats_breadcrumb_message(1),
              "Render stats HUD shown");
    check_str("breadcrumb hidden",
              lp_render_stats_breadcrumb_message(0),
              "Render stats HUD hidden");

    /* DeveloperSettings copy (both branches, verbatim). */
    check_str("dev subtitle perf on",
              lp_dev_settings_perf_subtitle(1),
              "Live renderer & memory HUD enabled on "
              "World view");
    check_str("dev subtitle perf off",
              lp_dev_settings_perf_subtitle(0),
              "Uses World Tools Stats toggle (hidden by "
              "default)");
    check_str("dev summary perf on",
              lp_dev_settings_perf_summary(1),
              "Enabled \xE2\x80\x94 overlays real-time FPS, "
              "frame time (ms), drawn/culled object counts, "
              "VRAM budget usage, GPU skinning, and mipmap "
              "preloading on World view.");
    check_str("dev summary perf off",
              lp_dev_settings_perf_summary(0),
              "Disabled \xE2\x80\x94 compact stats remain "
              "hidden unless turned on via World Tools "
              "\xE2\x86\x92 Stats.");

    /* Compact strip cull suffix. */
    char buf[64];
    check_int("cull suffix 0 ok",
              lp_render_stats_cull_suffix(0, buf, sizeof buf),
              LP_OK);
    check_str("cull suffix 0 empty", buf, "");
    check_int("cull suffix neg ok",
              lp_render_stats_cull_suffix(-5, buf, sizeof buf),
              LP_OK);
    check_str("cull suffix neg empty", buf, "");
    check_int("cull suffix 12 ok",
              lp_render_stats_cull_suffix(12, buf, sizeof buf),
              LP_OK);
    check_str("cull suffix 12", buf, " (12 culled)");
    check_int("cull suffix NULL invalid",
              lp_render_stats_cull_suffix(1, nullptr, 64),
              LP_INVALID_ARGUMENT);
    check_int("cull suffix len 0 invalid",
              lp_render_stats_cull_suffix(1, buf, 0),
              LP_INVALID_ARGUMENT);

    /* Non-regression: movement fields stay separate
     * (forward/back untouched by this piece). */
    LpMovementInput mv;
    mv.fwd = 1;
    mv.turn = -1;
    check_int("movement fwd separate", mv.fwd, 1);
    check_int("movement turn separate", mv.turn, -1);

    std::printf("render_stats_hud_harness: %d checks, %d "
                "failures\n", checks, failures);
    return failures ? 1 : 0;
}
