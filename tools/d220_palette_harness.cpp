/*
 * d220_palette_harness — non-Qt check of the design D220 palette
 * port (mirror cycle 234, Dec 6, 2026: Kaleaon/Linkpoint-Android
 * remote main 9e8e10e9 "feat(theme): mint the 11 D220 palette
 * presets (41 Ktheme palettes)", 17:36 CST; Publish #105 + CI #95
 * green; v2.0.0.105 "Linkpoint 2.0.3" live).
 *
 * Design D220 (W11, design main 06aa2863) mints the remaining 11
 * palette JSON presets: cobalt, gold, lcars_tng, metro_cyan,
 * metro_zune, stargate_atlantis, stargate_sg1, material_design,
 * material_design_dark, liquid_glass, liquid_glass_dark — token
 * values from design palettes.js mkPal VERBATIM
 * (s469-d220-tokens.json, re-verified identical at design main
 * by s556). Family assignments follow the design FAMILIES table
 * (s500 correction), NOT the old computed default: metro_cyan /
 * metro_zune / material_design_dark / liquid_glass_dark ->
 * TERMINAL_NEON; lcars_tng / stargate_atlantis / stargate_sg1
 * -> CONSOLE_AMBER; cobalt / gold -> METAL_JEWEL;
 * material_design / liquid_glass -> DAYLIGHT. Groups after
 * D220: TERMINAL 11 / CONSOLE 9 / METAL 12 / DAYLIGHT 9.
 *
 * This harness pins all 253 values through
 * lp_theme_palette_token, the catalogue shape (count 41,
 * mkPal order at indices 30..40, names / light flags /
 * families), the two deliberate M3 baseline seeds
 * (material_design pri IS #6750A4, material_design_dark pri
 * IS #D0BCFF — the M3-purple leak check carves exactly
 * those two keys out, decision B, test-only; design values
 * untouched), the WCAG AA bars on the raw pri values, the
 * Metro Cyan rename (existing `metro` is now "Windows Phone
 * Metro", so the new "Metro Cyan" is the only entry with
 * that display name), and the three pre-existing family
 * corrections (forest / royalb -> CONSOLE_AMBER, slateg ->
 * METAL_JEWEL; the two slate keys had been confused).
 *
 * The stub table is the contract half: the real .so must
 * reproduce these numbers; the vectors are its conformance
 * suite. Same standing as the other harnesses: a LINK CHECK
 * ONLY. No Qt 6 build, no live leg claimed.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do NOT "fix" them):
 * material_design pri is EXACTLY the M3 default purple
 * (0xFF6750A4) and material_design_dark pri EXACTLY the M3
 * dark purple (0xFFD0BCFF) — that is the design's own
 * baseline, not a leak; the leak assert skips exactly
 * those two keys. metro_cyan is a NEW key, distinct from
 * the existing `metro` (whose tokens are unchanged — only
 * its display name moved to "Windows Phone Metro").
 * lcars_tng bg/surf are pure black (0xFF000000) with ink
 * #FFCC99; liquid_glass bg/surf are pure white with ink
 * #000000. retro_os / cassette (light but non-DAYLIGHT by
 * the table) are NOT in this landing — they would break
 * the daylight ⟺ light assertion when they land (s500).
 *
 * CYCLE-337 AMENDMENT (Android a60b1d1c, mirror cycle
 * 337): 10 more palettes land after D220 (pipboy_green,
 * pipboy_amber, pipboy_blue, pipboy_white, synthwave,
 * cyber_ice, lcars_picard, stargate_destiny,
 * pipboy_manual, liquid_sky — pinned in full by
 * c337_theme_harness.cpp). The group counts this file
 * asserts therefore move 11/9/12/9 -> 16/12/12/11, the
 * palette count 41 -> 51, and daylight ⟺ light now runs
 * over all 51; the D220 rows themselves are unchanged.
 * Cycle 370 moves the counts forward again (groups
 * 17/13/13/13, 56 palettes) — the D220 rows are still
 * unchanged.
 * The cycle-234 "remaining palette queue" guess was
 * WRONG (only pipboy_amber matched); see D-L-THEME-11.
 */
