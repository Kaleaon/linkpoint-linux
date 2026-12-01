/*
 * material_harness — non-Qt check of the linkpoint-base C ABI
 * material-pass surface (design §6, E-3 remainder): the viewer's
 * deferred spot pass (spotLightF.glsl + deferredUtil.glsl at
 * cf58687) in forward form — the postLighting term in
 * prim_lit.mat + prim_lit_mask.mat, the bound-projector
 * selection, and the Filament spot-entity suppression.
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_material_* declaration in
 * include/linkpoint_base.h against the labelled stub and reports
 * what each returns. The mapping is pinned from the Android trunk
 * (read-only, do not modify it):
 *   materials/prim_lit.mat + materials/prim_lit_mask.mat — the
 *     postLighting term (identical in both; the mask discard
 *     only touches the base-colour alpha)
 *   app/.../world/Materials.kt — reproject (bind / unbind)
 *   app/.../world/WorldRenderer.kt — syncLights: bound-projector
 *     selection + entity suppression + shadow-slot exclusion
 *   app/.../world/GpuTextures.kt — GpuTexture remembers the
 *     fetched width (PROJECTOR_LOD — closes G-SPOT-PROJ-1)
 *   core/scene/SpotProjector.kt — selectBoundProjector
 *   app/test/.../SpotProjectorMaterialTest.kt — 9/9 vectors,
 *     reproduced below with the same test names in the check
 *     labels, plus the harness's own computed term goldens
 *   core/test/.../ProjectorSelectTest.kt — 6/6 vectors,
 *     reproduced below (selection section)
 *   Landing record (session 246):
 *     Linkpoint-Android remote main 1840ac32 (local 6175a1d,
 *     tree 6fe3c806; session 246 COMPLETE ~07:12 CST Dec 1,
 *     2026)
 *
 * The PURE functions (srgb_to_linear, distance_attenuation,
 * dlit, projector_diffuse, amb_rgb, amb_da,
 * projector_ambiance, projector_term, projector_select,
 * projector_suppressed, projector_from_resolved,
 * projector_clear) are computed by the stub — pure math over
 * their inputs, the same standing as the lp_projector_* pure
 * functions — so the harness checks the Android goldens
 * against them. There is NO session function in this section
 * (D-MAT-L2): the bound-projector state is shell-side
 * material-instance state, so there is no session-honesty
 * section here. A caller that mistakes the stub's term for
 * live projected light is still wrong about every pixel: no
 * texture is ever resident, no width is ever remembered, and
 * no material term is ever applied through this surface.
 *
 * Against the real linkpoint-base.so (once the base exports
 * the ABI) the same binary shape exercises the real surface;
 * run it then after a login against the local OpenSim
 * (http://127.0.0.1:9000/) with scripted ObjectUpdate traffic
 * carrying PARAMS_LIGHT (0x20) / PARAMS_LIGHT_IMAGE (0x40)
 * ExtraParams, checking the vectors below frame by frame
 * (camera at the origin looking -Z unless noted):
 *   L1 selection leg: two textured spots in view, only the
 *     nearer one's texture resident — the bound projector is
 *     the nearer one; when its texture finishes, the bound
 *     projector follows; the farther spot keeps its Filament
 *     entity the whole time.
 *   L2 suppression leg: the bound projector's entity is
 *     absent from the light list (suppressed) and absent
 *     from the spot shadow slots; the next spots still win
 *     shadows; when no textured spot is resident the term
 *     is unbound and every spot has an entity again.
 *   L3 term leg: a fragment on the beam at (0,0,-5) reads
 *     the composed golden (diffuse + ambiance, ambiance 0
 *     where the diffuse already lights it); a fragment at
 *     (0,3.6,-5) reads the off-center golden (edge fade
 *     0.3); a fragment past the influence size reads
 *     nothing. OpenSim sends no PARAMS_LIGHT in normal
 *     traffic, so the live legs need scripted traffic.
 *
 * Traps this harness pins (do not "fix" them): the light
 * direction for NdotL uses the ORIGIN, while the distance
 * attenuation and the focus ramp use the light CENTER; the
 * ambiance is sampled at FULL projLod with NO focus ramp
 * and is UNSHADOWED (the shadow uniform must not appear in
 * the ambiance line); amb_da is capped at 1 - lit, so the
 * ambiance adds nothing where the diffuse term already
 * lights the fragment; there is NO far clip (the viewer
 * never tests z > 1 — the size clip bounds the region); the
 * cone test is STRICT on 0 and 1; lod 0 is the sharpest —
 * no edge fade — so an edge of 0 returns 1.0 (the viewer's
 * d/0 limit); projLod <= 0 likewise; the texture is
 * uploaded linear and decoded sRGB->linear IN-SHADER, so
 * the texels the term takes are the RAW (sRGB-encoded)
 * samples; the viewer's pbrPunctual specular lobe has no
 * forward analogue here yet (G-MAT-L1); the s238/s241
 * pipeline.cpp / llvovolume.cpp line pins are STRUCK — they
 * are not cited anywhere in this harness.
 */
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int nearf(float got, float want, float tol) {
    return std::fabs(got - want) < tol;
}

