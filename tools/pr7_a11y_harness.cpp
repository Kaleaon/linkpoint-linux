/*
 * pr7_a11y_harness — non-Qt check of the PR #7 map tile grid /
 * radar spatial summary / logo & crystal accessibility surface
 * plus the 1440e2c4 onColorFor + status-token pure helpers
 * (mirror cycle 81, Dec 2, 2026).
 *
 * Sources pinned via the GitHub API (PAT route) at
 * Linkpoint-Android remote main, merge ccfab4bf (PR #7,
 * 2026-12-02T20:41:23Z) and commit 1440e2c4 (2026-12-02T20:36:13Z):
 * MapScreen.kt / PeopleScreens.kt / CrystalLoader.kt /
 * LinkpointCrystal.kt / TeleportCrystalHero.kt / LinkpointLogo.kt /
 * MapRadarLogoAccessibilityTest.kt (278 lines, 7 tests) /
 * core MapTiles.kt. Every vector below is transcribed from that
 * test file or from the diff hunks; nothing is invented.
 *
 * SPDX-License-Identifier: MIT
 *
 * All helpers here are PURE and the stub computes them FOR REAL.
 * There is no session verb in this section, so nothing here can
 * fail as LP_NOT_LINKED — a failure is a real contract failure.
 * The Qt 6 consumption (QAccessible grid role, AT-SPI, XDG
 * reduced-motion setting, resizable window, keyboard-first
 * Tab/Enter/Esc) is specified in docs/PR7-A11Y-PARAMETERS.md,
 * not probed here (no Qt 6 on this VM).
 *
 * Traps this harness pins (do not "fix" them):
 * - tiles carry NO individual accessible name (contentDescription
 *   = null); the grid has exactly ONE description, so TalkBack
 *   never traverses 25 stops;
 * - the radar NEVER invents a bearing when the self position is
 *   unknown, and never invents a distance when neither the
 *   avatar's distance nor the self position is known;
 * - the compass uses FULL words ("North-East"), not the
 *   minimap's abbreviations ("NE") — same sector math,
 *   different surface;
 * - the logo lockup NEVER divides by fontScale: px(200%) is
 *   exactly 2 * px(100%);
 * - reduced motion is a scale gate (<= 0), not a boolean the
 *   shell invents — the shell passes its desktop setting in;
 * - a NULL logo description stays NULL (empty out here =
 *   decorative, clears semantics), it never falls back to a
 *   guessed string;
 * - status tokens are enforced against THREE surfaces (bg, surf,
 *   surf2) — two is the pre-1440e2c4 defect (worst 1.97:1);
 * - raw palette values STAND — except the D206 pri escapes
 *   (aero pri 4.89 / solarpunk pri 5.01 vs bg, D206, mirror
 *   cycle 157): design D206 edited the table itself to close
 *   the escapes, so the builder no longer has to. The table
 *   is otherwise never edited to fix a ratio.
 */
#include <cmath>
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

static void check_str(const char* name, const char* got, const char* want) {
    checks++;
    int ok = got != nullptr && want != nullptr && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s (got \"%s\", want \"%s\")\n",
                ok ? "ok" : "FAIL", name,
                got != nullptr ? got : "<null>",
                want != nullptr ? want : "<null>");
    if (!ok) failures++;
}

static void check_double(const char* name, double got, double want, double tol) {
    checks++;
    int ok = std::fabs(got - want) <= tol;
    std::printf("  [%s] %s (got %.6f, want %.6f)\n",
                ok ? "ok" : "FAIL", name, got, want);
    if (!ok) failures++;
}

static void check_ratio_at_least(const char* name, uint32_t fg, uint32_t bg, double floor) {
    double r = 0.0;
    checks++;
    int ok = lp_theme_contrast_ratio(fg, bg, &r) == 0 && r >= floor;
    std::printf("  [%s] %s (ratio %.3f, floor %.2f)\n",
                ok ? "ok" : "FAIL", name, r, floor);
    if (!ok) failures++;
}