#include <cstdio>
#include <cstring>
#include <cstdint>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static void check_argb(const char* name, uint32_t got, uint32_t want) {
    checks++;
    const int ok = (got == want);
    std::printf("  [%s] %s (got 0x%08X, want 0x%08X)\n",
                ok ? "ok" : "FAIL", name, got, want);
    if (!ok) failures++;
}

static int token(const char* pal, const char* tok, uint32_t* out) {
    return lp_theme_palette_token(pal, tok, out);
}

static const char* kTokens[LP_THEME_TOKEN_COUNT] = {
    "bg", "surf", "surf2", "ink", "ink2", "pri", "onpri", "priC",
    "onpriC", "sec", "onsec", "sec2", "bdg", "onbdg", "info", "outv",
    "ok", "err", "warn", "sky1", "sky2", "gnd", "gnd2"
};

struct ExpectedD220 {
    const char* key;
    const char* name;
    int light;
    LpPaletteFamily family;
    uint32_t tokens[LP_THEME_TOKEN_COUNT];
};

/* The 11 D220 presets, mkPal order (s469-d220-tokens.json). */
static const ExpectedD220 kD220[11] = {
    { "cobalt", "Linkpoint Cobalt", 0, LP_PALETTE_FAMILY_METAL_JEWEL, { 0xFF030712, 0xFF111827, 0xFF1F2937, 0xFFF9FAFB, 0xFF9CA3AF, 0xFF38BDF8, 0xFF030712, 0xFF0369A1, 0xFFE0F2FE, 0xFF818CF8, 0xFF030712, 0xFFF43F5E, 0xFF818CF8, 0xFF030712, 0xFFF43F5E, 0xFF374961, 0xFF38BDF8, 0xFFF16060, 0xFFF59E0B, 0xFF123A6B, 0xFF0A2038, 0xFF0E1626, 0xFF030712 } },
    { "gold", "Linkpoint Gold", 0, LP_PALETTE_FAMILY_METAL_JEWEL, { 0xFF0A0D14, 0xFF141722, 0xFF1F293D, 0xFFF3F4F6, 0xFF9CA3AF, 0xFFD4AF37, 0xFF0A0D14, 0xFF856D34, 0xFFFFF8DC, 0xFF818CF8, 0xFF0A0D14, 0xFF38BDF8, 0xFF818CF8, 0xFF0A0D14, 0xFF38BDF8, 0xFF354769, 0xFFD4AF37, 0xFFF16060, 0xFFF59E0B, 0xFF16305C, 0xFF0E1F3F, 0xFF121A2E, 0xFF0A0D14 } },
    { "lcars_tng", "LCARS — TNG", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER, { 0xFF000000, 0xFF000000, 0xFF1F1F3D, 0xFFFFCC99, 0xFFFFCC99, 0xFFFF9900, 0xFF000000, 0xFFFFCC99, 0xFF000000, 0xFFCC99CC, 0xFF000000, 0xFFCC6699, 0xFFCC99CC, 0xFF000000, 0xFFCC6699, 0xFFCC99CC, 0xFFFF9900, 0xFFFF4040, 0xFFFFC46B, 0xFF333366, 0xFF1F1F3D, 0xFF1A1A33, 0xFF000000 } },
    { "metro_cyan", "Metro Cyan", 0, LP_PALETTE_FAMILY_TERMINAL_NEON, { 0xFF000000, 0xFF0F0F0F, 0xFF272E35, 0xFFF0F8FF, 0xFFB8CAD6, 0xFF00AEEF, 0xFF001A33, 0xFF0078D7, 0xFF000508, 0xFF2D89EF, 0xFF001A33, 0xFF00CC6A, 0xFF2D89EF, 0xFF001A33, 0xFF00CC6A, 0xFF4B4B4B, 0xFF00AEEF, 0xFFF46672, 0xFFF0A30A, 0xFF0F3A5C, 0xFF081F33, 0xFF0D1A26, 0xFF000000 } },
    { "metro_zune", "Metro Zune Orange", 0, LP_PALETTE_FAMILY_TERMINAL_NEON, { 0xFF000000, 0xFF000000, 0xFF242424, 0xFFFFFFFF, 0xFFCCCCCC, 0xFFF09609, 0xFF000000, 0xFF9F6306, 0xFFFFFFFF, 0xFFCCCCCC, 0xFF000000, 0xFF999999, 0xFFF09609, 0xFF000000, 0xFFCCCCCC, 0xFF333333, 0xFFF09609, 0xFFF25360, 0xFFF0A30A, 0xFF3A1A10, 0xFF24120B, 0xFF201510, 0xFF181818 } },
    { "stargate_atlantis", "Stargate Atlantis", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER, { 0xFF0B1B2E, 0xFF133355, 0xFF1A4068, 0xFFE8EFF7, 0xFF8FB0CC, 0xFFC7A56A, 0xFF0B1B2E, 0xFF8A6E3D, 0xFFFFF9ED, 0xFF6FCFE8, 0xFF001E2B, 0xFFE8D7A3, 0xFF6FCFE8, 0xFF001E2B, 0xFFE8D7A3, 0xFF255E92, 0xFFC4A062, 0xFFD99A98, 0xFFF59E0B, 0xFF1A4068, 0xFF0E2A44, 0xFF10283F, 0xFF0B1B2E } },
    { "stargate_sg1", "Stargate SG-1", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER, { 0xFF04141C, 0xFF0E2C3E, 0xFF143A52, 0xFFE8F4FF, 0xFF94B5C9, 0xFFFFC15A, 0xFF1A0E04, 0xFFB07820, 0xFF251800, 0xFF4FE0FF, 0xFF001E2B, 0xFFBE68FF, 0xFF4FE0FF, 0xFF001E2B, 0xFFBE68FF, 0xFF235B79, 0xFFFFC15A, 0xFFFF7575, 0xFFF59E0B, 0xFF143A52, 0xFF0A2536, 0xFF0E2C3E, 0xFF04141C } },
    { "material_design", "Material Design 3", 1, LP_PALETTE_FAMILY_DAYLIGHT, { 0xFFFEF7FF, 0xFFFEF7FF, 0xFFE7E0EC, 0xFF1D1B20, 0xFF49454F, 0xFF6750A4, 0xFFFFFFFF, 0xFFEADDFF, 0xFF21005D, 0xFF625B71, 0xFFFFFFFF, 0xFF7D5260, 0xFF625B71, 0xFFFFFFFF, 0xFF7D5260, 0xFFCAC4D0, 0xFF6750A4, 0xFFB3261E, 0xFF92400E, 0xFFEADDFF, 0xFFD0BCFF, 0xFFE6E0E9, 0xFFDED8E1 } },
    { "material_design_dark", "Material Design 3 Dark", 0, LP_PALETTE_FAMILY_TERMINAL_NEON, { 0xFF141218, 0xFF141218, 0xFF49454F, 0xFFE6E0E9, 0xFFCAC4D0, 0xFFD0BCFF, 0xFF381E72, 0xFF4F378B, 0xFFEADDFF, 0xFFCCC2DC, 0xFF332D41, 0xFFEFB8C8, 0xFFCCC2DC, 0xFF332D41, 0xFFEFB8C8, 0xFF676270, 0xFFD0BCFF, 0xFFF2B8B5, 0xFFF6A41A, 0xFF4F378B, 0xFF381E72, 0xFF211F26, 0xFF141218 } },
    { "liquid_glass", "Liquid Glass", 1, LP_PALETTE_FAMILY_DAYLIGHT, { 0xFFFFFFFF, 0xFFFFFFFF, 0xFFF2F2F7, 0xFF000000, 0xFF3C3C43, 0xFF0E64F3, 0xFFFFFFFF, 0xFFE4EEFE, 0xFF092149, 0xFF564ADE, 0xFFFFFFFF, 0xFF008198, 0xFF564ADE, 0xFFFFFFFF, 0xFF008198, 0xFFC7C7CC, 0xFF1E6EF4, 0xFFD9142A, 0xFF92400E, 0xFFE4EEFE, 0xFFC7DBFC, 0xFFF2F2F7, 0xFFE5E5EA } },
    { "liquid_glass_dark", "Liquid Glass Dark", 0, LP_PALETTE_FAMILY_TERMINAL_NEON, { 0xFF000000, 0xFF000000, 0xFF1C1C1E, 0xFFFFFFFF, 0xFFEBEBF5, 0xFF0091FF, 0xFF000000, 0xFF002C4C, 0xFF5CB8FF, 0xFF6D7CFF, 0xFF000000, 0xFF00D2E0, 0xFF6D7CFF, 0xFF000000, 0xFF00D2E0, 0xFF2C2C2E, 0xFF0091FF, 0xFFFF4245, 0xFFF59E0B, 0xFF002C4C, 0xFF000000, 0xFF2C2C2E, 0xFF000000 } },
};