static int nearv(const float got[3], const float want[3], float tol) {
    return nearf(got[0], want[0], tol) && nearf(got[1], want[1], tol) &&
           nearf(got[2], want[2], tol);
}

/* The Android test's projector(): origin (0,0,-1), axis (0,0,-1),
 * right (1,0,0), up (0,1,0), tan 1, aspect 1, near 2, far 11,
 * range 9, focus 2, ambiance 0.25, projLod 8, colour 0.5,
 * falloff 0.375, size 15, center (0,0,0). */
static LpSpotProjector test_projector(float aspect = 1.0f) {
    LpSpotProjector p{};
    p.local_id = 1;
    std::strncpy(p.texture, "12345678-1234-5678-1234-567812345678",
                 sizeof(p.texture) - 1);
    p.origin[0] = 0.0f;
    p.origin[1] = 0.0f;
    p.origin[2] = -1.0f;
    p.axis[0] = 0.0f;
    p.axis[1] = 0.0f;
    p.axis[2] = -1.0f;
    p.right[0] = 1.0f;
    p.right[1] = 0.0f;
    p.right[2] = 0.0f;
    p.up[0] = 0.0f;
    p.up[1] = 1.0f;
    p.up[2] = 0.0f;
    p.tan_half_fov = 1.0f;
    p.aspect = aspect;
    p.near = 2.0f;
    p.far = 11.0f;
    p.range = 9.0f;
    p.focus = 2.0f;
    p.ambiance = 0.25f;
    p.proj_lod = 8.0f;
    p.color_r = 0.5f;
    p.color_g = 0.5f;
    p.color_b = 0.5f;
    p.falloff = 0.375f;
    p.size = 15.0f;
    p.center[0] = 0.0f;
    p.center[1] = 0.0f;
    p.center[2] = 0.0f;
    return p;
}

/* The ProjectorSelectTest spec(): localId, spot, pos 0, direction
 * (0,0,-1), colour 1, colorA 1, intensity 10, falloff 15,
 * lightFalloff 0.375, radius 10, spot cone 0.7853982,
 * projection texture set. */
static LpProjectorCandidate test_candidate(int64_t local_id,
                                           int is_spot,
                                           const char* texture) {
    LpProjectorCandidate c{};
    c.spec.local_id = local_id;
    c.spec.is_spot = is_spot;
    c.spec.position[0] = 0.0f;
    c.spec.position[1] = 0.0f;
    c.spec.position[2] = 0.0f;
    c.spec.direction[0] = 0.0f;
    c.spec.direction[1] = 0.0f;
    c.spec.direction[2] = -1.0f;
    c.spec.has_direction = 1;
    c.spec.color_r = 1.0f;
    c.spec.color_g = 1.0f;
    c.spec.color_b = 1.0f;
    c.spec.color_a = 1.0f;
    c.spec.intensity_candela = 10.0f;
    c.spec.falloff = 15.0f;
    c.spec.light_falloff = 0.375f;
    c.spec.radius = 10.0f;
    c.spec.spot_inner = 0.7853982f;
    c.spec.spot_outer = 0.7853982f;
    if (texture != nullptr)
        std::strncpy(c.spec.projection_texture, texture,
                     sizeof(c.spec.projection_texture) - 1);
    std::strncpy(c.image.texture, "12345678-1234-5678-1234-567812345678",
                 sizeof(c.image.texture) - 1);
    c.image.fov = 1.57079632679f; /* pi/2 */
    c.image.focus = 2.0f;
    c.image.ambiance = 0.25f;
    c.rotation_xyzw[0] = 0.0f;
    c.rotation_xyzw[1] = 0.0f;
    c.rotation_xyzw[2] = 0.0f;
    c.rotation_xyzw[3] = 1.0f;
    c.scale[0] = 2.0f;
    c.scale[1] = 4.0f;
    c.scale[2] = 6.0f;
    return c;
}