int main(void) {
    char buf[512];
    char small[8];

    /* ---- Constants ---------------------------------------------- */
    check("constants: 5x5 grid, radius 2",
          LP_MAP_GRID_CELLS == 5 && LP_MAP_GRID_RADIUS == 2);
    check_str("constants: centre badge label is YOU",
              LP_MAP_CENTER_BADGE_LABEL, "YOU");
    check_str("constants: map search label",
              LP_MAP_SEARCH_LABEL, "Teleport to region or SLurl");
    check_str("constants: empty radar summary",
              LP_RADAR_EMPTY_SUMMARY, "Region radar: 0 other avatars nearby");
    check("constants: logo cycle 6000 ms, loader cycle 2600 ms",
          LP_LOGO_CYCLE_MS == 6000 && LP_CRYSTAL_LOADER_CYCLE_MS == 2600);
    check("constants: loader keyframe count 6",
          LP_CRYSTAL_LOADER_KEYFRAME_COUNT == 6);
    check_double("constants: teleport hero max gap 256/3",
                 (double)LP_TELEPORT_HERO_MAX_GAP, 256.0 / 3.0, 0.00001);
    check_str("constants: logo default description",
              LP_LOGO_DEFAULT_CONTENT_DESCRIPTION, "Linkpoint logo");
    check_str("constants: logo full description",
              LP_LOGO_FULL_CONTENT_DESCRIPTION,
              "Linkpoint, SecondLife Communicator");
    check_str("constants: crystal default description",
              LP_CRYSTAL_DEFAULT_CONTENT_DESCRIPTION,
              "Linkpoint crystal logo");
    check_str("constants: loader default description",
              LP_CRYSTAL_LOADER_DEFAULT_CONTENT_DESCRIPTION, "Loading");
    check_str("constants: teleport hero default description",
              LP_TELEPORT_HERO_DEFAULT_CONTENT_DESCRIPTION,
              "Teleport transition progress");

    /* ---- Map grid description (MapScreenAccessibility) ---------- */
    check("map description: Ahern 997,1002",
          lp_map_grid_description("Ahern", 997, 1002, buf, sizeof(buf)) == 0);
    check_str("map description: Ahern text",
              buf, "5 by 5 region map centered on current region Ahern");
    check("map description: NULL name falls back to coords",
          lp_map_grid_description(nullptr, 1000, 1001, buf, sizeof(buf)) == 0);
    check_str("map description: NULL name text",
              buf, "5 by 5 region map centered on current region 1000, 1001");
    check("map description: blank name falls back to coords",
          lp_map_grid_description("   ", 1000, 1001, buf, sizeof(buf)) == 0);
    check_str("map description: blank name text",
              buf, "5 by 5 region map centered on current region 1000, 1001");
    check("map description: padded name is trimmed",
          lp_map_grid_description("  Ahern  ", 997, 1002, buf, sizeof(buf)) == 0);
    check_str("map description: trimmed text",
              buf, "5 by 5 region map centered on current region Ahern");
    check("map description: short buffer rejected, out emptied",
          lp_map_grid_description("Ahern", 997, 1002, small, sizeof(small)) != 0 &&
              small[0] == '\0');
    check("map description: NULL out rejected",
          lp_map_grid_description("Ahern", 997, 1002, nullptr, 64) != 0);

    /* ---- Map grid tiles (MapTiles.around) ------------------------ */
    {
        LpMapTile tiles[25];
        size_t count = 0;
        check("map tiles: around(1000,1001) builds",
              lp_map_grid_tiles(1000, 1001, tiles, 25, &count) == 0 &&
                  count == 25);
        check("map tiles: tile[0] is north-west (998,1003)",
              tiles[0].x == 998 && tiles[0].y == 1003 &&
                  tiles[0].column == 0 && tiles[0].row == 0 &&
                  tiles[0].center == 0);
        check("map tiles: tile[12] is the centre (1000,1001)",
              tiles[12].x == 1000 && tiles[12].y == 1001 &&
                  tiles[12].column == 2 && tiles[12].row == 2 &&
                  tiles[12].center == 1);
        check("map tiles: tile[24] is south-east (1002,999)",
              tiles[24].x == 1002 && tiles[24].y == 999 &&
                  tiles[24].column == 4 && tiles[24].row == 4 &&
                  tiles[24].center == 0);
        check("map tiles: exactly one centre tile",
              [&] {
                  int centres = 0;
                  for (int i = 0; i < 25; i++) centres += tiles[i].center;
                  return centres == 1;
              }());
        check("map tiles: row 0 is north (y decreases with row)",
              tiles[4].y == 1003 && tiles[20].y == 999);
        check("map tiles: short capacity rejected",
              lp_map_grid_tiles(1000, 1001, tiles, 24, &count) != 0);
        check("map tiles: NULL args rejected",
              lp_map_grid_tiles(1000, 1001, nullptr, 25, &count) != 0 &&
                  lp_map_grid_tiles(1000, 1001, tiles, 25, nullptr) != 0);
    }
    {
        /* Near the 0,0 corner: tiles with x < 0 or y < 0 filtered. */
        LpMapTile tiles[25];
        size_t count = 0;
        check("map tiles: around(1,1) filters to 16",
              lp_map_grid_tiles(1, 1, tiles, 25, &count) == 0 && count == 16);
        check("map tiles: around(1,1) keeps the centre",
              [&] {
                  for (size_t i = 0; i < count; i++)
                      if (tiles[i].center == 1 && tiles[i].x == 1 && tiles[i].y == 1)
                          return 1;
                  return 0;
              }());
        check("map tiles: around(1,1) has no negative coords",
              [&] {
                  for (size_t i = 0; i < count; i++)
                      if (tiles[i].x < 0 || tiles[i].y < 0) return 0;
                  return 1;
              }());
    }

    /* ---- Radar compass bearings (RadarAccessibility) ------------ */
    check_str("radar bearing: (0,20) North",
              lp_radar_compass_bearing(0.0, 20.0), "North");
    check_str("radar bearing: (15,15) North-East",
              lp_radar_compass_bearing(15.0, 15.0), "North-East");
    check_str("radar bearing: (20,0) East",
              lp_radar_compass_bearing(20.0, 0.0), "East");
    check_str("radar bearing: (15,-15) South-East",
              lp_radar_compass_bearing(15.0, -15.0), "South-East");
    check_str("radar bearing: (0,-20) South",
              lp_radar_compass_bearing(0.0, -20.0), "South");
    check_str("radar bearing: (-15,-15) South-West",
              lp_radar_compass_bearing(-15.0, -15.0), "South-West");
    check_str("radar bearing: (-20,0) West",
              lp_radar_compass_bearing(-20.0, 0.0), "West");
    check_str("radar bearing: (-15,15) North-West",
              lp_radar_compass_bearing(-15.0, 15.0), "North-West");
    /* Sector boundaries around North (337.5..22.5 deg). */
    check_str("radar bearing: ~19.3 deg North",
              lp_radar_compass_bearing(3.5, 10.0), "North");
    check_str("radar bearing: ~26.6 deg North-East",
              lp_radar_compass_bearing(5.0, 10.0), "North-East");
    check_str("radar bearing: ~340.7 deg North",
              lp_radar_compass_bearing(-3.5, 10.0), "North");
    check_str("radar bearing: ~333.4 deg North-West",
              lp_radar_compass_bearing(-5.0, 10.0), "North-West");
    check_str("radar bearing: NaN refuses (\"?\")",
              lp_radar_compass_bearing(NAN, 10.0), "?");
    check_str("radar bearing: infinite refuses (\"?\")",
              lp_radar_compass_bearing(0.0, INFINITY), "?");

    /* ---- Radar spatial summary (RadarAccessibility) ------------- */
    {
        const float self[3] = {128.0f, 128.0f, 25.0f};
        const LpRadarAvatar avatars[3] = {
            {200.0, 128.0, 25.0, 72.0, 1},
            {136.0, 136.0, 25.0, 12.1, 1},
            {100.0, 100.0, 25.0, 39.6, 1},
        };
        check("radar summary: empty list",
              lp_radar_summarize(nullptr, 0, self, 3, buf, sizeof(buf)) == 0);
        check_str("radar summary: empty text",
                  buf, "Region radar: 0 other avatars nearby");
        check("radar summary: 3 avatars builds",
              lp_radar_summarize(avatars, 3, self, 3, buf, sizeof(buf)) == 0);
        check_str("radar summary: nearest 12 meters North-East",
                  buf,
                  "Region radar: 3 avatars nearby, nearest 12 meters North-East");
        /* Singular avatar + singular meter + fallback distance
         * (distance null, computed from self: (128,127) is 1 m South). */
        const LpRadarAvatar solo[1] = {{128.0, 127.0, 25.0, 0.0, 0}};
        check("radar summary: solo builds",
              lp_radar_summarize(solo, 1, self, 3, buf, sizeof(buf)) == 0);
        check_str("radar summary: 1 avatar, 1 meter South",
                  buf,
                  "Region radar: 1 avatar nearby, nearest 1 meter South");
        /* Same horizontal coords: "at current position". */
        const LpRadarAvatar overhead[1] = {{128.0, 128.0, 45.0, 20.0, 1}};
        check("radar summary: overhead builds",
              lp_radar_summarize(overhead, 1, self, 3, buf, sizeof(buf)) == 0);
        check_str("radar summary: at current position",
                  buf,
                  "Region radar: 1 avatar nearby, nearest 20 meters at current position");
        /* Unknown self: never invents a bearing. */
        check("radar summary: unknown self builds",
              lp_radar_summarize(avatars, 3, nullptr, 0, buf, sizeof(buf)) == 0);
        check_str("radar summary: unknown self, no bearing",
                  buf, "Region radar: 3 avatars nearby, nearest 12 meters");
        check("radar summary: unknown self + null distance builds",
              lp_radar_summarize(solo, 1, nullptr, 0, buf, sizeof(buf)) == 0);
        check_str("radar summary: unknown self + null distance, count only",
                  buf, "Region radar: 1 avatar nearby");
        /* 2D self (no z): distance still computed in the plane. */
        const float self2d[2] = {128.0f, 128.0f};
        check("radar summary: 2D self builds",
              lp_radar_summarize(solo, 1, self2d, 2, buf, sizeof(buf)) == 0);
        check_str("radar summary: 2D self text",
                  buf,
                  "Region radar: 1 avatar nearby, nearest 1 meter South");
        /* Invalid distance (negative) falls back to computed. */
        const LpRadarAvatar neg[1] = {{136.0, 136.0, 25.0, -5.0, 1}};
        check("radar summary: negative distance falls back",
              lp_radar_summarize(neg, 1, self, 3, buf, sizeof(buf)) == 0);
        check_str("radar summary: negative distance text",
                  buf,
                  "Region radar: 1 avatar nearby, nearest 11 meters North-East");
        check("radar summary: NULL avatars with count rejected",
              lp_radar_summarize(nullptr, 1, self, 3, buf, sizeof(buf)) != 0);
        check("radar summary: NULL out rejected",
              lp_radar_summarize(avatars, 3, self, 3, nullptr, 64) != 0);
        check("radar summary: short buffer rejected, out emptied",
              lp_radar_summarize(avatars, 3, self, 3, small, sizeof(small)) != 0 &&
                  small[0] == '\0');
    }

    /* ---- Logo & crystal gates (LinkpointLogoSpec /
     * CrystalLoaderDefaults / LinkpointCrystalDefaults) ---------- */
    check("logo gate: animated + scale 1 animates",
          lp_logo_should_animate(1, 1.0f) == 1);
    check("logo gate: animated + scale 0 is static",
          lp_logo_should_animate(1, 0.0f) == 0);
    check("logo gate: not animated + scale 1 is static",
          lp_logo_should_animate(0, 1.0f) == 0);
    check("logo gate: animated + negative scale is static",
          lp_logo_should_animate(1, -1.0f) == 0);
    check("crystal gate: scale 0 is reduced motion",
          lp_crystal_is_reduced_motion(0.0f) == 1);
    check("crystal gate: scale 1 is not reduced motion",
          lp_crystal_is_reduced_motion(1.0f) == 0);
    check("crystal gate: negative scale is reduced motion",
          lp_crystal_is_reduced_motion(-0.5f) == 1);

    /* ---- Logo content description ------------------------------- */
    check("logo description: Mark + default stays \"Linkpoint logo\"",
          lp_logo_resolve_content_description(LP_LOGO_VARIANT_MARK,
              LP_LOGO_DEFAULT_CONTENT_DESCRIPTION, buf, sizeof(buf)) == 0);
    check_str("logo description: Mark text", buf, "Linkpoint logo");
    check("logo description: Full + default upgrades",
          lp_logo_resolve_content_description(LP_LOGO_VARIANT_FULL,
              LP_LOGO_DEFAULT_CONTENT_DESCRIPTION, buf, sizeof(buf)) == 0);
    check_str("logo description: Full text",
              buf, "Linkpoint, SecondLife Communicator");
    check("logo description: Full + custom stays custom",
          lp_logo_resolve_content_description(LP_LOGO_VARIANT_FULL,
              "Custom mark", buf, sizeof(buf)) == 0);
    check_str("logo description: custom text", buf, "Custom mark");
    check("logo description: NULL stays NULL (empty = decorative)",
          lp_logo_resolve_content_description(LP_LOGO_VARIANT_MARK,
              nullptr, buf, sizeof(buf)) == 0 && buf[0] == '\0');
    check("logo description: short buffer rejected",
          lp_logo_resolve_content_description(LP_LOGO_VARIANT_FULL,
              LP_LOGO_DEFAULT_CONTENT_DESCRIPTION, small, sizeof(small)) != 0);

    /* ---- Logo lockup font sizes (200% scaling, no division) ----- */
    {
        float title_sp = 0.0f, subtitle_sp = 0.0f;
        check("lockup sizes: w=240 builds",
              lp_logo_lockup_font_sizes_sp(240.0f, &title_sp, &subtitle_sp) == 0);
        check_double("lockup sizes: w=240 title 17.76 sp",
                     (double)title_sp, 240.0 * 0.074, 0.001);
        check_double("lockup sizes: w=240 subtitle clamped to 11 sp",
                     (double)subtitle_sp, 11.0, 0.001);
        check("lockup sizes: w=256 builds",
              lp_logo_lockup_font_sizes_sp(256.0f, &title_sp, &subtitle_sp) == 0);
        check_double("lockup sizes: w=256 title 18.944 sp",
                     (double)title_sp, 256.0 * 0.074, 0.001);
        check_double("lockup sizes: w=256 subtitle 11.008 sp",
                     (double)subtitle_sp, 256.0 * 0.043, 0.001);
        check("lockup sizes: w=100 clamps to minimums",
              lp_logo_lockup_font_sizes_sp(100.0f, &title_sp, &subtitle_sp) == 0);
        check_double("lockup sizes: w=100 title 14 sp",
                     (double)title_sp, 14.0, 0.001);
        check_double("lockup sizes: w=100 subtitle 11 sp",
                     (double)subtitle_sp, 11.0, 0.001);
        check("lockup sizes: w=500 clamps to maximums",
              lp_logo_lockup_font_sizes_sp(500.0f, &title_sp, &subtitle_sp) == 0);
        check_double("lockup sizes: w=500 title 28 sp",
                     (double)title_sp, 28.0, 0.001);
        check_double("lockup sizes: w=500 subtitle 16 sp",
                     (double)subtitle_sp, 16.0, 0.001);
        check("lockup sizes: w=0 falls back to 256 dp",
              lp_logo_lockup_font_sizes_sp(0.0f, &title_sp, &subtitle_sp) == 0);
        check_double("lockup sizes: w=0 title 18.944 sp",
                     (double)title_sp, 256.0 * 0.074, 0.001);
        check("lockup sizes: NaN width falls back to 256 dp",
              lp_logo_lockup_font_sizes_sp(NAN, &title_sp, &subtitle_sp) == 0);
        check_double("lockup sizes: NaN title 18.944 sp",
                     (double)title_sp, 256.0 * 0.074, 0.001);
        check("lockup sizes: NULL outs rejected",
              lp_logo_lockup_font_sizes_sp(240.0f, nullptr, &subtitle_sp) != 0 &&
                  lp_logo_lockup_font_sizes_sp(240.0f, &title_sp, nullptr) != 0);
        /* 200% scaling is exactly linear: px(2.0) == 2 * px(1.0). */
        float px100 = lp_logo_scaled_text_px(title_sp, 2.75f, 1.0f);
        float px200 = lp_logo_scaled_text_px(title_sp, 2.75f, 2.0f);
        check_double("lockup scaling: 200% is exactly 2x 100%",
                     (double)px200, (double)px100 * 2.0, 0.001);
        check_double("lockup scaling: px = sp * density * scale",
                     (double)px100, (double)title_sp * 2.75, 0.001);
    }

    /* ---- Logo lockup text colours (WCAG AA 4.5 vs bg + surf) ---- */
    {
        /* ink palette tokens, read from the contract table (never
         * retyped): ink / ink2 vs bg / surf. */
        uint32_t ink = 0, ink2 = 0, bg = 0, surf = 0;
        uint32_t title = 0, subtitle = 0;
        check("lockup colours: ink tokens read",
              lp_theme_palette_token("ink", "ink", &ink) == 0 &&
                  lp_theme_palette_token("ink", "ink2", &ink2) == 0 &&
                  lp_theme_palette_token("ink", "bg", &bg) == 0 &&
                  lp_theme_palette_token("ink", "surf", &surf) == 0);
        check("lockup colours: ink palette builds",
              lp_logo_lockup_text_colours(ink, ink2, bg, surf,
                                          &title, &subtitle) == 0);
        check("lockup colours: title already legible, unchanged",
              title == ink);
        check_ratio_at_least("lockup colours: title vs bg >= 4.45",
                             title, bg, 4.45);
        check_ratio_at_least("lockup colours: title vs surf >= 4.45",
                             title, surf, 4.45);
        check_ratio_at_least("lockup colours: subtitle vs bg >= 4.45",
                             subtitle, bg, 4.45);
        check_ratio_at_least("lockup colours: subtitle vs surf >= 4.45",
                             subtitle, surf, 4.45);
        /* A dark ink on a dark bg must be lifted, not kept. */
        check("lockup colours: dark ink on dark bg builds",
              lp_logo_lockup_text_colours(0xFF101010u, 0xFF101010u,
                  bg, surf, &title, &subtitle) == 0);
        check("lockup colours: dark ink is lifted, not kept",
              title != 0xFF101010u);
        check_ratio_at_least("lockup colours: lifted title vs bg >= 4.45",
                             title, bg, 4.45);
        check_ratio_at_least("lockup colours: lifted title vs surf >= 4.45",
                             title, surf, 4.45);
        check("lockup colours: NULL outs rejected",
              lp_logo_lockup_text_colours(ink, ink2, bg, surf,
                                          nullptr, &subtitle) != 0);
    }

    /* ---- Crystal loader keyframes (2600 ms cycle) --------------- */
    {
        static const struct { int32_t ms; float v; } kKf[6] = {
            {0, 0.0f}, {312, 0.0f}, {1040, 1.0f},
            {1612, 1.0f}, {2288, 0.0f}, {2600, 0.0f},
        };
        for (int i = 0; i < 6; i++) {
            int32_t ms = -1;
            float v = -1.0f;
            char tag[64];
            std::snprintf(tag, sizeof(tag), "loader keyframe[%d] builds", i);
            check(tag, lp_crystal_loader_keyframe(i, &ms, &v) == 0);
            std::snprintf(tag, sizeof(tag), "loader keyframe[%d] == (%d, %.1f)",
                          i, kKf[i].ms, (double)kKf[i].v);
            check(tag, ms == kKf[i].ms && v == kKf[i].v);
        }
        int32_t ms = -1;
        float v = -1.0f;
        check("loader keyframe: index -1 / 6 rejected",
              lp_crystal_loader_keyframe(-1, &ms, &v) != 0 &&
                  lp_crystal_loader_keyframe(6, &ms, &v) != 0);
        check("loader keyframe: NULL outs rejected",
              lp_crystal_loader_keyframe(0, nullptr, &v) != 0 &&
                  lp_crystal_loader_keyframe(0, &ms, nullptr) != 0);
    }

    /* ---- onColorFor matched on-colour (1440e2c4) ----------------- */
    {
        const LpThemeOnColors on = {0xFF111111u, 0xFF222222u, 0xFF333333u,
                                    0xFF444444u, 0xFF555555u, 0xFF666666u,
                                    0xFF777777u, 0xFF888888u};
        struct Case { int kind; uint32_t want; const char* name; };
        static const Case kCases[] = {
            {LP_THEME_ACCENT_PRIMARY, 0xFF111111u, "primary -> onPrimary"},
            {LP_THEME_ACCENT_SECONDARY, 0xFF222222u, "secondary -> onSecondary"},
            {LP_THEME_ACCENT_TERTIARY, 0xFF333333u, "tertiary -> onTertiary"},
            {LP_THEME_ACCENT_ERROR, 0xFF444444u, "error -> onError"},
            {LP_THEME_ACCENT_OK, 0xFF555555u, "ok -> onOk"},
            {LP_THEME_ACCENT_WARN, 0xFF666666u, "warn -> onWarn"},
            {LP_THEME_ACCENT_INFO, 0xFF777777u, "info -> onInfo"},
            {LP_THEME_ACCENT_BADGE, 0xFF888888u, "badge -> onBadge"},
            {LP_THEME_ACCENT_CUSTOM, 0xFF111111u, "custom -> onPrimary"},
            {99, 0xFF111111u, "unknown kind -> onPrimary"},
        };
        for (size_t i = 0; i < sizeof(kCases) / sizeof(kCases[0]); i++) {
            uint32_t got = 0;
            char tag[64];
            std::snprintf(tag, sizeof(tag), "onColorFor: %s", kCases[i].name);
            check(tag, lp_theme_on_color_for(kCases[i].kind, &on, &got) == 0 &&
                       got == kCases[i].want);
        }
        uint32_t got = 0;
        check("onColorFor: NULL args rejected",
              lp_theme_on_color_for(LP_THEME_ACCENT_SECONDARY, nullptr, &got) != 0 &&
                  lp_theme_on_color_for(LP_THEME_ACCENT_SECONDARY, &on, nullptr) != 0);
        /* The pre-fix defect, stated as a rule: onPrimary over a
         * non-primary accent is NOT what this helper returns. */
        check("onColorFor: secondary does NOT resolve to onPrimary",
              lp_theme_on_color_for(LP_THEME_ACCENT_SECONDARY, &on, &got) == 0 &&
                  got != on.on_primary);
    }

    /* ---- Status token, three surfaces (1440e2c4) ----------------- */
    {
        /* forest ok + forest bg/surf/surf2, read from the
         * contract table (never retyped) — the 1.97:1 pre-fix
         * case is palette forest x layout polished, measured
         * on surfaceContainerHigh (== surf2). */
        uint32_t raw_ok = 0, bg = 0, surf = 0, surf2 = 0;
        uint32_t tok = 0;
        check("status token: forest tokens read",
              lp_theme_palette_token("forest", "ok", &raw_ok) == 0 &&
                  lp_theme_palette_token("forest", "bg", &bg) == 0 &&
                  lp_theme_palette_token("forest", "surf", &surf) == 0 &&
                  lp_theme_palette_token("forest", "surf2", &surf2) == 0);
        check("status token: raw forest ok is 0xFF1A3D1A",
              raw_ok == 0xFF1A3D1Au);
        check("status token: forest ok builds",
              lp_theme_status_token(raw_ok, bg, surf, surf2, &tok) == 0);
        check_ratio_at_least("status token: forest ok vs bg >= 2.95",
                             tok, bg, 2.95);
        check_ratio_at_least("status token: forest ok vs surf >= 2.95",
                             tok, surf, 2.95);
        check_ratio_at_least("status token: forest ok vs surf2 >= 2.95",
                             tok, surf2, 2.95);
        /* The chain equals ensure-against-both then ensure vs surf2. */
        uint32_t mid = 0, chained = 0;
        check("status token: chain step 1 builds",
              lp_theme_ensure_min_contrast_against_both(raw_ok,
                  bg, surf, LP_THEME_WCAG_AA_CHROME, &mid) == 0);
        check("status token: chain step 2 builds",
              lp_theme_ensure_min_contrast(mid, surf2,
                  LP_THEME_WCAG_AA_CHROME, &chained) == 0);
        check("status token: helper equals the manual chain",
              chained == tok);
        /* A token already >= 3.0 on all three surfaces is untouched
         * (bright green on forest's dark surfaces). */
        uint32_t kept = 0;
        check("status token: legible token builds",
              lp_theme_status_token(0xFF6CFF9Au, bg, surf, surf2, &kept) == 0);
        check("status token: legible token unchanged", kept == 0xFF6CFF9Au);
        check("status token: NULL out rejected",
              lp_theme_status_token(raw_ok, bg, surf, surf2, nullptr) != 0);
        /* D206 closed the pri escapes in the table itself
         * (mirror cycle 157): aero pri 0xFF12729F vs bg is
         * 4.89, solarpunk pri 0xFF1D7B43 vs bg is 5.01 — the
         * old 2.11 / 2.49 values are history, kept in
         * docs/D206-PALETTES-PARAMETERS.md. */
        double r = 0.0;
        check("D206: aero pri vs bg is 4.89",
              lp_theme_contrast_ratio(0xFF12729Fu, 0xFFEAF7FFu, &r) == 0 &&
                  std::fabs(r - 4.89) < 0.02);
        check("D206: solarpunk pri vs bg is 5.01",
              lp_theme_contrast_ratio(0xFF1D7B43u, 0xFFF2FBF4u, &r) == 0 &&
                  std::fabs(r - 5.01) < 0.02);
    }

    std::printf("pr7_a11y_harness: %s (%d checks, %d failures)\n",
                failures == 0 ? "all stub checks passed (PR #7 vectors "
                                "from MapRadarLogoAccessibilityTest.kt, "
                                "1440e2c4 onColorFor + status-token "
                                "helpers, no live leg claimed)"
                              : "FAILED",
                checks, failures);
    if (failures != 0) {
        std::printf("pr7_a11y_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    return 0;
}