static void check_token_seed(const char* pal, const char* tok, uint32_t want) {
    uint32_t got = 0;
    char tag[96];
    std::snprintf(tag, sizeof(tag), "D220 %s.%s is the deliberate seed", pal, tok);
    if (token(pal, tok, &got) != 0) got = 0xDEADBEEFu;
    check_argb(tag, got, want);
}

/* ---- Contrast bar: raw pri vs bg >= 4.5 (WCAG AA text) ------ */
static void check_pri_bar(const char* pal) {
    uint32_t pri = 0, bg = 0;
    double ratio = -1.0;
    const int ok = (token(pal, "pri", &pri) == 0) &&
                   (token(pal, "bg", &bg) == 0) &&
                   (lp_theme_contrast_ratio(pri, bg, &ratio) == 0) &&
                   (ratio >= 4.5);
    char tag[96];
    std::snprintf(tag, sizeof(tag), "D220 pri/bg %s >= 4.5", pal);
    checks++;
    std::printf("  [%s] %s (ratio %.4f)\n", ok ? "ok" : "FAIL", tag, ratio);
    if (!ok) failures++;
}

int main() {
    /* ---- Catalogue shape ------------------------------------- */
    {
        int count = -1;
        check("D220 palette count is 56 (41 + 10 cycle-337 + 5 cycle-370)",
              lp_theme_palette_count(&count) == 0 && count == 56);
    }

    /* ---- Identity + all 253 token values --------------------- */
    for (int i = 0; i < 11; i++) {
        const ExpectedD220& e = kD220[i];
        LpPaletteDef by_key{};
        char tag[128];
        std::snprintf(tag, sizeof(tag), "D220 by_key %s ok", e.key);
        check(tag, lp_theme_palette_by_key(e.key, &by_key) == 0);
        std::snprintf(tag, sizeof(tag), "D220 %s name", e.key);
        check(tag, std::strcmp(by_key.name, e.name) == 0);
        std::snprintf(tag, sizeof(tag), "D220 %s light flag", e.key);
        check(tag, by_key.light == e.light);
        std::snprintf(tag, sizeof(tag), "D220 %s family (FAMILIES table)", e.key);
        check(tag, by_key.family == e.family);
        LpPaletteFamily fam = LP_PALETTE_FAMILY_ALL;
        std::snprintf(tag, sizeof(tag), "D220 %s lp_theme_palette_family", e.key);
        check(tag, lp_theme_palette_family(e.key, &fam) == 0 && fam == e.family);
        LpPaletteDef by_index{};
        std::snprintf(tag, sizeof(tag), "D220 by_index %d is %s", 30 + i, e.key);
        check(tag, lp_theme_palette_by_index(30 + i, &by_index) == 0 &&
                     std::strcmp(by_index.key, e.key) == 0);
        for (int ti = 0; ti < LP_THEME_TOKEN_COUNT; ti++) {
            uint32_t got = 0;
            std::snprintf(tag, sizeof(tag), "D220 %s.%s", e.key, kTokens[ti]);
            if (token(e.key, kTokens[ti], &got) != 0) got = 0xDEADBEEFu;
            check_argb(tag, got, e.tokens[ti]);
        }
    }

    /* ---- Deliberate M3 baselines: the seeds ARE the values --- */
    check_token_seed("material_design", "pri", 0xFF6750A4u);
    check_token_seed("material_design_dark", "pri", 0xFFD0BCFFu);

    /* ---- WCAG AA bars on the raw pri values ------------------ */
    check_pri_bar("material_design");       /* 6.12:1, passes through */
    check_pri_bar("material_design_dark");  /* 10.91:1, passes through */
    check_pri_bar("liquid_glass");          /* 5.08:1, not an M3 seed */
    check_pri_bar("lcars_tng");             /* 9.81:1, pure-black bg */
    check_pri_bar("metro_cyan");            /* 8.30:1 */

    /* ---- Group counts: 17 / 13 / 13 / 13 (cycle 370) ------- */
    {
        int term = 0, cons = 0, metal = 0, day = 0;
        for (int i = 0; i < LP_THEME_PALETTE_COUNT; i++) {
            LpPaletteDef p{};
            if (lp_theme_palette_by_index(i, &p) != 0) { failures++; continue; }
            switch (p.family) {
                case LP_PALETTE_FAMILY_TERMINAL_NEON: term++; break;
                case LP_PALETTE_FAMILY_CONSOLE_AMBER: cons++; break;
                case LP_PALETTE_FAMILY_METAL_JEWEL: metal++; break;
                case LP_PALETTE_FAMILY_DAYLIGHT: day++; break;
                default: failures++; break;
            }
        }
        check("D220 group TERMINAL_NEON is 17", term == 17);
        check("D220 group CONSOLE_AMBER is 13", cons == 13);
        check("D220 group METAL_JEWEL is 13", metal == 13);
        check("D220 group DAYLIGHT is 13", day == 13);
    }

    /* ---- daylight ⟺ light, both ways, over all 56 ------------ */
    {
        int bad = 0;
        for (int i = 0; i < LP_THEME_PALETTE_COUNT; i++) {
            LpPaletteDef p{};
            if (lp_theme_palette_by_index(i, &p) != 0) { bad++; continue; }
            if ((p.family == LP_PALETTE_FAMILY_DAYLIGHT) != (p.light != 0)) bad++;
        }
        check("D220 daylight ⟺ light over all 56 palettes", bad == 0);
    }

    /* ---- Metro rename: one "Metro Cyan" only ----------------- */
    {
        LpPaletteDef metro{};
        check("D220 metro renamed \"Windows Phone Metro\"",
              lp_theme_palette_by_key("metro", &metro) == 0 &&
                  std::strcmp(metro.name, "Windows Phone Metro") == 0);
        int metro_cyan_names = 0;
        for (int i = 0; i < LP_THEME_PALETTE_COUNT; i++) {
            LpPaletteDef p{};
            if (lp_theme_palette_by_index(i, &p) != 0) continue;
            if (std::strcmp(p.name, "Metro Cyan") == 0) {
                metro_cyan_names++;
                check("D220 the only \"Metro Cyan\" is metro_cyan",
                      std::strcmp(p.key, "metro_cyan") == 0);
            }
        }
        check("D220 exactly one palette is named \"Metro Cyan\"",
              metro_cyan_names == 1);
    }

    /* ---- Pre-existing family corrections (s500) -------------- */
    {
        LpPaletteDef p{};
        check("D220 forest corrected to CONSOLE_AMBER",
              lp_theme_palette_by_key("forest", &p) == 0 &&
                  p.family == LP_PALETTE_FAMILY_CONSOLE_AMBER);
        check("D220 royalb corrected to CONSOLE_AMBER",
              lp_theme_palette_by_key("royalb", &p) == 0 &&
                  p.family == LP_PALETTE_FAMILY_CONSOLE_AMBER);
        check("D220 slateg corrected to METAL_JEWEL",
              lp_theme_palette_by_key("slateg", &p) == 0 &&
                  p.family == LP_PALETTE_FAMILY_METAL_JEWEL);
    }

    /* ---- Fallbacks intact ------------------------------------ */
    {
        uint32_t v = 0;
        check("D220 unknown palette falls back to ink's token",
              token("nope", "bg", &v) == 0 && v == 0xFF0A1112u);
        check("D220 unknown token key rejected",
              token("cobalt", "nope", &v) != 0);
        LpPaletteDef oob{};
        check("D220 by_index 56 rejected",
              lp_theme_palette_by_index(56, &oob) != 0);
    }

    std::printf("d220_palette_harness: %s (%d checks, %d failures)\n",
                failures == 0 ? "all stub checks passed (253 D220 token "
                                "values from design palettes.js mkPal, "
                                "families per the FAMILIES table, M3 seeds "
                                "pinned as deliberate baselines, groups "
                                "17/13/13/13 (cycle 370), Metro rename + slate "
                                "corrections, no live leg claimed)"
                              : "FAILED",
                checks, failures);
    if (failures != 0) {
        std::printf("d220_palette_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    return 0;
}