int main() {
    const char* kTexA = "aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaa1";
    const char* kTexB = "bbbbbbbb-bbbb-bbbb-bbbb-bbbbbbbbbbb2";
    const float kWhiteTexel[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    const float kGreyTexel[4] = {0.5f, 0.5f, 0.5f, 1.0f};
    const float kAlbedo[3] = {1.0f, 1.0f, 1.0f};

    /* ---- constants ---- */
    check("LP_MATERIAL_PROJECTOR_INTENSITY is 3.25 (spotLightF:319/:330)",
          nearf(LP_MATERIAL_PROJECTOR_INTENSITY, 3.25f, 1e-6f));
    check("LP_MATERIAL_PROJECTOR_SHADOW is 1.0 (always this chunk)",
          nearf(LP_MATERIAL_PROJECTOR_SHADOW, 1.0f, 1e-9f));
    check("LP_MATERIAL_PROJECTOR_PI is 3.14159265 (the shader literal)",
          nearf(LP_MATERIAL_PROJECTOR_PI, 3.14159265f, 1e-8f));
    check("LP_MATERIAL_PROJECTOR_QUARTER is 0.25 (edge + radial)",
          nearf(LP_MATERIAL_PROJECTOR_QUARTER, 0.25f, 1e-9f));
    check("LP_MATERIAL_SRGB_THRESHOLD is 0.04045 (the EOTF knee)",
          nearf(LP_MATERIAL_SRGB_THRESHOLD, 0.04045f, 1e-6f));

    /* ---- srgb_to_linear (srgbF.glsl:26-42) ---- */
    check("srgb 0 -> 0",
          nearf(lp_material_srgb_to_linear(0.0f), 0.0f, 1e-9f));
    check("srgb 1 -> 1",
          nearf(lp_material_srgb_to_linear(1.0f), 1.0f, 1e-6f));
    check("srgb at the knee 0.04045 -> 0.0031308 (low branch)",
          nearf(lp_material_srgb_to_linear(0.04045f), 0.0031308f, 1e-6f));
    check("srgb just above the knee 0.04046 -> 0.0031316 (high branch)",
          nearf(lp_material_srgb_to_linear(0.04046f), 0.0031316f, 1e-6f));
    check("srgb 0.5 -> 0.2140411",
          nearf(lp_material_srgb_to_linear(0.5f), 0.2140411f, 1e-5f));
    check("srgb 0.25 -> 0.0508761",
          nearf(lp_material_srgb_to_linear(0.25f), 0.0508761f, 1e-5f));

    /* ---- distance_attenuation (calcLegacyDistanceAttenuation,
     * deferredUtil:173-189) ---- */
    check("atten d=0 size 15 falloff 0.375 -> 1.0578512",
          nearf(lp_material_distance_attenuation(0.0f, 15.0f, 0.375f),
                1.0578512f, 1e-5f));
    check("atten d=7.5 (half size) -> 0.2644628",
          nearf(lp_material_distance_attenuation(7.5f, 15.0f, 0.375f),
                0.2644628f, 1e-5f));
    check("atten d=size -> 0",
          nearf(lp_material_distance_attenuation(15.0f, 15.0f, 0.375f),
                0.0f, 1e-6f));
    check("atten d beyond size -> 0",
          nearf(lp_material_distance_attenuation(30.0f, 15.0f, 0.375f),
                0.0f, 1e-6f));
    check("atten falloff 0 d=0 -> 2.0",
          nearf(lp_material_distance_attenuation(0.0f, 15.0f, 0.0f),
                2.0f, 1e-6f));
    check("atten degenerate size 0 -> 0",
          nearf(lp_material_distance_attenuation(5.0f, 0.0f, 0.375f),
                0.0f, 1e-6f));

    /* ---- dlit (getTexture2DLodDiffuse composition) ---- */
    {
        const float color[3] = {0.5f, 0.5f, 0.5f};
        const float tex[3] = {1.0f, 1.0f, 1.0f};
        float out[3] = {9.0f, 9.0f, 9.0f};
        lp_material_dlit(color, tex, 1.0f, 1.0f, out);
        const float want[3] = {0.5f, 0.5f, 0.5f};
        check("dlit colour x texel x alpha x fade 1 -> 0.5",
              nearv(out, want, 1e-6f));
        lp_material_dlit(color, tex, 1.0f, 0.3f, out);
        const float want_fade[3] = {0.15f, 0.15f, 0.15f};
        check("dlit edge fade 0.3 -> 0.15",
              nearv(out, want_fade, 1e-6f));
        lp_material_dlit(color, tex, 0.5f, 1.0f, out);
        const float want_alpha[3] = {0.25f, 0.25f, 0.25f};
        check("dlit texel alpha 0.5 -> 0.25",
              nearv(out, want_alpha, 1e-6f));
    }

    /* ---- projector_diffuse (spotLightF:319) ---- */
    {
        const float dlit[3] = {0.5f, 0.5f, 0.5f};
        float out[3] = {9.0f, 9.0f, 9.0f};
        /* dlit 0.5 x 3.25 x atten 0.4701561 x shadow 1 x (1/pi) x nl 1 */
        lp_material_projector_diffuse(dlit, 0.4701561f, 1.0f, kAlbedo,
                                      1.0f, out);
        const float want[3] = {0.2431899f, 0.2431899f, 0.2431899f};
        check("diffuse dlit 0.5 x 3.25 x atten x albedo/pi x nl 1 -> 0.2431899",
              nearv(out, want, 1e-5f));
        lp_material_projector_diffuse(dlit, 0.4701561f, 0.5f, kAlbedo,
                                      1.0f, out);
        const float want_shadow[3] = {0.1215950f, 0.1215950f, 0.1215950f};
        check("diffuse shadow 0.5 halves the lobe",
              nearv(out, want_shadow, 1e-5f));
        lp_material_projector_diffuse(dlit, 0.4701561f, 1.0f, kAlbedo,
                                      0.0f, out);
        const float want_zero[3] = {0.0f, 0.0f, 0.0f};
        check("diffuse nl 0 -> 0",
              nearv(out, want_zero, 1e-6f));
    }

    /* ---- amb_rgb (getTexture2DLodAmbient texel) ---- */
    {
        const float tex[3] = {1.0f, 1.0f, 1.0f};
        float out[3] = {9.0f, 9.0f, 9.0f};
        lp_material_amb_rgb(tex, 1.0f, 0.5f, 0.5f, out);
        const float want[3] = {1.0f, 1.0f, 1.0f};
        check("amb_rgb center (0.5,0.5) radial 1 -> 1",
              nearv(out, want, 1e-6f));
        lp_material_amb_rgb(tex, 1.0f, 0.5f, 0.95f, out);
        const float want_edge[3] = {0.19f, 0.19f, 0.19f};
        check("amb_rgb (0.5,0.95) radial 0.19 -> 0.19",
              nearv(out, want_edge, 1e-5f));
        lp_material_amb_rgb(tex, 1.0f, 0.0f, 0.0f, out);
        const float want_corner[3] = {0.0f, 0.0f, 0.0f};
        check("amb_rgb corner (0,0) radial 0 -> 0",
              nearv(out, want_corner, 1e-6f));
    }

    /* ---- amb_da (getProjectedLightAmbiance density) ---- */
    check("amb_da nl 1 capped at 1-nl -> 0",
          nearf(lp_material_amb_da(0.25f, 1.0f, 0.4701561f), 0.0f, 1e-6f));
    check("amb_da nl 0.8 atten 0.4701561 -> 0.2 (the cap)",
          nearf(lp_material_amb_da(0.25f, 0.8f, 0.4701561f), 0.2f, 1e-5f));
    check("amb_da nl 0 atten 1 -> 0.375",
          nearf(lp_material_amb_da(0.25f, 0.0f, 1.0f), 0.375f, 1e-6f));

    /* ---- projector_ambiance (spotLightF:330, unshadowed) ---- */
    {
        const float color[3] = {0.5f, 0.5f, 0.5f};
        const float amb_rgb[3] = {1.0f, 1.0f, 1.0f};
        float out[3] = {9.0f, 9.0f, 9.0f};
        /* amb_da 0.2 x colour 0.5 x amb_rgb 1 x 3.25 x (1/pi) */
        lp_material_projector_ambiance(0.2f, color, amb_rgb, kAlbedo, out);
        const float want[3] = {0.1034507f, 0.1034507f, 0.1034507f};
        check("ambiance amb_da 0.2 x 3.25 x albedo/pi -> 0.1034507",
              nearv(out, want, 1e-5f));
        lp_material_projector_ambiance(0.0f, color, amb_rgb, kAlbedo, out);
        const float want_zero[3] = {0.0f, 0.0f, 0.0f};
        check("ambiance amb_da 0 -> 0",
              nearv(out, want_zero, 1e-6f));
    }

    /* ---- composed term (prim_lit.mat, whole uUseProjector block) ---- */
    {
        LpSpotProjector p = test_projector();
        float out[3] = {9.0f, 9.0f, 9.0f};
        const float pos[3] = {0.0f, 0.0f, -5.0f};
        const float normal[3] = {0.0f, 0.0f, 1.0f};
        int applied = lp_material_projector_term(
            &p, 1.0f, pos, normal, kAlbedo, kWhiteTexel, kWhiteTexel,
            out);
        const float want[3] = {0.2431899f, 0.2431899f, 0.2431899f};
        check("term on-beam nl 1 -> 0.2431899 (ambiance 0: capped at 1-nl)",
              applied == 1 && nearv(out, want, 1e-4f));
        const float tilted[3] = {0.0f, 0.6f, 0.8f};
        applied = lp_material_projector_term(
            &p, 1.0f, pos, tilted, kAlbedo, kWhiteTexel, kWhiteTexel,
            out);
        const float want_tilted[3] = {0.2980027f, 0.2980027f, 0.2980027f};
        check("term tilted nl 0.8 -> 0.2980027 (diff 0.1945519 + amb 0.1034507)",
              applied == 1 && nearv(out, want_tilted, 1e-4f));
        const float off[3] = {0.0f, 3.6f, -5.0f};
        applied = lp_material_projector_term(
            &p, 1.0f, off, normal, kAlbedo, kWhiteTexel, kWhiteTexel,
            out);
        const float want_off[3] = {0.0583959f, 0.0583959f, 0.0583959f};
        check("term off-center (0,3.6,-5) -> 0.0583959 (edge fade 0.3)",
              applied == 1 && nearv(out, want_off, 1e-4f));
        const float beyond[3] = {0.0f, 0.0f, -16.0f};
        applied = lp_material_projector_term(
            &p, 1.0f, beyond, normal, kAlbedo, kWhiteTexel, kWhiteTexel,
            out);
        const float want_zero[3] = {0.0f, 0.0f, 0.0f};
        check("term beyond size (0,0,-16) -> not applied, out zeroed",
              applied == 0 && nearv(out, want_zero, 1e-6f));
        const float outside[3] = {0.0f, 9.0f, -5.0f};
        applied = lp_material_projector_term(
            &p, 1.0f, outside, normal, kAlbedo, kWhiteTexel, kWhiteTexel,
            out);
        check("term out of cone (0,9,-5) tc.v 1.625 -> not applied",
              applied == 0 && nearv(out, want_zero, 1e-6f));
        const float before[3] = {0.0f, 0.0f, -2.5f};
        applied = lp_material_projector_term(
            &p, 1.0f, before, normal, kAlbedo, kWhiteTexel, kWhiteTexel,
            out);
        check("term before near plane (0,0,-2.5) z 1.5 < near 2 -> not applied",
              applied == 0 && nearv(out, want_zero, 1e-6f));
        applied = lp_material_projector_term(
            &p, 0.5f, pos, normal, kAlbedo, kWhiteTexel, kWhiteTexel,
            out);
        const float want_shadow[3] = {0.1215950f, 0.1215950f, 0.1215950f};
        check("term shadow 0.5 halves the diffuse (ambiance stays 0)",
              applied == 1 && nearv(out, want_shadow, 1e-4f));
        applied = lp_material_projector_term(
            &p, 1.0f, pos, normal, kAlbedo, kGreyTexel, kGreyTexel,
            out);
        const float want_grey[3] = {0.0520526f, 0.0520526f, 0.0520526f};
        check("term grey texel 0.5 decoded in-term (0.2140411) -> 0.0520526",
              applied == 1 && nearv(out, want_grey, 1e-4f));
    }

    /* ---- select (ProjectorSelectTest, 6/6 transliterated) ---- */
    {
        LpProjectorCandidate two[2] = {
            test_candidate(1L, 1, kTexA),
            test_candidate(2L, 1, kTexB),
        };
        const int32_t widths_both[2] = {256, 128};
        int32_t index = -9;
        int rc = lp_material_projector_select(two, 2, widths_both, &index);
        check("select first resident textured spot wins (index 0)",
              rc == 0 && index == 0);
        const int32_t widths_second[2] = {-1, 128};
        rc = lp_material_projector_select(two, 2, widths_second, &index);
        check("select non-resident first spot is skipped (index 1)",
              rc == 0 && index == 1);
        LpProjectorCandidate three[3] = {
            test_candidate(1L, 0, nullptr),
            test_candidate(2L, 1, nullptr),
            test_candidate(3L, 1, kTexB),
        };
        const int32_t widths_three[3] = {64, 64, 64};
        rc = lp_material_projector_select(three, 3, widths_three, &index);
        check("select point lights and textureless spots are skipped (index 2)",
              rc == 0 && index == 2);
        const int32_t widths_none[2] = {-1, -1};
        rc = lp_material_projector_select(two, 2, widths_none, &index);
        check("select no resident texture means no projector (index -1)",
              rc == 1 && index == -1);
        rc = lp_material_projector_select(two, 0, widths_both, &index);
        check("select empty list means no projector",
              rc == 1 && index == -1);
        /* Select + resolve composition: the Android identity case —
         * identity rotation, scale (2,4,6), fov pi/2, width 256:
         * origin (0,0,-1), axis (0,0,-1), near 2, range 9,
         * size 15, focus 2, ambiance 0.25, projLod 8. */
        LpProjectorCandidate one[1] = {test_candidate(1L, 1, kTexA)};
        const int32_t width_256[1] = {256};
        rc = lp_material_projector_select(one, 1, width_256, &index);
        LpSpotProjector resolved{};
        int resolve_rc = 1;
        if (rc == 0 && index == 0)
            resolve_rc = lp_spot_projector_resolve(
                &one[0].spec, &one[0].image, one[0].rotation_xyzw,
                one[0].scale, width_256[0], &resolved);
        check("select+resolve identity frustum: origin (0,0,-1)",
              rc == 0 && index == 0 && resolve_rc == 0 &&
                  nearf(resolved.origin[2], -1.0f, 1e-5f) &&
                  nearf(resolved.origin[0], 0.0f, 1e-5f) &&
                  nearf(resolved.origin[1], 0.0f, 1e-5f));
        check("select+resolve identity frustum: axis (0,0,-1), near 2, range 9",
              resolve_rc == 0 &&
                  nearf(resolved.axis[2], -1.0f, 1e-5f) &&
                  nearf(resolved.near, 2.0f, 1e-5f) &&
                  nearf(resolved.range, 9.0f, 1e-5f));
        check("select+resolve identity frustum: size 15, focus 2, ambiance 0.25, projLod 8",
              resolve_rc == 0 &&
                  nearf(resolved.size, 15.0f, 1e-5f) &&
                  nearf(resolved.focus, 2.0f, 1e-5f) &&
                  nearf(resolved.ambiance, 0.25f, 1e-5f) &&
                  nearf(resolved.proj_lod, 8.0f, 1e-5f));
    }

    /* ---- suppression (syncLights) ---- */
    check("suppressed: bound local id 7 == 7 -> 1",
          lp_material_projector_suppressed(7, 7) == 1);
    check("suppressed: other local id 8 != bound 7 -> 0",
          lp_material_projector_suppressed(8, 7) == 0);
    check("suppressed: no projector bound (-1) -> 0",
          lp_material_projector_suppressed(7, -1) == 0);

    /* ---- from_resolved / clear (Materials.reproject) ---- */
    {
        LpSpotProjector p = test_projector();
        LpMaterialProjector m{};
        int rc = lp_material_projector_from_resolved(&p, &m);
        check("from_resolved binds: use 1, shadow 1.0",
              rc == 0 && m.use == 1 &&
                  nearf(m.shadow, 1.0f, 1e-9f));
        check("from_resolved copies origin/axis/center",
              nearf(m.origin[2], -1.0f, 1e-5f) &&
                  nearf(m.axis[2], -1.0f, 1e-5f) &&
                  nearf(m.center[0], 0.0f, 1e-5f) &&
                  nearf(m.center[1], 0.0f, 1e-5f) &&
                  nearf(m.center[2], 0.0f, 1e-5f));
        check("from_resolved copies frustum + texture",
              nearf(m.tan_half_fov, 1.0f, 1e-5f) &&
                  nearf(m.aspect, 1.0f, 1e-5f) &&
                  nearf(m.near, 2.0f, 1e-5f) &&
                  nearf(m.range, 9.0f, 1e-5f) &&
                  nearf(m.focus, 2.0f, 1e-5f) &&
                  nearf(m.ambiance, 0.25f, 1e-5f) &&
                  nearf(m.proj_lod, 8.0f, 1e-5f) &&
                  nearf(m.size, 15.0f, 1e-5f) &&
                  std::strcmp(m.texture,
                              "12345678-1234-5678-1234-567812345678") == 0);
        rc = lp_material_projector_clear(&m);
        check("clear unbinds: use 0",
              rc == 0 && m.use == 0);
        check("clear leaves other uniforms untouched (stale, never read)",
              nearf(m.origin[2], -1.0f, 1e-5f) &&
                  nearf(m.size, 15.0f, 1e-5f));
    }

    /* ---- guards ---- */
    {
        LpSpotProjector p = test_projector();
        float out[3] = {9.0f, 9.0f, 9.0f};
        const float pos[3] = {0.0f, 0.0f, -5.0f};
        const float normal[3] = {0.0f, 0.0f, 1.0f};
        check("guard term NULL projector -> 0",
              lp_material_projector_term(
                  nullptr, 1.0f, pos, normal, kAlbedo, kWhiteTexel,
                  kWhiteTexel, out) == 0);
        check("guard term NULL out -> 0",
              lp_material_projector_term(
                  &p, 1.0f, pos, normal, kAlbedo, kWhiteTexel,
                  kWhiteTexel, nullptr) == 0);
        check("guard term NULL world_pos -> 0",
              lp_material_projector_term(
                  &p, 1.0f, nullptr, normal, kAlbedo, kWhiteTexel,
                  kWhiteTexel, out) == 0);
        LpProjectorCandidate one[1] = {test_candidate(1L, 1, kTexA)};
        const int32_t width_256[1] = {256};
        int32_t index = -9;
        check("guard select NULL candidates -> 1",
              lp_material_projector_select(nullptr, 1, width_256,
                                           &index) == 1);
        check("guard select NULL widths -> 1",
              lp_material_projector_select(one, 1, nullptr, &index) == 1);
        check("guard select NULL index_out -> 1",
              lp_material_projector_select(one, 1, width_256,
                                           nullptr) == 1);
        check("guard select negative count -> 1",
              lp_material_projector_select(one, -1, width_256,
                                           &index) == 1);
        LpMaterialProjector m{};
        check("guard from_resolved NULL projector -> 1",
              lp_material_projector_from_resolved(nullptr, &m) == 1);
        check("guard from_resolved NULL out -> 1",
              lp_material_projector_from_resolved(&p, nullptr) == 1);
        check("guard clear NULL out -> 1",
              lp_material_projector_clear(nullptr) == 1);
    }

    if (failures == 0) {
        std::printf("material_harness: all checks passed\n");
        return 0;
    }
    std::printf("material_harness: %d FAILURES\n", failures);
    return 1;
}
