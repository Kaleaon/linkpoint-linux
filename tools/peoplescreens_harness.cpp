/*
 * peoplescreens_harness — non-Qt check of the mirror-cycle-351
 * R3 PeopleScreens RadarScreen 4-pack style branches contract
 * (Dec 9, 2026: Kaleaon/Linkpoint-Android remote commit
 * a60b1d1c "feat(viewer): add new UI layout packs and movement
 * preferences", parent cea65f1af32c09f2a428309244150adcc2b96224;
 * remote Android main d7557524, v2.0.0.106 "Linkpoint 2.0.4",
 * LIVE). Depends on R1 (cycle 349, remote 92e37cb5) and R2
 * (cycle 350, remote 2ae9d3d5).
 *
 * Pinned from the cea65f1a...a60b1d1c diff computed LOCALLY from
 * SHA-1-verified blobs fetched fresh this cycle via the GitHub
 * API (git blob sha recomputed locally, all MATCH):
 *  PeopleScreens.kt head 4f540701fcd24eb4fc0d0ec661bd0d05b
 *    0dad377 (61,276 B, 1182 lines) vs parent
 *    324d91b7285338b8335e693861b36737de0ddcb1 (49,114 B,
 *    987 lines); diff +208/-13, every hunk inside
 *    RadarScreen (:462) / its radarPlot lambda (:519).
 * The Android parity spec does NOT exist — this harness pins
 * the diff directly, as cycles 347/348/349/350 did.
 *
 * What this harness pins (do NOT "fix" these — they are the
 * landed behaviour):
 *  - Scope Surface: shape MEDIUM for LIQUID_GLASS /
 *    M3_EXPRESSIVE, SMALL otherwise; surface colour
 *    BACKGROUND for PIP_BOY / BOTTOM_TERMINAL,
 *    SURFACE_CONTAINER_LOW alpha 0.78 for LIQUID_GLASS,
 *    SURFACE_CONTAINER for M3_EXPRESSIVE,
 *    SURFACE_CONTAINER_LOW alpha 1 otherwise; border
 *    1.5 dp PRIMARY 0.78 (PIP_BOY), 1.5 dp PRIMARY 0.58
 *    (STARGATE_COMMAND), 1 dp ON_SURFACE 0.22
 *    (LIQUID_GLASS), 1.25 dp PRIMARY 0.45 (M3_EXPRESSIVE),
 *    1 dp OUTLINE otherwise; test tag "radar_scope_frame".
 *  - Scope backdrop black alpha 0.54 (PIP_BOY), 0.42 else.
 *  - Scope geometry: centre (0.5, 0.5), radius 0.46 of
 *    min(w, h) — identical for every chrome.
 *  - Canvas frame: PRIMARY 0.72 / 2.0 (PIP_BOY), PRIMARY
 *    0.52 / 2.0 (STARGATE_COMMAND), ON_SURFACE 0.24 / 2.0
 *    (LIQUID_GLASS), PRIMARY 0.42 / 2.5 (M3_EXPRESSIVE),
 *    OUTLINE 1.0 / 2.0 otherwise.
 *  - Crosshairs: PRIMARY crt ? 0.42 : 0.30 (PIP_BOY),
 *    PRIMARY 0.34 (STARGATE_COMMAND), ON_SURFACE 0.20
 *    (LIQUID_GLASS), OUTLINE 0.35 otherwise.
 *  - Scope reticles, complete for all 12 chromes (49 ops
 *    total): PIP_BOY 29 (ring + 16 ticks + 12 cross-ticks),
 *    STARGATE_COMMAND 16 (ring + 7 chevrons + 8 bracket
 *    legs), LIQUID_GLASS 2, M3_EXPRESSIVE 2, every other
 *    chrome 0 (else -> Unit). The `else` arms are
 *    non-regression anchors transcribed from the PARENT
 *    blob (D-C351-9).
 *  - Shout ring: TERTIARY, alpha 0.52 (PIP_BOY) / 0.42,
 *    stroke 2.0 (M3_EXPRESSIVE) / 1.5, dash 8/6.
 *  - Say ring halo: RING PRIMARY 0.16 / 6.0 (LIQUID_GLASS),
 *    DISC PRIMARY_CONTAINER 0.18 (M3_EXPRESSIVE), NONE
 *    otherwise; say ring PRIMARY, alpha 0.85 (PIP_BOY) /
 *    0.65, stroke 2.4 (M3_EXPRESSIVE) / 1.75.
 *  - Heading cone alpha: PIP_BOY crt ? 0.34 : 0.26,
 *    STARGATE_COMMAND 0.30, LIQUID_GLASS 0.22,
 *    M3_EXPRESSIVE 0.32, else 0.26; sweep-arc rim + ray
 *    iff PIP_BOY / STARGATE_COMMAND (rim 0.82 / 1.75,
 *    ray 0.90 / 1.75).
 *  - CRT seam (D-C351-4): crt_enabled -1 (UNSET) maps to
 *    the OFF branch; the host default-true is wired in R5.
 *  - V-910.1 non-regression: the LCARS chat-bar input shape
 *    is 20/10/20/10 and the feed shape is 16/8/8/8 (cycle
 *    348) — this piece has no input/feed shape of its own
 *    and must not disturb those values.
 *  - Invalid chrome: NONE (0) / 99 — the LpStatus helpers
 *    return LP_INVALID_ARGUMENT, the float helpers return
 *    LP_THEME_VALUE_UNPINNED (-1.0f); a crt_enabled outside
 *    {-1, 0, 1} is LP_INVALID_ARGUMENT / UNPINNED.
 *  - FORWARD/BACK on Linux is UNTOUCHED by this contract:
 *    the diff contains no dispatch, movement, forward,
 *    joystick or move reference at all (grep over
 *    peoplescreens.diff this cycle: zero hits outside the
 *    pre-existing heading-cone yaw display, which is a
 *    read-only angle, not a dispatch); no dispatch symbol
 *    is declared or touched; fwd and turn stay SEPARATE
 *    parameters in lp_movement_dispatch. R3 adds NO
 *    style-change call site (D-C351-5): RadarScreen only
 *    READS navChrome, so the NEUTRAL reset needs no call
 *    on this path.
 *  - R3 does NOT need the 10 missing palettes (D-C351-1 /
 *    D-C350-8): no palette name or value appears anywhere
 *    in the RadarScreen diff.
 *
 * The pure companions are computed FOR REAL by the stub.
 * There are NO counted session verbs in this section:
 * PeopleScreens is pure style tables plus the CRT seam;
 * the base session verb for host.crtEffectsEnabled waits
 * on the export (R5).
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

static void check_int(const char* name, int32_t got, int32_t want) {
    checks++;
    const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %d\n", (int)got);
        std::printf("      want: %d\n", (int)want);
        failures++;
    }
}

static void check_str(const char* name, const char* got,
                      const char* want) {
    checks++;
    const int ok = got != nullptr && want != nullptr &&
                   std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  \"%s\"\n", got == nullptr ? "(null)" : got);
        std::printf("      want: \"%s\"\n", want);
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

/* Expected tables, indexed by kChromes order. */
static const LpRadarScopeShapeKind kWantShape[12] = {
    LP_RADAR_SHAPE_SMALL,  /* BOTTOM_DOCK */
    LP_RADAR_SHAPE_SMALL,  /* BOTTOM_TERMINAL */
    LP_RADAR_SHAPE_SMALL,  /* LCARS_SPLIT_FRAME */
    LP_RADAR_SHAPE_SMALL,  /* TOP_PIVOT */
    LP_RADAR_SHAPE_SMALL,  /* LEFT_RAIL */
    LP_RADAR_SHAPE_SMALL,  /* BOTTOM_EDITORIAL */
    LP_RADAR_SHAPE_SMALL,  /* PIP_BOY */
    LP_RADAR_SHAPE_SMALL,  /* STARGATE_COMMAND */
    LP_RADAR_SHAPE_MEDIUM, /* LIQUID_GLASS */
    LP_RADAR_SHAPE_MEDIUM, /* M3_EXPRESSIVE */
    LP_RADAR_SHAPE_SMALL,  /* ORBITAL_HUD */
    LP_RADAR_SHAPE_SMALL,  /* COMPACT_DOCK */
};

