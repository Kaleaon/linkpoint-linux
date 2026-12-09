/*
 * d206_palette_harness — non-Qt check of the design D206 palette
 * port (mirror cycle 157, Dec 5, 2026: Kaleaon/Linkpoint-Android
 * remote main d8dc1da7ba5d803f1a5c897e03e6e81037e1f941, parent
 * 8a5f81cc; Palettes.kt +8/-8, ThemeAndLayoutTest.kt +52/-0).
 *
 * Design D206 lifted warn/sec2/info together on 7 palettes so
 * raw warn-on-surf2 reaches >= 4.55:1 (nouveau 2.36, calm 2.50,
 * forest 3.70, rose 4.27, slatec 3.42, slateg 3.93, solarpunk
 * 1.40 -> 4.55-4.58), and folded in the D127 aero/solarpunk
 * pri escapes (pri darkened, onpri white; aero pri vs bg 2.11
 * -> 4.89, solarpunk 2.49 -> 5.01). 25 token updates across 8
 * palettes, copied verbatim from Palettes.kt at d8dc1da7
 * (verified via the GitHub API this cycle, not from the brief
 * alone). Keys/palette ids UNCHANGED — values only.
 *
 * This harness pins all 25 values through lp_theme_palette_
 * token, the two contrast bars through lp_theme_contrast_
 * ratio (computed by the stub's ColorContrast.kt port), and
 * the onwarn gap (PaletteDef carries no onwarn token, so
 * neither does this contract — LP_THEME_TOKEN_COUNT stays
 * 23; no token is invented). Neighbour pins prove the
 * untouched tokens on the same rows did not move.
 *
 * The stub table is the contract half: the real .so must
 * reproduce these numbers; the vectors are its conformance
 * suite. Same standing as the other harnesses: a LINK CHECK
 * ONLY. No Qt 6 build, no live leg claimed.
 *
 * SPDX-License-Identifier: MIT
 *
 * Traps this harness pins (do NOT "fix" them):
 * sec2/info/warn move TOGETHER on the 7 lifted palettes —
 * they are one lifted value per palette, not three
 * independent choices; aero's onpri is white (0xFFFFFFFF)
 * and its pri is darkened, not lightened; solarpunk's
 * sec2/info/warn (0xFF90630D) is DARKER than its old
 * 0xFFF2C46C — the lift darkens the status colour against
 * a light surf2; the 4.55 bar is on the RAW warn token
 * against surf2 (no ensure_min_contrast blending); the
 * pri-vs-bg bar is WCAG AA text (4.5:1) on aero +
 * solarpunk only.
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
    /* Exact match: lp_theme_palette_token returns the table
     * value verbatim, no float math is involved. */
    const int ok = (got == want);
    std::printf("  [%s] %s (got 0x%08X, want 0x%08X)\n",
                ok ? "ok" : "FAIL", name, got, want);
    if (!ok) failures++;
}

static int token(const char* pal, const char* tok, uint32_t* out) {
    return lp_theme_palette_token(pal, tok, out);
}

static void check_token(const char* pal, const char* tok, uint32_t want) {
    uint32_t got = 0;
    char tag[96];
    std::snprintf(tag, sizeof(tag), "D206 %s.%s", pal, tok);
    if (token(pal, tok, &got) != 0) got = 0xDEADBEEFu;
    check_argb(tag, got, want);
}

static void check_ratio(const char* name, const char* pal,
                        const char* fg_tok, const char* bg_tok,
                        double bar) {
    uint32_t fg = 0, bg = 0;
    double ratio = -1.0;
    const int ok = (token(pal, fg_tok, &fg) == 0) &&
                   (token(pal, bg_tok, &bg) == 0) &&
                   (lp_theme_contrast_ratio(fg, bg, &ratio) == 0) &&
                   (ratio >= bar);
    checks++;
    std::printf("  [%s] %s (ratio %.4f, bar %.2f)\n",
                ok ? "ok" : "FAIL", name, ratio, bar);
    if (!ok) failures++;
}

