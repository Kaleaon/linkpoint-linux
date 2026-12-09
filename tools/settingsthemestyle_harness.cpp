/*
 * settingsthemestyle_harness — non-Qt check of the mirror-cycle-349
 * R1 SettingsThemeStyle 4-new-pack branches contract (Dec 9, 2026:
 * Kaleaon/Linkpoint-Android remote commit a60b1d1c "feat(viewer):
 * add new UI layout packs and movement preferences", parent
 * cea65f1a; remote Android main d7557524, v2.0.0.106 "Linkpoint
 * 2.0.4", LIVE).
 *
 * Pinned from the cea65f1a...a60b1d1c diff computed LOCALLY from
 * the two SHA-1-verified blobs fetched fresh this cycle via the
 * GitHub API (git blob sha recomputed locally, all MATCH):
 *  SettingsThemeStyle.kt head 28b87d21bab361ff6e01efa1bed129
 *    aa6962ecb1 (17,688 B, 418 lines) vs parent
 *    ba8b27eed3387456b4a1d2c0fee2e44a5e20a867 (16,943 B,
 *    399 lines).
 *  SettingsThemeStyleTest.kt is UNCHANGED in a60b1d1c (blob
 *    e2a1a10a00883fa0959ff12e0da9e76ae27a2c18 at both ends) —
 *    the Android test pins only pre-existing behaviour; the
 *    4-pack values below are pinned here from the diff text.
 * The Android parity spec (mirror-settingsthemestyle-
 * parity-spec.md) does NOT exist — this harness pins the diff
 * directly, as cycles 347/348 did.
 *
 * What this harness pins (do NOT "fix" these — they are the
 * landed behaviour):
 *  - listSpacing, complete for all 12 chromes: COMPACT_DOCK /
 *    BOTTOM_TERMINAL / PIP_BOY 10 dp; LCARS_SPLIT_FRAME /
 *    STARGATE_COMMAND / LEFT_RAIL / ORBITAL_HUD 12 dp;
 *    BOTTOM_DOCK / BOTTOM_EDITORIAL / TOP_PIVOT /
 *    LIQUID_GLASS / M3_EXPRESSIVE 14 dp. Plus the Android
 *    test's own invariant: every pack's spacing >= 8 dp.
 *  - buttonShape, complete for all 12 chromes: TOP_PIVOT
 *    rectangle; BOTTOM_TERMINAL / PIP_BOY / BOTTOM_EDITORIAL
 *    2 dp; LEFT_RAIL / STARGATE_COMMAND 4 dp; COMPACT_DOCK
 *    8 dp; LCARS_SPLIT_FRAME / ORBITAL_HUD / LIQUID_GLASS /
 *    M3_EXPRESSIVE 999 dp (pill); BOTTOM_DOCK the pack's own
 *    cornerSmall (proved by two different parameter values).
 *  - badgeShape, complete for all 12 chromes: TOP_PIVOT
 *    rectangle; BOTTOM_TERMINAL / BOTTOM_EDITORIAL / PIP_BOY
 *    2 dp; LEFT_RAIL / STARGATE_COMMAND 4 dp; COMPACT_DOCK
 *    6 dp; LCARS_SPLIT_FRAME / ORBITAL_HUD / BOTTOM_DOCK /
 *    LIQUID_GLASS / M3_EXPRESSIVE 999 dp (pill).
 *  - PresetGroupHeaderStrip marker, complete for all 12
 *    chromes: LCARS 22x10 pill (999); BOTTOM_TERMINAL text
 *    "::"; PIP_BOY text "[::]"; STARGATE_COMMAND 14x6
 *    chevron (radius 2); LEFT_RAIL / BOTTOM_EDITORIAL 3x16
 *    bar; TOP_PIVOT / COMPACT_DOCK / BOTTOM_DOCK /
 *    ORBITAL_HUD / LIQUID_GLASS / M3_EXPRESSIVE the 10x10
 *    box clipped to badgeShape (TOP_PIVOT rectangle,
 *    COMPACT_DOCK 6 dp, the rest 999 dp pill).
 *  - V-910.1 non-regression: the LCARS chat-bar input shape
 *    is 20/10/20/10 and the feed shape is 16/8/8/8 (cycle
 *    348) — this piece has no input/feed shape of its own
 *    and must not disturb those values.
 *  - Invalid chrome: NONE (0) / 99 — listSpacing returns
 *    LP_THEME_VALUE_UNPINNED (-1.0f, D-C349-7); the LpStatus
 *    helpers return LP_INVALID_ARGUMENT.
 *  - FORWARD/BACK on Linux is UNTOUCHED by this contract:
 *    the four functions are pure style tables; no dispatch
 *    symbol is declared or touched; fwd and turn stay
 *    SEPARATE parameters in lp_movement_dispatch, and the
 *    style-toggle NEUTRAL reset (D-C347-3, restated as
 *    D-C349-6) is a contract rule on every style-change
 *    path — this piece adds no style-change call site.
 *
 * The pure companions are computed FOR REAL by the stub.
 * There are NO counted session verbs in this section:
 * SettingsThemeStyle is pure geometry, no base session call
 * exists.
 *
 * SPDX-License-Identifier: MIT
 */
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cmath>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check_status(const char* name, LpStatus got, LpStatus want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %d\n", (int)got);
        std::printf("      want: %d\n", (int)want);
        failures++;
    }
}

