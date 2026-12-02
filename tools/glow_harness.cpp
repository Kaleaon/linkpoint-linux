/*
 * glow_harness — non-Qt check of the linkpoint-base C ABI
 * glow/bloom contract (E-5, mirror cycles 45 + 51; design
 * §6, Android trunk core `Glow.kt` + `LitMaterial` +
 * `prim_lit.mat`, sessions 256 + 258).
 *
 * SPDX-License-Identifier: MIT
 *
 * The contract (include/linkpoint_base.h, "Glow / bloom"
 * section + the "Emissive-alpha + PASS_GLOW" remainder
 * subsection): the twelve `RenderGlow*` viewer defaults
 * (enabled true, iterations 2, lumWeights (1,0,0),
 * maxExtractAlpha 0.25, minLuminance 9999 INERT,
 * resolutionPow 9, hdr false, strength 0.325,
 * warmthAmount 0, warmthWeights (1,0.5,0.7), width 1.3,
 * noise true); the pure viewer formulas
 * lp_glow_buffer_resolution (512-clamped), lp_glow_blur_
 * pass_count (iterations × 2), lp_glow_blur_delta
 * (width / glow_res, halved when pow < 9), the extract
 * luminance / warmth / alpha terms
 * (glowExtractF.glsl:48-49/:61), and the Filament resolver
 * lp_glow_resolve_bloom (strength 0.325 / resolution 512 /
 * levels 4 / threshold true / blend ADD); plus the two
 * counted session verbs lp_glow_get_settings /
 * lp_glow_set_settings (+2 → 222 standalone / 232
 * standing order, PROPOSED-ONLY until the C-ABI claim
 * freezes them); plus the cycle-51 remainder pure helpers
 * lp_glow_is_glow_face / lp_glow_alpha_byte /
 * lp_glow_can_render_as_mask / lp_glow_lit_variant /
 * lp_glow_emissive_additive / lp_glow_lit_key_shares /
 * lp_glow_legacy_emissive_alpha / lp_glow_pbr_glow_alpha
 * (+0 counted — the freeze stays 234 standalone / 244
 * standing order). The glTF MASK PASS_GLTF_GLOW draw
 * question is OPEN / PROPOSED-ONLY — no symbol for it,
 * and none is tested here.
 *
 * Pure helpers are computed for real by the stub (they are
 * the viewer formulas pinned by Glow.kt); the two session
 * verbs fail honestly (LP_NOT_LINKED; the getter echoes
 * the twelve viewer defaults, never a live value). No live
 * leg is claimed — the base has NO exported C ABI yet (no
 * @CName exports, no `.so`), there is no Qt 6 on this VM,
 * and the header remains a documented target contract the
 * base-side export must satisfy. The live E-5 leg (glow
 * on/off vs a live session, strength / resolution / levels
 * read-back through the Filament view, the 1.0-threshold
 * selection on a glowing face, the honest mismatch check)
 * waits on the `.so` link + the Filament 3D view.
 *
 * Traps this harness pins (do not "fix" them):
 * minLuminance is INERT in the viewer (hardcoded 9999 at
 * pipeline.cpp:7381) — the extract terms are 0 at the
 * defaults and the stored value changes nothing; TE glow
 * is NOT a PBR emissive term (pbropaqueF.glsl emissive is
 * material-only, alpha 0) — the glow path is the separate
 * PASS_GLOW pass, not the PBR emissive output; threshold
 * is ALWAYS true (the 1.0 threshold IS the selection
 * mechanism — wiring threshold=false would bloom nothing
 * selectively); the 1024 clamp feeds only the blur delta,
 * never the buffer size (buffers are allocated at the
 * 512-clamped size); RenderGlowWidth 1.3 has no Filament
 * analogue (spread comes from resolution + levels) and
 * the noise/dither path is dropped (no noise input on
 * BloomOptions); tone mapping is LINEAR while
 * post-processing is on, so the display-ready in-shader
 * colour is not tone-mapped twice.
 *
 * Remainder traps (cycle 51): do NOT force glowing opaque
 * faces UNLIT (glow is an emissive term now, not an
 * exclusion — the pre-remainder trunk rule); do NOT route
 * a glowing mask through the masked lit variant
 * ("glowing masks are hard to implement - don't mask",
 * llface.cpp:1192–1194); do NOT put uGlow on the masked
 * sibling (it declares none); do NOT let a glowing face
 * share a lit instance with a non-glowing one (the key
 * gains glow — the MAP_EMISSIVE batching analogue);
 * do NOT round the alpha byte (the (S32) cast truncates
 * toward zero — 0.5 encodes as 127, not 128); do NOT
 * guess the glTF MASK PASS_GLTF_GLOW draw (open corner
 * — no symbol, no test).
 *
 * NOTE on the check count: this harness counts checks live
 * (the `checks` counter, printed at the end) instead of a
 * hardcoded literal — the hardcoded-literal form miscounted
 * twice in prior cycles, and a live counter cannot drift
 * from the checks actually run.
 */
