/*
 * preset_groups_harness — non-Qt check of the linkpoint-base
 * C ABI COLLAPSIBLE PRESET GROUPS surface (mirror cycle
 * 115, Dec 3, 2026: Android remote main
 * c3c5a6e0ad0ed2782d1a1aba29ac1eb1ea072fe9, parent
 * 6bb511b51f42fd10102e328293bf009ccfee7010 — "feat(ui):
 * add collapsible preset groups to appearance picker").
 * The pure helpers (group order / counts / taglines /
 * labels / visible set / mask math / count text / header
 * model / active summary) are computed by the stub FOR
 * REAL from the cycle-35 catalogue tables + the trunk
 * rules pinned in include/linkpoint_base.h, and are
 * checked against the trunk files verified this cycle
 * (AppearancePicker.kt, SettingsThemeStyle.kt,
 * SettingsThemeStyleTest.kt at c3c5a6e0, saved in goal
 * hidden_files/scratch-c115/, plus the parent diff
 * against 6bb511b5 and LayoutPacks.kt PaletteFamily at
 * the same tree). The session verbs (live expanded mask
 * + family filter) fail honestly (LP_NOT_LINKED) with
 * the usual echoes — an echo, never a live selection.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do not "fix" them): the
 * default is ALL MINIMIZED (mask 0 — the trunk test
 * asserts the emptyList initialiser in source); expand-all
 * / minimize-all touch VISIBLE groups only (a filtered-out
 * group keeps its bit); all_visible_expanded is false
 * when no group is visible (the trunk's isNotEmpty()
 * guard); the preview rule is ACTIVE group = the active
 * palette's five tokens (bg, surf, pri, sec, sec2),
 * OTHER group = the first six palettes' "pri" — never the
 * other way round; the count badge reads "$count
 * presets", not "$count"; the active summary shows even
 * when everything is minimized; the expanded mask is
 * SESSION-ONLY (rememberSaveable, not theme.json) — a
 * restart reopens with all groups minimized; ALL is a
 * filter, not a group, and has no mask bit.
 */
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