static const LpRadarScopeColorRole kWantSurfaceRole[12] = {
    LP_RADAR_COLOR_SURFACE_CONTAINER_LOW, /* BOTTOM_DOCK */
    LP_RADAR_COLOR_BACKGROUND,            /* BOTTOM_TERMINAL */
    LP_RADAR_COLOR_SURFACE_CONTAINER_LOW, /* LCARS_SPLIT_FRAME */
    LP_RADAR_COLOR_SURFACE_CONTAINER_LOW, /* TOP_PIVOT */
    LP_RADAR_COLOR_SURFACE_CONTAINER_LOW, /* LEFT_RAIL */
    LP_RADAR_COLOR_SURFACE_CONTAINER_LOW, /* BOTTOM_EDITORIAL */
    LP_RADAR_COLOR_BACKGROUND,            /* PIP_BOY */
    LP_RADAR_COLOR_SURFACE_CONTAINER_LOW, /* STARGATE_COMMAND */
    LP_RADAR_COLOR_SURFACE_CONTAINER_LOW, /* LIQUID_GLASS */
    LP_RADAR_COLOR_SURFACE_CONTAINER,     /* M3_EXPRESSIVE */
    LP_RADAR_COLOR_SURFACE_CONTAINER_LOW, /* ORBITAL_HUD */
    LP_RADAR_COLOR_SURFACE_CONTAINER_LOW, /* COMPACT_DOCK */
};

static const float kWantSurfaceAlpha[12] = {
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    1.0f, 1.0f, 0.78f, 1.0f, 1.0f, 1.0f,
};

static const float kWantBorderWidth[12] = {
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    1.5f, 1.5f, 1.0f, 1.25f, 1.0f, 1.0f,
};

static const LpRadarScopeColorRole kWantBorderRole[12] = {
    LP_RADAR_COLOR_OUTLINE, /* BOTTOM_DOCK */
    LP_RADAR_COLOR_OUTLINE, /* BOTTOM_TERMINAL */
    LP_RADAR_COLOR_OUTLINE, /* LCARS_SPLIT_FRAME */
    LP_RADAR_COLOR_OUTLINE, /* TOP_PIVOT */
    LP_RADAR_COLOR_OUTLINE, /* LEFT_RAIL */
    LP_RADAR_COLOR_OUTLINE, /* BOTTOM_EDITORIAL */
    LP_RADAR_COLOR_PRIMARY, /* PIP_BOY */
    LP_RADAR_COLOR_PRIMARY, /* STARGATE_COMMAND */
    LP_RADAR_COLOR_ON_SURFACE, /* LIQUID_GLASS */
    LP_RADAR_COLOR_PRIMARY, /* M3_EXPRESSIVE */
    LP_RADAR_COLOR_OUTLINE, /* ORBITAL_HUD */
    LP_RADAR_COLOR_OUTLINE, /* COMPACT_DOCK */
};

static const float kWantBorderAlpha[12] = {
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    0.78f, 0.58f, 0.22f, 0.45f, 1.0f, 1.0f,
};

static const float kWantBgAlpha[12] = {
    0.42f, 0.42f, 0.42f, 0.42f, 0.42f, 0.42f,
    0.54f, 0.42f, 0.42f, 0.42f, 0.42f, 0.42f,
};