#include <cmath>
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

static int feq(float a, float b, float eps) {
    float d = a - b;
    if (d < 0.0f) d = -d;
    return d < eps ? 1 : 0;
}

int main() {
    LpGlowSettings s{};
    LpGlowSettings got{};
    LpGlowBloomOptions opt{};
    const float white[3] = {1.0f, 1.0f, 1.0f};
    const float red[3] = {1.0f, 0.0f, 0.0f};
    const float half_red[3] = {0.5f, 0.0f, 0.0f};
    const float green[3] = {0.0f, 1.0f, 0.0f};
    const float bright_red[3] = {2.0f, 0.0f, 0.0f};
    const float lum_w[3] = {1.0f, 0.0f, 0.0f};
    const float warm_w[3] = {1.0f, 0.5f, 0.7f};
    int rc = 0;

    std::printf("glow/bloom harness (cycles 45 + 51)\n");

    /* --- The twelve viewer defaults --- */
    rc = lp_glow_defaults(&s);
    check("defaults fills successfully", rc == 0);
    check("default enabled is true",
          s.enabled == LP_GLOW_ENABLED_DEFAULT &&
              s.enabled == 1);
    check("default iterations is 2",
          s.iterations == LP_GLOW_ITERATIONS_DEFAULT &&
              s.iterations == 2);
    check("default lumWeights are (1,0,0)",
          feq(s.lum_weights[0], 1.0f, 0.0001f) &&
              feq(s.lum_weights[1], 0.0f, 0.0001f) &&
              feq(s.lum_weights[2], 0.0f, 0.0001f));
    check("default maxExtractAlpha is 0.25",
          feq(s.max_extract_alpha,
              LP_GLOW_MAX_EXTRACT_ALPHA_DEFAULT, 0.0001f) &&
              feq(s.max_extract_alpha, 0.25f, 0.0001f));
    check("default minLuminance is 9999 (INERT)",
          feq(s.min_luminance, LP_GLOW_MIN_LUMINANCE_DEFAULT,
              0.001f) &&
              feq(s.min_luminance, 9999.0f, 0.001f));
    check("default resolutionPow is 9",
          s.resolution_pow == LP_GLOW_RESOLUTION_POW_DEFAULT &&
              s.resolution_pow == 9);
    check("default hdr is false",
          s.hdr == LP_GLOW_HDR_DEFAULT && s.hdr == 0);
    check("default strength is 0.325",
          feq(s.strength, LP_GLOW_STRENGTH_DEFAULT, 0.0001f) &&
              feq(s.strength, 0.325f, 0.0001f));
    check("default warmthAmount is 0",
          feq(s.warmth_amount, LP_GLOW_WARMTH_AMOUNT_DEFAULT,
              0.0001f) &&
              feq(s.warmth_amount, 0.0f, 0.0001f));
    check("default warmthWeights are (1,0.5,0.7)",
          feq(s.warmth_weights[0], 1.0f, 0.0001f) &&
              feq(s.warmth_weights[1], 0.5f, 0.0001f) &&
              feq(s.warmth_weights[2], 0.7f, 0.0001f));
    check("default width is 1.3",
          feq(s.width, LP_GLOW_WIDTH_DEFAULT, 0.0001f) &&
              feq(s.width, 1.3f, 0.0001f));
    check("default noise is true",
          s.noise == LP_GLOW_NOISE_DEFAULT && s.noise == 1);
    check("defaults rejects NULL out",
          lp_glow_defaults(nullptr) == -1);

    /* --- Buffer resolution (createGLBuffers clamp 512) --- */
    check("buffer resolution pow 9 is 512",
          lp_glow_buffer_resolution(9) == 512);
    check("buffer resolution pow 0 is 1",
          lp_glow_buffer_resolution(0) == 1);
    check("buffer resolution pow 10 clamps to 512",
          lp_glow_buffer_resolution(10) == 512);
    check("buffer resolution pow 30 clamps to 512",
          lp_glow_buffer_resolution(30) == 512);
    check("buffer resolution rejects pow -1",
          lp_glow_buffer_resolution(-1) == -1);
    check("buffer resolution rejects pow 31",
          lp_glow_buffer_resolution(31) == -1);

    /* --- Blur pass count (kernel = iterations * 2) --- */
    check("blur pass count iterations 2 is 4",
          lp_glow_blur_pass_count(2) == 4);
    check("blur pass count iterations 0 is 0",
          lp_glow_blur_pass_count(0) == 0);
    check("blur pass count iterations 3 is 6",
          lp_glow_blur_pass_count(3) == 6);
    check("blur pass count rejects negative iterations",
          lp_glow_blur_pass_count(-1) == -1);

    /* --- Blur delta (width / glow_res, halved when pow < 9) --- */
    check("blur delta (1.3, pow 9) is 1.3/512",
          feq(lp_glow_blur_delta(1.3f, 9), 1.3f / 512.0f,
              0.000001f));
    check("blur delta (1.3, pow 8) is 1.3/512 (halved)",
          feq(lp_glow_blur_delta(1.3f, 8), 1.3f / 512.0f,
              0.000001f));
    check("blur delta (1.3, pow 10) is 1.3/1024 (1024 clamp)",
          feq(lp_glow_blur_delta(1.3f, 10), 1.3f / 1024.0f,
              0.000001f));
    check("blur delta (1.3, pow 0) is 0.65 (halved)",
          feq(lp_glow_blur_delta(1.3f, 0), 0.65f, 0.000001f));
    check("blur delta rejects width 0",
          feq(lp_glow_blur_delta(0.0f, 9), -1.0f, 0.0001f));
    check("blur delta rejects pow -1",
          feq(lp_glow_blur_delta(1.3f, -1), -1.0f, 0.0001f));

    /* --- Extract luminance (glowExtractF.glsl:48) --- */
    check("extract luminance is 0 at minLuminance 9999",
          feq(lp_glow_extract_luminance(white, lum_w, 9999.0f),
              0.0f, 0.0001f));
    check("extract luminance smoothstep(0.5,1.5,1) is 0.5",
          feq(lp_glow_extract_luminance(red, lum_w, 0.5f),
              0.5f, 0.0001f));
    check("extract luminance at the low edge is 0",
          feq(lp_glow_extract_luminance(half_red, lum_w, 0.5f),
              0.0f, 0.0001f));
    check("extract luminance above the high edge is 1",
          feq(lp_glow_extract_luminance(bright_red, lum_w,
                                         0.5f),
              1.0f, 0.0001f));
    check("extract luminance rejects NULL colour",
          feq(lp_glow_extract_luminance(nullptr, lum_w, 0.5f),
              -1.0f, 0.0001f));

    /* --- Extract warmth (glowExtractF.glsl:49) --- */
    check("extract warmth is 0 at minLuminance 9999",
          feq(lp_glow_extract_warmth(white, warm_w, 9999.0f),
              0.0f, 0.0001f));
    check("extract warmth green at 0.5 weighted is 0",
          feq(lp_glow_extract_warmth(green, warm_w, 0.5f),
              0.0f, 0.0001f));
    check("extract warmth white at minLuminance 0.5 is 0.5",
          feq(lp_glow_extract_warmth(white, warm_w, 0.5f),
              0.5f, 0.0001f));
    check("extract warmth rejects NULL weights",
          feq(lp_glow_extract_warmth(white, nullptr, 0.5f),
              -1.0f, 0.0001f));

    /* --- Extract alpha (glowExtractF.glsl:61) --- */
    check("extract alpha at defaults is just image alpha",
          feq(lp_glow_extract_alpha(0.6f, 0.0f, 0.0f, 0.25f,
                                    0.0f),
              0.6f, 0.0001f));
    check("extract alpha mixes lum at warmthAmount 0",
          feq(lp_glow_extract_alpha(0.1f, 0.5f, 0.5f, 0.25f,
                                    0.0f),
              0.125f, 0.0001f));
    check("extract alpha mixes warmth at warmthAmount 1",
          feq(lp_glow_extract_alpha(0.1f, 0.0f, 1.0f, 0.25f,
                                    1.0f),
              0.25f, 0.0001f));
    check("extract alpha with zero image alpha is the mix",
          feq(lp_glow_extract_alpha(0.0f, 1.0f, 1.0f, 0.25f,
                                    0.0f),
              0.25f, 0.0001f));
    check("extract alpha rejects NaN image alpha",
          feq(lp_glow_extract_alpha(NAN, 0.0f, 0.0f, 0.25f,
                                    0.0f),
              -1.0f, 0.0001f));

    /* --- Resolver (Glow.kt resolveGlowBloom) --- */
    (void)lp_glow_defaults(&s);
    rc = lp_glow_resolve_bloom(&s, 1, &opt);
    check("resolve defaults: strength 0.325 / res 512 / "
          "levels 4 / threshold / ADD",
          rc == 0 && opt.enabled == 1 &&
              feq(opt.strength, 0.325f, 0.0001f) &&
              opt.resolution == 512 && opt.levels == 4 &&
              opt.threshold == 1 && opt.blend_additive == 1);
    rc = lp_glow_resolve_bloom(&s, 0, &opt);
    check("resolve disabled keeps the same options, "
          "enabled 0",
          rc == 0 && opt.enabled == 0 &&
              feq(opt.strength, 0.325f, 0.0001f) &&
              opt.resolution == 512 && opt.levels == 4 &&
              opt.threshold == 1 && opt.blend_additive == 1);
    s.strength = 2.0f;
    rc = lp_glow_resolve_bloom(&s, 1, &opt);
    check("resolve clamps strength above 1 to 1",
          rc == 0 && feq(opt.strength, 1.0f, 0.0001f));
    s.strength = -0.5f;
    rc = lp_glow_resolve_bloom(&s, 1, &opt);
    check("resolve clamps strength below 0 to 0",
          rc == 0 && feq(opt.strength, 0.0f, 0.0001f));
    (void)lp_glow_defaults(&s);
    s.iterations = 10;
    rc = lp_glow_resolve_bloom(&s, 1, &opt);
    check("resolve clamps levels above 12 to 12",
          rc == 0 && opt.levels == 12);
    s.iterations = 0;
    rc = lp_glow_resolve_bloom(&s, 1, &opt);
    check("resolve clamps levels below 3 to 3",
          rc == 0 && opt.levels == 3);
    (void)lp_glow_defaults(&s);
    s.resolution_pow = 0;
    rc = lp_glow_resolve_bloom(&s, 1, &opt);
    check("resolve resolutionPow 0 gives resolution 1",
          rc == 0 && opt.resolution == 1 && opt.levels == 4);
    check("resolve rejects NULL settings",
          lp_glow_resolve_bloom(nullptr, 1, &opt) == -1);
    check("resolve rejects NULL out",
          lp_glow_resolve_bloom(&s, 1, nullptr) == -1);
    (void)lp_glow_defaults(&s);
    s.resolution_pow = 31;
    check("resolve rejects out-of-domain resolutionPow",
          lp_glow_resolve_bloom(&s, 1, &opt) == -1);
    s.resolution_pow = 9;
    s.iterations = -1;
    check("resolve rejects negative iterations",
          lp_glow_resolve_bloom(&s, 1, &opt) == -1);

    /* --- Session verbs (fail honestly) --- */
    rc = (int)lp_glow_get_settings(&got);
    check("get settings echoes the twelve defaults",
          rc == LP_NOT_LINKED && got.enabled == 1 &&
              got.iterations == 2 &&
              feq(got.strength, 0.325f, 0.0001f) &&
              feq(got.min_luminance, 9999.0f, 0.001f) &&
              got.resolution_pow == 9 &&
              feq(got.width, 1.3f, 0.0001f));
    check("get settings rejects NULL out",
          (int)lp_glow_get_settings(nullptr) ==
              LP_INVALID_ARGUMENT);
    (void)lp_glow_defaults(&s);
    check("set settings fails honestly base_not_linked",
          (int)lp_glow_set_settings(&s) == LP_NOT_LINKED);
    check("set settings rejects NULL settings",
          (int)lp_glow_set_settings(nullptr) ==
              LP_INVALID_ARGUMENT);
    s.strength = NAN;
    check("set settings rejects NaN strength",
          (int)lp_glow_set_settings(&s) ==
              LP_INVALID_ARGUMENT);
    (void)lp_glow_defaults(&s);
    s.iterations = -1;
    check("set settings rejects negative iterations",
          (int)lp_glow_set_settings(&s) ==
              LP_INVALID_ARGUMENT);
    (void)lp_glow_defaults(&s);
    s.resolution_pow = 31;
    check("set settings rejects resolutionPow 31",
          (int)lp_glow_set_settings(&s) ==
              LP_INVALID_ARGUMENT);

    /* --- Emissive-alpha + PASS_GLOW remainder (cycle 51) --- */

    /* PASS_GLOW registration rule (llvovolume.cpp:6940-6950):
     * !is_alpha && glow_on && glow > 0 — each leg gates it. */
    check("glow face: opaque + on + 0.5 registers",
          lp_glow_is_glow_face(0, 1, 0.5f) == 1);
    check("glow face: opaque + on + 1.0 registers",
          lp_glow_is_glow_face(0, 1, 1.0f) == 1);
    check("glow face: alpha face never registers",
          lp_glow_is_glow_face(1, 1, 0.5f) == 0);
    check("glow face: glow off never registers",
          lp_glow_is_glow_face(0, 0, 0.5f) == 0);
    check("glow face: zero glow never registers",
          lp_glow_is_glow_face(0, 1, 0.0f) == 0);
    check("glow face: negative glow never registers",
          lp_glow_is_glow_face(0, 1, -0.5f) == 0);
    check("glow face: NaN glow never registers",
          lp_glow_is_glow_face(0, 1, NAN) == 0);

    /* TE glow as the TYPE_EMISSIVE vertex-attribute alpha
     * (llface.cpp:2143): (U8)llclamp((S32)(glow * 255), 0,
     * 255) — the (S32) cast truncates toward zero. */
    check("glow alpha byte 0.0 is 0",
          lp_glow_alpha_byte(0.0f) == 0);
    check("glow alpha byte 0.5 is 127 (truncates, not 128)",
          lp_glow_alpha_byte(0.5f) == 127);
    check("glow alpha byte 1.0 is 255",
          lp_glow_alpha_byte(1.0f) == 255);
    check("glow alpha byte 0.999 is 254",
          lp_glow_alpha_byte(0.999f) == 254);
    check("glow alpha byte 1.5 clamps to 255",
          lp_glow_alpha_byte(1.5f) == 255);
    check("glow alpha byte -0.1 clamps to 0",
          lp_glow_alpha_byte(-0.1f) == 0);
    check("glow alpha byte 0.25 is 63",
          lp_glow_alpha_byte(0.25f) == 63);
    check("glow alpha byte 0.1 is 25",
          lp_glow_alpha_byte(0.1f) == 25);
    check("glow alpha byte NaN is 0",
          lp_glow_alpha_byte(NAN) == 0);

    /* canRenderAsMask glow leg (llface.cpp:1192-1194):
     * only the glow leg is pinned — face alpha == 1.0 and
     * texture-is-alpha-mask are caller-side. */
    check("mask glow leg: zero glow can mask",
          lp_glow_can_render_as_mask(0.0f) == 1);
    check("mask glow leg: 0.001 glow cannot mask",
          lp_glow_can_render_as_mask(0.001f) == 0);
    check("mask glow leg: 0.5 glow cannot mask",
          lp_glow_can_render_as_mask(0.5f) == 0);
    check("mask glow leg: 1.0 glow cannot mask",
          lp_glow_can_render_as_mask(1.0f) == 0);
    check("mask glow leg: negative glow cannot mask",
          lp_glow_can_render_as_mask(-0.5f) == 0);

    /* Lit-variant routing (LitMaterial.litVariant): the
     * both-passes shape — glowing OPAQUE stays lit. */
    check("lit variant: glowing opaque (0.5) is OPAQUE",
          lp_glow_lit_variant(0, 0.5f,
                              LP_GLOW_ALPHA_OPAQUE, 0,
                              1.0f) == LP_GLOW_LIT_OPAQUE);
    check("lit variant: glowing opaque (1.0) is OPAQUE",
          lp_glow_lit_variant(0, 1.0f,
                              LP_GLOW_ALPHA_OPAQUE, 0,
                              1.0f) == LP_GLOW_LIT_OPAQUE);
    check("lit variant: plain opaque is OPAQUE",
          lp_glow_lit_variant(0, 0.0f,
                              LP_GLOW_ALPHA_OPAQUE, 0,
                              1.0f) == LP_GLOW_LIT_OPAQUE);
    check("lit variant: glowing opaque with blend is UNLIT",
          lp_glow_lit_variant(0, 0.5f,
                              LP_GLOW_ALPHA_OPAQUE, 1,
                              1.0f) == LP_GLOW_LIT_UNLIT);
    check("lit variant: glowing opaque, alpha 0.5, is UNLIT",
          lp_glow_lit_variant(0, 0.5f,
                              LP_GLOW_ALPHA_OPAQUE, 0,
                              0.5f) == LP_GLOW_LIT_UNLIT);
    check("lit variant: opaque at alpha 0.99 is OPAQUE "
          "(boundary)",
          lp_glow_lit_variant(0, 0.0f,
                              LP_GLOW_ALPHA_OPAQUE, 0,
                              0.99f) == LP_GLOW_LIT_OPAQUE);
    check("lit variant: opaque at alpha 0.98 is UNLIT",
          lp_glow_lit_variant(0, 0.0f,
                              LP_GLOW_ALPHA_OPAQUE, 0,
                              0.98f) == LP_GLOW_LIT_UNLIT);
    check("lit variant: fullbright wins over glow",
          lp_glow_lit_variant(1, 0.5f,
                              LP_GLOW_ALPHA_OPAQUE, 0,
                              1.0f) == LP_GLOW_LIT_UNLIT);
    check("lit variant: glowing mask is UNLIT",
          lp_glow_lit_variant(0, 0.5f, LP_GLOW_ALPHA_MASK,
                              0, 1.0f) == LP_GLOW_LIT_UNLIT);
    check("lit variant: glowing mask with blend is UNLIT",
          lp_glow_lit_variant(0, 0.5f, LP_GLOW_ALPHA_MASK,
                              1, 1.0f) == LP_GLOW_LIT_UNLIT);
    check("lit variant: plain mask is MASKED",
          lp_glow_lit_variant(0, 0.0f, LP_GLOW_ALPHA_MASK,
                              0, 1.0f) == LP_GLOW_LIT_MASKED);
    check("lit variant: plain mask with blend is MASKED",
          lp_glow_lit_variant(0, 0.0f, LP_GLOW_ALPHA_MASK,
                              1, 1.0f) == LP_GLOW_LIT_MASKED);
    check("lit variant: glowing blend is UNLIT",
          lp_glow_lit_variant(0, 0.5f, LP_GLOW_ALPHA_BLEND,
                              0, 1.0f) == LP_GLOW_LIT_UNLIT);
    check("lit variant: plain blend is UNLIT",
          lp_glow_lit_variant(0, 0.0f, LP_GLOW_ALPHA_BLEND,
                              0, 1.0f) == LP_GLOW_LIT_UNLIT);
    check("lit variant: out-of-range alpha mode is UNLIT",
          lp_glow_lit_variant(0, 0.0f,
                              (LpGlowAlphaMode)3, 0,
                              1.0f) == LP_GLOW_LIT_UNLIT);

    /* Emissive additive (prim_lit.mat): emissive +=
     * c.rgb * uGlow. */
    {
        float add[3] = {0.0f, 0.0f, 0.0f};
        rc = lp_glow_emissive_additive(white, 0.5f, add);
        check("emissive additive white * 0.5 is (0.5,0.5,0.5)",
              rc == 0 && feq(add[0], 0.5f, 0.0001f) &&
                  feq(add[1], 0.5f, 0.0001f) &&
                  feq(add[2], 0.5f, 0.0001f));
        rc = lp_glow_emissive_additive(red, 0.0f, add);
        check("emissive additive red * 0 is (0,0,0)",
              rc == 0 && feq(add[0], 0.0f, 0.0001f) &&
                  feq(add[1], 0.0f, 0.0001f) &&
                  feq(add[2], 0.0f, 0.0001f));
        {
            const float rgb[3] = {0.2f, 0.4f, 0.6f};
            rc = lp_glow_emissive_additive(rgb, 1.0f, add);
            check("emissive additive (0.2,0.4,0.6) * 1.0 "
                  "is unchanged",
                  rc == 0 && feq(add[0], 0.2f, 0.0001f) &&
                      feq(add[1], 0.4f, 0.0001f) &&
                      feq(add[2], 0.6f, 0.0001f));
        }
        check("emissive additive rejects NULL face rgb",
              lp_glow_emissive_additive(nullptr, 0.5f,
                                        add) == -1);
        check("emissive additive rejects NULL out",
              lp_glow_emissive_additive(white, 0.5f,
                                        nullptr) == -1);
    }

    /* Lit-instance key gains glow (MAP_EMISSIVE batching
     * analogue): two faces share only on the same glow
     * value — the comparison is bitwise, so 0.0 and -0.0
     * do NOT share. */
    check("lit key: same glow 0.5 shares",
          lp_glow_lit_key_shares(0.5f, 0.5f) == 1);
    check("lit key: glow 0.5 vs 0.0 does not share",
          lp_glow_lit_key_shares(0.5f, 0.0f) == 0);
    check("lit key: glow 0.0 vs 0.0 shares",
          lp_glow_lit_key_shares(0.0f, 0.0f) == 1);
    check("lit key: glow 1.0 vs 1.0 shares",
          lp_glow_lit_key_shares(1.0f, 1.0f) == 1);
    {
        float neg_zero = -0.0f;
        check("lit key: 0.0 vs -0.0 does not share "
              "(bitwise)",
              lp_glow_lit_key_shares(0.0f, neg_zero) == 0);
    }

    /* TYPE_EMISSIVE-alpha -> image-alpha, legacy
     * (lldrawpoolsimple.cpp:45-71): a = diffuse alpha x
     * vertex alpha. */
    check("legacy emissive alpha 0.8 x 0.5 is 0.4",
          feq(lp_glow_legacy_emissive_alpha(0.8f, 0.5f),
              0.4f, 0.0001f));
    check("legacy emissive alpha 1.0 x 0.7 is 0.7",
          feq(lp_glow_legacy_emissive_alpha(1.0f, 0.7f),
              0.7f, 0.0001f));
    check("legacy emissive alpha 0.0 x 0.5 is 0.0",
          feq(lp_glow_legacy_emissive_alpha(0.0f, 0.5f),
              0.0f, 0.0001f));
    check("legacy emissive alpha rejects NaN",
          feq(lp_glow_legacy_emissive_alpha(NAN, 0.5f),
              -1.0f, 0.0001f));

    /* TYPE_EMISSIVE-alpha -> image-alpha, PBR
     * (pbrglowF.glsl:57-61, :65-66): frag alpha =
     * max-channel of emissiveColor x srgb(emissiveMap)
     * x vertex alpha. */
    {
        const float ec[3] = {0.2f, 0.8f, 0.1f};
        const float em[3] = {1.0f, 1.0f, 1.0f};
        const float half_map[3] = {0.5f, 0.5f, 0.5f};
        check("PBR glow alpha (1,0,0) x (1,1,1) x 0.5 "
              "is 0.5",
              feq(lp_glow_pbr_glow_alpha(red, em, 0.5f),
                  0.5f, 0.0001f));
        check("PBR glow alpha max channel 0.8 x 1.0 is 0.8",
              feq(lp_glow_pbr_glow_alpha(ec, em, 1.0f),
                  0.8f, 0.0001f));
        check("PBR glow alpha (1,1,1) x (0.5,0.5,0.5) x "
              "0.5 is 0.25",
              feq(lp_glow_pbr_glow_alpha(white, half_map,
                                         0.5f),
                  0.25f, 0.0001f));
        check("PBR glow alpha rejects NULL emissive color",
              feq(lp_glow_pbr_glow_alpha(nullptr, em, 0.5f),
                  -1.0f, 0.0001f));
        check("PBR glow alpha rejects NaN vertex alpha",
              feq(lp_glow_pbr_glow_alpha(red, em, NAN),
                  -1.0f, 0.0001f));
    }

    /* --- Filament levels range --- */
    check("Filament levels range is 3..12",
          LP_GLOW_FILAMENT_LEVELS_MIN == 3 &&
              LP_GLOW_FILAMENT_LEVELS_MAX == 12);

    std::printf("glow/bloom: %d checks, %d failures\n", checks,
                failures);
    return failures == 0 ? 0 : 1;
}