int main() {
    /* G1 — group order (PRESET_GROUP_ORDER). */
    {
        LpPaletteFamily f = LP_PALETTE_FAMILY_ALL;
        check("G1 order[0] TERMINAL_NEON",
              lp_preset_group_order(0, &f) == 0 &&
                  f == LP_PALETTE_FAMILY_TERMINAL_NEON);
        check("G1 order[1] CONSOLE_AMBER",
              lp_preset_group_order(1, &f) == 0 &&
                  f == LP_PALETTE_FAMILY_CONSOLE_AMBER);
        check("G1 order[2] METAL_JEWEL",
              lp_preset_group_order(2, &f) == 0 &&
                  f == LP_PALETTE_FAMILY_METAL_JEWEL);
        check("G1 order[3] DAYLIGHT",
              lp_preset_group_order(3, &f) == 0 &&
                  f == LP_PALETTE_FAMILY_DAYLIGHT);
        check("G1 order[4] out of range",
              lp_preset_group_order(4, &f) == 1);
        check("G1 order[-1] out of range",
              lp_preset_group_order(-1, &f) == 1);
    }

    /* G2 — palette counts per family (17 / 13 / 13 / 13, cycle 370). */
    {
        int n = -1;
        check("G2 TERMINAL_NEON 17",
              lp_preset_group_count(LP_PALETTE_FAMILY_TERMINAL_NEON, &n) == 0 && n == 17);
        check("G2 CONSOLE_AMBER 13",
              lp_preset_group_count(LP_PALETTE_FAMILY_CONSOLE_AMBER, &n) == 0 && n == 13);
        check("G2 METAL_JEWEL 13",
              lp_preset_group_count(LP_PALETTE_FAMILY_METAL_JEWEL, &n) == 0 && n == 13);
        check("G2 DAYLIGHT 13",
              lp_preset_group_count(LP_PALETTE_FAMILY_DAYLIGHT, &n) == 0 && n == 13);
        check("G2 ALL 56",
              lp_preset_group_count(LP_PALETTE_FAMILY_ALL, &n) == 0 && n == 56);
        check("G2 invalid family",
              lp_preset_group_count((LpPaletteFamily)99, &n) == 1);
    }

    /* G3 — taglines, verbatim from SettingsThemeStyle.kt. */
    {
        char buf[128];
        check("G3 ALL tagline",
              lp_preset_group_tagline(LP_PALETTE_FAMILY_ALL, buf, sizeof(buf)) == 0 &&
                  std::strcmp(buf, "All curated colour packs across every preset group") == 0);
        check("G3 TERMINAL_NEON tagline",
              lp_preset_group_tagline(LP_PALETTE_FAMILY_TERMINAL_NEON, buf, sizeof(buf)) == 0 &&
                  std::strcmp(buf, "High-contrast telemetry, phosphor & neon dark themes") == 0);
        check("G3 CONSOLE_AMBER tagline",
              lp_preset_group_tagline(LP_PALETTE_FAMILY_CONSOLE_AMBER, buf, sizeof(buf)) == 0 &&
                  std::strcmp(buf, "LCARS, warm amber, crimson & tactical command palettes") == 0);
        check("G3 METAL_JEWEL tagline",
              lp_preset_group_tagline(LP_PALETTE_FAMILY_METAL_JEWEL, buf, sizeof(buf)) == 0 &&
                  std::strcmp(buf, "Deep jewel tones paired with gold, silver, bronze & platinum") == 0);
        check("G3 DAYLIGHT tagline",
              lp_preset_group_tagline(LP_PALETTE_FAMILY_DAYLIGHT, buf, sizeof(buf)) == 0 &&
                  std::strcmp(buf, "High-legibility paper, aero, civic & glacial light themes") == 0);
        check("G3 short buffer",
              lp_preset_group_tagline(LP_PALETTE_FAMILY_ALL, buf, 10) == 1);
        check("G3 invalid family",
              lp_preset_group_tagline((LpPaletteFamily)99, buf, sizeof(buf)) == 1);
    }

    /* G4 — family labels, verbatim from LayoutPacks.kt. */
    {
        char buf[32];
        check("G4 ALL label",
              lp_preset_group_label(LP_PALETTE_FAMILY_ALL, buf, sizeof(buf)) == 0 &&
                  std::strcmp(buf, "All") == 0);
        check("G4 TERMINAL_NEON label",
              lp_preset_group_label(LP_PALETTE_FAMILY_TERMINAL_NEON, buf, sizeof(buf)) == 0 &&
                  std::strcmp(buf, "Terminal & Neon") == 0);
        check("G4 CONSOLE_AMBER label",
              lp_preset_group_label(LP_PALETTE_FAMILY_CONSOLE_AMBER, buf, sizeof(buf)) == 0 &&
                  std::strcmp(buf, "Console & Amber") == 0);
        check("G4 METAL_JEWEL label",
              lp_preset_group_label(LP_PALETTE_FAMILY_METAL_JEWEL, buf, sizeof(buf)) == 0 &&
                  std::strcmp(buf, "Metal & Jewel") == 0);
        check("G4 DAYLIGHT label",
              lp_preset_group_label(LP_PALETTE_FAMILY_DAYLIGHT, buf, sizeof(buf)) == 0 &&
                  std::strcmp(buf, "Daylight") == 0);
    }

    /* G5 — visible groups for a family filter. */
    {
        LpPaletteFamily vis[LP_PRESET_GROUP_COUNT];
        int count = -1;
        check("G5 ALL renders 4 in order",
              lp_preset_group_visible(LP_PALETTE_FAMILY_ALL, vis, &count) == 0 &&
                  count == 4 &&
                  vis[0] == LP_PALETTE_FAMILY_TERMINAL_NEON &&
                  vis[1] == LP_PALETTE_FAMILY_CONSOLE_AMBER &&
                  vis[2] == LP_PALETTE_FAMILY_METAL_JEWEL &&
                  vis[3] == LP_PALETTE_FAMILY_DAYLIGHT);
        check("G5 DAYLIGHT renders 1",
              lp_preset_group_visible(LP_PALETTE_FAMILY_DAYLIGHT, vis, &count) == 0 &&
                  count == 1 && vis[0] == LP_PALETTE_FAMILY_DAYLIGHT);
        check("G5 TERMINAL_NEON renders 1",
              lp_preset_group_visible(LP_PALETTE_FAMILY_TERMINAL_NEON, vis, &count) == 0 &&
                  count == 1 && vis[0] == LP_PALETTE_FAMILY_TERMINAL_NEON);
        check("G5 invalid filter",
              lp_preset_group_visible((LpPaletteFamily)99, vis, &count) == 1);
    }

    /* G6 — mask math (bit = 1u << order index). */
    {
        uint32_t bit = 0;
        check("G6 bit TERMINAL_NEON 1",
              lp_preset_group_family_bit(LP_PALETTE_FAMILY_TERMINAL_NEON, &bit) == 0 && bit == 1u);
        check("G6 bit CONSOLE_AMBER 2",
              lp_preset_group_family_bit(LP_PALETTE_FAMILY_CONSOLE_AMBER, &bit) == 0 && bit == 2u);
        check("G6 bit METAL_JEWEL 4",
              lp_preset_group_family_bit(LP_PALETTE_FAMILY_METAL_JEWEL, &bit) == 0 && bit == 4u);
        check("G6 bit DAYLIGHT 8",
              lp_preset_group_family_bit(LP_PALETTE_FAMILY_DAYLIGHT, &bit) == 0 && bit == 8u);
        check("G6 ALL has no bit",
              lp_preset_group_family_bit(LP_PALETTE_FAMILY_ALL, &bit) == 1);
        uint32_t m = 0;
        int expanded = -1;
        check("G6 default mask 0 is minimized",
              lp_preset_group_is_expanded(LP_PRESET_GROUP_DEFAULT_MASK,
                                          LP_PALETTE_FAMILY_DAYLIGHT, &expanded) == 0 &&
                  expanded == 0);
        check("G6 toggle sets the bit",
              lp_preset_group_toggle(0, LP_PALETTE_FAMILY_DAYLIGHT, &m) == 0 && m == 8u);
        check("G6 toggle clears the bit",
              lp_preset_group_toggle(8u, LP_PALETTE_FAMILY_DAYLIGHT, &m) == 0 && m == 0u);
        check("G6 toggle leaves other bits alone",
              lp_preset_group_toggle(5u, LP_PALETTE_FAMILY_CONSOLE_AMBER, &m) == 0 && m == 7u);
        check("G6 toggle ALL rejected",
              lp_preset_group_toggle(0, LP_PALETTE_FAMILY_ALL, &m) == 1);
        check("G6 expand-all sets visible bits only",
              lp_preset_group_expand_all(5u, 10u, &m) == 0 && m == 15u);
        check("G6 expand-all keeps hidden bits",
              lp_preset_group_expand_all(1u, 10u, &m) == 0 && m == 11u);
        check("G6 minimize-all clears visible bits only",
              lp_preset_group_minimize_all(15u, 10u, &m) == 0 && m == 5u);
        check("G6 minimize-all keeps hidden bits",
              lp_preset_group_minimize_all(14u, 10u, &m) == 0 && m == 4u);
        int all = -1;
        check("G6 all-visible-expanded true",
              lp_preset_group_all_visible_expanded(15u, 10u, &all) == 0 && all == 1);
        check("G6 all-visible-expanded false when one hidden",
              lp_preset_group_all_visible_expanded(5u, 10u, &all) == 0 && all == 0);
        check("G6 all-visible-expanded false when none visible",
              lp_preset_group_all_visible_expanded(15u, 0u, &all) == 0 && all == 0);
        check("G6 all-visible-expanded false on empty mask",
              lp_preset_group_all_visible_expanded(0u, 15u, &all) == 0 && all == 0);
        LpPaletteFamily vis[2] = { LP_PALETTE_FAMILY_TERMINAL_NEON,
                                   LP_PALETTE_FAMILY_DAYLIGHT };
        check("G6 visible mask TN+DAYLIGHT 9",
              lp_preset_group_visible_mask(vis, 2, &m) == 0 && m == 9u);
        check("G6 visible mask empty 0",
              lp_preset_group_visible_mask(vis, 0, &m) == 0 && m == 0u);
        LpPaletteFamily bad[1] = { LP_PALETTE_FAMILY_ALL };
        check("G6 visible mask rejects ALL",
              lp_preset_group_visible_mask(bad, 1, &m) == 1);
    }

    /* G7 — count badge text ("$count presets"). */
    {
        char buf[32];
        check("G7 11 presets",
              lp_preset_group_count_text(11, buf, sizeof(buf)) == 0 &&
                  std::strcmp(buf, "11 presets") == 0);
        check("G7 51 presets",
              lp_preset_group_count_text(51, buf, sizeof(buf)) == 0 &&
                  std::strcmp(buf, "51 presets") == 0);
        check("G7 0 presets",
              lp_preset_group_count_text(0, buf, sizeof(buf)) == 0 &&
                  std::strcmp(buf, "0 presets") == 0);
        check("G7 negative count rejected",
              lp_preset_group_count_text(-1, buf, sizeof(buf)) == 1);
        check("G7 short buffer",
              lp_preset_group_count_text(30, buf, 4) == 1);
    }

    /* G8 — header model. Active palette ink (TERMINAL_NEON).
     * Ink tokens from the cycle-35 table: bg 0xFF0A1112,
     * surf 0xFF101A1C, pri 0xFF6CFF9A, sec 0xFF3E4E5E,
     * sec2 0xFF8AD0B0. */
    {
        LpPresetGroupHeader h;
        check("G8 active group header",
              lp_preset_group_header("ink", LP_PALETTE_FAMILY_TERMINAL_NEON,
                                     0, &h) == 0 &&
                  h.family == LP_PALETTE_FAMILY_TERMINAL_NEON &&
                  std::strcmp(h.label, "Terminal & Neon") == 0 &&
                  std::strcmp(h.tagline, "High-contrast telemetry, phosphor & neon dark themes") == 0 &&
                  h.count == 17 && h.expanded == LP_PRESET_GROUP_EXPANDED_MINIMIZED &&
                  h.has_active_preset == 1 &&
                  std::strcmp(h.active_preset_name, "Ink Terminal") == 0 &&
                  h.preview_count == 5 &&
                  h.preview_argb[0] == 0xFF0A1112u &&
                  h.preview_argb[1] == 0xFF101A1Cu &&
                  h.preview_argb[2] == 0xFF6CFF9Au &&
                  h.preview_argb[3] == 0xFF3E4E5Eu &&
                  h.preview_argb[4] == 0xFF8AD0B0u);
        check("G8 expanded bit flips the header state",
              lp_preset_group_header("ink", LP_PALETTE_FAMILY_TERMINAL_NEON,
                                     1u, &h) == 0 &&
                  h.expanded == LP_PRESET_GROUP_EXPANDED_EXPANDED &&
                  h.has_active_preset == 1);
        /* DAYLIGHT with active ink: not the active group —
         * first six DAYLIGHT palettes' "pri" in trunk order
         * (aero, paper, nouveau, calm, solarpunk, frost). */
        check("G8 other group previews first six pri",
              lp_preset_group_header("ink", LP_PALETTE_FAMILY_DAYLIGHT,
                                     0, &h) == 0 &&
                  h.count == 13 && h.has_active_preset == 0 &&
                  h.active_preset_name[0] == '\0' &&
                  h.preview_count == 6 &&
                  h.preview_argb[0] == 0xFF12729Fu && /* aero (D206) */
                  h.preview_argb[1] == 0xFF2C2C2Cu && /* paper */
                  h.preview_argb[2] == 0xFF7B5737u && /* nouveau */
                  h.preview_argb[3] == 0xFF38779Eu && /* calm */
                  h.preview_argb[4] == 0xFF1D7B43u && /* solarpunk (D206) */
                  h.preview_argb[5] == 0xFF1D63B8u);  /* frost */
        /* CONSOLE_AMBER has 13 palettes (cycle 370) — preview caps
         * at 6, not at the group size; first is lcars pri. */
        check("G8 console group previews cap at 6",
              lp_preset_group_header("ink", LP_PALETTE_FAMILY_CONSOLE_AMBER,
                                     0, &h) == 0 &&
                  h.count == 13 && h.preview_count == 6 &&
                  h.preview_argb[0] == 0xFFF2A65Au); /* lcars */
        /* METAL_JEWEL has 13 palettes (cycle 370) — preview caps at 6;
         * first is navy pri. */
        check("G8 large group previews cap at 6",
              lp_preset_group_header("ink", LP_PALETTE_FAMILY_METAL_JEWEL,
                                     0, &h) == 0 &&
                  h.count == 13 && h.preview_count == 6 &&
                  h.preview_argb[0] == 0xFFD4AF37u); /* navy */
        check("G8 unknown palette falls back to ink",
              lp_preset_group_header("nope", LP_PALETTE_FAMILY_TERMINAL_NEON,
                                     0, &h) == 0 &&
                  h.has_active_preset == 1 &&
                  std::strcmp(h.active_preset_name, "Ink Terminal") == 0);
        check("G8 ALL is not a group",
              lp_preset_group_header("ink", LP_PALETTE_FAMILY_ALL,
                                     0, &h) == 1);
    }

    /* G9 — active summary strip (always visible). */
    {
        LpPresetGroupActiveSummary s;
        check("G9 summary for ink",
              lp_preset_group_active_summary("ink", &s) == 0 &&
                  std::strcmp(s.palette_key, "ink") == 0 &&
                  std::strcmp(s.palette_name, "Ink Terminal") == 0 &&
                  std::strcmp(s.family_label, "Terminal & Neon") == 0 &&
                  s.swatch_argb[0] == 0xFF0A1112u &&
                  s.swatch_argb[1] == 0xFF101A1Cu &&
                  s.swatch_argb[2] == 0xFF6CFF9Au &&
                  s.swatch_argb[3] == 0xFF3E4E5Eu &&
                  s.swatch_argb[4] == 0xFF8AD0B0u);
        check("G9 summary unknown key falls back to ink",
              lp_preset_group_active_summary("nope", &s) == 0 &&
                  std::strcmp(s.palette_key, "ink") == 0);
        check("G9 summary for a daylight palette",
              lp_preset_group_active_summary("aero", &s) == 0 &&
                  std::strcmp(s.palette_name, "Frutiger Aero") == 0 &&
                  std::strcmp(s.family_label, "Daylight") == 0 &&
                  s.swatch_argb[0] == 0xFFEAF7FFu && /* aero bg */
                  s.swatch_argb[2] == 0xFF12729Fu);  /* aero pri (D206) */
    }

    /* S1 — session verbs fail honestly (LP_NOT_LINKED). */
    {
        uint32_t mask = 99;
        check("S1 get mask echoes 0 + NOT_LINKED",
              lp_preset_group_get_expanded_mask(&mask) == LP_NOT_LINKED &&
                  mask == LP_PRESET_GROUP_DEFAULT_MASK);
        check("S1 set mask returns NOT_LINKED",
              lp_preset_group_set_expanded_mask(15u) == LP_NOT_LINKED);
        check("S1 set mask rejects out-of-range bits",
              lp_preset_group_set_expanded_mask(16u) == LP_INVALID_ARGUMENT);
        LpPaletteFamily fam = LP_PALETTE_FAMILY_DAYLIGHT;
        check("S1 get family echoes ALL + NOT_LINKED",
              lp_preset_group_get_selected_family(&fam) == LP_NOT_LINKED &&
                  fam == LP_PALETTE_FAMILY_ALL);
        check("S1 set family returns NOT_LINKED",
              lp_preset_group_set_selected_family(LP_PALETTE_FAMILY_DAYLIGHT) ==
                  LP_NOT_LINKED);
        check("S1 set family rejects invalid value",
              lp_preset_group_set_selected_family((LpPaletteFamily)99) ==
                  LP_INVALID_ARGUMENT);
    }

    /* E1 — NULL outs are errors. */
    check("E1 order NULL", lp_preset_group_order(0, nullptr) == 1);
    check("E1 count NULL",
          lp_preset_group_count(LP_PALETTE_FAMILY_ALL, nullptr) == 1);
    check("E1 tagline NULL",
          lp_preset_group_tagline(LP_PALETTE_FAMILY_ALL, nullptr, 10) == 1);
    check("E1 label NULL",
          lp_preset_group_label(LP_PALETTE_FAMILY_ALL, nullptr, 10) == 1);
    {
        LpPaletteFamily vis[LP_PRESET_GROUP_COUNT];
        int count = 0;
        check("E1 visible NULL out",
              lp_preset_group_visible(LP_PALETTE_FAMILY_ALL, nullptr, &count) == 1);
        check("E1 visible NULL count",
              lp_preset_group_visible(LP_PALETTE_FAMILY_ALL, vis, nullptr) == 1);
    }
    check("E1 family bit NULL",
          lp_preset_group_family_bit(LP_PALETTE_FAMILY_DAYLIGHT, nullptr) == 1);
    check("E1 is-expanded NULL",
          lp_preset_group_is_expanded(0, LP_PALETTE_FAMILY_DAYLIGHT, nullptr) == 1);
    check("E1 toggle NULL",
          lp_preset_group_toggle(0, LP_PALETTE_FAMILY_DAYLIGHT, nullptr) == 1);
    check("E1 expand-all NULL",
          lp_preset_group_expand_all(0, 15u, nullptr) == 1);
    check("E1 minimize-all NULL",
          lp_preset_group_minimize_all(0, 15u, nullptr) == 1);
    check("E1 all-visible NULL",
          lp_preset_group_all_visible_expanded(0, 15u, nullptr) == 1);
    check("E1 visible mask NULL",
          lp_preset_group_visible_mask(nullptr, 1, nullptr) == 1);
    check("E1 count text NULL",
          lp_preset_group_count_text(7, nullptr, 10) == 1);
    check("E1 header NULL key",
          lp_preset_group_header(nullptr, LP_PALETTE_FAMILY_DAYLIGHT, 0, nullptr) == 1);
    {
        LpPresetGroupHeader h;
        check("E1 header NULL out",
              lp_preset_group_header("ink", LP_PALETTE_FAMILY_DAYLIGHT, 0, nullptr) == 1);
        (void)h;
    }
    check("E1 summary NULL key",
          lp_preset_group_active_summary(nullptr, nullptr) == 1);
    check("E1 get mask NULL",
          lp_preset_group_get_expanded_mask(nullptr) == LP_INVALID_ARGUMENT);
    check("E1 get family NULL",
          lp_preset_group_get_selected_family(nullptr) == LP_INVALID_ARGUMENT);

    std::printf("preset_groups_harness: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