static const LpRadarScopeColorRole kWantFrameRole[12] = {
    LP_RADAR_COLOR_OUTLINE, /* BOTTOM_DOCK */
    LP_RADAR_COLOR_OUTLINE, /* BOTTOM_TERMINAL */
    LP_RADAR_COLOR_OUTLINE, /* LCARS_SPLIT_FRAME */
    LP_RADAR_COLOR_OUTLINE, /* TOP_PIVOT */
    LP_RADAR_COLOR_OUTLINE, /* LEFT_RAIL */
    LP_RADAR_COLOR_OUTLINE, /* BOTTOM_EDITORIAL */
    LP_RADAR_COLOR_PRIMARY, /* PIP_BOY */
    LP_RADAR_COLOR_PRIMARY, /* STARGATE_COMMAND */
    LP_RADAR_COLOR_ON_SURFACE, /* LIQUID_GLASS */
    LP_RADAR_COLOR_PRIMARY, /* M3_EXPRESSIVE */
    LP_RADAR_COLOR_OUTLINE, /* ORBITAL_HUD */
    LP_RADAR_COLOR_OUTLINE, /* COMPACT_DOCK */
};

static const float kWantFrameAlpha[12] = {
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    0.72f, 0.52f, 0.24f, 0.42f, 1.0f, 1.0f,
};

static const float kWantFrameStroke[12] = {
    2.0f, 2.0f, 2.0f, 2.0f, 2.0f, 2.0f,
    2.0f, 2.0f, 2.0f, 2.5f, 2.0f, 2.0f,
};

/* Crosshair alpha for crt_enabled 0, then 1. */
static const float kWantCrossAlphaOff[12] = {
    0.35f, 0.35f, 0.35f, 0.35f, 0.35f, 0.35f,
    0.30f, 0.34f, 0.20f, 0.35f, 0.35f, 0.35f,
};
static const float kWantCrossAlphaOn[12] = {
    0.35f, 0.35f, 0.35f, 0.35f, 0.35f, 0.35f,
    0.42f, 0.34f, 0.20f, 0.35f, 0.35f, 0.35f,
};
static const LpRadarScopeColorRole kWantCrossRole[12] = {
    LP_RADAR_COLOR_OUTLINE, /* BOTTOM_DOCK */
    LP_RADAR_COLOR_OUTLINE, /* BOTTOM_TERMINAL */
    LP_RADAR_COLOR_OUTLINE, /* LCARS_SPLIT_FRAME */
    LP_RADAR_COLOR_OUTLINE, /* TOP_PIVOT */
    LP_RADAR_COLOR_OUTLINE, /* LEFT_RAIL */
    LP_RADAR_COLOR_OUTLINE, /* BOTTOM_EDITORIAL */
    LP_RADAR_COLOR_PRIMARY, /* PIP_BOY */
    LP_RADAR_COLOR_PRIMARY, /* STARGATE_COMMAND */
    LP_RADAR_COLOR_ON_SURFACE, /* LIQUID_GLASS */
    LP_RADAR_COLOR_OUTLINE, /* M3_EXPRESSIVE */
    LP_RADAR_COLOR_OUTLINE, /* ORBITAL_HUD */
    LP_RADAR_COLOR_OUTLINE, /* COMPACT_DOCK */
};

static const int32_t kWantReticleCount[12] = {
    0, 0, 0, 0, 0, 0, 29, 16, 2, 2, 0, 0,
};

/* Cone alpha for crt_enabled 0, then 1. */
static const float kWantConeOff[12] = {
    0.26f, 0.26f, 0.26f, 0.26f, 0.26f, 0.26f,
    0.26f, 0.30f, 0.22f, 0.32f, 0.26f, 0.26f,
};
static const float kWantConeOn[12] = {
    0.26f, 0.26f, 0.26f, 0.26f, 0.26f, 0.26f,
    0.34f, 0.30f, 0.22f, 0.32f, 0.26f, 0.26f,
};

/* One combined struct compare for a reticle op: every
 * field must match (kind / role / alpha / stroke /
 * angle / offsets / radius / axis / pos / half-len /
 * corner / leg / length). */
static void check_reticle_op(const char* name,
                             const LpRadarScopeReticleOp& got,
                             const LpRadarScopeReticleOp& want) {
    checks++;
    const int ok =
        got.kind == want.kind && got.role == want.role &&
        std::fabs(got.alpha - want.alpha) < 1e-5f &&
        std::fabs(got.stroke_width_px - want.stroke_width_px) < 1e-5f &&
        std::fabs(got.angle_deg - want.angle_deg) < 1e-4f &&
        std::fabs(got.inner_px_offset - want.inner_px_offset) < 1e-5f &&
        std::fabs(got.outer_px_offset - want.outer_px_offset) < 1e-5f &&
        std::fabs(got.radius_frac - want.radius_frac) < 1e-5f &&
        got.axis == want.axis &&
        std::fabs(got.pos_frac - want.pos_frac) < 1e-5f &&
        std::fabs(got.half_len_px - want.half_len_px) < 1e-5f &&
        got.corner == want.corner && got.leg == want.leg &&
        std::fabs(got.length_px - want.length_px) < 1e-5f;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  kind %d role %d a %.4f w %.4f ang %.4f "
                    "in %.4f out %.4f r %.4f ax %d pos %.4f half %.4f "
                    "c %d l %d len %.4f\n",
                    (int)got.kind, (int)got.role, (double)got.alpha,
                    (double)got.stroke_width_px, (double)got.angle_deg,
                    (double)got.inner_px_offset,
                    (double)got.outer_px_offset,
                    (double)got.radius_frac, (int)got.axis,
                    (double)got.pos_frac, (double)got.half_len_px,
                    (int)got.corner, (int)got.leg,
                    (double)got.length_px);
        std::printf("      want: kind %d role %d a %.4f w %.4f ang %.4f "
                    "in %.4f out %.4f r %.4f ax %d pos %.4f half %.4f "
                    "c %d l %d len %.4f\n",
                    (int)want.kind, (int)want.role, (double)want.alpha,
                    (double)want.stroke_width_px, (double)want.angle_deg,
                    (double)want.inner_px_offset,
                    (double)want.outer_px_offset,
                    (double)want.radius_frac, (int)want.axis,
                    (double)want.pos_frac, (double)want.half_len_px,
                    (int)want.corner, (int)want.leg,
                    (double)want.length_px);
        failures++;
    }
}