static void check_float(const char* name, float got, float want) {
    checks++;
    const float d = got - want;
    const int ok = d > -1e-5f && d < 1e-5f;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %f\n", (double)got);
        std::printf("      want: %f\n", (double)want);
        failures++;
    }
}

static void check_shape(const char* name, const LpSettingsShape& got,
                        int32_t rect, float radius) {
    checks++;
    const int ok = got.is_rectangle == rect &&
                   (rect != 0 || std::fabs(got.radius_dp - radius) < 1e-5f);
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  rect=%d radius=%f\n", (int)got.is_rectangle,
                    (double)got.radius_dp);
        std::printf("      want: rect=%d radius=%f\n", (int)rect,
                    (double)radius);
        failures++;
    }
}

static void check_marker(const char* name,
                         const LpSettingsGroupMarker& got,
                         LpSettingsGroupMarkerKind kind,
                         float w, float h, float radius, int32_t rect,
                         const char* text) {
    checks++;
    const int ok = got.kind == kind &&
                   std::fabs(got.width_dp - w) < 1e-5f &&
                   std::fabs(got.height_dp - h) < 1e-5f &&
                   std::fabs(got.corner_radius_dp - radius) < 1e-5f &&
                   got.is_rectangle == rect &&
                   std::strcmp(got.text, text) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  kind=%d %.1fx%.1f r=%.1f rect=%d text=\"%s\"\n",
                    (int)got.kind, (double)got.width_dp,
                    (double)got.height_dp, (double)got.corner_radius_dp,
                    (int)got.is_rectangle, got.text);
        std::printf("      want: kind=%d %.1fx%.1f r=%.1f rect=%d text=\"%s\"\n",
                    (int)kind, (double)w, (double)h, (double)radius,
                    (int)rect, text);
        failures++;
    }
}

static const char* chrome_name(LpLayoutNavChrome c) {
    switch (c) {
    case LP_NAV_CHROME_NONE: return "NONE";
    case LP_NAV_CHROME_BOTTOM_DOCK: return "BOTTOM_DOCK";
    case LP_NAV_CHROME_BOTTOM_TERMINAL: return "BOTTOM_TERMINAL";
    case LP_NAV_CHROME_LCARS_SPLIT_FRAME: return "LCARS_SPLIT_FRAME";
    case LP_NAV_CHROME_TOP_PIVOT: return "TOP_PIVOT";
    case LP_NAV_CHROME_LEFT_RAIL: return "LEFT_RAIL";
    case LP_NAV_CHROME_BOTTOM_EDITORIAL: return "BOTTOM_EDITORIAL";
    case LP_NAV_CHROME_PIP_BOY: return "PIP_BOY";
    case LP_NAV_CHROME_STARGATE_COMMAND: return "STARGATE_COMMAND";
    case LP_NAV_CHROME_LIQUID_GLASS: return "LIQUID_GLASS";
    case LP_NAV_CHROME_M3_EXPRESSIVE: return "M3_EXPRESSIVE";
    case LP_NAV_CHROME_ORBITAL_HUD: return "ORBITAL_HUD";
    case LP_NAV_CHROME_COMPACT_DOCK: return "COMPACT_DOCK";
    default: return "?";
    }
}

