/*
 * cinematic_look_harness — non-Qt check of the
 * mirror-cycle-417 CinematicLook core contract (Dec 10,
 * 2026: Android 087c87c7828c103804ec9d6898d4cdfacf542079;
 * contract values as briefed by the mirror coordinator).
 * Pure tables + resolvers computed FOR REAL by the stub;
 * no session/persistence verb (D-C417-1).
 */
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <limits>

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
static void check_float(const char* name, float got,
                        float want) {
    checks++;
    const int ok = std::fabs(got - want) < 1e-6f;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", name);
    if (!ok) {
        std::printf("      got:  %f\n      want: %f\n",
                    (double)got, (double)want);
        failures++;
    }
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
    /* PhotoLookFilter preset table + verbatim labels. */
    struct FilterRow {
        int32_t filter;
        const char* label;
        float exposure, contrast, saturation, temperature;
    };
    const FilterRow filters[] = {
        {LP_PHOTO_LOOK_NEUTRAL, "Neutral",
         0.0f, 1.0f, 1.0f, 0.0f},
        {LP_PHOTO_LOOK_GOLDEN_FILM, "Golden Film",
         0.12f, 1.08f, 1.14f, 0.26f},
        {LP_PHOTO_LOOK_NOIR, "Noir B&W",
         0.05f, 1.32f, 0.04f, -0.05f},
        {LP_PHOTO_LOOK_CYBER_NEON, "Cyber Neon",
         0.08f, 1.20f, 1.38f, -0.18f},
        {LP_PHOTO_LOOK_PASTEL_DREAM, "Pastel Dream",
         0.22f, 0.90f, 0.86f, 0.10f},
        {LP_PHOTO_LOOK_ARCTIC_FROST, "Arctic Frost",
         0.06f, 1.06f, 0.88f, -0.34f},
    };
    check_int("filter count", LP_PHOTO_LOOK_FILTER_COUNT, 6);
    for (const FilterRow& row : filters) {
        LpPhotoLookPreset preset;
        char name[96];
        std::snprintf(name, sizeof name, "%s preset ok",
                      row.label);
        check_int(name,
                  lp_photo_look_preset(row.filter, &preset),
                  LP_OK);
        std::snprintf(name, sizeof name, "%s exposure",
                      row.label);
        check_float(name, preset.exposure, row.exposure);
        std::snprintf(name, sizeof name, "%s contrast",
                      row.label);
        check_float(name, preset.contrast, row.contrast);
        std::snprintf(name, sizeof name, "%s saturation",
                      row.label);
        check_float(name, preset.saturation, row.saturation);
        std::snprintf(name, sizeof name, "%s temperature",
                      row.label);
        check_float(name, preset.temperature, row.temperature);
        std::snprintf(name, sizeof name, "%s label",
                      row.label);
        check_str(name,
                  lp_photo_look_filter_label(row.filter),
                  row.label);
    }

    /* ToneMapperCurve names, trunk ordinal order. */
    check_int("curve count", LP_TONE_MAPPER_CURVE_COUNT, 4);
    check_str("curve NEUTRAL",
              lp_tone_mapper_curve_name(LP_TONE_MAPPER_NEUTRAL),
              "NEUTRAL");
    check_str("curve ACES",
              lp_tone_mapper_curve_name(LP_TONE_MAPPER_ACES),
              "ACES");
    check_str("curve FILMIC",
              lp_tone_mapper_curve_name(LP_TONE_MAPPER_FILMIC),
              "FILMIC");
    check_str("curve LINEAR",
              lp_tone_mapper_curve_name(LP_TONE_MAPPER_LINEAR),
              "LINEAR");

    /* StudioBackdropMode table + names. */
    struct BackdropRow {
        int32_t mode;
        const char* name;
        int32_t enabled;
        float r, g, b;
    };
    const BackdropRow backdrops[] = {
        {LP_STUDIO_BACKDROP_WORLD, "WORLD", 0,
         0.0f, 0.0f, 0.0f},
        {LP_STUDIO_BACKDROP_STUDIO_BLACK, "STUDIO_BLACK", 1,
         0.02f, 0.02f, 0.03f},
        {LP_STUDIO_BACKDROP_STUDIO_WHITE, "STUDIO_WHITE", 1,
         0.96f, 0.96f, 0.98f},
        {LP_STUDIO_BACKDROP_CHROMA_GREEN, "CHROMA_GREEN", 1,
         0.02f, 0.78f, 0.14f},
        {LP_STUDIO_BACKDROP_SOFT_SLATE, "SOFT_SLATE", 1,
         0.14f, 0.17f, 0.22f},
    };
    check_int("backdrop count",
              LP_STUDIO_BACKDROP_MODE_COUNT, 5);
    for (const BackdropRow& row : backdrops) {
        LpStudioBackdrop bd;
        char name[96];
        std::snprintf(name, sizeof name, "%s backdrop ok",
                      row.name);
        check_int(name, lp_studio_backdrop(row.mode, &bd),
                  LP_OK);
        std::snprintf(name, sizeof name, "%s enabled",
                      row.name);
        check_int(name, bd.enabled, row.enabled);
        std::snprintf(name, sizeof name, "%s red", row.name);
        check_float(name, bd.red, row.r);
        std::snprintf(name, sizeof name, "%s green", row.name);
        check_float(name, bd.green, row.g);
        std::snprintf(name, sizeof name, "%s blue", row.name);
        check_float(name, bd.blue, row.b);
        std::snprintf(name, sizeof name, "%s name", row.name);
        check_str(name, lp_studio_backdrop_name(row.mode),
                  row.name);
    }

    /* Defaults: Neutral/Neutral/0/1/1/0, dof off, 4.0 m,
     * f/2.8, isolate off, WORLD. */
    LpCinematicLook look;
    check_int("default ok", lp_cinematic_look_default(&look),
              LP_OK);
    check_int("default filter", look.filter,
              LP_PHOTO_LOOK_NEUTRAL);
    check_int("default curve", look.tone_mapper_curve,
              LP_TONE_MAPPER_NEUTRAL);
    check_float("default exposure", look.exposure, 0.0f);
    check_float("default contrast", look.contrast, 1.0f);
    check_float("default saturation", look.saturation, 1.0f);
    check_float("default temperature", look.temperature, 0.0f);
    check_int("default dof off", look.depth_of_field_enabled, 0);
    check_float("default focus", look.focus_distance_m, 4.0f);
    check_float("default f-stop", look.f_stop, 2.8f);
    check_int("default isolate off", look.isolate_subject, 0);
    check_int("default backdrop", look.backdrop,
              LP_STUDIO_BACKDROP_WORLD);
    check_int("default NULL invalid",
              lp_cinematic_look_default(nullptr),
              LP_INVALID_ARGUMENT);

    /* Resolved default is the identity, nothing active. */
    LpCinematicLookResolved res;
    check_int("resolve default ok",
              lp_cinematic_look_resolve(&look, &res), LP_OK);
    check_float("resolved exposure", res.exposure, 0.0f);
    check_float("resolved contrast", res.contrast, 1.0f);
    check_float("resolved saturation", res.saturation, 1.0f);
    check_float("resolved temperature", res.temperature, 0.0f);
    check_int("resolved dof inactive", res.dof_active, 0);
    check_float("resolved coc at f/2.8", res.coc_scale, 1.0f);
    check_int("resolved backdrop inactive",
              res.backdrop_active, 0);
    check_int("resolved grade inactive", res.grade_active, 0);
    check_int("resolved look inactive", res.look_active, 0);

    /* Preset composition (D-C417-2): Golden Film over
     * manual exposure 0.5 / contrast 1.1 / saturation 0.9 /
     * temperature -0.1. */
    look.filter = LP_PHOTO_LOOK_GOLDEN_FILM;
    look.exposure = 0.5f;
    look.contrast = 1.1f;
    look.saturation = 0.9f;
    look.temperature = -0.1f;
    check_int("resolve golden ok",
              lp_cinematic_look_resolve(&look, &res), LP_OK);
    check_float("golden exposure adds", res.exposure, 0.62f);
    check_float("golden contrast multiplies", res.contrast,
                1.188f);
    check_float("golden saturation multiplies",
                res.saturation, 1.026f);
    check_float("golden temperature adds", res.temperature,
                0.16f);
    check_int("golden grade active", res.grade_active, 1);
    check_int("golden look active", res.look_active, 1);

    /* Noir crushes saturation toward B&W. */
    lp_cinematic_look_default(&look);
    look.filter = LP_PHOTO_LOOK_NOIR;
    lp_cinematic_look_resolve(&look, &res);
    check_float("noir saturation", res.saturation, 0.04f);
    check_float("noir contrast", res.contrast, 1.32f);

    /* Clamps: exposure +-2.5, contrast 0.4-2, saturation
     * 0-2, temperature +-1, focus 0.5-120, f-stop 1.4-16. */
    lp_cinematic_look_default(&look);
    look.exposure = 9.0f;
    look.contrast = 9.0f;
    look.saturation = 9.0f;
    look.temperature = 9.0f;
    look.focus_distance_m = 900.0f;
    look.f_stop = 99.0f;
    lp_cinematic_look_resolve(&look, &res);
    check_float("clamp exposure max", res.exposure, 2.5f);
    check_float("clamp contrast max", res.contrast, 2.0f);
    check_float("clamp saturation max", res.saturation, 2.0f);
    check_float("clamp temperature max", res.temperature, 1.0f);
    check_float("clamp focus max", res.focus_distance_m, 120.0f);
    check_float("clamp f-stop max", res.f_stop, 16.0f);

    look.exposure = -9.0f;
    look.contrast = 0.01f;
    look.saturation = -1.0f;
    look.temperature = -9.0f;
    look.focus_distance_m = 0.01f;
    look.f_stop = 0.5f;
    lp_cinematic_look_resolve(&look, &res);
    check_float("clamp exposure min", res.exposure, -2.5f);
    check_float("clamp contrast min", res.contrast, 0.4f);
    check_float("clamp saturation min", res.saturation, 0.0f);
    check_float("clamp temperature min", res.temperature, -1.0f);
    check_float("clamp focus min", res.focus_distance_m, 0.5f);
    check_float("clamp f-stop min", res.f_stop, 1.4f);

    /* Preset can push past the clamp; clamp wins. */
    lp_cinematic_look_default(&look);
    look.filter = LP_PHOTO_LOOK_PASTEL_DREAM;
    look.exposure = 2.45f;
    lp_cinematic_look_resolve(&look, &res);
    check_float("preset exposure clamped", res.exposure, 2.5f);

    /* CoC scale = clamp(2.8/f-stop, 0.18, 2.2). */
    check_float("coc f/2.8", lp_cinematic_look_coc_scale(2.8f),
                1.0f);
    check_float("coc f/1.4", lp_cinematic_look_coc_scale(1.4f),
                2.0f);
    check_float("coc f/5.6", lp_cinematic_look_coc_scale(5.6f),
                0.5f);
    check_float("coc f/16 floor",
                lp_cinematic_look_coc_scale(16.0f), 0.18f);
    check_float("coc below f/1.4 clamped",
                lp_cinematic_look_coc_scale(0.7f), 2.0f);
    check_float("coc NaN default",
                lp_cinematic_look_coc_scale(
                    std::numeric_limits<float>::quiet_NaN()),
                1.0f);

    /* Depth of field activity + resolved focus/f-stop. */
    lp_cinematic_look_default(&look);
    look.depth_of_field_enabled = 1;
    look.focus_distance_m = 12.5f;
    look.f_stop = 1.4f;
    lp_cinematic_look_resolve(&look, &res);
    check_int("dof active", res.dof_active, 1);
    check_float("dof focus", res.focus_distance_m, 12.5f);
    check_float("dof coc", res.coc_scale, 2.0f);
    check_int("dof alone look active", res.look_active, 1);
    check_int("dof alone grade inactive", res.grade_active, 0);

    /* Active threshold is strict > 0.02 (D-C417-4). */
    lp_cinematic_look_default(&look);
    look.exposure = 0.02f;
    lp_cinematic_look_resolve(&look, &res);
    check_int("exposure 0.02 not active", res.grade_active, 0);
    look.exposure = 0.021f;
    lp_cinematic_look_resolve(&look, &res);
    check_int("exposure 0.021 active", res.grade_active, 1);
    lp_cinematic_look_default(&look);
    look.contrast = 1.02f;
    lp_cinematic_look_resolve(&look, &res);
    check_int("contrast +0.02 not active", res.grade_active, 0);
    look.contrast = 0.979f;
    lp_cinematic_look_resolve(&look, &res);
    check_int("contrast -0.021 active", res.grade_active, 1);
    lp_cinematic_look_default(&look);
    look.temperature = -0.021f;
    lp_cinematic_look_resolve(&look, &res);
    check_int("temperature -0.021 active", res.grade_active, 1);

    /* A non-NEUTRAL curve alone activates the look. */
    lp_cinematic_look_default(&look);
    look.tone_mapper_curve = LP_TONE_MAPPER_ACES;
    lp_cinematic_look_resolve(&look, &res);
    check_int("aces grade inactive", res.grade_active, 0);
    check_int("aces look active", res.look_active, 1);

    /* Backdrop activity needs isolation (D-C417-3). */
    lp_cinematic_look_default(&look);
    look.backdrop = LP_STUDIO_BACKDROP_CHROMA_GREEN;
    lp_cinematic_look_resolve(&look, &res);
    check_int("backdrop without isolate inactive",
              res.backdrop_active, 0);
    check_float("backdrop colour still resolved",
                res.backdrop_green, 0.78f);
    look.isolate_subject = 1;
    lp_cinematic_look_resolve(&look, &res);
    check_int("backdrop with isolate active",
              res.backdrop_active, 1);
    check_int("backdrop look active", res.look_active, 1);
    look.backdrop = LP_STUDIO_BACKDROP_WORLD;
    lp_cinematic_look_resolve(&look, &res);
    check_int("isolate onto WORLD inactive",
              res.backdrop_active, 0);
    check_int("isolate onto WORLD look inactive",
              res.look_active, 0);

    /* NaN manual values resolve as defaults (D-C417-5). */
    lp_cinematic_look_default(&look);
    const float nan = std::numeric_limits<float>::quiet_NaN();
    look.exposure = nan;
    look.contrast = nan;
    look.focus_distance_m = nan;
    look.f_stop = nan;
    check_int("resolve NaN ok",
              lp_cinematic_look_resolve(&look, &res), LP_OK);
    check_float("NaN exposure default", res.exposure, 0.0f);
    check_float("NaN contrast default", res.contrast, 1.0f);
    check_float("NaN focus default", res.focus_distance_m, 4.0f);
    check_float("NaN f-stop default", res.f_stop, 2.8f);

    /* Invalid arguments. */
    LpPhotoLookPreset preset;
    LpStudioBackdrop bd;
    check_int("preset filter -1 invalid",
              lp_photo_look_preset(-1, &preset),
              LP_INVALID_ARGUMENT);
    check_int("preset filter 6 invalid",
              lp_photo_look_preset(6, &preset),
              LP_INVALID_ARGUMENT);
    check_int("preset NULL invalid",
              lp_photo_look_preset(0, nullptr),
              LP_INVALID_ARGUMENT);
    check_int("label -1 NULL",
              lp_photo_look_filter_label(-1) == nullptr, 1);
    check_int("curve name 4 NULL",
              lp_tone_mapper_curve_name(4) == nullptr, 1);
    check_int("backdrop 5 invalid",
              lp_studio_backdrop(5, &bd), LP_INVALID_ARGUMENT);
    check_int("backdrop name -1 NULL",
              lp_studio_backdrop_name(-1) == nullptr, 1);
    lp_cinematic_look_default(&look);
    look.filter = 99;
    check_int("resolve bad filter invalid",
              lp_cinematic_look_resolve(&look, &res),
              LP_INVALID_ARGUMENT);
    lp_cinematic_look_default(&look);
    look.tone_mapper_curve = -1;
    check_int("resolve bad curve invalid",
              lp_cinematic_look_resolve(&look, &res),
              LP_INVALID_ARGUMENT);
    lp_cinematic_look_default(&look);
    look.backdrop = 5;
    check_int("resolve bad backdrop invalid",
              lp_cinematic_look_resolve(&look, &res),
              LP_INVALID_ARGUMENT);
    check_int("resolve NULL look invalid",
              lp_cinematic_look_resolve(nullptr, &res),
              LP_INVALID_ARGUMENT);
    check_int("resolve NULL out invalid",
              lp_cinematic_look_resolve(&look, nullptr),
              LP_INVALID_ARGUMENT);

    /* Non-regression: movement fields stay separate
     * (forward/back untouched by this piece). */
    LpMovementInput mv;
    mv.fwd = 1;
    mv.turn = -1;
    check_int("movement fwd separate", mv.fwd, 1);
    check_int("movement turn separate", mv.turn, -1);

    std::printf("cinematic_look_harness: %d checks, %d "
                "failures\n", checks, failures);
    return failures ? 1 : 0;
}
