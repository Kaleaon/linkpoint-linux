/*
 * activecontent_harness — non-Qt check of the mirror-cycle-357
 * activeContent dispatcher contract (Dec 9, 2026: Kaleaon/
 * Linkpoint-Android remote commit a60b1d1c "feat(viewer): add
 * new UI layout packs and movement preferences", parent
 * cea65f1af32c09f2a428309244150adcc2b96224; remote Android
 * main d7557524, v2.0.0.106 "Linkpoint 2.0.4", LIVE).
 * Depends on R1 (cycle 349), R2 (cycle 350), R3 (cycle 351),
 * R4 (cycle 352) and R5 (cycle 353).
 *
 * Pinned from the a60b1d1c blobs re-fetched FRESH via
 * gh_fetch.py --blob this cycle (git blob sha recomputed
 * locally, all MATCH): Root.kt head
 * 18fa1635f1171abffbc2b5e452f6180025ac969a (2401 lines,
 * 110,022 B), PeopleScreens.kt head
 * 4f540701fcd24eb4fc0d0ec661bd0d05b0dad377 (1182 lines,
 * 61,276 B), MoreScreens.kt head
 * 4af3a13174960ac511ec1173c9be0203259113f9 (1294 lines,
 * 63,386 B). The Android parity spec does NOT exist —
 * this harness pins the source directly, as cycles
 * 347/348/349/350/351/352/353 did.
 *
 * What this harness pins (do NOT "fix" these — they are the
 * landed behaviour):
 *  - Tab enum (Root.kt :62-:69): six tabs in ordinal order
 *    CHAT 0 / PEOPLE 1 / RADAR 2 / MAP 3 / WORLD 4 / MORE 5,
 *    labels "Chat" / "People" / "Radar" / "Map" / "World" /
 *    "More".
 *  - activeContent dispatch (Root.kt :260-:281): the six-arm
 *    `when (currentTab)` — CHAT -> ChatScreen, PEOPLE ->
 *    FriendsScreen, RADAR -> RadarScreen, MAP -> MapScreen,
 *    WORLD -> worldViewport, MORE -> MoreScreen. WORLD is
 *    the worldViewport movable content, not a screen
 *    composable.
 *  - Content-slot rule (D-C357-2): a shell takes only a
 *    content slot + the 12 arguments; every screen is
 *    mounted through the dispatcher, never directly by a
 *    shell.
 *  - Zen scaffold (Root.kt :291-:300): 1 iff tab == WORLD
 *    && zen — the zen Scaffold replaces the shell entirely.
 *  - Split cockpit (Root.kt :240): WORLD && !isZen &&
 *    availWidth >= 840 dp && splitCockpitEnabled; world
 *    0.64 / pane 0.36. Expand button (Root.kt :267) shows
 *    when WORLD && !isZen && width >= 840 dp &&
 *    !splitCockpitEnabled (48 dp, "split_cockpit_expand").
 *  - keepWorldReady (Root.kt :257-:259): the background
 *    world viewport stays mounted iff keepWorldInBackground
 *    && worldVisited && currentTab != WORLD.
 *  - AutoPilotStatusBanner (Root.kt :227-:234): shown when
 *    !isZen on every tab EXCEPT RADAR.
 *  - Radar yaw (PeopleScreens.kt :796): yawDeg =
 *    -toDegrees(bodyYawRadians) — the minus is part of the
 *    pin. Heading cone is a 50 deg FOV wedge, yawDeg +/- 25.
 *  - Radar defaults (PeopleScreens.kt :486-:487):
 *    showMapBackdrop = 1, tapToTeleportMode = 1.
 *  - More settings redirect (MoreScreens.kt :215-:222):
 *    openSettingsRequested drives the hub into SETTINGS.
 *  - Wide breakpoint 680 dp is REUSED from cycle 353
 *    (D-C357-3) — re-pinned here as non-regression; the
 *    840 dp split-cockpit breakpoint is its own predicate.
 *  - V-910.1 non-regression: the LCARS chat-bar input shape
 *    is 20/10/20/10 and the feed shape is 16/8/8/8 (cycle
 *    348) — this piece has no input/feed shape of its own
 *    and must not disturb those values.
 *  - FORWARD/BACK on Linux is UNTOUCHED by this contract:
 *    grep over the activeContent body + the three blobs for
 *    setMovement / dispatch / joystick returns zero
 *    movement-dispatch hits; no dispatch symbol is declared
 *    or touched; LpMovementInput keeps fwd and turn as
 *    SEPARATE int32 fields (pinned below by struct
 *    assignment, no stub call); this piece adds NO
 *    style-change call site, so the D-C350-6 NEUTRAL-reset
 *    rule is restated, not re-landed.
 *  - MORE mount consumes the cycle-341 label
 *    (lp_presence_account_label) and the cycle-343 presence
 *    (lp_presence_status_label) — no new label / presence
 *    symbol here.
 *
 * The pure companions are computed FOR REAL by the stub.
 * There are ZERO counted session verbs in this section —
 * every mount takes the host the shell already holds.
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
    const int ok = d > -1e-4f && d < 1e-4f;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %f\n", (double)got);
        std::printf("      want: %f\n", (double)want);
        failures++;
    }
}

static void check_int(const char* name, int got, int want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %d\n", got);
        std::printf("      want: %d\n", want);
        failures++;
    }
}

static void check_string(const char* name, const char* got,
                         const char* want) {
    checks++;
    const int ok = got != nullptr && want != nullptr &&
                   std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %s\n", got ? got : "(null)");
        std::printf("      want: %s\n", want ? want : "(null)");
        failures++;
    }
}

int main() {
    /* ---- Tab labels (Root.kt :62-:69) ---- */
    {
        struct Case { LpRootTab tab; const char* label; };
        static const Case kCases[] = {
            {LP_ROOT_TAB_CHAT, "Chat"},
            {LP_ROOT_TAB_PEOPLE, "People"},
            {LP_ROOT_TAB_RADAR, "Radar"},
            {LP_ROOT_TAB_MAP, "Map"},
            {LP_ROOT_TAB_WORLD, "World"},
            {LP_ROOT_TAB_MORE, "More"},
        };
        char buf[32];
        for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
            char name[96];
            std::snprintf(name, sizeof(name), "tab label %s rc",
                          kCases[i].label);
            check_status(name,
                         lp_root_tab_label(kCases[i].tab, buf,
                                           sizeof(buf)),
                         LP_OK);
            std::snprintf(name, sizeof(name), "tab label %s",
                          kCases[i].label);
            check_string(name, buf, kCases[i].label);
        }
        check_status("tab label NONE rc",
                     lp_root_tab_label(LP_ROOT_TAB_NONE, buf,
                                       sizeof(buf)),
                     LP_INVALID_ARGUMENT);
        check_status("tab label unknown 99 rc",
                     lp_root_tab_label((LpRootTab)99, buf, sizeof(buf)),
                     LP_INVALID_ARGUMENT);
        check_status("tab label too-small buffer rc",
                     lp_root_tab_label(LP_ROOT_TAB_PEOPLE, buf, 4),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Tab ordinals (Kotlin enum ordinals 0..5) ---- */
    {
        static const LpRootTab kTabs[] = {
            LP_ROOT_TAB_CHAT, LP_ROOT_TAB_PEOPLE, LP_ROOT_TAB_RADAR,
            LP_ROOT_TAB_MAP, LP_ROOT_TAB_WORLD, LP_ROOT_TAB_MORE,
        };
        for (int32_t o = 0; o < LP_ROOT_TAB_COUNT; ++o) {
            char name[64];
            std::snprintf(name, sizeof(name), "tab ordinal %d", (int)o);
            check_int(name, (int)lp_root_tab_for_ordinal(o), (int)kTabs[o]);
        }
        check_int("tab ordinal -1 -> NONE",
                  (int)lp_root_tab_for_ordinal(-1),
                  (int)LP_ROOT_TAB_NONE);
        check_int("tab ordinal 6 -> NONE",
                  (int)lp_root_tab_for_ordinal(6),
                  (int)LP_ROOT_TAB_NONE);
        check_int("tab ordinal 99 -> NONE",
                  (int)lp_root_tab_for_ordinal(99),
                  (int)LP_ROOT_TAB_NONE);
    }

    /* ---- Dispatch: tab -> screen (Root.kt :260-:281) ---- */
    {
        struct Case { LpRootTab tab; LpRootScreen screen; };
        static const Case kCases[] = {
            {LP_ROOT_TAB_CHAT, LP_ROOT_SCREEN_CHAT_SCREEN},
            {LP_ROOT_TAB_PEOPLE, LP_ROOT_SCREEN_FRIENDS_SCREEN},
            {LP_ROOT_TAB_RADAR, LP_ROOT_SCREEN_RADAR_SCREEN},
            {LP_ROOT_TAB_MAP, LP_ROOT_SCREEN_MAP_SCREEN},
            {LP_ROOT_TAB_WORLD, LP_ROOT_SCREEN_WORLD_VIEWPORT},
            {LP_ROOT_TAB_MORE, LP_ROOT_SCREEN_MORE_SCREEN},
        };
        for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
            char name[96];
            std::snprintf(name, sizeof(name),
                          "dispatch tab %d -> screen %d",
                          (int)kCases[i].tab, (int)kCases[i].screen);
            check_int(name,
                      (int)lp_active_content_screen_for_tab(
                          kCases[i].tab),
                      (int)kCases[i].screen);
        }
        check_int("dispatch NONE tab -> NONE screen",
                  (int)lp_active_content_screen_for_tab(
                      LP_ROOT_TAB_NONE),
                  (int)LP_ROOT_SCREEN_NONE);
        check_int("dispatch unknown tab 99 -> NONE screen",
                  (int)lp_active_content_screen_for_tab(
                      (LpRootTab)99),
                  (int)LP_ROOT_SCREEN_NONE);
    }

    /* ---- Screen names ---- */
    {
        struct Case { LpRootScreen screen; const char* name; };
        static const Case kCases[] = {
            {LP_ROOT_SCREEN_CHAT_SCREEN, "ChatScreen"},
            {LP_ROOT_SCREEN_FRIENDS_SCREEN, "FriendsScreen"},
            {LP_ROOT_SCREEN_RADAR_SCREEN, "RadarScreen"},
            {LP_ROOT_SCREEN_MAP_SCREEN, "MapScreen"},
            {LP_ROOT_SCREEN_WORLD_VIEWPORT, "worldViewport"},
            {LP_ROOT_SCREEN_MORE_SCREEN, "MoreScreen"},
        };
        char buf[32];
        for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); ++i) {
            char name[96];
            std::snprintf(name, sizeof(name), "screen name %s rc",
                          kCases[i].name);
            check_status(name,
                         lp_active_content_screen_name(
                             kCases[i].screen, buf, sizeof(buf)),
                         LP_OK);
            std::snprintf(name, sizeof(name), "screen name %s",
                          kCases[i].name);
            check_string(name, buf, kCases[i].name);
        }
        check_status("screen name NONE rc",
                     lp_active_content_screen_name(
                         LP_ROOT_SCREEN_NONE, buf, sizeof(buf)),
                     LP_INVALID_ARGUMENT);
        check_status("screen name too-small buffer rc",
                     lp_active_content_screen_name(
                         LP_ROOT_SCREEN_FRIENDS_SCREEN, buf, 4),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Content-slot rule (D-C357-2) ---- */
    {
        static const LpRootTab kTabs[] = {
            LP_ROOT_TAB_CHAT, LP_ROOT_TAB_PEOPLE, LP_ROOT_TAB_RADAR,
            LP_ROOT_TAB_MAP, LP_ROOT_TAB_WORLD, LP_ROOT_TAB_MORE,
        };
        for (size_t i = 0; i < sizeof(kTabs) / sizeof(kTabs[0]); ++i) {
            int32_t mounted = 0;
            char name[96];
            std::snprintf(name, sizeof(name),
                          "dispatcher mounts tab %d rc", (int)kTabs[i]);
            check_status(name,
                         lp_active_content_screen_mounted_by_dispatcher(
                             kTabs[i], &mounted),
                         LP_OK);
            std::snprintf(name, sizeof(name),
                          "dispatcher mounts tab %d", (int)kTabs[i]);
            check_int(name, (int)mounted, 1);
        }
        int32_t mounted = 0;
        check_status("dispatcher mounts NONE rc",
                     lp_active_content_screen_mounted_by_dispatcher(
                         LP_ROOT_TAB_NONE, &mounted),
                     LP_INVALID_ARGUMENT);
        check_status("dispatcher mounts unknown 99 rc",
                     lp_active_content_screen_mounted_by_dispatcher(
                         (LpRootTab)99, &mounted),
                     LP_INVALID_ARGUMENT);
        check_status("dispatcher mounts NULL out rc",
                     lp_active_content_screen_mounted_by_dispatcher(
                         LP_ROOT_TAB_CHAT, nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Zen scaffold (D-C357-11) ---- */
    {
        check_int("zen scaffold WORLD+zen",
                  lp_active_content_zen_scaffold(LP_ROOT_TAB_WORLD, 1),
                  1);
        check_int("zen scaffold WORLD+no-zen",
                  lp_active_content_zen_scaffold(LP_ROOT_TAB_WORLD, 0),
                  0);
        check_int("zen scaffold CHAT+zen",
                  lp_active_content_zen_scaffold(LP_ROOT_TAB_CHAT, 1),
                  0);
        check_int("zen scaffold MORE+zen",
                  lp_active_content_zen_scaffold(LP_ROOT_TAB_MORE, 1),
                  0);
        check_int("zen scaffold NONE+zen",
                  lp_active_content_zen_scaffold(LP_ROOT_TAB_NONE, 1),
                  0);
    }

    /* ---- Split cockpit (Root.kt :240) ---- */
    {
        check_int("split cockpit WORLD 840 enabled",
                  lp_active_content_split_cockpit(
                      LP_ROOT_TAB_WORLD, 0, 840.0f, 1),
                  1);
        check_int("split cockpit WORLD 1200 enabled",
                  lp_active_content_split_cockpit(
                      LP_ROOT_TAB_WORLD, 0, 1200.0f, 1),
                  1);
        check_int("split cockpit WORLD 839.9 enabled",
                  lp_active_content_split_cockpit(
                      LP_ROOT_TAB_WORLD, 0, 839.9f, 1),
                  0);
        check_int("split cockpit WORLD 840 zen",
                  lp_active_content_split_cockpit(
                      LP_ROOT_TAB_WORLD, 1, 840.0f, 1),
                  0);
        check_int("split cockpit WORLD 840 disabled",
                  lp_active_content_split_cockpit(
                      LP_ROOT_TAB_WORLD, 0, 840.0f, 0),
                  0);
        check_int("split cockpit CHAT 840 enabled",
                  lp_active_content_split_cockpit(
                      LP_ROOT_TAB_CHAT, 0, 840.0f, 1),
                  0);
        check_float("split cockpit breakpoint 840 dp",
                    LP_ACTIVE_CONTENT_SPLIT_COCKPIT_BREAKPOINT_DP,
                    840.0f);
        check_float("split world weight 0.64",
                    LP_ACTIVE_CONTENT_SPLIT_WORLD_WEIGHT, 0.64f);
        check_float("split pane weight 0.36",
                    LP_ACTIVE_CONTENT_SPLIT_PANE_WEIGHT, 0.36f);
    }

    /* ---- Split-cockpit expand button (Root.kt :267) ---- */
    {
        check_int("split expand WORLD 840 disabled",
                  lp_active_content_split_expand_visible(
                      LP_ROOT_TAB_WORLD, 0, 840.0f, 0),
                  1);
        check_int("split expand WORLD 840 enabled",
                  lp_active_content_split_expand_visible(
                      LP_ROOT_TAB_WORLD, 0, 840.0f, 1),
                  0);
        check_int("split expand WORLD 840 zen",
                  lp_active_content_split_expand_visible(
                      LP_ROOT_TAB_WORLD, 1, 840.0f, 0),
                  0);
        check_int("split expand WORLD 839 disabled",
                  lp_active_content_split_expand_visible(
                      LP_ROOT_TAB_WORLD, 0, 839.0f, 0),
                  0);
        check_int("split expand CHAT 840 disabled",
                  lp_active_content_split_expand_visible(
                      LP_ROOT_TAB_CHAT, 0, 840.0f, 0),
                  0);
        check_float("split expand min size 48 dp",
                    LP_ACTIVE_CONTENT_SPLIT_EXPAND_MIN_DP, 48.0f);
        check_string("split expand testTag",
                     LP_ACTIVE_CONTENT_SPLIT_EXPAND_TAG,
                     "split_cockpit_expand");
    }

    /* ---- keepWorldReady (Root.kt :257-:259, D-C357-6) ---- */
    {
        check_int("keep world ready CHAT keep+visited",
                  lp_active_content_keep_world_ready(
                      1, 1, LP_ROOT_TAB_CHAT),
                  1);
        check_int("keep world ready WORLD keep+visited",
                  lp_active_content_keep_world_ready(
                      1, 1, LP_ROOT_TAB_WORLD),
                  0);
        check_int("keep world ready CHAT not-keep",
                  lp_active_content_keep_world_ready(
                      0, 1, LP_ROOT_TAB_CHAT),
                  0);
        check_int("keep world ready CHAT not-visited",
                  lp_active_content_keep_world_ready(
                      1, 0, LP_ROOT_TAB_CHAT),
                  0);
        check_int("keep world ready NONE",
                  lp_active_content_keep_world_ready(
                      1, 1, LP_ROOT_TAB_NONE),
                  0);
        check_int("keep world ready unknown 99",
                  lp_active_content_keep_world_ready(
                      1, 1, (LpRootTab)99),
                  0);
    }

    /* ---- AutoPilotStatusBanner (Root.kt :227-:234, D-C357-10) ---- */
    {
        check_int("autopilot banner CHAT no-zen",
                  lp_active_content_autopilot_banner_visible(
                      LP_ROOT_TAB_CHAT, 0),
                  1);
        check_int("autopilot banner RADAR no-zen",
                  lp_active_content_autopilot_banner_visible(
                      LP_ROOT_TAB_RADAR, 0),
                  0);
        check_int("autopilot banner WORLD no-zen",
                  lp_active_content_autopilot_banner_visible(
                      LP_ROOT_TAB_WORLD, 0),
                  1);
        check_int("autopilot banner MORE zen",
                  lp_active_content_autopilot_banner_visible(
                      LP_ROOT_TAB_MORE, 1),
                  0);
        check_int("autopilot banner RADAR zen",
                  lp_active_content_autopilot_banner_visible(
                      LP_ROOT_TAB_RADAR, 1),
                  0);
        check_int("autopilot banner NONE no-zen",
                  lp_active_content_autopilot_banner_visible(
                      LP_ROOT_TAB_NONE, 0),
                  0);
    }

    /* ---- Radar yaw (PeopleScreens.kt :796, D-C357-4) ---- */
    {
        check_float("radar yaw 0 rad -> 0 deg",
                    lp_active_content_radar_yaw_deg(0.0f), 0.0f);
        check_float("radar yaw pi rad -> -180 deg",
                    lp_active_content_radar_yaw_deg(3.14159265f),
                    -180.0f);
        check_float("radar yaw -pi/2 rad -> 90 deg",
                    lp_active_content_radar_yaw_deg(-1.57079633f),
                    90.0f);
        check_float("radar yaw pi/2 rad -> -90 deg",
                    lp_active_content_radar_yaw_deg(1.57079633f),
                    -90.0f);
        check_float("radar cone start yaw 0 -> -25",
                    lp_active_content_radar_cone_start_deg(0.0f),
                    -25.0f);
        check_float("radar cone start yaw 90 -> 65",
                    lp_active_content_radar_cone_start_deg(90.0f),
                    65.0f);
        check_float("radar cone start yaw -180 -> -205",
                    lp_active_content_radar_cone_start_deg(-180.0f),
                    -205.0f);
        check_float("radar cone FOV 50 deg",
                    LP_ACTIVE_CONTENT_RADAR_CONE_FOV_DEG, 50.0f);
        check_float("radar cone half-angle 25 deg",
                    LP_ACTIVE_CONTENT_RADAR_CONE_HALF_DEG, 25.0f);
    }

    /* ---- Radar defaults (PeopleScreens.kt :486-:487, D-C357-5) ---- */
    {
        int32_t backdrop = 0;
        int32_t tap = 0;
        check_status("radar defaults rc",
                     lp_active_content_radar_defaults(&backdrop, &tap),
                     LP_OK);
        check_int("radar default showMapBackdrop", (int)backdrop, 1);
        check_int("radar default tapToTeleportMode", (int)tap, 1);
        check_status("radar defaults NULL backdrop rc",
                     lp_active_content_radar_defaults(nullptr, &tap),
                     LP_INVALID_ARGUMENT);
        check_status("radar defaults NULL tap rc",
                     lp_active_content_radar_defaults(&backdrop,
                                                      nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- More settings redirect (MoreScreens.kt :215-:222) ---- */
    {
        check_int("more settings redirect requested",
                  lp_active_content_more_settings_redirect(1), 1);
        check_int("more settings redirect not requested",
                  lp_active_content_more_settings_redirect(0), 0);
        check_int("more settings redirect nonzero",
                  lp_active_content_more_settings_redirect(2), 1);
    }

    /* ---- Wide breakpoint reuse (D-C357-3, cycle 353) ---- */
    {
        check_float("wide breakpoint 680 dp reused",
                    lp_designpackshells_wide_breakpoint_dp(), 680.0f);
    }

    /* ---- Forward/back untouched (D-C357-8) ---- */
    {
        /* LpMovementInput keeps fwd and turn as SEPARATE
         * int32 fields: setting fwd must not touch turn.
         * Struct assignment only — no stub call, no
         * dispatch. */
        LpMovementInput input{};
        input.fwd = 1;
        input.turn = 0;
        check_int("movement input fwd separate", (int)input.fwd, 1);
        check_int("movement input turn separate", (int)input.turn,
                  0);
        input.fwd = -1;
        input.turn = 1;
        check_int("movement input fwd -1 separate",
                  (int)input.fwd, -1);
        check_int("movement input turn 1 separate",
                  (int)input.turn, 1);
    }

    /* ---- V-910.1 non-regression (cycle 348) ---------------- */
    {
        LpNavChromeCorners bar{};
        LpNavChromeCorners feed{};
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

    std::printf("activecontent_harness: %d checks, %d failures\n",
                checks, failures);
    return failures == 0 ? 0 : 1;
}