/* The 12 real chromes, in enum order. */
static const LpLayoutNavChrome kChromes[12] = {
    LP_NAV_CHROME_BOTTOM_DOCK,
    LP_NAV_CHROME_BOTTOM_TERMINAL,
    LP_NAV_CHROME_LCARS_SPLIT_FRAME,
    LP_NAV_CHROME_TOP_PIVOT,
    LP_NAV_CHROME_LEFT_RAIL,
    LP_NAV_CHROME_BOTTOM_EDITORIAL,
    LP_NAV_CHROME_PIP_BOY,
    LP_NAV_CHROME_STARGATE_COMMAND,
    LP_NAV_CHROME_LIQUID_GLASS,
    LP_NAV_CHROME_M3_EXPRESSIVE,
    LP_NAV_CHROME_ORBITAL_HUD,
    LP_NAV_CHROME_COMPACT_DOCK,
};

static float want_spacing(LpLayoutNavChrome c) {
    switch (c) {
    case LP_NAV_CHROME_COMPACT_DOCK:
    case LP_NAV_CHROME_BOTTOM_TERMINAL:
    case LP_NAV_CHROME_PIP_BOY:
        return 10.0f;
    case LP_NAV_CHROME_LCARS_SPLIT_FRAME:
    case LP_NAV_CHROME_STARGATE_COMMAND:
    case LP_NAV_CHROME_LEFT_RAIL:
    case LP_NAV_CHROME_ORBITAL_HUD:
        return 12.0f;
    default:
        return 14.0f;
    }
}