int main() {
    /* ---- The 25 D206 values (V-D206-1..25) -------------------- */
    /* aero: pri + onpri (D127 escape folded in). */
    check_token("aero", "pri", 0xFF12729F);
    check_token("aero", "onpri", 0xFFFFFFFF);
    /* nouveau: sec2 + info + warn lifted together. */
    check_token("nouveau", "sec2", 0xFF8C502F);
    check_token("nouveau", "info", 0xFF8C502F);
    check_token("nouveau", "warn", 0xFF8C502F);
    /* calm: sec2 + info + warn lifted together. */
    check_token("calm", "sec2", 0xFF506E87);
    check_token("calm", "info", 0xFF506E87);
    check_token("calm", "warn", 0xFF506E87);
    /* forest: sec2 + info + warn lifted together. */
    check_token("forest", "sec2", 0xFFA4B99D);
    check_token("forest", "info", 0xFFA4B99D);
    check_token("forest", "warn", 0xFFA4B99D);
    /* rose: sec2 + info + warn lifted together. */
    check_token("rose", "sec2", 0xFFCDB0B0);
    check_token("rose", "info", 0xFFCDB0B0);
    check_token("rose", "warn", 0xFFCDB0B0);
    /* slatec: sec2 + info + warn lifted together. */
    check_token("slatec", "sec2", 0xFF92BCCB);
    check_token("slatec", "info", 0xFF92BCCB);
    check_token("slatec", "warn", 0xFF92BCCB);
    /* slateg: sec2 + info + warn lifted together. */
    check_token("slateg", "sec2", 0xFFACB7C1);
    check_token("slateg", "info", 0xFFACB7C1);
    check_token("slateg", "warn", 0xFFACB7C1);
    /* solarpunk: pri + onpri (D127 escape) + sec2/info/warn. */
    check_token("solarpunk", "pri", 0xFF1D7B43);
    check_token("solarpunk", "onpri", 0xFFFFFFFF);
    check_token("solarpunk", "sec2", 0xFF90630D);
    check_token("solarpunk", "info", 0xFF90630D);
    check_token("solarpunk", "warn", 0xFF90630D);

    /* ---- Contrast bar 1: raw warn-on-surf2 >= 4.55:1 --------- */
    check_ratio("D206 warn/surf2 nouveau >= 4.55", "nouveau",
                "warn", "surf2", 4.55);
    check_ratio("D206 warn/surf2 calm >= 4.55", "calm",
                "warn", "surf2", 4.55);
    check_ratio("D206 warn/surf2 forest >= 4.55", "forest",
                "warn", "surf2", 4.55);
    check_ratio("D206 warn/surf2 rose >= 4.55", "rose",
                "warn", "surf2", 4.55);
    check_ratio("D206 warn/surf2 slatec >= 4.55", "slatec",
                "warn", "surf2", 4.55);
    check_ratio("D206 warn/surf2 slateg >= 4.55", "slateg",
                "warn", "surf2", 4.55);
    check_ratio("D206 warn/surf2 solarpunk >= 4.55", "solarpunk",
                "warn", "surf2", 4.55);

    /* ---- Contrast bar 2: pri-vs-bg >= 4.5:1 (WCAG AA) -------- */
    check_ratio("D206 pri/bg aero >= 4.5", "aero", "pri", "bg", 4.5);
    check_ratio("D206 pri/bg solarpunk >= 4.5", "solarpunk",
                "pri", "bg", 4.5);

    /* ---- onwarn gap: no onwarn token exists ------------------ */
    check("D206 token count stays 23 (no onwarn token)",
          LP_THEME_TOKEN_COUNT == 23);
    {
        int found_onwarn = 0;
        for (int i = 0; i < LP_THEME_TOKEN_COUNT; i++) {
            char key[32];
            if (lp_theme_token_key(i, key, sizeof(key)) == 0 &&
                std::strcmp(key, "onwarn") == 0) {
                found_onwarn = 1;
            }
        }
        check("D206 no token key is \"onwarn\"", !found_onwarn);
    }
    {
        uint32_t v = 0;
        check("D206 palette_token rejects \"onwarn\"",
              token("aero", "onwarn", &v) != 0);
    }

    /* ---- Neighbours: untouched tokens did not move ------------ */
    check_token("aero", "bg", 0xFFEAF7FF);
    check_token("aero", "sec2", 0xFF0A6FA0);
    check_token("solarpunk", "bg", 0xFFF2FBF4);
    check_token("solarpunk", "surf2", 0xFFE2F2E8);
    check_token("nouveau", "bg", 0xFFF6F0E6);
    check_token("calm", "surf2", 0xFFE5EEF4);

    /* ---- Catalogue intact ------------------------------------ */
    {
        int count = -1;
        check("D206 palette count is 56 (30 at D206 + 11 D220 + 10 cycle 337 + 5 cycle 370)",
              lp_theme_palette_count(&count) == 0 && count == 56);
    }

    std::printf("d206_palette_harness: %s (%d checks, %d failures)\n",
                failures == 0 ? "all stub checks passed (25 D206 values "
                                "from Palettes.kt at d8dc1da7, warn/surf2 "
                                ">= 4.55 on 7 palettes, pri/bg >= 4.5 on "
                                "aero + solarpunk, onwarn gap recorded, "
                                "no live leg claimed)"
                              : "FAILED",
                checks, failures);
    if (failures != 0) {
        std::printf("d206_palette_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    return 0;
}