static LpRadarScopeReticleOp make_op(LpRadarReticleOpKind kind,
                                     LpRadarScopeColorRole role,
                                     float alpha, float stroke) {
    LpRadarScopeReticleOp op{};
    op.kind = kind;
    op.role = role;
    op.alpha = alpha;
    op.stroke_width_px = stroke;
    return op;
}

int main() {
    /* ---- Constants --------------------------------------- */
    check_float("scope radius fraction 0.46",
                LP_RADAR_SCOPE_RADIUS_FRACTION, 0.46f);
    check_float("scope centre x 0.5",
                LP_RADAR_SCOPE_CENTER_X_FRACTION, 0.5f);
    check_float("scope centre y 0.5",
                LP_RADAR_SCOPE_CENTER_Y_FRACTION, 0.5f);
    check_int("tick count 16", LP_RADAR_SCOPE_TICK_COUNT, 16);
    check_int("chevron count 7", LP_RADAR_SCOPE_CHEVRON_COUNT, 7);
    check_float("bracket length 14 px",
                LP_RADAR_SCOPE_BRACKET_LEN_PX, 14.0f);
    check_str("scope frame test tag",
              LP_RADAR_SCOPE_FRAME_TEST_TAG, "radar_scope_frame");

    /* ---- Scope shape ------------------------------------- */
    for (int i = 0; i < 12; i++) {
        char name[96];
        LpRadarScopeShapeKind got{};
        std::snprintf(name, sizeof(name), "%s shape rc",
                      chrome_name(kChromes[i]));
        check_status(name,
                     lp_radar_scope_shape(kChromes[i], &got), LP_OK);
        std::snprintf(name, sizeof(name), "%s shape",
                      chrome_name(kChromes[i]));
        check_int(name, (int32_t)got, (int32_t)kWantShape[i]);
    }
    check_status("shape NONE invalid",
                 lp_radar_scope_shape(LP_NAV_CHROME_NONE, nullptr),
                 LP_INVALID_ARGUMENT);
    {
        LpRadarScopeShapeKind got{};
        check_status("shape 99 invalid",
                     lp_radar_scope_shape((LpLayoutNavChrome)99, &got),
                     LP_INVALID_ARGUMENT);
        check_status("shape NULL out invalid",
                     lp_radar_scope_shape(LP_NAV_CHROME_PIP_BOY,
                                          nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Scope surface ----------------------------------- */
    for (int i = 0; i < 12; i++) {
        char name[96];
        LpRadarScopeSurface got{};
        std::snprintf(name, sizeof(name), "%s surface rc",
                      chrome_name(kChromes[i]));
        check_status(name,
                     lp_radar_scope_surface(kChromes[i], &got), LP_OK);
        std::snprintf(name, sizeof(name), "%s surface role",
                      chrome_name(kChromes[i]));
        check_int(name, (int32_t)got.role,
                  (int32_t)kWantSurfaceRole[i]);
        std::snprintf(name, sizeof(name), "%s surface alpha",
                      chrome_name(kChromes[i]));
        check_float(name, got.alpha, kWantSurfaceAlpha[i]);
    }
    check_status("surface NONE invalid",
                 lp_radar_scope_surface(LP_NAV_CHROME_NONE, nullptr),
                 LP_INVALID_ARGUMENT);
    {
        LpRadarScopeSurface got{};
        check_status("surface 99 invalid",
                     lp_radar_scope_surface((LpLayoutNavChrome)99,
                                            &got),
                     LP_INVALID_ARGUMENT);
        check_status("surface NULL out invalid",
                     lp_radar_scope_surface(LP_NAV_CHROME_PIP_BOY,
                                            nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Scope border ------------------------------------ */
    for (int i = 0; i < 12; i++) {
        char name[96];
        LpRadarScopeBorder got{};
        std::snprintf(name, sizeof(name), "%s border rc",
                      chrome_name(kChromes[i]));
        check_status(name,
                     lp_radar_scope_border(kChromes[i], &got), LP_OK);
        std::snprintf(name, sizeof(name), "%s border width",
                      chrome_name(kChromes[i]));
        check_float(name, got.width_dp, kWantBorderWidth[i]);
        std::snprintf(name, sizeof(name), "%s border role",
                      chrome_name(kChromes[i]));
        check_int(name, (int32_t)got.role,
                  (int32_t)kWantBorderRole[i]);
        std::snprintf(name, sizeof(name), "%s border alpha",
                      chrome_name(kChromes[i]));
        check_float(name, got.alpha, kWantBorderAlpha[i]);
    }
    check_status("border NONE invalid",
                 lp_radar_scope_border(LP_NAV_CHROME_NONE, nullptr),
                 LP_INVALID_ARGUMENT);
    {
        LpRadarScopeBorder got{};
        check_status("border 99 invalid",
                     lp_radar_scope_border((LpLayoutNavChrome)99, &got),
                     LP_INVALID_ARGUMENT);
        check_status("border NULL out invalid",
                     lp_radar_scope_border(LP_NAV_CHROME_PIP_BOY,
                                           nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Scope backdrop black alpha ---------------------- */
    for (int i = 0; i < 12; i++) {
        char name[96];
        std::snprintf(name, sizeof(name), "%s bg black alpha",
                      chrome_name(kChromes[i]));
        check_float(name,
                    lp_radar_scope_bg_black_alpha(kChromes[i]),
                    kWantBgAlpha[i]);
    }
    check_float("bg black alpha NONE unpinned",
                lp_radar_scope_bg_black_alpha(LP_NAV_CHROME_NONE),
                LP_THEME_VALUE_UNPINNED);
    check_float("bg black alpha 99 unpinned",
                lp_radar_scope_bg_black_alpha(
                    (LpLayoutNavChrome)99),
                LP_THEME_VALUE_UNPINNED);

    /* ---- Scope geometry ---------------------------------- */
    {
        LpRadarScopeGeometry got{};
        check_status("geometry rc",
                     lp_radar_scope_geometry(&got), LP_OK);
        check_float("geometry centre x 0.5", got.center_x_frac, 0.5f);
        check_float("geometry centre y 0.5", got.center_y_frac, 0.5f);
        check_float("geometry radius 0.46", got.radius_frac, 0.46f);
        check_status("geometry NULL out invalid",
                     lp_radar_scope_geometry(nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Canvas frame ------------------------------------ */
    for (int i = 0; i < 12; i++) {
        char name[96];
        LpRadarScopeFrame got{};
        std::snprintf(name, sizeof(name), "%s frame rc",
                      chrome_name(kChromes[i]));
        check_status(name,
                     lp_radar_scope_frame(kChromes[i], &got), LP_OK);
        std::snprintf(name, sizeof(name), "%s frame role",
                      chrome_name(kChromes[i]));
        check_int(name, (int32_t)got.role,
                  (int32_t)kWantFrameRole[i]);
        std::snprintf(name, sizeof(name), "%s frame alpha",
                      chrome_name(kChromes[i]));
        check_float(name, got.alpha, kWantFrameAlpha[i]);
        std::snprintf(name, sizeof(name), "%s frame stroke",
                      chrome_name(kChromes[i]));
        check_float(name, got.stroke_width_px, kWantFrameStroke[i]);
    }
    check_status("frame NONE invalid",
                 lp_radar_scope_frame(LP_NAV_CHROME_NONE, nullptr),
                 LP_INVALID_ARGUMENT);
    {
        LpRadarScopeFrame got{};
        check_status("frame 99 invalid",
                     lp_radar_scope_frame((LpLayoutNavChrome)99, &got),
                     LP_INVALID_ARGUMENT);
        check_status("frame NULL out invalid",
                     lp_radar_scope_frame(LP_NAV_CHROME_PIP_BOY,
                                          nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Crosshairs (crt 0 and 1) ------------------------ */
    for (int crt = 0; crt <= 1; crt++) {
        for (int i = 0; i < 12; i++) {
            char name[96];
            LpRadarScopeCrosshair got{};
            std::snprintf(name, sizeof(name),
                          "%s crosshair crt=%d rc",
                          chrome_name(kChromes[i]), crt);
            check_status(name,
                         lp_radar_scope_crosshair(kChromes[i], crt,
                                                  &got),
                         LP_OK);
            std::snprintf(name, sizeof(name),
                          "%s crosshair crt=%d role",
                          chrome_name(kChromes[i]), crt);
            check_int(name, (int32_t)got.role,
                      (int32_t)kWantCrossRole[i]);
            std::snprintf(name, sizeof(name),
                          "%s crosshair crt=%d alpha",
                          chrome_name(kChromes[i]), crt);
            check_float(name, got.alpha,
                        crt == 0 ? kWantCrossAlphaOff[i]
                                 : kWantCrossAlphaOn[i]);
        }
    }
    {
        /* UNSET (-1) maps to the OFF branch (D-C351-4). */
        LpRadarScopeCrosshair got{};
        check_status("crosshair PIP_BOY crt=-1 rc",
                     lp_radar_scope_crosshair(LP_NAV_CHROME_PIP_BOY,
                                              -1, &got),
                     LP_OK);
        check_float("crosshair PIP_BOY crt=-1 alpha 0.30",
                    got.alpha, 0.30f);
        check_status("crosshair crt=2 invalid",
                     lp_radar_scope_crosshair(LP_NAV_CHROME_PIP_BOY,
                                              2, &got),
                     LP_INVALID_ARGUMENT);
        check_status("crosshair NONE invalid",
                     lp_radar_scope_crosshair(LP_NAV_CHROME_NONE, 0,
                                              &got),
                     LP_INVALID_ARGUMENT);
        check_status("crosshair 99 invalid",
                     lp_radar_scope_crosshair(
                         (LpLayoutNavChrome)99, 0, &got),
                     LP_INVALID_ARGUMENT);
        check_status("crosshair NULL out invalid",
                     lp_radar_scope_crosshair(LP_NAV_CHROME_PIP_BOY,
                                              0, nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Reticle op counts ------------------------------- */
    for (int i = 0; i < 12; i++) {
        char name[96];
        int32_t got = -1;
        std::snprintf(name, sizeof(name), "%s reticle count rc",
                      chrome_name(kChromes[i]));
        check_status(name,
                     lp_radar_scope_reticle_op_count(kChromes[i],
                                                     &got),
                     LP_OK);
        std::snprintf(name, sizeof(name), "%s reticle count",
                      chrome_name(kChromes[i]));
        check_int(name, got, kWantReticleCount[i]);
    }
    check_status("reticle count NONE invalid",
                 lp_radar_scope_reticle_op_count(LP_NAV_CHROME_NONE,
                                                 nullptr),
                 LP_INVALID_ARGUMENT);
    {
        int32_t got = -1;
        check_status("reticle count 99 invalid",
                     lp_radar_scope_reticle_op_count(
                         (LpLayoutNavChrome)99, &got),
                     LP_INVALID_ARGUMENT);
        check_status("reticle count NULL out invalid",
                     lp_radar_scope_reticle_op_count(
                         LP_NAV_CHROME_PIP_BOY, nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Reticle ops, full tables ------------------------ */
    {
        /* PIP_BOY, crt off: ring + 16 ticks + 12 ticks. */
        const LpLayoutNavChrome c = LP_NAV_CHROME_PIP_BOY;
        for (int idx = 0; idx < 29; idx++) {
            char name[96];
            LpRadarScopeReticleOp got{};
            std::snprintf(name, sizeof(name),
                          "PIP_BOY reticle op %d rc", idx);
            check_status(name,
                         lp_radar_scope_reticle_op(c, idx, 0, &got),
                         LP_OK);
            LpRadarScopeReticleOp want{};
            if (idx == 0) {
                want = make_op(LP_RADAR_RETICLE_RING,
                               LP_RADAR_COLOR_PRIMARY, 0.22f, 1.4f);
                want.radius_frac = 1.0f;
            } else if (idx >= 1 && idx <= 16) {
                const int i = idx - 1;
                const int cardinal = (i % 4 == 0) ? 1 : 0;
                want = make_op(
                    LP_RADAR_RETICLE_RADIAL_LINE,
                    LP_RADAR_COLOR_PRIMARY,
                    cardinal ? 0.72f : 0.38f,
                    cardinal ? 2.0f : 1.2f);
                want.angle_deg =
                    (float)i * LP_RADAR_SCOPE_TICK_STEP_DEG;
                want.inner_px_offset =
                    cardinal ? -LP_RADAR_SCOPE_TICK_CARDINAL_LEN_PX
                             : -LP_RADAR_SCOPE_TICK_MINOR_LEN_PX;
                want.outer_px_offset = 0.0f;
            } else {
                static const int kSteps[6] = {1, 2, 3, 5, 6, 7};
                const int k = (idx - 17) / 2;
                const int axis = (idx - 17) % 2;
                want = make_op(LP_RADAR_RETICLE_AXIS_TICK,
                               LP_RADAR_COLOR_PRIMARY, 0.45f, 1.2f);
                want.axis = axis;
                want.pos_frac = (float)kSteps[k] / 8.0f;
                want.half_len_px = 4.0f;
            }
            std::snprintf(name, sizeof(name),
                          "PIP_BOY reticle op %d", idx);
            check_reticle_op(name, got, want);
        }
        /* PIP_BOY ring alpha is CRT-gated: 0.32 on. */
        {
            LpRadarScopeReticleOp got{};
            check_status("PIP_BOY reticle op 0 crt=1 rc",
                         lp_radar_scope_reticle_op(c, 0, 1, &got),
                         LP_OK);
            LpRadarScopeReticleOp want =
                make_op(LP_RADAR_RETICLE_RING,
                        LP_RADAR_COLOR_PRIMARY, 0.32f, 1.4f);
            want.radius_frac = 1.0f;
            check_reticle_op("PIP_BOY reticle op 0 crt=1", got,
                             want);
            /* UNSET (-1) maps to OFF: 0.22 (D-C351-4). */
            check_status("PIP_BOY reticle op 0 crt=-1 rc",
                         lp_radar_scope_reticle_op(c, 0, -1, &got),
                         LP_OK);
            want.alpha = 0.22f;
            check_reticle_op("PIP_BOY reticle op 0 crt=-1", got,
                             want);
        }
        /* STARGATE_COMMAND: ring + 7 chevrons + 8 legs. */
        const LpLayoutNavChrome s = LP_NAV_CHROME_STARGATE_COMMAND;
        for (int idx = 0; idx < 16; idx++) {
            char name[96];
            LpRadarScopeReticleOp got{};
            std::snprintf(name, sizeof(name),
                          "STARGATE reticle op %d rc", idx);
            check_status(name,
                         lp_radar_scope_reticle_op(s, idx, 0, &got),
                         LP_OK);
            LpRadarScopeReticleOp want{};
            if (idx == 0) {
                want = make_op(LP_RADAR_RETICLE_RING,
                               LP_RADAR_COLOR_PRIMARY, 0.36f, 1.75f);
                want.radius_frac = 1.0f;
            } else if (idx >= 1 && idx <= 7) {
                const int i = idx - 1;
                const int first = (i == 0) ? 1 : 0;
                want = make_op(
                    LP_RADAR_RETICLE_RADIAL_LINE,
                    first ? LP_RADAR_COLOR_PRIMARY
                          : LP_RADAR_COLOR_SECONDARY,
                    first ? 1.0f : 0.85f,
                    first ? 3.2f : 2.2f);
                want.angle_deg =
                    -90.0f + (float)i * (360.0f / 7.0f);
                want.inner_px_offset = -8.0f;
                want.outer_px_offset = 4.0f;
            } else {
                const int leg_index = idx - 8;
                want = make_op(LP_RADAR_RETICLE_BRACKET,
                               LP_RADAR_COLOR_PRIMARY, 0.85f, 2.5f);
                want.corner = leg_index / 2;
                want.leg = leg_index % 2;
                want.length_px = 14.0f;
            }
            std::snprintf(name, sizeof(name),
                          "STARGATE reticle op %d", idx);
            check_reticle_op(name, got, want);
        }
        /* LIQUID_GLASS: halo ring + ring. */
        const LpLayoutNavChrome l = LP_NAV_CHROME_LIQUID_GLASS;
        for (int idx = 0; idx < 2; idx++) {
            char name[96];
            LpRadarScopeReticleOp got{};
            std::snprintf(name, sizeof(name),
                          "LIQUID reticle op %d rc", idx);
            check_status(name,
                         lp_radar_scope_reticle_op(l, idx, 0, &got),
                         LP_OK);
            LpRadarScopeReticleOp want{};
            if (idx == 0) {
                want = make_op(LP_RADAR_RETICLE_RING,
                               LP_RADAR_COLOR_PRIMARY, 0.14f, 5.0f);
            } else {
                want = make_op(LP_RADAR_RETICLE_RING,
                               LP_RADAR_COLOR_ON_SURFACE, 0.24f,
                               1.2f);
            }
            want.radius_frac = 1.0f;
            std::snprintf(name, sizeof(name),
                          "LIQUID reticle op %d", idx);
            check_reticle_op(name, got, want);
        }
        /* M3_EXPRESSIVE: filled disc + ring. */
        const LpLayoutNavChrome m = LP_NAV_CHROME_M3_EXPRESSIVE;
        for (int idx = 0; idx < 2; idx++) {
            char name[96];
            LpRadarScopeReticleOp got{};
            std::snprintf(name, sizeof(name),
                          "M3 reticle op %d rc", idx);
            check_status(name,
                         lp_radar_scope_reticle_op(m, idx, 0, &got),
                         LP_OK);
            LpRadarScopeReticleOp want{};
            if (idx == 0) {
                want = make_op(LP_RADAR_RETICLE_DISC,
                               LP_RADAR_COLOR_PRIMARY_CONTAINER,
                               0.14f, 0.0f);
            } else {
                want = make_op(LP_RADAR_RETICLE_RING,
                               LP_RADAR_COLOR_PRIMARY, 0.34f, 2.0f);
            }
            want.radius_frac = 1.0f;
            std::snprintf(name, sizeof(name),
                          "M3 reticle op %d", idx);
            check_reticle_op(name, got, want);
        }
        /* Invalid op inputs. */
        {
            LpRadarScopeReticleOp got{};
            check_status("reticle op index -1 invalid",
                         lp_radar_scope_reticle_op(c, -1, 0, &got),
                         LP_INVALID_ARGUMENT);
            check_status("reticle op index 29 invalid",
                         lp_radar_scope_reticle_op(c, 29, 0, &got),
                         LP_INVALID_ARGUMENT);
            check_status("reticle op crt=2 invalid",
                         lp_radar_scope_reticle_op(c, 0, 2, &got),
                         LP_INVALID_ARGUMENT);
            check_status("reticle op NONE invalid",
                         lp_radar_scope_reticle_op(
                             LP_NAV_CHROME_NONE, 0, 0, &got),
                         LP_INVALID_ARGUMENT);
            check_status("reticle op NULL out invalid",
                         lp_radar_scope_reticle_op(c, 0, 0, nullptr),
                         LP_INVALID_ARGUMENT);
        }
    }

    /* ---- Shout ring -------------------------------------- */
    for (int i = 0; i < 12; i++) {
        char name[96];
        LpRadarScopeShoutRing got{};
        std::snprintf(name, sizeof(name), "%s shout ring rc",
                      chrome_name(kChromes[i]));
        check_status(name,
                     lp_radar_scope_shout_ring(kChromes[i], &got),
                     LP_OK);
        std::snprintf(name, sizeof(name), "%s shout ring role",
                      chrome_name(kChromes[i]));
        check_int(name, (int32_t)got.role,
                  (int32_t)LP_RADAR_COLOR_TERTIARY);
        std::snprintf(name, sizeof(name), "%s shout ring alpha",
                      chrome_name(kChromes[i]));
        check_float(name, got.alpha,
                    kChromes[i] == LP_NAV_CHROME_PIP_BOY ? 0.52f
                                                         : 0.42f);
        std::snprintf(name, sizeof(name), "%s shout ring stroke",
                      chrome_name(kChromes[i]));
        check_float(name, got.stroke_width_px,
                    kChromes[i] == LP_NAV_CHROME_M3_EXPRESSIVE
                        ? 2.0f
                        : 1.5f);
    }
    {
        LpRadarScopeShoutRing got{};
        check_status("shout ring PIP_BOY dash rc",
                     lp_radar_scope_shout_ring(LP_NAV_CHROME_PIP_BOY,
                                               &got),
                     LP_OK);
        check_float("shout ring dash on 8", got.dash_on_px, 8.0f);
        check_float("shout ring dash off 6", got.dash_off_px, 6.0f);
        check_status("shout ring NONE invalid",
                     lp_radar_scope_shout_ring(LP_NAV_CHROME_NONE,
                                               nullptr),
                     LP_INVALID_ARGUMENT);
        check_status("shout ring 99 invalid",
                     lp_radar_scope_shout_ring(
                         (LpLayoutNavChrome)99, &got),
                     LP_INVALID_ARGUMENT);
        check_status("shout ring NULL out invalid",
                     lp_radar_scope_shout_ring(LP_NAV_CHROME_PIP_BOY,
                                               nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Say ring halo ----------------------------------- */
    for (int i = 0; i < 12; i++) {
        char name[96];
        LpRadarScopeSayHalo got{};
        std::snprintf(name, sizeof(name), "%s say halo rc",
                      chrome_name(kChromes[i]));
        check_status(name,
                     lp_radar_scope_say_halo(kChromes[i], &got),
                     LP_OK);
        LpRadarSayHaloKind want_kind = LP_RADAR_SAY_HALO_NONE;
        LpRadarScopeColorRole want_role = LP_RADAR_COLOR_PRIMARY;
        float want_alpha = 0.0f;
        float want_stroke = 0.0f;
        if (kChromes[i] == LP_NAV_CHROME_LIQUID_GLASS) {
            want_kind = LP_RADAR_SAY_HALO_RING;
            want_role = LP_RADAR_COLOR_PRIMARY;
            want_alpha = 0.16f;
            want_stroke = 6.0f;
        } else if (kChromes[i] == LP_NAV_CHROME_M3_EXPRESSIVE) {
            want_kind = LP_RADAR_SAY_HALO_DISC;
            want_role = LP_RADAR_COLOR_PRIMARY_CONTAINER;
            want_alpha = 0.18f;
            want_stroke = 0.0f;
        }
        std::snprintf(name, sizeof(name), "%s say halo kind",
                      chrome_name(kChromes[i]));
        check_int(name, (int32_t)got.kind, (int32_t)want_kind);
        std::snprintf(name, sizeof(name), "%s say halo role",
                      chrome_name(kChromes[i]));
        check_int(name, (int32_t)got.role, (int32_t)want_role);
        std::snprintf(name, sizeof(name), "%s say halo alpha",
                      chrome_name(kChromes[i]));
        check_float(name, got.alpha, want_alpha);
        std::snprintf(name, sizeof(name), "%s say halo stroke",
                      chrome_name(kChromes[i]));
        check_float(name, got.stroke_width_px, want_stroke);
    }
    check_status("say halo NONE invalid",
                 lp_radar_scope_say_halo(LP_NAV_CHROME_NONE, nullptr),
                 LP_INVALID_ARGUMENT);
    {
        LpRadarScopeSayHalo got{};
        check_status("say halo 99 invalid",
                     lp_radar_scope_say_halo((LpLayoutNavChrome)99,
                                             &got),
                     LP_INVALID_ARGUMENT);
        check_status("say halo NULL out invalid",
                     lp_radar_scope_say_halo(LP_NAV_CHROME_PIP_BOY,
                                             nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Say ring ---------------------------------------- */
    for (int i = 0; i < 12; i++) {
        char name[96];
        LpRadarScopeSayRing got{};
        std::snprintf(name, sizeof(name), "%s say ring rc",
                      chrome_name(kChromes[i]));
        check_status(name,
                     lp_radar_scope_say_ring(kChromes[i], &got),
                     LP_OK);
        std::snprintf(name, sizeof(name), "%s say ring role",
                      chrome_name(kChromes[i]));
        check_int(name, (int32_t)got.role,
                  (int32_t)LP_RADAR_COLOR_PRIMARY);
        std::snprintf(name, sizeof(name), "%s say ring alpha",
                      chrome_name(kChromes[i]));
        check_float(name, got.alpha,
                    kChromes[i] == LP_NAV_CHROME_PIP_BOY ? 0.85f
                                                         : 0.65f);
        std::snprintf(name, sizeof(name), "%s say ring stroke",
                      chrome_name(kChromes[i]));
        check_float(name, got.stroke_width_px,
                    kChromes[i] == LP_NAV_CHROME_M3_EXPRESSIVE
                        ? 2.4f
                        : 1.75f);
    }
    check_status("say ring NONE invalid",
                 lp_radar_scope_say_ring(LP_NAV_CHROME_NONE, nullptr),
                 LP_INVALID_ARGUMENT);
    {
        LpRadarScopeSayRing got{};
        check_status("say ring 99 invalid",
                     lp_radar_scope_say_ring((LpLayoutNavChrome)99,
                                             &got),
                     LP_INVALID_ARGUMENT);
        check_status("say ring NULL out invalid",
                     lp_radar_scope_say_ring(LP_NAV_CHROME_PIP_BOY,
                                             nullptr),
                     LP_INVALID_ARGUMENT);
    }

    /* ---- Heading cone alpha (crt 0 and 1) ---------------- */
    for (int crt = 0; crt <= 1; crt++) {
        for (int i = 0; i < 12; i++) {
            char name[96];
            std::snprintf(name, sizeof(name),
                          "%s cone alpha crt=%d",
                          chrome_name(kChromes[i]), crt);
            check_float(name,
                        lp_radar_scope_cone_alpha(kChromes[i], crt),
                        crt == 0 ? kWantConeOff[i] : kWantConeOn[i]);
        }
    }
    check_float("cone alpha PIP_BOY crt=-1 is OFF 0.26",
                lp_radar_scope_cone_alpha(LP_NAV_CHROME_PIP_BOY,
                                          -1),
                0.26f);
    check_float("cone alpha NONE unpinned",
                lp_radar_scope_cone_alpha(LP_NAV_CHROME_NONE, 0),
                LP_THEME_VALUE_UNPINNED);
    check_float("cone alpha 99 unpinned",
                lp_radar_scope_cone_alpha((LpLayoutNavChrome)99, 0),
                LP_THEME_VALUE_UNPINNED);
    check_float("cone alpha crt=2 unpinned",
                lp_radar_scope_cone_alpha(LP_NAV_CHROME_PIP_BOY, 2),
                LP_THEME_VALUE_UNPINNED);

    /* ---- Heading-cone sweep rim + ray -------------------- */
    for (int i = 0; i < 12; i++) {
        char name[96];
        LpRadarScopeSweep got{};
        std::snprintf(name, sizeof(name), "%s sweep rc",
                      chrome_name(kChromes[i]));
        check_status(name,
                     lp_radar_scope_sweep(kChromes[i], &got), LP_OK);
        const int want_rim =
            (kChromes[i] == LP_NAV_CHROME_PIP_BOY ||
             kChromes[i] == LP_NAV_CHROME_STARGATE_COMMAND)
                ? 1
                : 0;
        std::snprintf(name, sizeof(name), "%s sweep has_rim",
                      chrome_name(kChromes[i]));
        check_int(name, got.has_rim, want_rim);
        std::snprintf(name, sizeof(name), "%s sweep rim alpha",
                      chrome_name(kChromes[i]));
        check_float(name, got.rim_alpha,
                    want_rim ? 0.82f : 0.0f);
        std::snprintf(name, sizeof(name), "%s sweep rim stroke",
                      chrome_name(kChromes[i]));
        check_float(name, got.rim_stroke_px,
                    want_rim ? 1.75f : 0.0f);
        std::snprintf(name, sizeof(name), "%s sweep ray alpha",
                      chrome_name(kChromes[i]));
        check_float(name, got.ray_alpha,
                    want_rim ? 0.90f : 0.0f);
        std::snprintf(name, sizeof(name), "%s sweep ray stroke",
                      chrome_name(kChromes[i]));
        check_float(name, got.ray_stroke_px,
                    want_rim ? 1.75f : 0.0f);
    }
    check_status("sweep NONE invalid",
                 lp_radar_scope_sweep(LP_NAV_CHROME_NONE, nullptr),
                 LP_INVALID_ARGUMENT);
    {
        LpRadarScopeSweep got{};
        check_status("sweep 99 invalid",
                     lp_radar_scope_sweep((LpLayoutNavChrome)99,
                                          &got),
                     LP_INVALID_ARGUMENT);
        check_status("sweep NULL out invalid",
                     lp_radar_scope_sweep(LP_NAV_CHROME_PIP_BOY,
                                          nullptr),
                     LP_INVALID_ARGUMENT);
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

    std::printf("peoplescreens_harness: %d checks, %d failures\n",
                checks, failures);
    return failures == 0 ? 0 : 1;
}