int main() {
    char name[128];

    /* ---- listSpacing: exact value for every chrome -------- */
    for (int i = 0; i < 12; i++) {
        LpLayoutNavChrome c = kChromes[i];
        std::snprintf(name, sizeof(name), "listSpacing %s is %.0f dp",
                      chrome_name(c), (double)want_spacing(c));
        check_float(name, lp_settings_list_spacing(c), want_spacing(c));
    }

    /* ---- listSpacing: the Android test's own invariant ----- */
    for (int i = 0; i < 12; i++) {
        LpLayoutNavChrome c = kChromes[i];
        checks++;
        const float v = lp_settings_list_spacing(c);
        const int ok = v >= 8.0f;
        std::snprintf(name, sizeof(name),
                      "listSpacing %s >= 8 dp (Android test invariant)",
                      chrome_name(c));
        std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
        if (!ok) {
            std::printf("      got:  %f\n", (double)v);
            failures++;
        }
    }

    /* ---- listSpacing: invalid chrome ----------------------- */
    check_float("listSpacing NONE is UNPINNED (-1)",
                lp_settings_list_spacing(LP_NAV_CHROME_NONE),
                LP_THEME_VALUE_UNPINNED);
    check_float("listSpacing chrome 99 is UNPINNED (-1)",
                lp_settings_list_spacing((LpLayoutNavChrome)99),
                LP_THEME_VALUE_UNPINNED);

    /* ---- buttonShape: exact shape for every chrome -------- */
    {
        LpSettingsShape s{};
        for (int i = 0; i < 12; i++) {
            LpLayoutNavChrome c = kChromes[i];
            std::snprintf(name, sizeof(name), "buttonShape %s",
                          chrome_name(c));
            check_status(name, lp_settings_button_shape(c, 3.0f, &s),
                         LP_OK);
            /* The status check above already counted; now pin
             * the value in the same call's result. */
            switch (c) {
            case LP_NAV_CHROME_TOP_PIVOT:
                check_shape("buttonShape TOP_PIVOT rectangle", s, 1, 0.0f);
                break;
            case LP_NAV_CHROME_BOTTOM_TERMINAL:
            case LP_NAV_CHROME_PIP_BOY:
            case LP_NAV_CHROME_BOTTOM_EDITORIAL:
                check_shape("buttonShape 2dp arm", s, 0, 2.0f);
                break;
            case LP_NAV_CHROME_LEFT_RAIL:
            case LP_NAV_CHROME_STARGATE_COMMAND:
                check_shape("buttonShape 4dp arm", s, 0, 4.0f);
                break;
            case LP_NAV_CHROME_COMPACT_DOCK:
                check_shape("buttonShape COMPACT_DOCK 8dp", s, 0, 8.0f);
                break;
            case LP_NAV_CHROME_LCARS_SPLIT_FRAME:
            case LP_NAV_CHROME_ORBITAL_HUD:
            case LP_NAV_CHROME_LIQUID_GLASS:
            case LP_NAV_CHROME_M3_EXPRESSIVE:
                check_shape("buttonShape 999dp pill arm", s, 0, 999.0f);
                break;
            case LP_NAV_CHROME_BOTTOM_DOCK:
                check_shape("buttonShape BOTTOM_DOCK cornerSmall=3", s, 0,
                            3.0f);
                break;
            default:
                break;
            }
        }
        /* BOTTOM_DOCK follows the parameter, not a constant. */
        check_status("buttonShape BOTTOM_DOCK cornerSmall=12 rc",
                     lp_settings_button_shape(LP_NAV_CHROME_BOTTOM_DOCK,
                                              12.0f, &s),
                     LP_OK);
        check_shape("buttonShape BOTTOM_DOCK cornerSmall=12", s, 0, 12.0f);
    }

    /* ---- buttonShape: invalid inputs ----------------------- */
    {
        LpSettingsShape s{};
        check_status("buttonShape NULL out",
                     lp_settings_button_shape(LP_NAV_CHROME_PIP_BOY, 3.0f,
                                              nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("buttonShape negative cornerSmall",
                     lp_settings_button_shape(LP_NAV_CHROME_BOTTOM_DOCK,
                                              -1.0f, &s),
                     LP_INVALID_ARGUMENT);
        check_status("buttonShape NONE",
                     lp_settings_button_shape(LP_NAV_CHROME_NONE, 3.0f, &s),
                     LP_INVALID_ARGUMENT);
        check_status("buttonShape chrome 99",
                     lp_settings_button_shape((LpLayoutNavChrome)99, 3.0f,
                                              &s),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- badgeShape: exact shape for every chrome ---------- */
    {
        LpSettingsShape s{};
        for (int i = 0; i < 12; i++) {
            LpLayoutNavChrome c = kChromes[i];
            std::snprintf(name, sizeof(name), "badgeShape %s",
                          chrome_name(c));
            check_status(name, lp_settings_badge_shape(c, &s), LP_OK);
            switch (c) {
            case LP_NAV_CHROME_TOP_PIVOT:
                check_shape("badgeShape TOP_PIVOT rectangle", s, 1, 0.0f);
                break;
            case LP_NAV_CHROME_BOTTOM_TERMINAL:
            case LP_NAV_CHROME_BOTTOM_EDITORIAL:
            case LP_NAV_CHROME_PIP_BOY:
                check_shape("badgeShape 2dp arm", s, 0, 2.0f);
                break;
            case LP_NAV_CHROME_LEFT_RAIL:
            case LP_NAV_CHROME_STARGATE_COMMAND:
                check_shape("badgeShape 4dp arm", s, 0, 4.0f);
                break;
            case LP_NAV_CHROME_COMPACT_DOCK:
                check_shape("badgeShape COMPACT_DOCK 6dp", s, 0, 6.0f);
                break;
            default:
                check_shape("badgeShape 999dp pill arm", s, 0, 999.0f);
                break;
            }
        }
        check_status("badgeShape NULL out",
                     lp_settings_badge_shape(LP_NAV_CHROME_PIP_BOY, nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("badgeShape NONE",
                     lp_settings_badge_shape(LP_NAV_CHROME_NONE, &s),
                     LP_INVALID_ARGUMENT);
        check_status("badgeShape chrome 99",
                     lp_settings_badge_shape((LpLayoutNavChrome)99, &s),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- PresetGroupHeaderStrip marker: every chrome ------- */
    {
        LpSettingsGroupMarker m{};
        for (int i = 0; i < 12; i++) {
            LpLayoutNavChrome c = kChromes[i];
            std::snprintf(name, sizeof(name), "groupMarker %s",
                          chrome_name(c));
            check_status(name, lp_settings_group_marker(c, &m), LP_OK);
            switch (c) {
            case LP_NAV_CHROME_LCARS_SPLIT_FRAME:
                check_marker("groupMarker LCARS 22x10 pill", m,
                             LP_SETTINGS_MARKER_PILL, 22.0f, 10.0f, 999.0f,
                             0, "");
                break;
            case LP_NAV_CHROME_BOTTOM_TERMINAL:
                check_marker("groupMarker TERMINAL text ::", m,
                             LP_SETTINGS_MARKER_TEXT, 0.0f, 0.0f, 0.0f, 0,
                             "::");
                break;
            case LP_NAV_CHROME_PIP_BOY:
                check_marker("groupMarker PIP_BOY text [::]", m,
                             LP_SETTINGS_MARKER_TEXT, 0.0f, 0.0f, 0.0f, 0,
                             "[::]");
                break;
            case LP_NAV_CHROME_STARGATE_COMMAND:
                check_marker("groupMarker STARGATE 14x6 chevron", m,
                             LP_SETTINGS_MARKER_CHEVRON, 14.0f, 6.0f, 2.0f,
                             0, "");
                break;
            case LP_NAV_CHROME_LEFT_RAIL:
            case LP_NAV_CHROME_BOTTOM_EDITORIAL:
                check_marker("groupMarker 3x16 bar", m,
                             LP_SETTINGS_MARKER_BAR, 3.0f, 16.0f, 0.0f, 0,
                             "");
                break;
            case LP_NAV_CHROME_TOP_PIVOT:
                check_marker("groupMarker TOP_PIVOT 10 box rectangle",
                             m, LP_SETTINGS_MARKER_BOX, 10.0f, 10.0f, 0.0f,
                             1, "");
                break;
            case LP_NAV_CHROME_COMPACT_DOCK:
                check_marker("groupMarker COMPACT_DOCK 10 box r6", m,
                             LP_SETTINGS_MARKER_BOX, 10.0f, 10.0f, 6.0f, 0,
                             "");
                break;
            default:
                check_marker("groupMarker 10 box pill", m,
                             LP_SETTINGS_MARKER_BOX, 10.0f, 10.0f, 999.0f,
                             0, "");
                break;
            }
        }
        check_status("groupMarker NULL out",
                     lp_settings_group_marker(LP_NAV_CHROME_PIP_BOY,
                                              nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("groupMarker NONE",
                     lp_settings_group_marker(LP_NAV_CHROME_NONE, &m),
                     LP_INVALID_ARGUMENT);
        check_status("groupMarker chrome 99",
                     lp_settings_group_marker((LpLayoutNavChrome)99, &m),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- V-910.1 non-regression (cycle 348) ---------------- */
    {
        LpNavChromeCorners bar{};
        LpNavChromeCorners feed{};
        /* Pack corners are inputs only (the LCARS bar/feed
         * radii are fixed values, independent of them); use
         * the cycle-348 convention, Polished 16/22. */
        check_status("V-910.1 LCARS chat bar shape rc",
                     lp_nav_chrome_chat_bar_shape(
                         LP_NAV_CHROME_LCARS_SPLIT_FRAME, 16.0f, 22.0f,
                         &bar),
                     LP_OK);
        checks++;
        const int bar_ok = bar.is_rectangle == 0 &&
                           std::fabs(bar.top_start_dp - 20.0f) < 1e-5f &&
                           std::fabs(bar.top_end_dp - 10.0f) < 1e-5f &&
                           std::fabs(bar.bottom_start_dp - 20.0f) < 1e-5f &&
                           std::fabs(bar.bottom_end_dp - 10.0f) < 1e-5f;
        std::printf("  [%s] V-910.1 LCARS chat input shape 20/10/20/10\n",
                    bar_ok ? "ok" : "FAIL");
        if (!bar_ok) failures++;
        check_status("V-910.1 LCARS chat feed shape rc",
                     lp_nav_chrome_chat_feed_shape(
                         LP_NAV_CHROME_LCARS_SPLIT_FRAME, 16.0f, 22.0f,
                         &feed),
                     LP_OK);
        checks++;
        const int feed_ok = feed.is_rectangle == 0 &&
                            std::fabs(feed.top_start_dp - 16.0f) < 1e-5f &&
                            std::fabs(feed.top_end_dp - 8.0f) < 1e-5f &&
                            std::fabs(feed.bottom_start_dp - 8.0f) < 1e-5f &&
                            std::fabs(feed.bottom_end_dp - 8.0f) < 1e-5f;
        std::printf("  [%s] V-910.1 LCARS chat feed shape 16/8/8/8\n",
                    feed_ok ? "ok" : "FAIL");
        if (!feed_ok) failures++;
    }

    std::printf("settingsthemestyle_harness: %d checks, %d failures\n",
                checks, failures);
    return failures == 0 ? 0 : 1;
}
