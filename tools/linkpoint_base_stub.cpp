/*
 * linkpoint_base STUB — for the login_harness link-check ONLY.
 *
 * SPDX-License-Identifier: MIT
 *
 * Implements include/linkpoint_base.h with functions that always fail
 * honestly (lp_login returns 1, "base not linked"). This exists so the
 * harness proves the ABI signatures compile, link and run — it NEVER
 * performs a login, never touches the network, and MUST NEVER SHIP.
 * The real implementation is the linkpoint-base linuxX64 shared
 * library, once the base exports this ABI (base-side work, not this
 * repo). Any test that passes against this stub proves the harness,
 * not the login.
 */
#include "linkpoint_base.h"

#include <algorithm>
#include <cctype>
#include <cstdarg>
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <strings.h>
#include <limits>

#include <regex>
#include <map>
#include <string>
#include <vector>

extern "C" {

int lp_login(const LpLoginRequest* request, LpLoginResult* out,
             char* error_buf, size_t error_buf_len,
             char* error_code, size_t error_code_len) {
    (void)request;
    (void)out;
    if (error_buf != nullptr && error_buf_len > 0) {
        const char* msg = "linkpoint-base shared library not linked (stub)";
        std::strncpy(error_buf, msg, error_buf_len - 1);
        error_buf[error_buf_len - 1] = '\0';
    }
    if (error_code != nullptr && error_code_len > 0) {
        const char* code = "base_not_linked";
        std::strncpy(error_code, code, error_code_len - 1);
        error_code[error_code_len - 1] = '\0';
    }
    return 1;
}

void lp_logout(void) {
    /* Stub: no session exists. */
}

const char* lp_base_version(void) {
    return LINKPOINT_BASE_ABI_VERSION "-stub";
}

/* ---- Login failure description (D64.6) — stub -------------------- */
/* PURE function (LoginClient.describeFailure, Login.kt:224):
 * the stub computes it for real — no session, no network.
 * The eight known reasons, verbatim from Login.kt REASONS. */
struct U64ReasonEntry {
    const char* reason;
    const char* code;
    const char* message;
};
static const U64ReasonEntry kLoginReasons[] = {
    {"mfa_challenge", "mfa_required",
     "This account uses multi-factor authentication. Enter the code from your authenticator app."},
    {"key", "bad_credentials", "The name or password is incorrect."},
    {"presence", "already_logged_in",
     "This account is already logged in. Wait a minute and try again, or log out of the other session."},
    {"tos", "terms", "The grid requires you to accept its Terms of Service before logging in."},
    {"update", "update_required", "The grid requires a newer viewer version."},
    {"critical", "critical_message", "The grid has a critical message that must be read before logging in:"},
    {"disabled", "account_disabled", "This account has been disabled."},
    {"mfa_failure", "mfa_failed", "The multi-factor code was not accepted. Try the next code."},
};

static void u64_copy_str(char* dst, size_t dst_len, const char* src) {
    if (dst_len == 0) return;
    if (src == nullptr) src = "";
    std::strncpy(dst, src, dst_len - 1);
    dst[dst_len - 1] = '\0';
}

static int u64_is_blank_str(const char* s) {
    if (s == nullptr || s[0] == '\0') return 1;
    for (const char* p = s; *p != '\0'; p++) {
        if (*p != ' ' && *p != '\t' && *p != '\n' && *p != '\r' &&
            *p != '\f' && *p != '\v')
            return 0;
    }
    return 1;
}

int lp_login_describe_failure(const char* reason,
                              const char* grid_message,
                              LpLoginFailure* out) {
    if (out == nullptr) return 1;
    if (reason == nullptr) reason = "";
    const U64ReasonEntry* known = nullptr;
    for (size_t i = 0; i < sizeof(kLoginReasons) / sizeof(kLoginReasons[0]); i++) {
        if (std::strcmp(reason, kLoginReasons[i].reason) == 0) {
            known = &kLoginReasons[i];
            break;
        }
    }
    u64_copy_str(out->reason, sizeof(out->reason), reason);
    u64_copy_str(out->code, sizeof(out->code),
                 known != nullptr ? known->code : "login_failed");
    out->mfa_required =
        (std::strcmp(reason, "mfa_challenge") == 0 ||
         std::strcmp(reason, "mfa_failure") == 0) ? 1 : 0;
    /* Known reason: the curated message wins — EXCEPT a critical
     * refusal with a non-blank grid message, where the grid's own
     * text IS the message the user must read before a retry may
     * assert read_critical, so it is surfaced verbatim after the
     * label (TPV fix, Android 41e8d244). The label ends with ":"
     * and the composite is "<label> <grid message>". The known
     * pointer is dereferenced ONLY after the null check — the
     * 7d63ca88 lesson: a REASONS lookup is nullable, never
     * dereference it bare. Unknown reason: the grid's message
     * verbatim when non-blank, else "Login failed" — no reason is
     * ever invented. */
    if (known != nullptr && std::strcmp(reason, "critical") == 0 &&
        !u64_is_blank_str(grid_message)) {
        /* Build "<label> <grid message>" in a temp buffer, then
         * copy (truncation at the 512-byte message field is the
         * same rule the struct has always had). The grid message
         * may itself carry leading/trailing whitespace; keep it
         * verbatim apart from the single separating space. */
        std::string composed = std::string(known->message) + " " + grid_message;
        u64_copy_str(out->message, sizeof(out->message), composed.c_str());
    } else if (known != nullptr) {
        u64_copy_str(out->message, sizeof(out->message), known->message);
    } else if (!u64_is_blank_str(grid_message)) {
        u64_copy_str(out->message, sizeof(out->message), grid_message);
    } else {
        u64_copy_str(out->message, sizeof(out->message), "Login failed");
    }
    /* The grid's words ride along verbatim, even for a known
     * reason (the UI shows them alongside the curated text). */
    u64_copy_str(out->grid_message, sizeof(out->grid_message),
                 grid_message != nullptr ? grid_message : "");
    return 0;
}

/* ---- TPV 3-gap fix (mirror cycle 110) — stub: pure, computed for real. */

const char* lp_grid_terms_url(const char* grid_key) {
    /* Pure table over Grid.termsUrl (Login.kt): Agni and Aditi
     * point at Linden Lab's Second Life terms; every other grid
     * has no terms URL. A NULL/blank key is not a grid. */
    if (grid_key == nullptr) return "";
    if (std::strcmp(grid_key, LP_GRID_AGNI) == 0 ||
        std::strcmp(grid_key, LP_GRID_ADITI) == 0)
        return LP_GRID_TERMS_URL_SL;
    return "";
}

int lp_login_effective_version(const char* viewer_version,
                               char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    /* The buildParams version rule (Login.kt): trim, take 32,
     * empty -> the base's ViewerIdentity.VERSION fallback. */
    const char* fallback = LP_VIEWER_IDENTITY_FALLBACK_VERSION;
    if (viewer_version == nullptr) {
        u64_copy_str(out, out_len, fallback);
        return 0;
    }
    const char* begin = viewer_version;
    while (*begin == ' ' || *begin == '\t' || *begin == '\n' ||
           *begin == '\r' || *begin == '\f' || *begin == '\v')
        begin++;
    const char* end = viewer_version + std::strlen(viewer_version);
    while (end > begin && (end[-1] == ' ' || end[-1] == '\t' ||
                           end[-1] == '\n' || end[-1] == '\r' ||
                           end[-1] == '\f' || end[-1] == '\v'))
        end--;
    if (end <= begin) {
        u64_copy_str(out, out_len, fallback);
        return 0;
    }
    size_t len = static_cast<size_t>(end - begin);
    if (len > 32) len = 32;
    if (len > out_len - 1) len = out_len - 1;
    std::memcpy(out, begin, len);
    out[len] = '\0';
    return 0;
}

/* ---- Animesh (U-58) — stub: every call fails honestly. ---------- */

int lp_animesh_get_settings(LpAnimeshSettings* out) {
    /* No base linked: report the viewer defaults the shell would
     * have received, but return failure so no caller mistakes the
     * stub for the real core. */
    if (out != nullptr) {
        out->allow_left_click = 0;
        out->max_legal_offset = 3.0f;
        out->max_legal_size = 64.0f;
        out->debug = 0;
    }
    return 1; /* base_not_linked */
}

int lp_animesh_set_settings(const LpAnimeshSettings* settings) {
    (void)settings;
    return 1; /* base_not_linked */
}

int lp_animesh_is_animesh(const char* object_id) {
    (void)object_id;
    return -1; /* unknown / base not linked */
}

int lp_animesh_request_rig(int64_t local_id) {
    (void)local_id;
    return 0; /* no fetch started */
}

int lp_animesh_pose_count(const char* root_id) {
    (void)root_id;
    return -1; /* unknown / base not linked */
}

int lp_animesh_pose_joint(const char* root_id, int32_t index,
                          char* name_buf, size_t name_buf_len,
                          float pos_xyz[3], float rot_xyzw[4]) {
    (void)root_id;
    (void)index;
    if (name_buf != nullptr && name_buf_len > 0) name_buf[0] = '\0';
    if (pos_xyz != nullptr) {
        pos_xyz[0] = pos_xyz[1] = pos_xyz[2] = 0.0f;
    }
    if (rot_xyzw != nullptr) {
        rot_xyzw[0] = rot_xyzw[1] = rot_xyzw[2] = 0.0f;
        rot_xyzw[3] = 1.0f;
    }
    return 1; /* base_not_linked */
}

int lp_animesh_bounds(const char* root_id, LpAabb* out) {
    (void)root_id;
    if (out != nullptr) {
        out->min_x = out->min_y = out->min_z = 0.0f;
        out->max_x = out->max_y = out->max_z = 0.0f;
    }
    return -1; /* unknown / base not linked */
}

int64_t lp_animesh_control_cost(const char* root_id) {
    (void)root_id;
    return -1; /* unknown / base not linked */
}

int64_t lp_animesh_complexity_for(const char* object_id) {
    (void)object_id;
    return -1; /* unknown / base not linked */
}

/* ---- Sun/moon light at night (E-1, design §6) — stub. ----------- */
/* Every call fails honestly (rc 1). The neither-up values are the
 * only safe fill: black diffuse + direction (0,0,-1) is what the
 * viewer itself uses when neither body is up, so a caller that
 * ignores the return code still lights nothing — but callers must
 * check the return code; these are NOT live values. */

int lp_env_light_state(LpEnvLightState* out) {
    if (out != nullptr) {
        out->sun_up = 0;
        out->moon_up = 0;
        out->light_direction[0] = 0.0f;
        out->light_direction[1] = 0.0f;
        out->light_direction[2] = -1.0f;
        out->light_diffuse[0] = 0.0f;
        out->light_diffuse[1] = 0.0f;
        out->light_diffuse[2] = 0.0f;
        out->sun_direction[0] = 0.0f;
        out->sun_direction[1] = 0.0f;
        out->sun_direction[2] = 1.0f;
        out->moon_direction[0] = 0.0f;
        out->moon_direction[1] = 0.0f;
        out->moon_direction[2] = -1.0f;
        out->sun_diffuse[0] = 0.0f;
        out->sun_diffuse[1] = 0.0f;
        out->sun_diffuse[2] = 0.0f;
        out->moon_diffuse[0] = 0.0f;
        out->moon_diffuse[1] = 0.0f;
        out->moon_diffuse[2] = 0.0f;
        out->scene_light_strength = 3.0f; /* member default, llsettingsvo.h:119 */
        out->sun_intensity = 3.0f;        /* non-classic ×3.0, deferredUtil:615 */
    }
    return 1; /* base_not_linked */
}

int lp_env_light_diffuse(float rgb[3]) {
    if (rgb != nullptr) {
        rgb[0] = rgb[1] = rgb[2] = 0.0f; /* black — neither-up value */
    }
    return 1; /* base_not_linked */
}

int lp_env_light_direction(float xyz[3]) {
    if (xyz != nullptr) {
        xyz[0] = 0.0f;
        xyz[1] = 0.0f;
        xyz[2] = -1.0f; /* neither-up direction */
    }
    return 1; /* base_not_linked */
}

int lp_env_water_light_color(float rgb[3]) {
    if (rgb != nullptr) {
        rgb[0] = rgb[1] = rgb[2] = 0.0f; /* black — neither-up value */
    }
    return 1; /* base_not_linked */
}

int lp_env_scene_light_strength(float* out) {
    if (out != nullptr) *out = 3.0f; /* member default, llsettingsvo.h:119 */
    return 1; /* base_not_linked */
}

/* ---- SH ambient / cloud shadow on objects (E-6) — stub. ----------- */
/* The raise helper is computed for real (it is pure); every session
 * call fails honestly (rc 1). The fills are the only safe ones: black
 * scene + sun ambient (no light), the viewer's FIXED moonAmbient
 * (0.00825, 0.00825, 0.015 — a constant, echoed like the E-1 3.0f
 * default), cloudShadow 0, sun_up 0 — a caller that ignores the
 * return code still lights nothing, but callers must check rc;
 * these are NOT live values. The raise NEVER reaches the scene
 * ambient fill: that was the s225 error, and the stub must not
 * repeat it. */

float lp_env_sun_ambient_raise(float ambient, float cloud_shadow) {
    return ambient + (1.0f - ambient) * cloud_shadow * 0.5f;
}

int lp_env_ambient_state(LpEnvAmbientState* out) {
    if (out != nullptr) {
        out->scene_ambient[0] = 0.0f;
        out->scene_ambient[1] = 0.0f;
        out->scene_ambient[2] = 0.0f;
        out->sun_ambient[0] = 0.0f;
        out->sun_ambient[1] = 0.0f;
        out->sun_ambient[2] = 0.0f;
        out->moon_ambient[0] = 0.00825f; /* fixed mMoonAmbient */
        out->moon_ambient[1] = 0.00825f;
        out->moon_ambient[2] = 0.015f;
        out->cloud_shadow = 0.0f;
        out->sun_up = 0;
    }
    return 1; /* base_not_linked */
}

int lp_env_scene_ambient(float rgb[3]) {
    if (rgb != nullptr) {
        rgb[0] = rgb[1] = rgb[2] = 0.0f; /* black — no live ambient */
    }
    return 1; /* base_not_linked */
}

int lp_env_water_ambient(float rgb[3]) {
    if (rgb != nullptr) {
        rgb[0] = rgb[1] = rgb[2] = 0.0f; /* black — no live ambient */
    }
    return 1; /* base_not_linked */
}

int lp_env_sun_ambient(float rgb[3]) {
    if (rgb != nullptr) {
        rgb[0] = rgb[1] = rgb[2] = 0.0f; /* black — no live ambient */
    }
    return 1; /* base_not_linked */
}

/* ---- Analytic amblit term (E-6 remainder) — stub. ----------------- */
/* Every function here is PURE and is computed for real, exactly
 * like lp_env_sun_ambient_raise — there is no session to fail
 * against, so there is no base_not_linked return. The harness
 * pins the trunk's AmblitTest vectors at 1e-12 (double; float
 * cannot carry them). NULL array arguments are ignored silently
 * (no crash, no output). */

double lp_amblit_srgb_to_linear(double c) {
    if (c <= 0.04045) return c / 12.92;
    return std::pow((c + 0.055) / 1.055, 2.4);
}

void lp_amblit_tmp_ambient(const double ambient[3],
                           double cloud_shadow, double out[3]) {
    if (ambient == nullptr || out == nullptr) return;
    for (int i = 0; i < 3; i++)
        out[i] = ambient[i] + (1.0 - ambient[i]) * cloud_shadow * 0.5;
}

void lp_amblit_raw(const double tmp_ambient[3], double out[3]) {
    if (tmp_ambient == nullptr || out == nullptr) return;
    for (int i = 0; i < 3; i++)
        out[i] = std::pow(tmp_ambient[i], LP_AMBLIT_EXPONENT) *
                 LP_AMBLIT_SCALE;
}

double lp_amblit_ambient_lighting_factor(const double normal[3],
                                         const double light_dir[3]) {
    if (normal == nullptr || light_dir == nullptr) return 1.0;
    double dot = std::fabs(normal[0] * light_dir[0] +
                           normal[1] * light_dir[1] +
                           normal[2] * light_dir[2]);
    if (dot > 1.0) dot = 1.0;
    const double a = dot * 0.5;
    return 1.0 - a * a;
}

double lp_amblit_grey_per_frame(const double ambient[3],
                                double cloud_shadow,
                                double sky_ambient_scale) {
    if (ambient == nullptr) return 0.0;
    double tmp[3];
    double raw[3];
    lp_amblit_tmp_ambient(ambient, cloud_shadow, tmp);
    lp_amblit_raw(tmp, raw);
    const double lum = LP_AMBLIT_LUMINANCE_R *
                           lp_amblit_srgb_to_linear(raw[0]) +
                       LP_AMBLIT_LUMINANCE_G *
                           lp_amblit_srgb_to_linear(raw[1]) +
                       LP_AMBLIT_LUMINANCE_B *
                           lp_amblit_srgb_to_linear(raw[2]);
    return lum * sky_ambient_scale;
}

void lp_amblit_classic_per_frame(const double ambient[3],
                                 double cloud_shadow,
                                 double sky_ambient_scale,
                                 double out[3]) {
    if (ambient == nullptr || out == nullptr) return;
    double tmp[3];
    double raw[3];
    lp_amblit_tmp_ambient(ambient, cloud_shadow, tmp);
    lp_amblit_raw(tmp, raw);
    for (int i = 0; i < 3; i++) out[i] = raw[i] * sky_ambient_scale;
}

LpProbeMixWeights lp_amblit_probe_mix_weights(double probe_scale) {
    double w_mix = probe_scale;
    if (w_mix < 0.0) w_mix = 0.0;
    if (w_mix > 1.0) w_mix = 1.0;
    LpProbeMixWeights w;
    w.amblit_weight = 1.0 - w_mix;
    w.probe_weight = w_mix * probe_scale;
    return w;
}

void lp_amblit_mix(const double amblit[3], const double probe[3],
                   double probe_scale, double out[3]) {
    if (amblit == nullptr || probe == nullptr || out == nullptr)
        return;
    const LpProbeMixWeights w =
        lp_amblit_probe_mix_weights(probe_scale);
    for (int i = 0; i < 3; i++)
        out[i] = w.amblit_weight * amblit[i] +
                 w.probe_weight * probe[i];
}

double lp_amblit_probe_scale_for_asset(int has_asset_value,
                                      double asset_value) {
    if (!has_asset_value)
        return LP_AMBLIT_PROBE_AMBIANCE_AUTO_ADJUST;
    return asset_value;
}

LpAmblitBind lp_amblit_resolve_bind(const double ambient[3],
                                    double cloud_shadow,
                                    double probe_scale) {
    LpAmblitBind bind;
    bind.grey = lp_amblit_grey_per_frame(
        ambient, cloud_shadow, LP_AMBLIT_SKY_AMBIENT_SCALE);
    const LpProbeMixWeights w =
        lp_amblit_probe_mix_weights(probe_scale);
    bind.amblit_weight = w.amblit_weight;
    bind.probe_weight = w.probe_weight;
    return bind;
}

/* ---- Amblit material wiring (E-6 remainder, session 262) — stub. - */
/* The three pure helpers are computed for real, exactly like the
 * cycle-57 resolver (DynamicSH.iblIntensity + fingerprint +
 * the fragment-term arithmetic); the four session verbs fail
 * honestly with rc 1 (base_not_linked). The clamp order in
 * lp_dynamic_sh_ibl_intensity mirrors the trunk exactly: the
 * Lumiya base is clamped to [0.05, 4.0] FIRST, then multiplied
 * by the probe weight (double, narrowed to float like the
 * trunk's .toFloat()), then clamped to [0, 4.0] — so at s = 0
 * the result is 0.0 (the old 0.05 floor is gone from the
 * RESULT), and at s < 0 the result is -0.0 (0.0 * a negative
 * scale), which compares equal to 0.0 under ==. The quantize
 * rule in the fingerprint is Kotlin Math.round(float) —
 * floor(x + 0.5) — applied in float arithmetic. */

float lp_dynamic_sh_ibl_intensity(const float ambient[3],
                                  double probe_scale) {
    if (ambient == nullptr) return 0.0f;
    /* Float arithmetic, like the trunk's FloatArray path — the
     * luminance weights here are float literals, NOT the double
     * LP_AMBLIT_LUMINANCE_* constants (those belong to the
     * double grey path). */
    const float lum = 0.2126f * ambient[0] +
                      0.7152f * ambient[1] +
                      0.0722f * ambient[2];
    float base = lum * LP_DYNAMIC_SH_IBL_INTENSITY_FACTOR;
    if (base < LP_DYNAMIC_SH_IBL_INTENSITY_MIN)
        base = LP_DYNAMIC_SH_IBL_INTENSITY_MIN;
    if (base > LP_DYNAMIC_SH_IBL_INTENSITY_MAX)
        base = LP_DYNAMIC_SH_IBL_INTENSITY_MAX;
    const float probe_weight = static_cast<float>(
        lp_amblit_probe_mix_weights(probe_scale).probe_weight);
    float intensity = base * probe_weight;
    if (intensity < 0.0f) intensity = 0.0f;
    if (intensity > LP_DYNAMIC_SH_IBL_INTENSITY_MAX)
        intensity = LP_DYNAMIC_SH_IBL_INTENSITY_MAX;
    return intensity;
}

namespace {

/* Kotlin Math.round(float): (int) floor(x + 0.5f), in float
 * arithmetic. The trunk's DynamicSH.quantize. */
int64_t dynamic_sh_quantize(float value, float step) {
    if (step <= 0.0f) return 0;
    return static_cast<int64_t>(
        std::floor(value / step + 0.5f));
}

} /* namespace */

int64_t lp_dynamic_sh_fingerprint(const float sh[27],
                                  float intensity) {
    if (sh == nullptr) return 0;
    int64_t fp = 17;
    for (int i = 0; i < LP_DYNAMIC_SH_COEFFS; i++)
        fp = fp * 31 + dynamic_sh_quantize(
                         sh[i], LP_DYNAMIC_SH_FINGERPRINT_QUANTUM);
    fp = fp * 31 + dynamic_sh_quantize(
                     intensity,
                     LP_DYNAMIC_SH_INTENSITY_FINGERPRINT_QUANTUM);
    return fp;
}

void lp_amblit_fragment_term(const double base_color[3],
                             double grey,
                             const double normal[3],
                             const double light_dir[3],
                             double weight,
                             double out[3]) {
    if (base_color == nullptr || normal == nullptr ||
        light_dir == nullptr || out == nullptr)
        return;
    const double factor =
        lp_amblit_ambient_lighting_factor(normal, light_dir);
    for (int i = 0; i < 3; i++)
        out[i] = grey * factor * weight * base_color[i] /
                 3.141592653589793;
}

int lp_env_sky_probe_scale(double* out) {
    (void)out;
    return 1; /* base_not_linked */
}

int lp_materials_reamblit(double grey,
                          const double light_dir[3],
                          double weight) {
    (void)grey;
    (void)light_dir;
    (void)weight;
    return 1; /* base_not_linked */
}

int lp_env_indirect_light_update(const float sh[27],
                                 const float ambient[3],
                                 double probe_scale,
                                 int* rebuilt) {
    (void)sh;
    (void)ambient;
    (void)probe_scale;
    (void)rebuilt;
    return 1; /* base_not_linked */
}

int lp_env_reflections_update(const float sh[27],
                              const float ambient[3],
                              double probe_scale,
                              int* rebuilt) {
    (void)sh;
    (void)ambient;
    (void)probe_scale;
    (void)rebuilt;
    return 1; /* base_not_linked */
}

/* ---- Live material editor (Phase 4, design §6) — stub. ------------- */
/* The pure helpers are computed for real, exactly like the
 * trunk's MaterialEditor.kt (resolveEditorState / applyEdit /
 * buildOverrideDocument / alphaFromTransparency /
 * transparencyFromAlpha + ResolvedPbr.resolve); the single
 * session verb lp_commit_face_material_edit fails honestly
 * with rc 1 (base_not_linked). Clamp order mirrors the trunk:
 * factors and alpha are clamped with Kotlin coerceIn
 * semantics ([0,1] / [0,100] for the spinner); a texture
 * edit with has_texture_id == 0 clears the slot; the
 * BASE_COLOR dirty bit is shared by the RGB edit and the
 * transparency edit (the viewer has no D_TRANSPARENCY
 * bit). The resolve merge is per field — override, then
 * base, then the sDefault — with transforms carried through
 * from base + override, never edited. */

namespace {

/* Kotlin coerceIn for floats, exactly as the trunk uses it. */
float material_clamp(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

/* The nil UUID as text, for the resolve no-material rule. */
int material_id_is_nil(const char* id) {
    return id == nullptr || id[0] == '\0' ||
           std::strcmp(id, LP_MATERIAL_NIL_UUID) == 0;
}

void material_copy_texture(char dst[37], const char* src) {
    if (src == nullptr || src[0] == '\0') {
        dst[0] = '\0';
        return;
    }
    std::strncpy(dst, src, 36);
    dst[36] = '\0';
}

} /* namespace */

void lp_gltf_material_defaults(LpGltfMaterial* out) {
    if (out == nullptr) return;
    out->base_color[0] = 1.0f;
    out->base_color[1] = 1.0f;
    out->base_color[2] = 1.0f;
    out->base_color[3] = 1.0f;
    out->metallic_factor = 1.0f;
    out->roughness_factor = 1.0f;
    out->emissive[0] = 0.0f;
    out->emissive[1] = 0.0f;
    out->emissive[2] = 0.0f;
    out->alpha_mode = LP_MATERIAL_ALPHA_OPAQUE;
    out->alpha_cutoff = 0.5f;
    out->double_sided = 0;
    for (int i = 0; i < 4; i++) {
        out->textures[i][0] = '\0';
        out->has_texture[i] = 0;
        out->transforms[i].offset_u = 0.0f;
        out->transforms[i].offset_v = 0.0f;
        out->transforms[i].scale_u = 1.0f;
        out->transforms[i].scale_v = 1.0f;
        out->transforms[i].rotation = 0.0f;
        out->has_transform[i] = 0;
    }
}

float lp_material_alpha_from_transparency(float percent) {
    const float p = material_clamp(percent, 0.0f, 100.0f);
    return material_clamp(1.0f - p / 100.0f, 0.0f, 1.0f);
}

float lp_material_transparency_from_alpha(float alpha) {
    return (1.0f - material_clamp(alpha, 0.0f, 1.0f)) * 100.0f;
}

int lp_material_editor_resolve(const LpGltfMaterial* base,
                               const LpMaterialOverride* override,
                               const char* material_id,
                               LpMaterialEditorState* out) {
    if (out == nullptr) return 1;
    lp_gltf_material_defaults(&out->material);
    out->base_material_id[0] = '\0';
    out->has_override = 0;
    out->dirty_mask = 0;
    out->editable = 0;
    out->has_unsaved_changes = 0;
    out->transparency = 100.0f;
    if (material_id_is_nil(material_id)) {
        out->face_state = LP_MATERIAL_FACE_NO_MATERIAL;
        return 0;
    }
    if (std::strcmp(material_id, LP_BLANK_MATERIAL_ASSET_ID) == 0) {
        out->face_state = LP_MATERIAL_FACE_BLANK;
        material_copy_texture(out->base_material_id, material_id);
        return 0;
    }
    /* Merged resolve, per field: override -> base -> sDefault.
     * Factors clamp to [0,1] (setFromModel clamps; the trunk's
     * resolve clamps too). Textures and transforms start from
     * the base and are overwritten slot by slot by the
     * override; the override never clears a slot. */
    LpGltfMaterial merged;
    lp_gltf_material_defaults(&merged);
    if (base != nullptr) {
        for (int i = 0; i < 4; i++) merged.base_color[i] = base->base_color[i];
        merged.metallic_factor = base->metallic_factor;
        merged.roughness_factor = base->roughness_factor;
        for (int i = 0; i < 3; i++) merged.emissive[i] = base->emissive[i];
        merged.alpha_mode = base->alpha_mode;
        merged.alpha_cutoff = base->alpha_cutoff;
        merged.double_sided = base->double_sided;
        for (int s = 0; s < 4; s++) {
            if (base->has_texture[s]) {
                material_copy_texture(merged.textures[s],
                                      base->textures[s]);
                merged.has_texture[s] = 1;
            }
            if (base->has_transform[s]) {
                merged.transforms[s] = base->transforms[s];
                merged.has_transform[s] = 1;
            }
        }
    }
    if (override != nullptr) {
        if (override->has_base_color)
            for (int i = 0; i < 4; i++)
                merged.base_color[i] = override->base_color[i];
        if (override->has_emissive)
            for (int i = 0; i < 3; i++)
                merged.emissive[i] = override->emissive[i];
        if (override->has_metallic_factor)
            merged.metallic_factor = override->metallic_factor;
        if (override->has_roughness_factor)
            merged.roughness_factor = override->roughness_factor;
        if (override->has_alpha_mode)
            merged.alpha_mode = override->alpha_mode;
        if (override->has_alpha_cutoff)
            merged.alpha_cutoff = override->alpha_cutoff;
        if (override->has_double_sided)
            merged.double_sided = override->double_sided;
        for (int s = 0; s < 4; s++) {
            if (override->has_texture[s]) {
                material_copy_texture(merged.textures[s],
                                      override->textures[s]);
                merged.has_texture[s] = 1;
            }
            if (override->has_transform[s]) {
                merged.transforms[s] = override->transforms[s];
                merged.has_transform[s] = 1;
            }
        }
    }
    merged.metallic_factor =
        material_clamp(merged.metallic_factor, 0.0f, 1.0f);
    merged.roughness_factor =
        material_clamp(merged.roughness_factor, 0.0f, 1.0f);
    merged.alpha_cutoff =
        material_clamp(merged.alpha_cutoff, 0.0f, 1.0f);
    out->material = merged;
    out->face_state = (override != nullptr)
                          ? LP_MATERIAL_FACE_OVERRIDE
                          : LP_MATERIAL_FACE_BASE_ONLY;
    material_copy_texture(out->base_material_id, material_id);
    out->has_override = (override != nullptr) ? 1 : 0;
    out->editable = 1;
    out->transparency = lp_material_transparency_from_alpha(
        merged.base_color[3]);
    return 0;
}

int lp_material_editor_apply_edit(const LpMaterialEditorState* state,
                                  const LpMaterialEdit* edit,
                                  LpMaterialEditorState* out) {
    if (state == nullptr || edit == nullptr || out == nullptr)
        return 1;
    *out = *state;
    if (!state->editable) return 0;
    LpGltfMaterial& m = out->material;
    switch (edit->field) {
        case LP_MATERIAL_FIELD_BASE_COLOR:
            if (edit->use_percent) {
                /* Transparency edit: baseColorFactor[3] only,
                 * same dirty bit as the RGB edit (the viewer
                 * has no D_TRANSPARENCY bit). */
                m.base_color[3] =
                    lp_material_alpha_from_transparency(
                        edit->percent);
            } else {
                for (int i = 0; i < 3; i++)
                    m.base_color[i] =
                        material_clamp(edit->rgb[i], 0.0f, 1.0f);
            }
            break;
        case LP_MATERIAL_FIELD_BASE_COLOR_TEXTURE:
            /* Texture edit: has_texture_id == 0 clears the slot. */
            if (edit->has_texture_id) {
                material_copy_texture(
                    m.textures[LP_MATERIAL_TEX_BASE_COLOR],
                    edit->texture_id);
                m.has_texture[LP_MATERIAL_TEX_BASE_COLOR] = 1;
            } else {
                m.textures[LP_MATERIAL_TEX_BASE_COLOR][0] = '\0';
                m.has_texture[LP_MATERIAL_TEX_BASE_COLOR] = 0;
            }
            break;
        case LP_MATERIAL_FIELD_METALLIC_FACTOR:
            m.metallic_factor =
                material_clamp(edit->factor, 0.0f, 1.0f);
            break;
        case LP_MATERIAL_FIELD_ROUGHNESS_FACTOR:
            m.roughness_factor =
                material_clamp(edit->factor, 0.0f, 1.0f);
            break;
        case LP_MATERIAL_FIELD_METALLIC_ROUGHNESS_TEXTURE:
            if (edit->has_texture_id) {
                material_copy_texture(
                    m.textures[LP_MATERIAL_TEX_METALLIC_ROUGHNESS],
                    edit->texture_id);
                m.has_texture[LP_MATERIAL_TEX_METALLIC_ROUGHNESS] = 1;
            } else {
                m.textures[LP_MATERIAL_TEX_METALLIC_ROUGHNESS][0] = '\0';
                m.has_texture[LP_MATERIAL_TEX_METALLIC_ROUGHNESS] = 0;
            }
            break;
        case LP_MATERIAL_FIELD_EMISSIVE_COLOR:
            for (int i = 0; i < 3; i++)
                m.emissive[i] =
                    material_clamp(edit->rgb[i], 0.0f, 1.0f);
            break;
        case LP_MATERIAL_FIELD_EMISSIVE_TEXTURE:
            if (edit->has_texture_id) {
                material_copy_texture(
                    m.textures[LP_MATERIAL_TEX_EMISSIVE],
                    edit->texture_id);
                m.has_texture[LP_MATERIAL_TEX_EMISSIVE] = 1;
            } else {
                m.textures[LP_MATERIAL_TEX_EMISSIVE][0] = '\0';
                m.has_texture[LP_MATERIAL_TEX_EMISSIVE] = 0;
            }
            break;
        case LP_MATERIAL_FIELD_NORMAL_TEXTURE:
            if (edit->has_texture_id) {
                material_copy_texture(
                    m.textures[LP_MATERIAL_TEX_NORMAL],
                    edit->texture_id);
                m.has_texture[LP_MATERIAL_TEX_NORMAL] = 1;
            } else {
                m.textures[LP_MATERIAL_TEX_NORMAL][0] = '\0';
                m.has_texture[LP_MATERIAL_TEX_NORMAL] = 0;
            }
            break;
        case LP_MATERIAL_FIELD_DOUBLE_SIDED:
            m.double_sided = edit->boolean_value ? 1 : 0;
            break;
        case LP_MATERIAL_FIELD_ALPHA_MODE:
            m.alpha_mode = edit->alpha_mode;
            break;
        case LP_MATERIAL_FIELD_ALPHA_CUTOFF:
            m.alpha_cutoff =
                material_clamp(edit->factor, 0.0f, 1.0f);
            break;
        default:
            return 0;
    }
    out->dirty_mask |= (1u << edit->field);
    out->has_unsaved_changes = 1;
    out->transparency = lp_material_transparency_from_alpha(
        m.base_color[3]);
    return 0;
}

int lp_material_editor_build_override_document(
    const LpMaterialEditorState* state,
    LpGltfMaterial* out) {
    if (state == nullptr || out == nullptr) return -1;
    if (!state->editable || state->dirty_mask == 0) return 0;
    *out = state->material;
    return 1;
}

int lp_material_editor_dirty_has(uint32_t dirty_mask,
                                 LpMaterialEditorField field) {
    if (field < 0 || field >= LP_MATERIAL_EDITOR_FIELD_COUNT)
        return 0;
    return (dirty_mask & (1u << field)) != 0 ? 1 : 0;
}

int lp_commit_face_material_edit(const char* object_id,
                                 int side,
                                 const LpGltfMaterial* material) {
    (void)object_id;
    (void)side;
    (void)material;
    return 1; /* base_not_linked */
}

/* ---- Lua scripting / automation (U-59) — stub. ------------------ */
/* Every call fails honestly. The settings fill is the core's own
 * viewer defaults (MacroSettings.DEFAULT: automation.macro, /lua,
 * LSL OFF, /lua, 1000 steps) and the run-result fill is FAILED
 * with a base_not_linked error — the stub echoes defaults, never
 * the caller's values, so no caller can mistake it for the core.
 * The LSL run is refused in the same shape the core refuses it
 * while the channel is OFF, for the same reason (the channel is
 * OFF by default); the stub proves the shape, not the refusal. */

int lp_macro_get_settings(LpMacroSettings* out) {
    if (out != nullptr) {
        std::strncpy(out->automation_script_name, "automation.macro",
                     sizeof(out->automation_script_name) - 1);
        out->automation_script_name[sizeof(out->automation_script_name) - 1] = '\0';
        std::strncpy(out->command_prefix, "/lua",
                     sizeof(out->command_prefix) - 1);
        out->command_prefix[sizeof(out->command_prefix) - 1] = '\0';
        out->accept_lsl_commands = 0; /* OFF by default */
        std::strncpy(out->lsl_command_prefix, "/lua",
                     sizeof(out->lsl_command_prefix) - 1);
        out->lsl_command_prefix[sizeof(out->lsl_command_prefix) - 1] = '\0';
        out->max_steps_per_run = 1000;
    }
    return 1; /* base_not_linked */
}

int lp_macro_set_settings(const LpMacroSettings* settings) {
    (void)settings;
    return 1; /* base_not_linked */
}

static void fill_failed_run(LpMacroRunResult* out) {
    if (out == nullptr) return;
    out->outcome = LP_MACRO_FAILED;
    out->steps_used = 0;
    out->error_kind = LP_MACRO_DENIED;
    out->error_line = 0;
    const char* msg = "linkpoint-base shared library not linked (stub)";
    std::strncpy(out->error_text, msg, sizeof(out->error_text) - 1);
    out->error_text[sizeof(out->error_text) - 1] = '\0';
    out->log[0] = '\0';
}

int lp_macro_run_text(const char* text, LpMacroSource source,
                      LpMacroRunResult* out) {
    (void)text;
    (void)source;
    fill_failed_run(out);
    return 1; /* base_not_linked */
}

int lp_macro_run_command(const char* line, LpMacroSource source,
                         LpMacroRunResult* out) {
    (void)line;
    (void)source;
    fill_failed_run(out);
    return 1; /* base_not_linked */
}

int lp_macro_callback_count(void) {
    return -1; /* unknown / base not linked */
}

int lp_macro_clear_callbacks(void) {
    return 1; /* base_not_linked */
}

int lp_macro_lsl_accepted(void) {
    return -1; /* unknown / base not linked */
}

int lp_macro_step_budget(void) {
    return -1; /* unknown / base not linked */
}

int lp_macro_enforcement_state(void) {
    return -1; /* unknown / base not linked */
}

/* ---- Punctual (local) lights (E-3, design §6) — stub. ----------- */
/* Every call fails honestly. The decode fills are the viewer's
 * LLLightParams / LLLightImageParams CONSTRUCTOR defaults (white,
 * intensity 1, radius 10, falloff 0.75, cutoff 0; zero UUID,
 * fov pi/2, focus 0, ambiance 0) — never the caller's wire
 * values — so no caller can mistake the stub for the core.
 * The stub does NOT clamp: clamping happens on receipt in the
 * real decode (unpack routes every scalar through its setter),
 * and the harness proves the shape, not the clamp. The select
 * stub writes no lights and reports out_count 0. */

int lp_light_decode_params(const uint8_t* data, size_t len,
                           LpLightParams* out) {
    (void)data;
    (void)len;
    if (out != nullptr) {
        out->color_r = 1.0f;
        out->color_g = 1.0f;
        out->color_b = 1.0f;
        out->intensity = 1.0f;
        out->radius = 10.0f;   /* ctor default, NOT the 5.0 build default */
        out->falloff = 0.75f;  /* ctor default, NOT the 1.0 build default */
        out->cutoff = 0.0f;
    }
    return 1; /* base_not_linked */
}

int lp_light_image_decode_params(const uint8_t* data, size_t len,
                                 LpLightImageParams* out) {
    (void)data;
    (void)len;
    if (out != nullptr) {
        out->texture[0] = '\0'; /* no projection texture */
        out->fov = 1.57079632679f; /* pi/2 — ctor default */
        out->focus = 0.0f;
        out->ambiance = 0.0f;
    }
    return 1; /* base_not_linked */
}

int lp_light_is_light(const char* object_id) {
    (void)object_id;
    return -1; /* unknown / base not linked */
}

int lp_light_is_spotlight(const char* object_id) {
    (void)object_id;
    return -1; /* unknown / base not linked */
}

int lp_nearby_lights_select(const LpLightCandidate* candidates,
                            int32_t count,
                            const float camera_xyz[3],
                            float far_clip,
                            int32_t deferred,
                            int32_t local_light_count,
                            LpNearbyLight* out,
                            int32_t out_capacity,
                            int32_t* out_count) {
    (void)candidates;
    (void)count;
    (void)camera_xyz;
    (void)far_clip;
    (void)deferred;
    (void)local_light_count;
    (void)out;
    (void)out_capacity;
    if (out_count != nullptr) *out_count = 0;
    return 1; /* base_not_linked */
}

/* ---- Punctual-light fade hysteresis (E-3, LIGHT_FADE_TIME) — stub. - */
/* Every stateful call fails honestly: create returns NULL (no
 * fade set exists until the base exports the surface), update /
 * tick / nearby return 1, count returns -1, fade_for returns 1
 * without filling. reset / forget / destroy are no-ops on NULL.
 * The ONE exception is lp_light_fade_visibility: it is pure
 * math (no base state), so the stub computes it — the same
 * standing as the camera presets, which are pinned contract
 * constants that pass against the stub by design. A caller that
 * mistakes the stub's visibility numbers for a live fade is
 * still wrong about every light: no set exists, so no light
 * ever reaches the renderer through this surface. */

LpLightFadeSet* lp_light_fade_create(void) {
    return nullptr; /* base_not_linked: no fade set */
}

void lp_light_fade_destroy(LpLightFadeSet* set) {
    (void)set; /* no-op on NULL */
}

void lp_light_fade_reset(LpLightFadeSet* set) {
    (void)set; /* no-op on NULL */
}

void lp_light_fade_forget(LpLightFadeSet* set, int64_t local_id) {
    (void)set;
    (void)local_id; /* no-op on NULL */
}

int lp_light_fade_count(const LpLightFadeSet* set) {
    (void)set;
    return -1; /* unknown / base not linked */
}

int lp_light_fade_for(const LpLightFadeSet* set, int64_t local_id,
                      LpLightFadeEntry* entry_out) {
    (void)set;
    (void)local_id;
    (void)entry_out;
    return 1; /* base_not_linked: no fade stored */
}

float lp_light_fade_visibility(float fade) {
    /* Pure setupHWLights formula — computed here, no base state.
     * fade >= 0.2 is fully visible; fade <= -0.2 is fully out. */
    float v;
    if (fade >= LP_LIGHT_FADE_TIME) return 1.0f;
    if (fade <= -LP_LIGHT_FADE_TIME) return 0.0f;
    if (fade >= 0.0f) v = fade / LP_LIGHT_FADE_TIME;
    else v = 1.0f + fade / LP_LIGHT_FADE_TIME;
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    return v;
}

int lp_light_fade_update(LpLightFadeSet* set,
                         const LpLightCandidate* candidates,
                         int32_t count,
                         const float camera_xyz[3],
                         float far_clip,
                         int32_t deferred,
                         int32_t local_light_count) {
    (void)set;
    (void)candidates;
    (void)count;
    (void)camera_xyz;
    (void)far_clip;
    (void)deferred;
    (void)local_light_count;
    return 1; /* base_not_linked */
}

int lp_light_fade_tick(LpLightFadeSet* set,
                       float frame_interval,
                       LpFadedNearbyLight* out,
                       int32_t out_capacity,
                       int32_t* out_count) {
    (void)set;
    (void)frame_interval;
    (void)out;
    (void)out_capacity;
    if (out_count != nullptr) *out_count = 0;
    return 1; /* base_not_linked */
}

int lp_light_fade_nearby(LpLightFadeSet* set,
                         const LpLightCandidate* candidates,
                         int32_t count,
                         const float camera_xyz[3],
                         float far_clip,
                         int32_t deferred,
                         float frame_interval,
                         int32_t local_light_count,
                         LpFadedNearbyLight* out,
                         int32_t out_capacity,
                         int32_t* out_count) {
    (void)set;
    (void)candidates;
    (void)count;
    (void)camera_xyz;
    (void)far_clip;
    (void)deferred;
    (void)frame_interval;
    (void)local_light_count;
    (void)out;
    (void)out_capacity;
    if (out_count != nullptr) *out_count = 0;
    return 1; /* base_not_linked */
}

/* ---- Voice gate (base 5569886f) — stub. ------------------------------ */
/* Every call fails honestly by returning the no-data value
 * LP_VOICE_UNKNOWN — never a caller value, never WebRtc. The
 * stub echoes "no features were fetched", which is the only safe
 * fill: a caller that ignores the (absent) link still shows
 * voice as unknown, never as available. The real .so must return
 * WebRtc for ANY non-null features map ("webrtc", "vivox", "",
 * "p2p", NULL type alike) and Unknown only when the features
 * fetch never answered. */

LpVoiceAvailability lp_voice_availability_from_features(
    int32_t features_present, const char* voice_server_type) {
    (void)features_present;
    (void)voice_server_type;
    return LP_VOICE_UNKNOWN; /* no data / base not linked */
}

/* ---- Text-only client mode (U-60) — stub. --------------------------- */
/* Every call fails honestly. Settings getters echo the viewer
 * defaults (no_asset_fetch=false) but return failure, so no caller
 * mistakes the stub for the real core; setters never store the
 * caller's values. Verb calls report "not sent"; landmark/gesture
 * queries report "unknown". The D60.4 gate state answers -1
 * (unknown), never 0 or 1 — the stub must not claim downloads are
 * gated (they are not; there is no base) nor that they flow. */

int lp_text_mode_get_settings(LpTextModeSettings* out) {
    if (out != nullptr) {
        out->no_asset_fetch = 0; /* viewer default: assets fetch */
    }
    return 1; /* base_not_linked */
}

int lp_text_mode_set_settings(const LpTextModeSettings* settings) {
    (void)settings;
    return 1; /* base_not_linked */
}

int lp_text_mode_no_asset_fetch(void) {
    return -1; /* unknown / base not linked */
}

int lp_touch_object(int64_t local_id, const LpGrabSurface* surface) {
    (void)local_id;
    (void)surface;
    return 1; /* base_not_linked */
}

int lp_grab_object(int64_t local_id, const float grab_offset[3],
                   const LpGrabSurface* surface) {
    (void)local_id;
    (void)grab_offset;
    (void)surface;
    return 1; /* base_not_linked */
}

int lp_move_grabbed_object(const char* object_id,
                           const float grab_offset_initial[3],
                           const float grab_position[3],
                           int64_t time_since_last_ms,
                           const LpGrabSurface* surface) {
    (void)object_id;
    (void)grab_offset_initial;
    (void)grab_position;
    (void)time_since_last_ms;
    (void)surface;
    return 1; /* base_not_linked */
}

int lp_release_grab(int64_t local_id, const LpGrabSurface* surface) {
    (void)local_id;
    (void)surface;
    return 1; /* base_not_linked */
}

int lp_landmarks_folder_id(char* buf, size_t buf_len) {
    (void)buf;
    (void)buf_len;
    return 1; /* unknown / base not linked */
}

int lp_create_landmark(const char* name, const char* description) {
    (void)name;
    (void)description;
    return -1; /* base not linked */
}

int lp_landmarks_count(void) {
    return -1; /* unknown / base not linked */
}

int lp_landmark_at(int32_t index, LpLandmark* out) {
    (void)index;
    (void)out;
    return 1; /* unknown / base not linked */
}

int lp_teleport_to_landmark(const char* landmark_id) {
    (void)landmark_id;
    return 1; /* base_not_linked */
}

int lp_start_animation(const char* anim_id) {
    (void)anim_id;
    return 1; /* base_not_linked */
}

int lp_stop_animation(const char* anim_id) {
    (void)anim_id;
    return 1; /* base_not_linked */
}

int lp_stop_all_animations(void) {
    return 1; /* base_not_linked */
}

int lp_play_gesture(const char* item_id) {
    (void)item_id;
    return -1; /* base not linked */
}

int lp_play_gesture_asset(const char* asset_id) {
    (void)asset_id;
    return -1; /* base not linked */
}

/* ---- GPU texture memory eviction (design §6) — stub: every call
 * fails honestly. The pure policy functions return -1 / failure
 * like every other stub surface; the real .so implements the
 * TextureEviction.kt policy (selectVictims oldest-first,
 * never-used-this-frame, exact mip-chain sum) and the
 * GpuTextures store (frame counter, lastUsed/bytes accounting,
 * evictFor on upload, textureCount/textureBytesUsed). */

int64_t lp_texture_eviction_gpu_bytes(const int64_t* level_sizes,
                                      int32_t level_count) {
    (void)level_sizes;
    (void)level_count;
    return -1; /* unknown / base not linked */
}

int64_t lp_texture_eviction_budget_for(int64_t vram_mb,
                                       int64_t max_vram_budget_mb) {
    (void)vram_mb;
    (void)max_vram_budget_mb;
    return -1; /* unknown / base not linked */
}

int64_t lp_texture_eviction_target_for(int64_t budget_mb) {
    (void)budget_mb;
    return -1; /* unknown / base not linked */
}

int32_t lp_texture_eviction_select_victims(
    const LpTextureEntry* entries, int32_t entry_count,
    int64_t incoming_bytes, int64_t budget_bytes,
    const char* const* used_this_frame, int32_t used_count,
    char (*victims_out)[37], int32_t victims_capacity,
    int32_t* out_count) {
    (void)entries;
    (void)entry_count;
    (void)incoming_bytes;
    (void)budget_bytes;
    (void)used_this_frame;
    (void)used_count;
    (void)victims_out;
    (void)victims_capacity;
    if (out_count != nullptr) *out_count = 0;
    return 1; /* base_not_linked */
}

int64_t lp_texture_eviction_begin_frame(void) {
    return -1; /* unknown / base not linked */
}

int lp_texture_eviction_note_upload(const char* texture_id,
                                    int64_t bytes) {
    (void)texture_id;
    (void)bytes;
    return 1; /* base_not_linked */
}

int lp_texture_eviction_mark_used(const char* texture_id) {
    (void)texture_id;
    return 1; /* base_not_linked */
}

int lp_texture_eviction_evict_for_upload(int64_t incoming_bytes) {
    (void)incoming_bytes;
    return -1; /* base_not_linked */
}

int lp_texture_count(void) {
    return -1; /* unknown / base not linked */
}

int64_t lp_texture_bytes_used(void) {
    return -1; /* unknown / base not linked */
}

/* ---- Camera presets + LEAP-style camera API (U-61) — stub. ---- */
/* Every call fails honestly (rc 1 / -1) EXCEPT
 * lp_camera_builtin_preset: the six preset values are pinned
 * constants of the contract itself (viewer preset files at
 * cf586871 + Penny Patton table), so the stub answers them
 * from the same table the header documents — the values live
 * in the contract, not in the base. Everything else (resolve,
 * settings, apply/save/delete/reset, state, LEAP read-out)
 * lives in core and fails honestly until the export lands. */

int lp_camera_builtin_preset(int32_t index, LpCameraPreset* out) {
    static const LpCameraPreset kPresets[LP_CAMERA_PRESET_COUNT] = {
        {"Front View", {2.2f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f},
         LP_CAMERA_DEFAULT_FOV_RADIANS, 1.0f,
         LP_CAMERA_DEFAULT_ZOOM_FRACTION},
        {"Rear View", {-3.0f, 0.0f, 0.75f}, {1.0f, 0.0f, 1.0f},
         LP_CAMERA_DEFAULT_FOV_RADIANS, 1.0f,
         LP_CAMERA_DEFAULT_ZOOM_FRACTION},
        {"Side View", {-1.0f, 0.7f, 0.5f}, {1.5f, 0.7f, 1.0f},
         LP_CAMERA_DEFAULT_FOV_RADIANS, 1.0f,
         LP_CAMERA_DEFAULT_ZOOM_FRACTION},
        {"Over the Shoulder — Left", {-2.0f, 0.4f, -0.2f},
         {0.9f, 0.7f, 0.2f}, LP_CAMERA_DEFAULT_FOV_RADIANS, 1.5f,
         LP_CAMERA_DEFAULT_ZOOM_FRACTION},
        {"Over the Shoulder — Centre", {-2.0f, 0.0f, -0.2f},
         {0.9f, 0.0f, 0.2f}, LP_CAMERA_DEFAULT_FOV_RADIANS, 1.5f,
         LP_CAMERA_DEFAULT_ZOOM_FRACTION},
        {"Over the Shoulder — Right", {-2.0f, -0.4f, -0.2f},
         {0.9f, -0.7f, 0.2f}, LP_CAMERA_DEFAULT_FOV_RADIANS, 1.5f,
         LP_CAMERA_DEFAULT_ZOOM_FRACTION},
    };
    if (out == nullptr || index < 0 || index >= LP_CAMERA_PRESET_COUNT) {
        return 1;
    }
    *out = kPresets[index];
    return 0;
}

int lp_camera_preset_resolve(const LpCameraPreset* preset,
                             const float avatar_xyz[3],
                             const float avatar_rotation[4],
                             LpCameraState* out) {
    (void)preset;
    (void)avatar_xyz;
    (void)avatar_rotation;
    if (out != nullptr) {
        out->position[0] = out->position[1] = out->position[2] = 0.0f;
        out->rotation[0] = out->rotation[1] = out->rotation[2] = 0.0f;
        out->rotation[3] = 1.0f;
        out->focus[0] = out->focus[1] = out->focus[2] = 0.0f;
        out->fov_radians = LP_CAMERA_DEFAULT_FOV_RADIANS;
        out->mode = LP_CAMERA_THIRD_PERSON;
    }
    return 1; /* base_not_linked */
}

int lp_camera_get_settings(LpCameraPresetSettings* out) {
    /* No base linked: report the defaults the shell would have
     * received, but return failure so no caller mistakes the
     * stub for the real core. */
    if (out != nullptr) {
        std::strncpy(out->active_name, LP_CAMERA_DEFAULT_ACTIVE_NAME,
                     sizeof(out->active_name) - 1);
        out->active_name[sizeof(out->active_name) - 1] = '\0';
        out->custom_count = 0;
    }
    return 1; /* base_not_linked */
}

int lp_camera_set_settings(const LpCameraPresetSettings* settings) {
    (void)settings;
    return 1; /* base_not_linked */
}

int lp_camera_settings_text(char* out, size_t out_len) {
    (void)out;
    (void)out_len;
    return 1; /* base_not_linked */
}

int lp_camera_load_settings_text(const char* text) {
    (void)text;
    return 1; /* base_not_linked */
}

int lp_camera_apply_preset(const char* name) {
    (void)name;
    return -1; /* base_not_linked */
}

int lp_camera_save_preset(const LpCameraPreset* preset) {
    (void)preset;
    return -1; /* base_not_linked */
}

int lp_camera_delete_preset(const char* name) {
    (void)name;
    return -1; /* base_not_linked */
}

int lp_camera_reset_presets(void) {
    return 1; /* base_not_linked */
}

int lp_camera_get_state(LpCameraState* out) {
    if (out != nullptr) {
        out->position[0] = out->position[1] = out->position[2] = 0.0f;
        out->rotation[0] = out->rotation[1] = out->rotation[2] = 0.0f;
        out->rotation[3] = 1.0f;
        out->focus[0] = out->focus[1] = out->focus[2] = 0.0f;
        out->fov_radians = LP_CAMERA_DEFAULT_FOV_RADIANS;
        out->mode = LP_CAMERA_THIRD_PERSON;
    }
    return 1; /* base_not_linked */
}

int lp_camera_update_state(const LpCameraState* state) {
    (void)state;
    return 1; /* base_not_linked */
}

int lp_camera_get_camera(LpCameraGetCameraReply* out) {
    if (out != nullptr) {
        out->position[0] = out->position[1] = out->position[2] = 0.0f;
        out->rotation[0] = out->rotation[1] = out->rotation[2] = 0.0f;
        out->rotation[3] = 1.0f;
        out->fov_radians = LP_CAMERA_DEFAULT_FOV_RADIANS;
        out->focus_position[0] = out->focus_position[1] =
            out->focus_position[2] = 0.0f;
    }
    return 1; /* base_not_linked */
}

int lp_camera_dispatch_leap(const char* api, const char* op,
                            LpCameraGetCameraReply* out) {
    (void)api;
    (void)op;
    if (out != nullptr) {
        out->position[0] = out->position[1] = out->position[2] = 0.0f;
        out->rotation[0] = out->rotation[1] = out->rotation[2] = 0.0f;
        out->rotation[3] = 1.0f;
        out->fov_radians = LP_CAMERA_DEFAULT_FOV_RADIANS;
        out->focus_position[0] = out->focus_position[1] =
            out->focus_position[2] = 0.0f;
    }
    return -1; /* base_not_linked */
}

/* ---- Camera floater + FoV slider (U-61 shell follow-up) — stub. ---- */
/* Every call fails honestly (rc 1 / -1) EXCEPT the defined
 * empty form: lp_camera_floater_pose_json fills the contract's
 * empty form (all nulls) and returns 1 — the empty form is a
 * contract constant, like the pinned preset values, so the
 * stub answers it. lp_camera_floater_get_state echoes the
 * Rear View defaults (selected == draft, dirty 0) and returns
 * 1; lp_camera_floater_get_mode echoes ThirdPerson and
 * returns 1. The stub never takes a caller value: after any
 * set_draft_* call the echoed draft still holds the pinned
 * Rear View values, and discard leaves the state unchanged. */

int lp_camera_floater_get_state(LpCameraFloaterState* out) {
    if (out != nullptr) {
        LpCameraPreset rear;
        std::memset(&rear, 0, sizeof(rear));
        lp_camera_builtin_preset(LP_CAMERA_PRESET_REAR, &rear);
        out->selected = rear;
        out->draft = rear;
        out->dirty = 0;
        std::strncpy(out->active_name, LP_CAMERA_DEFAULT_ACTIVE_NAME,
                     sizeof(out->active_name) - 1);
        out->active_name[sizeof(out->active_name) - 1] = '\0';
    }
    return 1; /* base_not_linked */
}

int lp_camera_floater_select_preset(const char* name) {
    (void)name;
    return -1; /* base_not_linked */
}

int lp_camera_floater_set_draft_zoom(float zoom_fraction) {
    (void)zoom_fraction;
    return 1; /* base_not_linked */
}

int lp_camera_floater_set_draft_fov(float fov_radians) {
    (void)fov_radians;
    return 1; /* base_not_linked */
}

int lp_camera_floater_set_draft_preset(const LpCameraPreset* draft) {
    (void)draft;
    return 1; /* base_not_linked */
}

int lp_camera_floater_commit_draft(void) {
    return -1; /* base_not_linked */
}

int lp_camera_floater_discard_draft(void) {
    return 1; /* base_not_linked */
}

int lp_camera_floater_pose_json(char* out, size_t out_len) {
    /* The defined empty form is a contract constant: fill it
     * and fail honestly, so the floater's `—` rows are proven
     * without inventing a pose. */
    if (out != nullptr && out_len > 0) {
        std::strncpy(out, LP_CAMERA_FLOATER_POSE_JSON_EMPTY,
                     out_len - 1);
        out[out_len - 1] = '\0';
    }
    return 1; /* base_not_linked */
}

int lp_camera_floater_get_mode(int32_t* out) {
    if (out != nullptr) {
        *out = LP_CAMERA_THIRD_PERSON;
    }
    return 1; /* base_not_linked */
}

/* ---- Mesh LOD policy (design §6, Android s235) — stub. --------- */
/* The pure resolver is computed here, no base state — the same
 * standing as lp_light_fade_visibility and the camera presets:
 * lp_mesh_lod_select_detail / _name / _select_name /
 * _radius are pinned contract math that pass against the stub
 * by design. Every stateful call fails honestly: create
 * returns NULL (no fetcher exists until the base exports the
 * surface), request returns -1, peek returns NULL, face_count
 * returns -1, failure returns -1, clear / destroy are no-ops
 * on NULL. A caller that mistakes the stub's resolver numbers
 * for a live mesh is still wrong about every mesh: no fetcher
 * exists, so no mesh ever reaches the renderer through this
 * surface. */

int lp_mesh_lod_select_detail(float distance, float radius,
                              float lod_factor) {
    /* MeshLod.selectDetail, verbatim: degenerate inputs first,
     * lodFactor clamped >= 0.01, tan rounded to 0.01 HALF-UP
     * (the viewer's ll_round: floor(x + 0.5), half away from
     * zero — cycle 15 settled this; the cycle-13/14 rintf
     * half-to-even form was the Kotlin round() shape, not
     * the viewer's), then the thresholds. */
    if (distance <= 0.0f || std::isnan(distance)) return 3;
    if (radius <= 0.0f || std::isnan(radius)) return 0;
    float factor = lod_factor < LP_MESH_LOD_FACTOR_MIN
                       ? LP_MESH_LOD_FACTOR_MIN
                       : lod_factor;
    float tan = std::floor(factor * radius / distance * 100.0f + 0.5f) /
                100.0f;
    if (tan <= LP_MESH_LOD_THRESHOLD_LOWEST) return 0;
    if (tan <= LP_MESH_LOD_THRESHOLD_LOW) return 1;
    if (tan <= LP_MESH_LOD_THRESHOLD_MEDIUM) return 2;
    return 3;
}

int lp_mesh_lod_name(int32_t detail, char* out, size_t out_len) {
    static const char* names[] = {
        LP_MESH_LOD_NAME_LOWEST, LP_MESH_LOD_NAME_LOW,
        LP_MESH_LOD_NAME_MEDIUM, LP_MESH_LOD_NAME_HIGHEST,
    };
    if (detail < 0) detail = 0;
    if (detail > 3) detail = 3;
    const char* name = names[detail];
    if (out == nullptr || out_len == 0) return 1;
    if (std::strlen(name) + 1 > out_len) return 1;
    std::strncpy(out, name, out_len - 1);
    out[out_len - 1] = '\0';
    return 0;
}

int lp_mesh_lod_select_name(float distance, float radius,
                            float lod_factor, char* out,
                            size_t out_len) {
    int detail = lp_mesh_lod_select_detail(distance, radius, lod_factor);
    return lp_mesh_lod_name(detail, out, out_len);
}

float lp_mesh_lod_radius(float scale_x, float scale_y,
                         float scale_z) {
    /* WorldRenderer.meshRadius: 0.5 * |scale|. */
    float len = std::sqrt(scale_x * scale_x + scale_y * scale_y +
                          scale_z * scale_z);
    return 0.5f * len;
}

LpMeshFetcher* lp_mesh_fetcher_create(void) {
    return nullptr; /* base_not_linked: no fetcher */
}

void lp_mesh_fetcher_destroy(LpMeshFetcher* fetcher) {
    (void)fetcher; /* no-op on NULL */
}

void lp_mesh_fetcher_clear(LpMeshFetcher* fetcher) {
    (void)fetcher; /* no-op on NULL */
}

int lp_mesh_fetcher_request(LpMeshFetcher* fetcher,
                            const char* asset_id) {
    (void)fetcher;
    (void)asset_id;
    return -1; /* base_not_linked */
}

LpDecodedMesh* lp_mesh_fetcher_peek(LpMeshFetcher* fetcher,
                                    const char* asset_id,
                                    const char* preferred_lod) {
    (void)fetcher;
    (void)asset_id;
    (void)preferred_lod;
    return nullptr; /* base_not_linked: nothing decoded */
}

int lp_mesh_decoded_face_count(const LpDecodedMesh* mesh) {
    (void)mesh;
    return -1; /* unknown / base not linked */
}

int lp_mesh_fetcher_failure(LpMeshFetcher* fetcher,
                            const char* asset_id,
                            char* error_buf, size_t error_buf_len) {
    (void)fetcher;
    (void)asset_id;
    (void)error_buf;
    (void)error_buf_len;
    return -1; /* base_not_linked */
}

/* ---- LOD UI (design §6, Windows session-167 spec) — stub. -------- */
/* The two snapshot getters fail honestly (no renderer state
 * exists until the base exports the surface). The two action
 * calls VALIDATE their range at the boundary first — the
 * validation rule lives in the contract, not in the base —
 * so an out-of-range factor/distance returns
 * LP_INVALID_ARGUMENT even against the stub, while an
 * in-range value returns LP_NOT_LINKED (nothing to apply it
 * to). A factor above LP_LOD_UI_FACTOR_MAX (4.0) is
 * clamped, not rejected — the clamp is a real-.so check
 * (the setter must echo lod_factor == 4.0 via
 * lp_lod_json); the stub cannot observe the clamp. */

int lp_lod_json(char* out, size_t out_len) {
    (void)out;
    (void)out_len;
    return 1; /* base_not_linked: no snapshot exists */
}

int lp_lod_capabilities_json(char* out, size_t out_len) {
    (void)out;
    (void)out_len;
    return 1; /* base_not_linked: no capabilities exist */
}

LpStatus lp_set_lod_factor(float factor) {
    /* The viewer's lower clamp (llappviewer.cpp:570). NaN
     * is not >= 0.01, so it is invalid too. */
    if (std::isnan(factor) || factor < LP_MESH_LOD_FACTOR_MIN)
        return LP_INVALID_ARGUMENT;
    /* Above the cap: clamped at the boundary (a Linkpoint
     * choice until O-LOD-UI-1 pins MAX_LOD_FACTOR) — but
     * there is no base to apply the clamped value to. */
    return LP_NOT_LINKED;
}

LpStatus lp_set_draw_distance(float metres) {
    if (std::isnan(metres) ||
        metres < static_cast<float>(LP_LOD_UI_DRAW_DISTANCE_MIN) ||
        metres > static_cast<float>(LP_LOD_UI_DRAW_DISTANCE_MAX))
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

/* ---- Teleport-attempt epoch guard (design §5/§6, Android
 * s236/237) — stub. ------------------------------------------------- */
/* No session exists until the base exports the surface, so
 * every call fails honestly: next_attempt_id returns -1 (no
 * counter), session returns 1 (no session to read),
 * attempt_id returns -1 (no current attempt),
 * fail_session / retry / teleport return 1
 * (base_not_linked). The epoch-guard RULE itself is pure
 * logic and is checked by the teleport harness against its
 * in-harness reference model (the two new Android tests
 * plus the disconnected-retry determinism test, reproduced
 * vector-for-vector); the stub carries no session state to
 * run it on. A caller that mistakes a stub return for a
 * live teleport is wrong about every teleport: no session
 * exists, no request was sent, nothing reached the grid. */

int64_t lp_teleport_next_attempt_id(void) {
    return -1; /* base_not_linked: no counter */
}

int lp_teleport_session(LpTeleportSessionState* out) {
    (void)out;
    return 1; /* base_not_linked: no session */
}

int64_t lp_teleport_attempt_id(void) {
    return -1; /* base_not_linked: no current attempt */
}

int lp_teleport_fail_session(const char* reason, int64_t attempt_id) {
    (void)reason;
    (void)attempt_id;
    return 1; /* base_not_linked: no session to fail */
}

int lp_teleport_retry(void) {
    return 1; /* base_not_linked: no session to retry */
}

int lp_teleport(const char* region_name, float x, float y, float z) {
    (void)region_name;
    (void)x;
    (void)y;
    (void)z;
    return 1; /* base_not_linked: no lookup, no request sent */
}

/* ---- Teleport overlay (mirror cycle 17) — stub. --------------- */
/* No session exists until the base exports the surface, so
 * every call fails honestly: overlay_state returns 1 (no
 * session to display), retry_enabled returns -1 (no base to
 * ask), overlay_json returns 1 (no snapshot exists). The
 * overlay RULES themselves are pure logic — retry is
 * FAILED-only, a stale-attempt lookup failure changes
 * nothing, dismiss hides the overlay without touching the
 * session — and are checked by the teleport_ui harness
 * against its in-harness reference model; the stub carries
 * no session state to run them on. A caller that mistakes
 * a stub return for a live overlay is wrong about every
 * teleport: no session exists, no destination is shown,
 * no Retry button is enabled. */

int lp_teleport_overlay_state(LpTeleportOverlayState* out) {
    (void)out;
    return 1; /* base_not_linked: no session to display */
}

int lp_teleport_overlay_retry_enabled(void) {
    return -1; /* base_not_linked: no session, no rule to apply */
}

int lp_teleport_overlay_json(char* out, size_t out_len) {
    (void)out;
    (void)out_len;
    return 1; /* base_not_linked: no snapshot exists */
}

/* ---- U-62 voice moderation + voice processing + trust rank — stub. --- */
/* The pure parts are computed here (the predicate, the estate /
 * parcel-owner checks, the trust-rank ladder, the settings
 * parse/serialize) — they are pure logic transcribed from the
 * base's Kotlin, in the same way the mesh-LOD resolver, the
 * light-fade visibility and the camera presets are computed by
 * the stub. Every stateful call fails honestly as
 * LP_NOT_LINKED: no session exists, no cap was ever granted,
 * no POST was ever sent. The stub never touches the network
 * and never opens an audio device.
 *
 * The parse below is the base's VoiceProcessingSettings.parse
 * in C: blank lines, `#` comments and unknown keys ignored;
 * a missing or unparseable value fails safe to its default;
 * a noise level outside 0..4 clamps into range. A bad file
 * can never silently disable processing — the stub proves
 * the shape, the real .so proves the values.
 *
 * Uuid.ZERO is the all-zero UUID string; a parcel with no
 * owner (public land) is false for everyone but gods. */

static int u62_uuid_eq(const char* a, const char* b) {
    if (a == nullptr || b == nullptr) return 0;
    return std::strcmp(a, b) == 0;
}

static int32_t u62_can_manage_estate(const LpVoiceModerationContext* ctx) {
    if (ctx->is_godlike) return 1;
    if (ctx->is_estate_manager) return 1;
    if (ctx->region_owner_present &&
        u62_uuid_eq(ctx->region_owner_id, ctx->local_agent_id)) return 1;
    return 0;
}

static int32_t u62_is_parcel_owned_by_agent(
        const LpVoiceModerationParcelView* parcel,
        const LpVoiceModerationContext* ctx) {
    if (ctx->is_godlike) return 1;
    if (!parcel->owner_present) return 0; /* public land */
    if (u62_uuid_eq(parcel->owner_id, ctx->local_agent_id)) return 1;
    if (u62_uuid_eq(parcel->owner_id,
                    "00000000-0000-0000-0000-000000000000")) return 0;
    /* For group-owned parcels the owner id IS the group id; the
     * shell fills group_session_moderator_power from its own
     * group list for that group (0 when the parcel is not
     * group-owned — a person UUID is never a group id, so
     * hasGroupPower is false there by construction). */
    if (!parcel->is_group_owned) return 0;
    return ctx->group_session_moderator_power ? 1 : 0;
}

int32_t lp_voice_can_manage_estate(const LpVoiceModerationContext* ctx) {
    if (ctx == nullptr) return -1;
    return u62_can_manage_estate(ctx);
}

int32_t lp_voice_is_parcel_owned_by_agent(
        const LpVoiceModerationParcelView* parcel,
        const LpVoiceModerationContext* ctx) {
    if (parcel == nullptr || ctx == nullptr) return -1;
    return u62_is_parcel_owned_by_agent(parcel, ctx);
}

int32_t lp_voice_is_nearby_chat_moderator(
        const LpVoiceModerationContext* ctx) {
    if (ctx == nullptr) return -1;
    if (!ctx->region_webrtc_enabled) return 0;
    if (!ctx->is_spatial_channel) return 0;
    if (!ctx->voice_connected) return 0;
    if (!ctx->parcel_present) return u62_can_manage_estate(ctx);
    if (!ctx->parcel.allows_voice) return 0;
    if (ctx->parcel.voice_restricted)
        return u62_is_parcel_owned_by_agent(&ctx->parcel, ctx);
    return u62_can_manage_estate(ctx);
}

LpStatus lp_voice_moderation_context(LpVoiceModerationContext* out) {
    (void)out;
    return LP_NOT_LINKED; /* no session: no local id yet */
}

LpStatus lp_moderate_mute(const char* agent_id) {
    (void)agent_id;
    return LP_NOT_LINKED; /* no cap granted: fail-closed, no POST */
}

LpStatus lp_moderate_unmute(const char* agent_id) {
    (void)agent_id;
    return LP_NOT_LINKED; /* no cap granted: fail-closed, no POST */
}

LpStatus lp_moderate_mute_all(void) {
    return LP_NOT_LINKED; /* no cap granted: fail-closed, no POST */
}

LpStatus lp_moderate_unmute_all(void) {
    return LP_NOT_LINKED; /* no cap granted: fail-closed, no POST */
}

LpStatus lp_voice_self_moderator_muted(int32_t* out_muted) {
    (void)out_muted;
    return LP_NOT_LINKED; /* no session to poll */
}

/* --- Voice-processing settings: pure parse / serialize. --- */

static void u62_trim(char* s) {
    /* In-place trim of leading + trailing ASCII whitespace. */
    size_t len = std::strlen(s);
    size_t start = 0;
    while (start < len && (s[start] == ' ' || s[start] == '\t' ||
                           s[start] == '\r' || s[start] == '\n')) start++;
    while (len > start && (s[len - 1] == ' ' || s[len - 1] == '\t' ||
                           s[len - 1] == '\r' || s[len - 1] == '\n')) len--;
    if (start > 0) std::memmove(s, s + start, len - start);
    s[len - start] = '\0';
}

/* "true"/"1" -> 1, "false"/"0" -> 0, anything else -> -1 (keep default). */
static int u62_parse_bool(const char* value) {
    if (std::strcmp(value, "true") == 0 || std::strcmp(value, "1") == 0) return 1;
    if (std::strcmp(value, "false") == 0 || std::strcmp(value, "0") == 0) return 0;
    return -1;
}

LpStatus lp_voice_processing_parse(const char* text,
                                   LpVoiceProcessingSettings* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* Defaults first: a missing or unparseable value fails safe. */
    out->echo_cancellation = 1;
    out->automatic_gain_control = 1;
    out->noise_suppression_level = LP_VOICE_NS_VERY_HIGH;
    if (text == nullptr) return LP_OK;
    /* Walk lines without mutating the caller's text. */
    const char* p = text;
    while (*p != '\0') {
        const char* nl = std::strchr(p, '\n');
        size_t linelen = (nl != nullptr)
            ? static_cast<size_t>(nl - p) : std::strlen(p);
        char line[256];
        if (linelen >= sizeof(line)) linelen = sizeof(line) - 1;
        std::memcpy(line, p, linelen);
        line[linelen] = '\0';
        p = (nl != nullptr) ? nl + 1 : p + linelen;
        u62_trim(line);
        if (line[0] == '\0' || line[0] == '#') continue;
        char* eq = std::strchr(line, '=');
        if (eq == nullptr) continue;
        *eq = '\0';
        char* key = line;
        char* value = eq + 1;
        u62_trim(key);
        u62_trim(value);
        if (std::strcmp(key, "echo_cancellation") == 0) {
            int b = u62_parse_bool(value);
            if (b >= 0) out->echo_cancellation = b;
        } else if (std::strcmp(key, "automatic_gain_control") == 0) {
            int b = u62_parse_bool(value);
            if (b >= 0) out->automatic_gain_control = b;
        } else if (std::strcmp(key, "noise_suppression_level") == 0) {
            /* Strict integer: optional sign + digits only, else keep default. */
            const char* v = value;
            int neg = 0;
            if (*v == '-' || *v == '+') { neg = (*v == '-'); v++; }
            long n = 0;
            int digits = 0;
            int bad = 0;
            while (*v != '\0') {
                if (*v < '0' || *v > '9') { bad = 1; break; }
                n = n * 10 + (*v - '0');
                digits++;
                v++;
            }
            if (!bad && digits > 0) {
                if (neg) n = -n;
                if (n < LP_VOICE_NS_NONE) n = LP_VOICE_NS_NONE;
                if (n > LP_VOICE_NS_VERY_HIGH) n = LP_VOICE_NS_VERY_HIGH;
                out->noise_suppression_level = static_cast<int32_t>(n);
            }
        }
        /* Unknown keys are ignored. */
    }
    return LP_OK;
}

LpStatus lp_voice_processing_serialize(
        const LpVoiceProcessingSettings* settings,
        char* out, size_t out_len) {
    if (settings == nullptr || out == nullptr || out_len == 0) {
        return LP_INVALID_ARGUMENT;
    }
    if (settings->noise_suppression_level < LP_VOICE_NS_NONE ||
        settings->noise_suppression_level > LP_VOICE_NS_VERY_HIGH) {
        return LP_INVALID_ARGUMENT;
    }
    int needed = std::snprintf(
        out, out_len,
        "# linkpoint-voice-processing-settings v1\n"
        "echo_cancellation=%s\n"
        "automatic_gain_control=%s\n"
        "noise_suppression_level=%d\n",
        settings->echo_cancellation ? "true" : "false",
        settings->automatic_gain_control ? "true" : "false",
        static_cast<int>(settings->noise_suppression_level));
    if (needed < 0 || static_cast<size_t>(needed) >= out_len) {
        return LP_INVALID_ARGUMENT; /* buffer too small */
    }
    return LP_OK;
}

LpStatus lp_voice_processing_get_settings(
        LpVoiceProcessingSettings* out) {
    /* No base linked: report the viewer defaults the shell would
     * have received, but return failure so no caller mistakes the
     * stub for the real core. */
    if (out != nullptr) {
        out->echo_cancellation = 1;
        out->automatic_gain_control = 1;
        out->noise_suppression_level = LP_VOICE_NS_VERY_HIGH;
    }
    return LP_NOT_LINKED;
}

LpStatus lp_voice_processing_update_settings(
        const LpVoiceProcessingSettings* settings) {
    if (settings == nullptr ||
        settings->noise_suppression_level < LP_VOICE_NS_NONE ||
        settings->noise_suppression_level > LP_VOICE_NS_VERY_HIGH) {
        return LP_INVALID_ARGUMENT; /* validated at the boundary first */
    }
    return LP_NOT_LINKED; /* no session to update */
}

LpStatus lp_voice_processing_apply(
        const LpVoiceProcessingSettings* settings) {
    (void)settings;
    return LP_NOT_LINKED; /* no engine: the APM is U-32's half */
}

LpTrustRank lp_voice_trust_rank_for(int64_t age_days,
                                    int32_t is_friend,
                                    int32_t shared_group_count,
                                    int32_t locally_blocked_or_muted) {
    if (locally_blocked_or_muted) return LP_TRUST_NUISANCE;
    LpTrustRank base;
    if (age_days < 0) {
        base = LP_TRUST_VISITOR; /* unknown age never promotes */
    } else if (age_days < LP_TRUST_NEW_USER_DAYS) {
        base = LP_TRUST_VISITOR;
    } else if (age_days < LP_TRUST_USER_DAYS) {
        base = LP_TRUST_NEW_USER;
    } else if (age_days < LP_TRUST_KNOWN_USER_DAYS) {
        base = LP_TRUST_USER;
    } else if (age_days < LP_TRUST_TRUSTED_USER_DAYS) {
        base = LP_TRUST_KNOWN_USER;
    } else if (is_friend || shared_group_count > 0) {
        base = LP_TRUST_TRUSTED_USER;
    } else {
        base = LP_TRUST_KNOWN_USER;
    }
    if (!is_friend) return base;
    /* A friend is at least a User, whatever their age. */
    if (base == LP_TRUST_VISITOR || base == LP_TRUST_NEW_USER) {
        return LP_TRUST_USER;
    }
    return base;
}

LpStatus lp_voice_trust_rank_label(LpTrustRank rank,
                                   char* out, size_t out_len) {
    const char* label = nullptr;
    switch (rank) {
        case LP_TRUST_VISITOR: label = "Visitor"; break;
        case LP_TRUST_NEW_USER: label = "New User"; break;
        case LP_TRUST_USER: label = "User"; break;
        case LP_TRUST_KNOWN_USER: label = "Known User"; break;
        case LP_TRUST_TRUSTED_USER: label = "Trusted User"; break;
        case LP_TRUST_NUISANCE: label = "Nuisance"; break;
        default: return LP_INVALID_ARGUMENT;
    }
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    if (std::strlen(label) + 1 > out_len) return LP_INVALID_ARGUMENT;
    std::strcpy(out, label);
    return LP_OK;
}

int32_t lp_voice_suggest_local_mute(LpTrustRank rank,
                                    int32_t participant_count) {
    if (rank < LP_TRUST_VISITOR || rank > LP_TRUST_NUISANCE) return -1;
    if (rank == LP_TRUST_NUISANCE) return 1;
    if (rank == LP_TRUST_VISITOR &&
        participant_count >= LP_TRUST_CROWD_THRESHOLD) return 1;
    return 0;
}

/* ---- E-3 renderer remainder: Filament point/spot lights — stub. --- */
/* The PURE functions are computed here (no base state), the
 * same standing as lp_light_fade_visibility and the camera
 * presets: filamentIntensityCandela, spotConeAngles and
 * resolveFilamentLights are pure math over their inputs, so
 * the stub computes them and the harness checks the Android
 * FilamentLightsTest goldens against them. A caller that
 * mistakes the stub's candela/cone/spec numbers for live
 * lights is still wrong about every light: no sync state
 * exists, no entity is ever created, and no light ever
 * reaches the renderer through this surface. The stateful
 * sync calls fail honestly: create returns NULL, sync /
 * applied return 1, count returns -1, destroy is a no-op
 * on NULL. */

/* legacyDistanceAttenuation (LightParams.kt:191-194):
 * t = 1 - clamp((distance + falloff) / (1 + falloff), 0, 1);
 * return t*t*2. */
static float e3r_legacy_atten(float distance, float falloff) {
    float ratio = (distance + falloff) / (1.0f + falloff);
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;
    float t = 1.0f - ratio;
    return t * t * 2.0f;
}

/* Rotate a vector by a unit quaternion (x, y, z, w):
 * v' = v + 2 * cross(q.xyz, cross(q.xyz, v) + w*v). The
 * result is normalised (a unit quat keeps a unit vector
 * unit, but the normalise guards a sloppy caller). */
static void e3r_rotate_minus_z(const float q[4], float out_xyz[3]) {
    float v[3] = {0.0f, 0.0f, -1.0f};
    float qx = q[0], qy = q[1], qz = q[2], qw = q[3];
    /* a = cross(q.xyz, v) + w*v */
    float ax = qy * v[2] - qz * v[1] + qw * v[0];
    float ay = qz * v[0] - qx * v[2] + qw * v[1];
    float az = qx * v[1] - qy * v[0] + qw * v[2];
    /* b = cross(q.xyz, a) */
    float bx = qy * az - qz * ay;
    float by = qz * ax - qx * az;
    float bz = qx * ay - qy * ax;
    out_xyz[0] = v[0] + 2.0f * bx;
    out_xyz[1] = v[1] + 2.0f * by;
    out_xyz[2] = v[2] + 2.0f * bz;
    float len = std::sqrt(out_xyz[0] * out_xyz[0] +
                          out_xyz[1] * out_xyz[1] +
                          out_xyz[2] * out_xyz[2]);
    if (len > 0.0f) {
        out_xyz[0] /= len;
        out_xyz[1] /= len;
        out_xyz[2] /= len;
    }
}

/* A projection texture counts only when it is a real UUID:
 * "" and the all-zero UUID are NOT a spot (isLightSpotlight
 * = mLightTexture.notNull(); a zero-UUID image block is
 * not a spot — FilamentLightsTest.spotWithoutTextureIsAPoint). */
static int e3r_is_zero_uuid(const char* texture) {
    if (texture == nullptr || texture[0] == '\0') return 1;
    static const char kZeroUuid[] =
        "00000000-0000-0000-0000-000000000000";
    return std::strcmp(texture, kZeroUuid) == 0;
}

float lp_filament_intensity_candela(const LpLightParams* params) {
    if (params == nullptr) return 0.0f;
    float viewer_at_half =
        3.25f * e3r_legacy_atten(0.5f,
                                 params->falloff *
                                     LP_LIGHT_DEFERRED_FALLOFF);
    return viewer_at_half * LP_FILAMENT_INTENSITY_CALIBRATION *
           params->radius * params->radius * params->intensity;
}

int lp_spot_cone_angles(const LpLightImageParams* image,
                        float* inner_out, float* outer_out) {
    if (inner_out == nullptr || outer_out == nullptr) return 1;
    /* NULL image -> the ctor default fov pi/2 (defensive). */
    const float kPiOver2 = 1.57079632679f;
    float fov = (image != nullptr) ? image->fov : kPiOver2;
    float outer = fov / 2.0f;
    if (outer < LP_SPOT_CONE_MIN_RAD) outer = LP_SPOT_CONE_MIN_RAD;
    if (outer > LP_SPOT_CONE_MAX_RAD) outer = LP_SPOT_CONE_MAX_RAD;
    *inner_out = outer; /* hard edge: inner == outer */
    *outer_out = outer;
    return 0;
}

int lp_resolve_filament_lights(const LpFadedNearbyLight* inputs,
                               int32_t count,
                               LpFilamentLightSpec* out,
                               int32_t out_capacity,
                               int32_t* out_count) {
    if (out_count != nullptr) *out_count = 0;
    if (inputs == nullptr || out == nullptr || out_count == nullptr)
        return 1;
    if (count < 0 || out_capacity < 0) return 1;
    /* Cap FIRST (256), then the render-time skips — the
     * viewer caps mNearbyLights before the per-light skips. */
    int32_t capped = count;
    if (capped > LP_FILAMENT_MAX_SYNCED_LIGHTS)
        capped = LP_FILAMENT_MAX_SYNCED_LIGHTS;
    /* Count first so a too-small buffer fails cleanly
     * without a partial write. */
    int32_t produced = 0;
    for (int32_t i = 0; i < capped; i++) {
        const LpLightParams* p = &inputs[i].params;
        if (p->radius <= 0.0f) continue;
        float eff = p->color_r;
        if (p->color_g > eff) eff = p->color_g;
        if (p->color_b > eff) eff = p->color_b;
        eff *= p->intensity;
        if (eff < LP_LIGHT_MIN_INTENSITY) continue;
        produced++;
    }
    if (out_capacity < produced) return 1;
    int32_t written = 0;
    for (int32_t i = 0; i < capped; i++) {
        const LpFadedNearbyLight* in = &inputs[i];
        const LpLightParams* p = &in->params;
        if (p->radius <= 0.0f) continue;
        float eff = p->color_r;
        if (p->color_g > eff) eff = p->color_g;
        if (p->color_b > eff) eff = p->color_b;
        eff *= p->intensity;
        if (eff < LP_LIGHT_MIN_INTENSITY) continue;
        int is_spot = 0;
        if (in->has_image != 0 && !e3r_is_zero_uuid(in->image.texture))
            is_spot = 1;
        LpFilamentLightSpec* spec = &out[written];
        spec->local_id = in->local_id;
        spec->is_spot = is_spot;
        spec->position[0] = in->position[0];
        spec->position[1] = in->position[1];
        spec->position[2] = in->position[2];
        spec->has_direction = is_spot;
        if (is_spot) {
            e3r_rotate_minus_z(in->rotation_xyzw, spec->direction);
        } else {
            spec->direction[0] = 0.0f;
            spec->direction[1] = 0.0f;
            spec->direction[2] = 0.0f;
        }
        spec->color_r = p->color_r;
        spec->color_g = p->color_g;
        spec->color_b = p->color_b;
        spec->intensity_candela = lp_filament_intensity_candela(p);
        spec->falloff = p->radius * LP_LIGHT_DEFERRED_SIZE_SCALE;
        spec->radius = p->radius; /* s241: the spot-shadow
                                   * priority reads it */
        if (is_spot) {
            float inner = 0.0f, outer = 0.0f;
            lp_spot_cone_angles(&in->image, &inner, &outer);
            spec->spot_inner = inner;
            spec->spot_outer = outer;
            std::strncpy(spec->projection_texture, in->image.texture,
                         sizeof(spec->projection_texture) - 1);
            spec->projection_texture[sizeof(spec->projection_texture) - 1] =
                '\0';
        } else {
            spec->spot_inner = 0.0f;
            spec->spot_outer = 0.0f;
            spec->projection_texture[0] = '\0';
        }
        written++;
    }
    *out_count = written;
    return 0;
}

LpFilamentLightSync* lp_sync_lights_create(void) {
    return nullptr; /* base_not_linked: no sync state */
}

void lp_sync_lights_destroy(LpFilamentLightSync* sync) {
    (void)sync; /* no-op on NULL */
}

int lp_sync_lights(LpFilamentLightSync* sync,
                   const LpFilamentLightSpec* specs,
                   int32_t count) {
    (void)sync;
    (void)specs;
    (void)count;
    return 1; /* base_not_linked */
}

int lp_sync_lights_count(const LpFilamentLightSync* sync) {
    (void)sync;
    return -1; /* unknown / base not linked */
}

int lp_sync_lights_applied(const LpFilamentLightSync* sync,
                           int64_t local_id,
                           LpFilamentLightSpec* out) {
    (void)sync;
    (void)local_id;
    (void)out;
    return 1; /* base_not_linked: nothing tracked */
}

/* ---- U-64 in-viewer account creation — stub ---------------------- */
/* The gate and the scheme parser are PURE string functions
 * (D-U64-L1): the stub computes them, exactly as it computes
 * the camera presets and the LOD resolver. A caller that
 * mistakes the stub's gate/parse answers for a live join
 * flow is still wrong about everything else: no web frame
 * exists, no modal opens, no prefill ever reaches a login
 * form through this surface. The stateful half (the modal,
 * the sheets, the login call) does not exist in the stub. */

static int u64_hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* Percent-decode src[0..src_len) into dst (dst_len incl. NUL).
 * '%' MUST be followed by two hex digits (LLURI::unescape):
 * a malformed escape FAILS the whole parse (returns 2) — it
 * is never left literal (cycle 26, D-U64-L5; the cycle-20
 * literal fallback is superseded). '+' is NOT a space in a
 * path segment. Returns 0 on success, 1 when the decoded
 * value does not fit dst, 2 on a malformed '%' escape. */
static int u64_pct_decode(const char* src, size_t src_len, char* dst,
                          size_t dst_len) {
    size_t o = 0;
    for (size_t i = 0; i < src_len; i++) {
        char c = src[i];
        if (c == '%') {
            if (i + 2 >= src_len) return 2;
            int hi = u64_hex_val(src[i + 1]);
            int lo = u64_hex_val(src[i + 2]);
            if (hi < 0 || lo < 0) return 2;
            if (o + 1 >= dst_len) return 1;
            dst[o++] = static_cast<char>((hi << 4) | lo);
            i += 2;
            continue;
        }
        if (o + 1 >= dst_len) return 1;
        dst[o++] = c;
    }
    dst[o] = '\0';
    return 0;
}

/* Case-insensitive host == domain, or host ends with
 * '.' + domain. `host` is NOT NUL-terminated (host_len). */
static int u64_host_is_domain(const char* host, size_t host_len,
                              const char* domain) {
    size_t dlen = std::strlen(domain);
    if (host_len == dlen) {
        for (size_t i = 0; i < dlen; i++) {
            if (std::tolower(static_cast<unsigned char>(host[i])) !=
                domain[i])
                return 0;
        }
        return 1;
    }
    if (host_len > dlen + 1 && host[host_len - dlen - 1] == '.') {
        const char* tail = host + (host_len - dlen);
        for (size_t i = 0; i < dlen; i++) {
            if (std::tolower(static_cast<unsigned char>(tail[i])) !=
                domain[i])
                return 0;
        }
        return 1;
    }
    return 0;
}

int lp_is_second_life_login_server(const char* login_url) {
    if (login_url == nullptr || login_url[0] == '\0') return 0;
    /* Host starts after "://" when a scheme is present,
     * otherwise at the start of the string. */
    const char* host = login_url;
    const char* scheme_end = std::strstr(login_url, "://");
    if (scheme_end != nullptr) host = scheme_end + 3;
    /* Host ends at the first '/', '?', '#', or ':' (port). */
    size_t host_len = 0;
    while (host[host_len] != '\0' && host[host_len] != '/' &&
           host[host_len] != '?' && host[host_len] != '#' &&
           host[host_len] != ':')
        host_len++;
    if (host_len == 0) return 0;
    return u64_host_is_domain(host, host_len, "lindenlab.com") ||
           u64_host_is_domain(host, host_len, "secondlife.com");
}

int lp_is_forgot_password_available(const char* login_url) {
    /* Same gate as account creation (JoinFlow
     * .isForgotPasswordAvailable delegates to
     * isAccountCreationAvailable). */
    return lp_is_second_life_login_server(login_url);
}

const char* lp_forgot_password_url(void) {
    /* Verbatim as shipped (http) — the shell opens it in the
     * external browser, never in a floater. */
    return LP_FORGOT_PASSWORD_URL;
}

LpJoinAction lp_join_action_parse(const char* url,
                                  LpJoinPrefill* prefill) {
    if (url == nullptr) return LP_JOIN_ACTION_NONE;
    /* Core JoinFlow.parse, faithfully (cycle 26, D-U64-L5):
     * scheme "secondlife://" case-insensitive, then the
     * empty-host slash (three slashes total). A URL shorter
     * than 14 chars cannot be a join URL. */
    size_t url_len = std::strlen(url);
    if (url_len < 14) return LP_JOIN_ACTION_NONE;
    static const char kScheme[] = "secondlife://";
    for (size_t i = 0; i < 13; i++) {
        if (std::tolower(static_cast<unsigned char>(url[i])) !=
            kScheme[i])
            return LP_JOIN_ACTION_NONE;
    }
    if (url[13] != '/') return LP_JOIN_ACTION_NONE;
    /* Path after the third slash; a query ('?') or fragment
     * ('#') suffix is stripped BEFORE matching. */
    const char* path = url + 14;
    size_t path_len = 0;
    while (path[path_len] != '\0' && path[path_len] != '?' &&
           path[path_len] != '#')
        path_len++;
    /* Split on '/', dropping EMPTY segments (core filters
     * them): doubled slashes are tolerated anywhere. Only
     * the first five segments are stored — the parser never
     * needs more (extras past the password are ignored) —
     * but the count keeps running so a long tail still
     * counts as >= 5 segments. */
    const char* seg[5];
    size_t seg_len[5];
    size_t nseg = 0;
    size_t i = 0;
    while (i < path_len) {
        size_t j = i;
        while (j < path_len && path[j] != '/') j++;
        if (j > i) {
            if (nseg < 5) {
                seg[nseg] = path + i;
                seg_len[nseg] = j - i;
            }
            nseg++;
        }
        i = j + 1;
    }
    if (nseg < 2) return LP_JOIN_ACTION_NONE;
    /* "app" / "floaterjoin" match exactly, case-sensitive. */
    auto seg_is = [&](size_t idx, const char* name) -> int {
        size_t nlen = std::strlen(name);
        return seg_len[idx] == nlen &&
               std::strncmp(seg[idx], name, nlen) == 0;
    };
    if (!seg_is(0, "app")) return LP_JOIN_ACTION_NONE;
    if (!seg_is(1, "floaterjoin")) return LP_JOIN_ACTION_NONE;
    if (nseg < 3) return LP_JOIN_ACTION_IGNORED; /* bare prefix */
    if (seg_is(2, "close")) return LP_JOIN_ACTION_CLOSE;
    if (seg_is(2, "tos")) return LP_JOIN_ACTION_TOS;
    if (seg_is(2, "tc")) return LP_JOIN_ACTION_TC;
    if (seg_is(2, "privacy")) return LP_JOIN_ACTION_PRIVACY;
    if (!seg_is(2, "join")) return LP_JOIN_ACTION_IGNORED;
    /* join: needs at least a username and a password segment;
     * further segments are IGNORED (the official handler reads
     * only params[1] and params[2]). Split FIRST, then
     * percent-decode each segment, so %2F cannot smuggle an
     * extra segment. */
    if (nseg < 5) return LP_JOIN_ACTION_REJECTED; /* T7/T8 */
    if (prefill == nullptr) return LP_JOIN_ACTION_REJECTED;
    /* Decode into temporaries first so a failed decode leaves
     * *prefill untouched. */
    char user[sizeof(prefill->username)];
    char pass[sizeof(prefill->password)];
    if (u64_pct_decode(seg[3], seg_len[3], user, sizeof(user)) != 0)
        return LP_JOIN_ACTION_REJECTED; /* malformed % / too long */
    if (u64_pct_decode(seg[4], seg_len[4], pass,
                       sizeof(pass)) != 0)
        return LP_JOIN_ACTION_REJECTED; /* malformed % / too long */
    /* Deliberate tightening (core D64.3): a BLANK username or
     * an EMPTY password is refused. A whitespace-only password
     * (" ") is NOT empty and is accepted — the core checks
     * password.isEmpty(), not isBlank(). */
    if (u64_is_blank_str(user)) return LP_JOIN_ACTION_REJECTED;
    if (pass[0] == '\0') return LP_JOIN_ACTION_REJECTED;
    std::strncpy(prefill->username, user,
                 sizeof(prefill->username) - 1);
    prefill->username[sizeof(prefill->username) - 1] = '\0';
    std::strncpy(prefill->password, pass,
                 sizeof(prefill->password) - 1);
    prefill->password[sizeof(prefill->password) - 1] = '\0';
    /* CredentialPrefill parity (D-U64-L6): setCredentialFields
     * sets BOTH remember flags true. */
    prefill->remember_name = 1;
    prefill->remember_password = 1;
    return LP_JOIN_ACTION_JOIN;
}

/* ---- U-67 recording consent (design §14 U-67) ------------------ */
/* Stub: no base linked, no session exists. The setter validates
 * its argument purely (LP_INVALID_ARGUMENT for anything but
 * 0/1) and otherwise fails honestly; the getter echoes the
 * default consent (1 — K-U67-3, consent given by default) and
 * returns LP_NOT_LINKED so no caller mistakes the echo for a
 * live flag; the nearby snapshot does not exist yet. */

LpStatus lp_set_recording_consent(int consent) {
    if (consent != 0 && consent != 1)
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing to set */
}

LpStatus lp_get_recording_consent(int* consent_out) {
    if (consent_out == nullptr)
        return LP_INVALID_ARGUMENT;
    *consent_out = LP_RECORDING_CONSENT_DEFAULT;
    return LP_NOT_LINKED; /* default echo, not a live flag */
}

int lp_nearby_json(char* out, size_t out_len) {
    (void)out;
    (void)out_len;
    return 1; /* base_not_linked: no snapshot exists */
}

/* ---- U-68 movement prediction + remote interpolation ------------ */
/* Stub: no base linked, no session exists. The PURE functions
 * (phase predicates, predict, ping delay/advance, omega
 * rotation, scope-guard predicates) are computed here for real
 * — they are pure arithmetic with no session behind them, the
 * same standing as lp_mesh_lod_select_detail /
 * lp_light_fade_visibility / lp_texture_eviction_gpu_bytes.
 * The SESSION calls (settings/capabilities getters, the five
 * setters, the tick) fail honestly: the setters validate
 * their arguments purely (LP_INVALID_ARGUMENT on bad input)
 * and otherwise return LP_NOT_LINKED; the getters return 1
 * (base_not_linked); the tick returns LP_NOT_LINKED. The
 * taper curve is NOT computed anywhere here — the phase
 * predicates assert the boundaries only (O-U68-4). */

int lp_motion_phase_is_full(float t_seconds, float phase_out) {
    return t_seconds <= phase_out ? 1 : 0;
}

int lp_motion_phase_is_tapering(float t_seconds,
                                float interpolation_time,
                                float phase_out) {
    return (t_seconds > phase_out &&
            t_seconds < interpolation_time) ? 1 : 0;
}

int lp_motion_phase_is_stopped(float t_seconds,
                               float interpolation_time) {
    return t_seconds >= interpolation_time ? 1 : 0;
}

void lp_motion_predict(const float pos[3], const float vel[3],
                       const float accel[3], float dt_seconds,
                       float time_dilation,
                       float out_pos[3], float out_vel[3]) {
    /* dt_eff = dt * dilation; the half-step term uses the
     * physics timestep 1/45 s (LP_MOTION_PHYSICS_TIMESTEP).
     * Computed in double, rounded to float on output, so
     * the harness goldens (spec §10) hold to 1e-4. */
    const double dt = (double)dt_seconds * (double)time_dilation;
    const double half = 0.5 * (dt - 1.0 / 45.0);
    for (int i = 0; i < 3; i++) {
        const double p = pos != nullptr ? (double)pos[i] : 0.0;
        const double v = vel != nullptr ? (double)vel[i] : 0.0;
        const double a = accel != nullptr ? (double)accel[i] : 0.0;
        if (out_pos != nullptr)
            out_pos[i] = (float)(p + (v + half * a) * dt);
        if (out_vel != nullptr)
            out_vel[i] = (float)(v + a * dt);
    }
}

float lp_motion_ping_delay(float ping_seconds,
                           float time_dilation,
                           float frame_seconds) {
    return (float)(0.5 * (double)time_dilation *
                   ((double)ping_seconds + (double)frame_seconds));
}

float lp_motion_ping_advance(float velocity,
                             float ping_seconds,
                             float time_dilation,
                             float frame_seconds) {
    return (float)((double)velocity *
                   (double)lp_motion_ping_delay(ping_seconds,
                                                time_dilation,
                                                frame_seconds));
}

float lp_motion_omega_rotation(float omega_rad_s,
                               float dt_seconds) {
    return (float)((double)omega_rad_s * (double)dt_seconds);
}

int lp_motion_may_extrapolate(int is_selected, int is_static,
                              int circuit_dead_or_blocked) {
    if (is_selected || is_static || circuit_dead_or_blocked)
        return 0;
    return 1;
}

int lp_motion_within_region_crossing(float seconds_since_crossing,
                                     float region_crossing_time) {
    return seconds_since_crossing <= region_crossing_time ? 1 : 0;
}

int lp_motion_settings_json(char* out, size_t out_len) {
    (void)out;
    (void)out_len;
    return 1; /* base_not_linked: no settings snapshot exists */
}

int lp_motion_capabilities_json(char* out, size_t out_len) {
    (void)out;
    (void)out_len;
    return 1; /* base_not_linked: no capabilities snapshot exists */
}

LpStatus lp_motion_set_velocity_interpolate(int enabled) {
    if (enabled != 0 && enabled != 1)
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing to set; the
                           * sim-side send is gated on packet-
                           * capture verification (G-U68-5) */
}

LpStatus lp_motion_set_ping_interpolate(int enabled) {
    if (enabled != 0 && enabled != 1)
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing to set */
}

LpStatus lp_motion_set_interpolation_time(float seconds) {
    if (!std::isfinite(seconds) || seconds < 0.0f)
        return LP_INVALID_ARGUMENT; /* negative, NaN, infinite */
    return LP_NOT_LINKED; /* no session: nothing to set */
}

LpStatus lp_motion_set_phase_out(float seconds) {
    if (!std::isfinite(seconds) || seconds < 0.0f)
        return LP_INVALID_ARGUMENT; /* negative, NaN, infinite */
    return LP_NOT_LINKED; /* no session: nothing to set */
}

LpStatus lp_motion_set_region_crossing_time(float seconds) {
    if (!std::isfinite(seconds) || seconds < 0.0f)
        return LP_INVALID_ARGUMENT; /* negative, NaN, infinite */
    return LP_NOT_LINKED; /* no session: nothing to set */
}

LpStatus lp_motion_tick(void) {
    return LP_NOT_LINKED; /* no session: no frame to tick */
}

/* ---- U-63 i18n (design §14 U-63; core LANDED b72d1104) --------- */
/* The PURE functions (normalize, map_regional, resolve,
 * grid_code) are computed by the stub for real — pure
 * BCP 47 arithmetic with no session behind them, the
 * same standing as the motion phase predicates and the
 * LOD resolver. The SESSION calls (preference getter /
 * setter, cap POST, purge-flag getter) fail honestly
 * (LP_NOT_LINKED); the getter echoes the core defaults
 * the way the animesh getter echoes viewer defaults —
 * an echo, never a live preference. lp_language_string
 * has no table in the stub (the 346-key table lives in
 * the core) and fails honestly (rc 1, base_not_linked),
 * writing nothing — the fallback ladder (request -> en
 * -> key) is checked against a harness-local model
 * with real en literals copied verbatim from
 * StringKeys.kt, labelled as a model. No fr/ja text is
 * invented anywhere here; the one fr/ja pair the
 * harness checks is copied verbatim from
 * StringsTable.kt. */

namespace {

/* Small string helpers for the pure ladder. All work on
 * std::string; the C entry points copy the result out
 * only when it fits (result + NUL <= out_len). */

std::string u63_trim(const std::string& s) {
    size_t b = 0;
    while (b < s.size() &&
           std::isspace(static_cast<unsigned char>(s[b])))
        b++;
    size_t e = s.size();
    while (e > b &&
           std::isspace(static_cast<unsigned char>(s[e - 1])))
        e--;
    return s.substr(b, e - b);
}

std::string u63_lower(const std::string& s) {
    std::string out = s;
    for (size_t i = 0; i < out.size(); i++)
        out[i] = static_cast<char>(
            std::tolower(static_cast<unsigned char>(out[i])));
    return out;
}

std::string u63_upper(const std::string& s) {
    std::string out = s;
    for (size_t i = 0; i < out.size(); i++)
        out[i] = static_cast<char>(
            std::toupper(static_cast<unsigned char>(out[i])));
    return out;
}

std::vector<std::string> u63_split(const std::string& s, char sep) {
    std::vector<std::string> parts;
    size_t start = 0;
    while (true) {
        size_t at = s.find(sep, start);
        if (at == std::string::npos) {
            parts.push_back(s.substr(start));
            break;
        }
        parts.push_back(s.substr(start, at - start));
        start = at + 1;
    }
    return parts;
}

std::string u63_join(const std::vector<std::string>& parts) {
    std::string out;
    for (size_t i = 0; i < parts.size(); i++) {
        if (i != 0) out += "-";
        out += parts[i];
    }
    return out;
}

/* LanguageResolver.normalize, verbatim: strip the
 * `.UTF-8` / `@...` suffix, `_` -> `-`, junk -> "en";
 * language subtag lowercase, 4-letter script Titlecase,
 * 2-letter region UPPERCASE. */
std::string u63_normalize(const std::string& code) {
    std::string base = code;
    size_t dot = base.find('.');
    if (dot != std::string::npos) base = base.substr(0, dot);
    size_t at = base.find('@');
    if (at != std::string::npos) base = base.substr(0, at);
    base = u63_trim(base);
    for (size_t i = 0; i < base.size(); i++)
        if (base[i] == '_') base[i] = '-';
    if (base.empty() || base == "C" ||
        u63_lower(base) == "posix")
        return "en";
    std::vector<std::string> raw = u63_split(base, '-');
    std::vector<std::string> parts;
    for (size_t i = 0; i < raw.size(); i++)
        if (!raw[i].empty()) parts.push_back(raw[i]);
    if (parts.empty()) return "en";
    std::vector<std::string> out;
    for (size_t i = 0; i < parts.size(); i++) {
        const std::string& p = parts[i];
        if (i == 0) {
            out.push_back(u63_lower(p));
        } else if (p.size() == 4) {
            std::string t = u63_lower(p);
            t[0] = static_cast<char>(std::toupper(
                static_cast<unsigned char>(t[0])));
            out.push_back(t);
        } else if (p.size() == 2) {
            out.push_back(u63_upper(p));
        } else {
            out.push_back(u63_lower(p));
        }
    }
    return u63_join(out);
}

/* LanguageResolver.mapRegional, verbatim (F335.1). */
std::string u63_map_regional(const std::string& code) {
    std::string n = u63_normalize(code);
    if (n == "zh-CN" || n == "zh-SG") return "zh-Hans";
    if (n == "zh-TW" || n == "zh-HK" || n == "zh-MO")
        return "zh-Hant";
    if (n == "pt-AO" || n == "pt-MZ") return "pt-PT";
    if (n == "no" || n == "nn") return "nb";
    if (n == "en-AU") return "en-GB";
    if (n == "en-NZ" || n == "en-IE" || n == "en-ZA" ||
        n == "en-IN" || n == "en-SG" || n == "en-HK" ||
        n == "en-MY" || n == "en-MT")
        return "en-GB";
    if (n == "en-CA") return "en";
    return n;
}

bool u63_in(const std::string& code,
            const std::vector<std::string>& available) {
    for (size_t i = 0; i < available.size(); i++)
        if (available[i] == code) return true;
    return false;
}

/* LanguageResolver.resolve, verbatim, against the shipped
 * available set {en, fr, ja} (LanguageResolver.SUPPORTED).
 * Exact -> parent -> same-language region -> English. */
std::string u63_resolve(const std::string& preference,
                        const std::string& system_language) {
    static const std::vector<std::string> kAvailable = {"en", "fr", "ja"};
    std::string wanted = u63_map_regional(
        preference == LP_LANGUAGE_DEFAULT_CODE ? system_language
                                              : preference);
    if (u63_in(wanted, kAvailable)) return wanted;
    std::string cur = wanted;
    while (cur.find('-') != std::string::npos) {
        cur = cur.substr(0, cur.find_last_of('-'));
        if (u63_in(cur, kAvailable)) return cur;
    }
    std::string primary = wanted.substr(0, wanted.find('-'));
    for (size_t i = 0; i < kAvailable.size(); i++) {
        std::string avail_primary =
            kAvailable[i].substr(0, kAvailable[i].find('-'));
        if (u63_lower(avail_primary) == u63_lower(primary))
            return kAvailable[i];
    }
    if (u63_in("en", kAvailable)) return "en";
    if (!kAvailable.empty()) return kAvailable[0];
    return "en";
}

/* Copy `value` into `out` when it fits (value + NUL <=
 * out_len); return 0 on success, 1 on any bad argument
 * or overflow, writing nothing. */
int u63_copy_out(const std::string& value, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    if (value.size() + 1 > out_len) return 1;
    std::memcpy(out, value.c_str(), value.size() + 1);
    return 0;
}

} // namespace

int lp_language_normalize(const char* code, char* out, size_t out_len) {
    if (code == nullptr) return 1;
    return u63_copy_out(u63_normalize(code), out, out_len);
}

int lp_language_map_regional(const char* code, char* out, size_t out_len) {
    if (code == nullptr) return 1;
    return u63_copy_out(u63_map_regional(code), out, out_len);
}

int lp_language_resolve(const char* preference,
                        const char* system_language, char* out,
                        size_t out_len) {
    if (preference == nullptr || system_language == nullptr) return 1;
    return u63_copy_out(
        u63_resolve(preference, system_language), out, out_len);
}

int lp_language_grid_code(const char* resolved_language, char* out,
                          size_t out_len) {
    if (resolved_language == nullptr) return 1;
    std::string n = u63_normalize(resolved_language);
    size_t dash = n.find('-');
    std::string grid = (dash == std::string::npos)
                           ? n
                           : n.substr(0, dash);
    return u63_copy_out(u63_lower(grid), out, out_len);
}

int lp_language_string(const char* key, const char* language,
                       char* out, size_t out_len) {
    (void)key;
    (void)language;
    (void)out;
    (void)out_len;
    return 1; /* base_not_linked: the 346-key table lives in
               * the core; no table is linked into the stub */
}

LpStatus lp_language_get_preference(LpLanguagePreference* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* Echo the core defaults, the way the animesh getter
     * echoes viewer defaults — an echo, never a live
     * preference. */
    std::memset(out->language, 0, sizeof(out->language));
    std::strncpy(out->language, LP_LANGUAGE_DEFAULT_CODE,
                 sizeof(out->language) - 1);
    out->language_is_public = 1;
    out->purge_cache_on_next_startup = 0;
    return LP_NOT_LINKED; /* no session: no live preference */
}

LpStatus lp_language_set_preference(const LpLanguagePreference* pref) {
    if (pref == nullptr) return LP_INVALID_ARGUMENT;
    if (pref->language[0] == '\0') return LP_INVALID_ARGUMENT;
    if ((pref->language_is_public != 0 &&
         pref->language_is_public != 1) ||
        (pref->purge_cache_on_next_startup != 0 &&
         pref->purge_cache_on_next_startup != 1))
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing to set */
}

LpStatus lp_language_update_agent_language(void) {
    return LP_NOT_LINKED; /* no session, no cap to POST to */
}

LpStatus lp_language_purge_flag(int* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    *out = 0; /* echo: no purge pending without a session */
    return LP_NOT_LINKED;
}

/* ---- Spot shadows (E-3 remainder, design §6) -------------------- */
/* The PURE functions (priority, select) are computed by the stub
 * for real — pure math over their inputs, the same standing as
 * lp_light_fade_visibility, lp_mesh_lod_select_detail and
 * lp_filament_intensity_candela. The session calls (shadow-detail
 * get/set, the applied-shadow flag on the sync state) fail
 * honestly (LP_NOT_LINKED / rc 1) against the stub. */

float lp_spot_shadow_priority(const LpFilamentLightSpec* spec,
                              const float camera_xyz[3],
                              const float camera_at_xyz[3]) {
    if (spec == nullptr || camera_xyz == nullptr ||
        camera_at_xyz == nullptr)
        return 0.0f;
    if (spec->is_spot == 0 || spec->radius <= 0.0f) return 0.0f;
    /* The direction a spot without one falls back to is the
     * trunk default (0,0,-1) — the Kotlin `?: Vec3(0,0,-1)`.
     * A real spot always carries one (has_direction == 1). */
    float dir[3];
    if (spec->has_direction != 0) {
        dir[0] = spec->direction[0];
        dir[1] = spec->direction[1];
        dir[2] = spec->direction[2];
    } else {
        dir[0] = 0.0f;
        dir[1] = 0.0f;
        dir[2] = -1.0f;
    }
    /* Doubly-offset eval point (llvovolume.cpp:3342–3350):
     * forward along the beam by the radius, back along the
     * camera's forward axis by the same radius. */
    float eval[3];
    for (int i = 0; i < 3; i++)
        eval[i] = spec->position[i] + dir[i] * spec->radius -
                  camera_at_xyz[i] * spec->radius;
    float dx = eval[0] - camera_xyz[0];
    float dy = eval[1] - camera_xyz[1];
    float dz = eval[2] - camera_xyz[2];
    float distance = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (distance < LP_SPOT_SHADOW_MIN_DISTANCE)
        distance = LP_SPOT_SHADOW_MIN_DISTANCE;
    float r = spec->radius / distance;
    return r * r;
}

int lp_spot_shadow_select(const LpFilamentLightSpec* specs,
                          int32_t count,
                          const float camera_xyz[3],
                          const float camera_at_xyz[3],
                          int32_t shadow_detail,
                          int64_t* out_local_ids,
                          int32_t out_capacity,
                          int32_t* out_count) {
    if (out_count != nullptr) *out_count = 0;
    if (out_local_ids == nullptr || out_count == nullptr ||
        camera_xyz == nullptr || camera_at_xyz == nullptr)
        return 1;
    if (count < 0 || out_capacity < 0) return 1;
    if (count > 0 && specs == nullptr) return 1;
    /* Gate off: no winners, success — level 0/1 behaves like
     * the viewer with spot maps unallocated. */
    if (shadow_detail < LP_SPOT_SHADOW_DETAIL_MIN) return 0;
    /* Stable insertion sort of the spot indices by descending
     * priority — ties keep input order, matching the viewer's
     * insertion sort in setupSpotLight. */
    std::vector<int32_t> order;
    for (int32_t i = 0; i < count; i++) {
        if (specs[i].is_spot == 0) continue;
        float p = lp_spot_shadow_priority(&specs[i], camera_xyz,
                                          camera_at_xyz);
        size_t at = order.size();
        while (at > 0) {
            float q = lp_spot_shadow_priority(
                &specs[order[at - 1]], camera_xyz, camera_at_xyz);
            if (p <= q) break;
            at--;
        }
        order.insert(order.begin() + static_cast<long>(at), i);
    }
    int32_t taken = static_cast<int32_t>(order.size());
    if (taken > LP_SPOT_SHADOW_MAX) taken = LP_SPOT_SHADOW_MAX;
    if (out_capacity < taken) return 1;
    for (int32_t i = 0; i < taken; i++)
        out_local_ids[i] = specs[order[static_cast<size_t>(i)]].local_id;
    *out_count = taken;
    return 0;
}

LpStatus lp_shadow_detail_get(int* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* Echo the viewer default, the way the animesh getter
     * echoes viewer defaults — an echo, never a live
     * preference. */
    *out = LP_SHADOW_DETAIL_DEFAULT;
    return LP_NOT_LINKED; /* no session: no live preference */
}

LpStatus lp_shadow_detail_set(int detail) {
    if (detail < LP_SHADOW_DETAIL_NONE ||
        detail > LP_SHADOW_DETAIL_SUN_MOON_PROJECTORS)
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing to set */
}

int lp_sync_lights_set_shadow(LpFilamentLightSync* sync,
                              int64_t local_id,
                              int32_t casts_shadow) {
    (void)local_id;
    if (sync == nullptr) return 1; /* base_not_linked: no sync
                                    * state exists in the stub */
    if (casts_shadow != 0 && casts_shadow != 1) return 1;
    return 1; /* no sync state exists in the stub */
}

int lp_sync_lights_shadow(const LpFilamentLightSync* sync,
                          int64_t local_id,
                          int* casts_shadow_out) {
    (void)local_id;
    (void)casts_shadow_out;
    if (sync == nullptr) return 1; /* base_not_linked: no sync
                                    * state exists in the stub */
    return 1; /* no sync state exists in the stub */
}

/* U-69 STREAMING + PRIORITY (mirror cycle 28) ----------------------
 * The PURE functions are computed by the stub for real, on the
 * cycles 2–27 pattern (LOD / fade / candela precedent): a pure
 * function has no session state, so the stub IS the reference
 * implementation of the spec's arithmetic and the harness proves
 * the spec's T1/T3/T4/T5/T6/T15/T20 goldens against it. The
 * SESSION calls (the two JSON getters, fetch_now, tick) fail
 * honestly (rc 1 / LP_NOT_LINKED) — no queue exists in the stub,
 * no snapshot exists, nothing is fetched. The queue-ordering
 * vectors (T2/T8/T9/T11/T16) and the gate/cache/failure models
 * (T10/T12/T13/T14/T17/T18/T19) live in the harness as labelled
 * reference MODELS over these pure functions, not as stub calls:
 * a model passing proves the harness's reading of the spec, not
 * a live queue. */

float lp_streaming_virtual_size(float screen_width_px,
                                float screen_height_px) {
    /* T1: pixel area; T11: 0 is valid (off-screen, lowest
     * priority, never a cancellation). */
    if (!std::isfinite(screen_width_px) ||
        !std::isfinite(screen_height_px) ||
        screen_width_px < 0.0f || screen_height_px < 0.0f)
        return -1.0f;
    return screen_width_px * screen_height_px;
}

int lp_streaming_boost_rank(LpStreamingBoost boost) {
    /* D-U69-1: the enum values ARE the ranks. */
    switch (boost) {
        case LP_STREAMING_BOOST_WORLD:     return 0;
        case LP_STREAMING_BOOST_UI:        return 1;
        case LP_STREAMING_BOOST_AVATAR:    return 2;
        case LP_STREAMING_BOOST_ON_DEMAND: return 3;
        default: return -1;
    }
}

int lp_streaming_discard_levels(int from_px, int to_px) {
    /* T4: halving per level. */
    if (from_px <= 0 || to_px <= 0 || to_px > from_px) return -1;
    int levels = 0;
    int size = from_px;
    while (size > to_px) {
        size /= 2;
        levels++;
    }
    return levels;
}

int lp_streaming_pump_requests_per_frame(int budget_ms,
                                         int ms_per_request) {
    /* T5: 8 ms / 2 ms per request = 4 per frame. */
    if (budget_ms <= 0 || ms_per_request <= 0) return -1;
    return budget_ms / ms_per_request;
}

int lp_streaming_burst_frames(int total_requests,
                              int per_frame) {
    /* T5: ceil(200 / 4) = 50 frames to drain. */
    if (total_requests <= 0 || per_frame <= 0) return -1;
    return (total_requests + per_frame - 1) / per_frame;
}

int lp_streaming_scene_slots_kept(int gate_slots,
                                  int on_demand_cap) {
    /* T6 / D-U69-2: the scene queue always keeps a slot. */
    if (gate_slots < 0 || on_demand_cap < 0 ||
        on_demand_cap > gate_slots)
        return -1;
    return gate_slots - on_demand_cap;
}

int lp_streaming_pill_total(int textures_pending,
                            int meshes_pending,
                            int materials_pending,
                            int sculpts_pending) {
    /* T20: 12 + 5 + 3 + 0 = 20. */
    if (textures_pending < 0 || meshes_pending < 0 ||
        materials_pending < 0 || sculpts_pending < 0)
        return -1;
    return textures_pending + meshes_pending +
           materials_pending + sculpts_pending;
}

int lp_streaming_json(char* out, size_t out_len) {
    (void)out;
    (void)out_len;
    return 1; /* base_not_linked: no snapshot exists */
}

int lp_streaming_capabilities_json(char* out, size_t out_len) {
    (void)out;
    (void)out_len;
    return 1; /* base_not_linked: no capability state exists */
}

LpStatus lp_streaming_fetch_now(const char* id) {
    if (id == nullptr || id[0] == '\0')
        return LP_INVALID_ARGUMENT; /* malformed id */
    return LP_NOT_LINKED; /* no session: no queue to jump */
}

LpStatus lp_streaming_tick(void) {
    return LP_NOT_LINKED; /* no session: no frame to pump */
}

/* ---- Spot projector pass (E-3 remainder, design §6) ------------- */
/* The PURE functions (origin, range, to_tc, inside_cone,
 * focus_lod, diffuse_edge_fade, ambient_radial_falloff,
 * projector_lod, resolve) are computed by the stub for real
 * — pure math over their inputs, the same standing as
 * lp_spot_shadow_priority, lp_light_fade_visibility,
 * lp_mesh_lod_select_detail and lp_filament_intensity_candela.
 * The session calls (prefetch, texture_width) fail honestly
 * (LP_NOT_LINKED) against the stub: no texture store exists,
 * no texture is ever resident, and no width is ever
 * remembered here. */

namespace {

/* Trunk Vec3.normalized(): (0,0,1) for a near-zero vector
 * (length <= 1e-12) — a degenerate rotation never yields NaN. */
void projector_normalize(float v[3]) {
    float len = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (len > 1e-12f) {
        v[0] /= len;
        v[1] /= len;
        v[2] /= len;
    } else {
        v[0] = 0.0f;
        v[1] = 0.0f;
        v[2] = 1.0f;
    }
}

/* Trunk Quat.rotate (Math.kt): u = (x,y,z); t = 2(u x v);
 * v' = v + t*w + u x t. The quaternion is taken as given
 * (the scene's render rotation is unit length). */
void projector_rotate(const float q[4], const float v[3], float out[3]) {
    float ux = q[0], uy = q[1], uz = q[2], w = q[3];
    float cx = uy * v[2] - uz * v[1];
    float cy = uz * v[0] - ux * v[2];
    float cz = ux * v[1] - uy * v[0];
    float tx = 2.0f * cx, ty = 2.0f * cy, tz = 2.0f * cz;
    float dx = uy * tz - uz * ty;
    float dy = uz * tx - ux * tz;
    float dz = ux * ty - uy * tx;
    out[0] = v[0] + tx * w + dx;
    out[1] = v[1] + ty * w + dy;
    out[2] = v[2] + tz * w + dz;
}

/* fov/2 coerced into the Filament cone range (same clamp as
 * lp_spot_cone_angles), with the half-angle capped just
 * below pi/2 so the float tan(pi/2) sign-flip cannot make
 * `dist` negative. */
float projector_clamped_half_fov(float fov) {
    float half = fov / 2.0f;
    if (half < LP_SPOT_CONE_MIN_RAD) half = LP_SPOT_CONE_MIN_RAD;
    if (half > LP_PROJECTOR_HALF_FOV_MAX_RAD)
        half = LP_PROJECTOR_HALF_FOV_MAX_RAD;
    return half;
}

float projector_coerced_scale(float s) {
    return s < LP_PROJECTOR_MIN_SCALE ? LP_PROJECTOR_MIN_SCALE : s;
}

} // namespace

int lp_projector_origin(const float position[3],
                        const float rotation_xyzw[4],
                        const float scale[3],
                        float fov,
                        float origin_out[3]) {
    if (position == nullptr || rotation_xyzw == nullptr ||
        scale == nullptr || origin_out == nullptr)
        return 1;
    float s[3];
    s[0] = projector_coerced_scale(scale[0]);
    s[1] = projector_coerced_scale(scale[1]);
    s[2] = projector_coerced_scale(scale[2]);
    float at_in[3] = {0.0f, 0.0f, -s[2] * 0.5f};
    float at[3];
    projector_rotate(rotation_xyzw, at_in, at);
    float np[3];
    np[0] = position[0] + at[0];
    np[1] = position[1] + at[1];
    np[2] = position[2] + at[2];
    float axis[3] = {at[0], at[1], at[2]};
    projector_normalize(axis);
    float dist = (s[1] * 0.5f) /
                 std::tan(projector_clamped_half_fov(fov));
    origin_out[0] = np[0] - axis[0] * dist;
    origin_out[1] = np[1] - axis[1] * dist;
    origin_out[2] = np[2] - axis[2] * dist;
    return 0;
}

float lp_projector_range(float radius, float scale_z) {
    float range = radius * 1.5f - projector_coerced_scale(scale_z);
    return range < LP_PROJECTOR_MIN_RANGE ? LP_PROJECTOR_MIN_RANGE
                                          : range;
}

int lp_projector_to_tc(const LpSpotProjector* projector,
                       const float world_pos[3],
                       LpProjectedTc* out) {
    if (projector == nullptr || world_pos == nullptr || out == nullptr)
        return 1;
    out->u = 0.5f;
    out->v = 0.5f;
    out->clipped = 1;
    float dx = world_pos[0] - projector->center[0];
    float dy = world_pos[1] - projector->center[1];
    float dz = world_pos[2] - projector->center[2];
    float center_dist =
        std::sqrt(dx * dx + dy * dy + dz * dz);
    if (center_dist >= projector->size) return 0;
    float rx = world_pos[0] - projector->origin[0];
    float ry = world_pos[1] - projector->origin[1];
    float rz = world_pos[2] - projector->origin[2];
    float z = rx * projector->axis[0] + ry * projector->axis[1] +
              rz * projector->axis[2];
    if (z < projector->near) return 0;
    float x = rx * projector->right[0] + ry * projector->right[1] +
              rz * projector->right[2];
    float y = rx * projector->up[0] + ry * projector->up[1] +
              rz * projector->up[2];
    out->u = 0.5f + 0.5f * (x / (z * projector->tan_half_fov *
                                  projector->aspect));
    out->v = 0.5f + 0.5f * (y / (z * projector->tan_half_fov));
    out->clipped = 0;
    return 0;
}

int lp_projector_inside_cone(const LpProjectedTc* tc) {
    if (tc == nullptr) return 0;
    if (tc->clipped != 0) return 0;
    return (tc->u > 0.0f && tc->u < 1.0f && tc->v > 0.0f &&
            tc->v < 1.0f)
               ? 1
               : 0;
}

float lp_projector_focus_lod(float light_distance,
                            float focus,
                            float range,
                            float proj_lod) {
    float diff;
    if (range <= 0.0f) {
        diff = (light_distance > focus) ? 1.0f : 0.0f;
    } else {
        diff = (light_distance - focus) / range;
        if (diff < 0.0f) diff = 0.0f;
        if (diff > 1.0f) diff = 1.0f;
    }
    return diff * proj_lod;
}

float lp_projector_diffuse_edge_fade(float u, float v,
                                     float lod, float proj_lod) {
    if (proj_lod <= 0.0f) return 1.0f;
    float det = lod / (proj_lod * 0.5f);
    if (det > 1.0f) det = 1.0f;
    float edge = 0.25f * det;
    if (edge <= 0.0f) return 1.0f;
    float dx = 0.5f - std::fabs(u - 0.5f);
    float dy = 0.5f - std::fabs(v - 0.5f);
    float d = dx < dy ? dx : dy;
    float fade = d / edge;
    if (fade < 0.0f) fade = 0.0f;
    if (fade > 1.0f) fade = 1.0f;
    return fade;
}

float lp_projector_ambient_radial_falloff(float u, float v) {
    float dx = u - 0.5f;
    float dy = v - 0.5f;
    float d = dx * dx + dy * dy;
    float falloff = (0.25f - d) / 0.25f;
    if (falloff < 0.0f) falloff = 0.0f;
    if (falloff > 1.0f) falloff = 1.0f;
    return falloff;
}

float lp_projector_lod(int32_t texture_width) {
    if (texture_width <= 1) return 0.0f;
    return std::log2(static_cast<float>(texture_width));
}

int lp_spot_projector_resolve(const LpFilamentLightSpec* spec,
                              const LpLightImageParams* image,
                              const float rotation_xyzw[4],
                              const float scale[3],
                              int32_t texture_width,
                              LpSpotProjector* out) {
    if (spec == nullptr || image == nullptr ||
        rotation_xyzw == nullptr || scale == nullptr || out == nullptr)
        return 1;
    if (spec->is_spot == 0) return 1;
    if (spec->projection_texture[0] == '\0') return 1;
    if (texture_width <= 0) return 1;
    float s[3];
    s[0] = projector_coerced_scale(scale[0]);
    s[1] = projector_coerced_scale(scale[1]);
    s[2] = projector_coerced_scale(scale[2]);
    float right_in[3] = {1.0f, 0.0f, 0.0f};
    float up_in[3] = {0.0f, 1.0f, 0.0f};
    float axis_in[3] = {0.0f, 0.0f, -1.0f};
    float right[3], up[3], axis[3];
    projector_rotate(rotation_xyzw, right_in, right);
    projector_rotate(rotation_xyzw, up_in, up);
    projector_rotate(rotation_xyzw, axis_in, axis);
    projector_normalize(right);
    projector_normalize(up);
    projector_normalize(axis);
    float tan_half = std::tan(projector_clamped_half_fov(image->fov));
    float dist = (s[1] * 0.5f) / tan_half;
    float origin[3];
    if (lp_projector_origin(spec->position, rotation_xyzw, scale,
                            image->fov, origin) != 0)
        return 1;
    float size = spec->radius * 1.5f;
    float near_plane = dist;
    float far_plane = size + dist - s[2];
    out->local_id = spec->local_id;
    std::strncpy(out->texture, spec->projection_texture,
                 sizeof(out->texture) - 1);
    out->texture[sizeof(out->texture) - 1] = '\0';
    for (int i = 0; i < 3; i++) {
        out->origin[i] = origin[i];
        out->axis[i] = axis[i];
        out->right[i] = right[i];
        out->up[i] = up[i];
        out->center[i] = spec->position[i];
    }
    out->tan_half_fov = tan_half;
    out->aspect = s[0] / s[1];
    out->near = near_plane;
    out->far = far_plane;
    out->range = far_plane - near_plane < LP_PROJECTOR_MIN_RANGE
                     ? LP_PROJECTOR_MIN_RANGE
                     : far_plane - near_plane;
    out->focus = image->focus;
    out->ambiance = image->ambiance;
    out->proj_lod = lp_projector_lod(texture_width);
    out->color_r = spec->color_r * spec->color_a;
    out->color_g = spec->color_g * spec->color_a;
    out->color_b = spec->color_b * spec->color_a;
    out->falloff = spec->light_falloff;
    out->size = size;
    return 0;
}

LpStatus lp_projector_prefetch_texture(const char* texture_uuid) {
    if (texture_uuid == nullptr || texture_uuid[0] == '\0')
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: no texture store exists */
}

LpStatus lp_projector_texture_width(const char* texture_uuid,
                                    int32_t* width_out) {
    if (texture_uuid == nullptr || texture_uuid[0] == '\0' ||
        width_out == nullptr)
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: no width is remembered */
}

/* ---- Material pass: postLighting term + spot-entity suppression -- */
/* PURE functions (prim_lit.mat postLighting term,
 * selectBoundProjector, syncLights suppression,
 * Materials.reproject): the stub computes them for real — no
 * session, no network — the same standing as the lp_projector_*
 * pure functions. No session function exists in this section
 * (D-MAT-L2): the bound-projector state is shell-side
 * material-instance state. */
float lp_material_srgb_to_linear(float c) {
    if (c <= LP_MATERIAL_SRGB_THRESHOLD) return c / 12.92f;
    return std::pow((c + 0.055f) / 1.055f, 2.4f);
}

float lp_material_distance_attenuation(float center_distance,
                                      float size, float falloff) {
    if (size <= 0.0f) return 0.0f;
    float n = (center_distance / size + falloff) / (1.0f + falloff);
    if (n < 0.0f) n = 0.0f;
    if (n > 1.0f) n = 1.0f;
    float a = 1.0f - n;
    return a * a * 2.0f;
}

void lp_material_dlit(const float color[3],
                      const float texel_rgb[3], float texel_a,
                      float edge_fade, float out[3]) {
    if (color == nullptr || texel_rgb == nullptr || out == nullptr)
        return;
    for (int i = 0; i < 3; i++)
        out[i] = color[i] * texel_rgb[i] * texel_a * edge_fade;
}

void lp_material_projector_diffuse(const float dlit[3],
                                   float dist_atten, float shadow,
                                   const float albedo[3], float nl,
                                   float out[3]) {
    if (dlit == nullptr || albedo == nullptr || out == nullptr)
        return;
    for (int i = 0; i < 3; i++)
        out[i] = dlit[i] * LP_MATERIAL_PROJECTOR_INTENSITY *
                 dist_atten * shadow *
                 (albedo[i] / LP_MATERIAL_PROJECTOR_PI) * nl;
}

void lp_material_amb_rgb(const float tex_rgb[3], float tex_a,
                         float u, float v, float out[3]) {
    if (tex_rgb == nullptr || out == nullptr) return;
    float radial = lp_projector_ambient_radial_falloff(u, v);
    for (int i = 0; i < 3; i++)
        out[i] = tex_rgb[i] * tex_a * radial;
}

float lp_material_amb_da(float ambiance, float nl,
                         float dist_atten) {
    float da = ambiance * (1.0f + (nl * nl * 0.5f + 0.5f));
    da *= dist_atten;
    float cap = 1.0f - nl;
    return da < cap ? da : cap;
}

void lp_material_projector_ambiance(float amb_da,
                                    const float color[3],
                                    const float amb_rgb[3],
                                    const float albedo[3],
                                    float out[3]) {
    if (color == nullptr || amb_rgb == nullptr ||
        albedo == nullptr || out == nullptr)
        return;
    for (int i = 0; i < 3; i++)
        out[i] = amb_da * color[i] * amb_rgb[i] *
                 LP_MATERIAL_PROJECTOR_INTENSITY *
                 (albedo[i] / LP_MATERIAL_PROJECTOR_PI);
}

int lp_material_projector_term(const LpSpotProjector* projector,
                               float shadow,
                               const float world_pos[3],
                               const float normal[3],
                               const float albedo[3],
                               const float diffuse_texel[4],
                               const float amb_texel[4],
                               float out_rgb[3]) {
    if (out_rgb != nullptr) {
        out_rgb[0] = 0.0f;
        out_rgb[1] = 0.0f;
        out_rgb[2] = 0.0f;
    }
    if (projector == nullptr || world_pos == nullptr ||
        normal == nullptr || albedo == nullptr ||
        diffuse_texel == nullptr || amb_texel == nullptr ||
        out_rgb == nullptr)
        return 0;
    LpProjectedTc tc{};
    if (lp_projector_to_tc(projector, world_pos, &tc) != 0 ||
        tc.clipped != 0)
        return 0;
    if (lp_projector_inside_cone(&tc) == 0) return 0;
    float l_dist = 0.0f;
    for (int i = 0; i < 3; i++)
        l_dist += (world_pos[i] - projector->center[i]) *
                  projector->axis[i];
    float lod = lp_projector_focus_lod(l_dist, projector->focus,
                                       projector->range,
                                       projector->proj_lod);
    float edge_fade = lp_projector_diffuse_edge_fade(
        tc.u, tc.v, lod, projector->proj_lod);
    float decoded_diffuse[3];
    for (int i = 0; i < 3; i++)
        decoded_diffuse[i] =
            lp_material_srgb_to_linear(diffuse_texel[i]);
    float color[3] = {projector->color_r, projector->color_g,
                      projector->color_b};
    float dlit[3];
    lp_material_dlit(color, decoded_diffuse, diffuse_texel[3],
                     edge_fade, dlit);
    float center_dist = 0.0f;
    for (int i = 0; i < 3; i++) {
        float d = world_pos[i] - projector->center[i];
        center_dist += d * d;
    }
    center_dist = std::sqrt(center_dist);
    float dist_atten = lp_material_distance_attenuation(
        center_dist, projector->size, projector->falloff);
    float l_vec[3];
    float l_len = 0.0f;
    for (int i = 0; i < 3; i++) {
        l_vec[i] = projector->origin[i] - world_pos[i];
        l_len += l_vec[i] * l_vec[i];
    }
    l_len = std::sqrt(l_len);
    float nl = 0.0f;
    if (l_len > 0.0f) {
        for (int i = 0; i < 3; i++)
            nl += normal[i] * (l_vec[i] / l_len);
        if (nl < 0.0f) nl = 0.0f;
    }
    float diffuse[3];
    lp_material_projector_diffuse(dlit, dist_atten, shadow, albedo,
                                  nl, diffuse);
    float decoded_amb[3];
    for (int i = 0; i < 3; i++)
        decoded_amb[i] = lp_material_srgb_to_linear(amb_texel[i]);
    float amb_rgb[3];
    lp_material_amb_rgb(decoded_amb, amb_texel[3], tc.u, tc.v,
                        amb_rgb);
    float amb_da = lp_material_amb_da(projector->ambiance, nl,
                                      dist_atten);
    float amb[3];
    lp_material_projector_ambiance(amb_da, color, amb_rgb, albedo,
                                   amb);
    for (int i = 0; i < 3; i++)
        out_rgb[i] = diffuse[i] + amb[i];
    return 1;
}

int lp_material_projector_select(const LpProjectorCandidate* candidates,
                                 int32_t count,
                                 const int32_t* widths,
                                 int32_t* index_out) {
    if (index_out != nullptr) *index_out = -1;
    if (candidates == nullptr || widths == nullptr ||
        index_out == nullptr || count < 0)
        return 1;
    for (int32_t i = 0; i < count; i++) {
        if (candidates[i].spec.is_spot == 0) continue;
        if (candidates[i].spec.projection_texture[0] == '\0')
            continue;
        if (widths[i] <= 0) continue;
        *index_out = i;
        return 0;
    }
    return 1;
}

int lp_material_projector_suppressed(int64_t local_id,
                                    int64_t bound_local_id) {
    if (bound_local_id < 0) return 0;
    return local_id == bound_local_id ? 1 : 0;
}

int lp_material_projector_from_resolved(const LpSpotProjector* projector,
                                        LpMaterialProjector* out) {
    if (projector == nullptr || out == nullptr) return 1;
    out->use = 1;
    for (int i = 0; i < 3; i++) {
        out->origin[i] = projector->origin[i];
        out->axis[i] = projector->axis[i];
        out->right[i] = projector->right[i];
        out->up[i] = projector->up[i];
        out->center[i] = projector->center[i];
    }
    out->tan_half_fov = projector->tan_half_fov;
    out->aspect = projector->aspect;
    out->near = projector->near;
    out->range = projector->range;
    out->focus = projector->focus;
    out->ambiance = projector->ambiance;
    out->proj_lod = projector->proj_lod;
    out->color_r = projector->color_r;
    out->color_g = projector->color_g;
    out->color_b = projector->color_b;
    out->falloff = projector->falloff;
    out->size = projector->size;
    out->shadow = LP_MATERIAL_PROJECTOR_SHADOW;
    std::strncpy(out->texture, projector->texture,
                 sizeof(out->texture) - 1);
    out->texture[sizeof(out->texture) - 1] = '\0';
    return 0;
}

int lp_material_projector_clear(LpMaterialProjector* out) {
    if (out == nullptr) return 1;
    out->use = 0;
    return 0;
}

/* ---- U-65 Omnifilter + CmdLine — stub ------------------------------- */
/* PURE functions (MessageRuleEngine / MessageHaystack / CmdLine):
 * the stub computes them for real — no session, no network — the
 * same standing as lp_light_fade_visibility,
 * lp_mesh_lod_select_detail and lp_filament_intensity_candela.
 * The session getters fail honestly (return 1) and the actions
 * validate their arguments then return LP_NOT_LINKED, the way
 * every prior cycle's stub does. The stub does NOT validate
 * JSON shape for lp_omnifilter_set_rules (no JSON parser here):
 * LP_INVALID_ARGUMENT for malformed JSON is the real export's
 * behaviour, recorded not probed. Lowercasing is ASCII-only
 * (std::tolower); the core's lowercase() is Unicode-aware —
 * vectors are ASCII, and the difference is recorded here, not
 * hidden. Regex is std::regex ECMAScript; the core uses Kotlin
 * Regex — vectors use only constructs valid in both. */

static std::string u65_lower_ascii(const std::string& s) {
    std::string out = s;
    for (size_t i = 0; i < out.size(); i++)
        out[i] = static_cast<char>(
            std::tolower(static_cast<unsigned char>(out[i])));
    return out;
}

static std::string u65_trim(const std::string& s) {
    size_t first = 0;
    while (first < s.size() &&
           std::isspace(static_cast<unsigned char>(s[first])))
        first++;
    size_t last = s.size();
    while (last > first &&
           std::isspace(static_cast<unsigned char>(s[last - 1])))
        last--;
    return s.substr(first, last - first);
}

/* Copy `value` into `out` when it fits (value + NUL <= out_len);
 * return 0 on success, 1 on any bad argument or overflow,
 * writing nothing — the u63_copy_out convention. */
static int u65_copy_out(const std::string& value, char* out,
                        size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    if (value.size() + 1 > out_len) return 1;
    std::memcpy(out, value.c_str(), value.size() + 1);
    return 0;
}

static std::vector<std::string> u65_split_ws(const std::string& s) {
    std::vector<std::string> parts;
    std::string cur;
    for (size_t i = 0; i < s.size(); i++) {
        char c = s[i];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            if (!cur.empty()) {
                parts.push_back(cur);
                cur.clear();
            }
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) parts.push_back(cur);
    return parts;
}

/* Strict float token: Kotlin's toFloatOrNull() shape — optional
 * sign, digits with an optional fraction, optional exponent, or
 * NaN / Inf. strtof() alone would also take hex floats ("0x10"),
 * which Kotlin rejects, so the token is validated first. */
static int u65_parse_float(const std::string& token, float* out) {
    if (token.empty() || out == nullptr) return 0;
    std::string lower = u65_lower_ascii(token);
    if (lower == "nan" || lower == "+nan" || lower == "-nan" ||
        lower == "inf" || lower == "+inf" || lower == "-inf" ||
        lower == "infinity" || lower == "+infinity" ||
        lower == "-infinity") {
        char* end = nullptr;
        *out = std::strtof(token.c_str(), &end);
        return (end != nullptr && *end == '\0') ? 1 : 0;
    }
    size_t i = 0;
    if (token[i] == '+' || token[i] == '-') i++;
    int digits = 0;
    while (i < token.size() && std::isdigit(
               static_cast<unsigned char>(token[i]))) {
        i++;
        digits++;
    }
    if (i < token.size() && token[i] == '.') {
        i++;
        while (i < token.size() && std::isdigit(
                   static_cast<unsigned char>(token[i]))) {
            i++;
            digits++;
        }
    }
    if (digits == 0) return 0;
    if (i < token.size() && (token[i] == 'e' || token[i] == 'E')) {
        i++;
        if (i < token.size() && (token[i] == '+' || token[i] == '-'))
            i++;
        int exp_digits = 0;
        while (i < token.size() && std::isdigit(
                   static_cast<unsigned char>(token[i]))) {
            i++;
            exp_digits++;
        }
        if (exp_digits == 0) return 0;
    }
    if (i != token.size()) return 0;
    char* end = nullptr;
    *out = std::strtof(token.c_str(), &end);
    return (end != nullptr && *end == '\0') ? 1 : 0;
}

static int u65_parse_int(const std::string& token, int* out) {
    if (token.empty() || out == nullptr) return 0;
    errno = 0;
    char* end = nullptr;
    long value = std::strtol(token.c_str(), &end, 10);
    if (end == nullptr || *end != '\0' || errno == ERANGE) return 0;
    if (value < INT_MIN || value > INT_MAX) return 0;
    *out = static_cast<int>(value);
    return 1;
}

/* Bit index of a source type in the LpOmnifilterRule.types
 * bitmask (declaration order), or -1 for an invalid type. */
static int u65_source_bit(int source_type) {
    switch (source_type) {
        case LP_SOURCE_LOCAL_CHAT: return 0;
        case LP_SOURCE_GROUP_CHAT: return 1;
        case LP_SOURCE_NOTICE: return 2;
        case LP_SOURCE_INVITE: return 3;
        case LP_SOURCE_INSTANT_MESSAGE: return 4;
        case LP_SOURCE_OBJECT_CHAT: return 5;
        case LP_SOURCE_OBJECT_IM: return 6;
        case LP_SOURCE_DIALOG: return 7;
        case LP_SOURCE_FRIENDSHIP: return 8;
        case LP_SOURCE_OFFER: return 9;
        case LP_SOURCE_TP_LURE: return 10;
        case LP_SOURCE_TP_REQUEST: return 11;
        case LP_SOURCE_LOAD_URL: return 12;
        default: return -1;
    }
}

int lp_omnifilter_source_from_ordinal(int ordinal) {
    switch (ordinal) {
        case 0: return LP_SOURCE_LOCAL_CHAT;
        case 1: return LP_SOURCE_GROUP_CHAT;
        case 2: return LP_SOURCE_NOTICE;
        case 3: return LP_SOURCE_INVITE;
        case 4: return LP_SOURCE_INSTANT_MESSAGE;
        case 5: return LP_SOURCE_OBJECT_CHAT;
        case 6: return LP_SOURCE_OBJECT_IM;
        case 8: return LP_SOURCE_DIALOG;
        case 9: return LP_SOURCE_FRIENDSHIP;
        case 10: return LP_SOURCE_OFFER;
        case 11: return LP_SOURCE_TP_LURE;
        case 12: return LP_SOURCE_TP_REQUEST;
        case 13: return LP_SOURCE_LOAD_URL;
        default: return -1; /* 7 (ScriptError, dropped) + unknown */
    }
}

int lp_omnifilter_match_kind_from_ordinal(int ordinal) {
    if (ordinal >= 0 && ordinal <= 2) return ordinal;
    return -1;
}

/* Shared sender/content match; `full` selects regex FULL
 * (sender) vs SEARCH (content). */
static int u65_match_impl(const char* needle, const char* haystack,
                          int kind, int case_insensitive, int full) {
    std::string n = needle != nullptr ? needle : "";
    std::string h = haystack != nullptr ? haystack : "";
    if (kind == LP_MATCH_REGEX) {
        try {
            std::regex::flag_type flags = std::regex::ECMAScript;
            if (case_insensitive) flags |= std::regex::icase;
            std::regex re(n, flags);
            return full ? (std::regex_match(h, re) ? 1 : 0)
                        : (std::regex_search(h, re) ? 1 : 0);
        } catch (const std::regex_error&) {
            return 0; /* invalid regex never matches */
        }
    }
    if (kind != LP_MATCH_EXACT && kind != LP_MATCH_SUBSTRING)
        return 0; /* unknown kind never matches */
    if (case_insensitive) {
        n = u65_lower_ascii(n);
        h = u65_lower_ascii(h);
    }
    if (kind == LP_MATCH_SUBSTRING)
        return h.find(n) != std::string::npos ? 1 : 0;
    return h == n ? 1 : 0;
}

int lp_omnifilter_match_strings(const char* needle,
                                const char* haystack,
                                int kind,
                                int case_insensitive) {
    return u65_match_impl(needle, haystack, kind, case_insensitive, 1);
}

int lp_omnifilter_search_strings(const char* needle,
                                 const char* haystack,
                                 int kind,
                                 int case_insensitive) {
    return u65_match_impl(needle, haystack, kind, case_insensitive, 0);
}

int lp_omnifilter_rule_matches(const LpOmnifilterRule* rule,
                               const char* sender,
                               const char* content,
                               const char* region,
                               const char* owner_id,
                               int source_type) {
    if (rule == nullptr) return 0;
    if (rule->enabled == 0) return 0;
    const char* s = sender != nullptr ? sender : "";
    const char* c = content != nullptr ? content : "";
    if (rule->sender[0] != '\0' &&
        !u65_match_impl(rule->sender, s, rule->sender_match,
                        rule->sender_case_insensitive, 1))
        return 0;
    if (rule->owner_id[0] != '\0') {
        if (owner_id == nullptr || owner_id[0] == '\0') return 0;
        if (std::strcmp(rule->owner_id, owner_id) != 0) return 0;
    }
    if (rule->region[0] != '\0') {
        if (region == nullptr || region[0] == '\0') return 0;
        if (std::strcmp(rule->region, region) != 0) return 0;
    }
    if (rule->types != 0) {
        int bit = u65_source_bit(source_type);
        if (bit < 0) return 0;
        if ((rule->types & (1u << bit)) == 0) return 0;
    }
    if (rule->content[0] != '\0' &&
        !u65_match_impl(rule->content, c, rule->content_match,
                        rule->content_case_insensitive, 0))
        return 0;
    return 1;
}

int lp_omnifilter_reply_delay_ms(double seconds) {
    if (std::isnan(seconds)) return 0;
    if (seconds <= 0.0) return 0;
    if (seconds >= LP_OMNIFILTER_REPLY_DELAY_MAX_S) return 3000;
    return static_cast<int>(seconds * 1000.0); /* truncate, Kotlin .toInt() */
}

int lp_omnifilter_dialog_content(const char* message,
                                 const char* const* buttons,
                                 int button_count,
                                 char* out, size_t out_len) {
    if (out == nullptr || out_len == 0 || button_count < 0) return 0;
    if (button_count > 0 && buttons == nullptr) return 0;
    std::string built = message != nullptr ? message : "";
    for (int i = 0; i < button_count; i++) {
        built += "\nbutton_name=";
        if (buttons[i] != nullptr) built += buttons[i];
    }
    return u65_copy_out(built, out, out_len) == 0 ? 1 : 0;
}

static int u65_hex_value(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static std::string u65_url_unescape(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '%' && i + 2 < s.size()) {
            int hi = u65_hex_value(s[i + 1]);
            int lo = u65_hex_value(s[i + 2]);
            if (hi >= 0 && lo >= 0) {
                out += static_cast<char>(hi * 16 + lo);
                i += 2;
                continue;
            }
        }
        out += s[i];
    }
    return out;
}

int lp_omnifilter_parse_offer_region(const char* description,
                                     char* out, size_t out_len) {
    if (description == nullptr || out == nullptr || out_len == 0)
        return 0;
    std::string trimmed = u65_trim(description);
    if (trimmed.empty()) return 0;
    if (trimmed.find("://") != std::string::npos) {
        std::vector<std::string> tokens;
        std::string cur;
        for (size_t i = 0; i < trimmed.size(); i++) {
            if (trimmed[i] == '/') {
                if (!cur.empty()) {
                    tokens.push_back(cur);
                    cur.clear();
                }
            } else {
                cur += trimmed[i];
            }
        }
        if (!cur.empty()) tokens.push_back(cur);
        if (tokens.size() != 7)
            return u65_copy_out("UnknownRegion", out, out_len) == 0
                       ? 1
                       : 0;
        return u65_copy_out(u65_url_unescape(tokens[tokens.size() - 4]),
                            out, out_len) == 0
                   ? 1
                   : 0;
    }
    const std::string marker = "located at ";
    size_t at = trimmed.find(marker);
    if (at == std::string::npos) return 0;
    size_t start = at + marker.size();
    size_t lt = trimmed.find(" <", start);
    if (lt == std::string::npos) return 0;
    return u65_copy_out(trimmed.substr(start, lt - start), out,
                        out_len) == 0
               ? 1
               : 0;
}

/* The 20 shipped default words, in LpCmdLineCommand order. */
static const char* kU65CmdLineWords[LP_CMDLINE_COMMAND_COUNT] = {
    "gtp", "gth", "flr", "tph", "mapto", "dd", "key2name", "offertp",
    "calc", "cpcampos", "pstcampos", "rolld", "bw", "cao", "clrchat",
    "tp2cam", "tp2", "/touch", "/siton", "/standup",
};

int lp_cmdline_first_word(const char* line, char* out, size_t out_len) {
    if (line == nullptr || out == nullptr || out_len == 0) return 0;
    std::string t = u65_trim(line);
    if (t.empty()) {
        out[0] = '\0';
        return 0;
    }
    size_t end = t.find_first_of(" \t");
    std::string word = (end == std::string::npos)
                           ? t
                           : t.substr(0, end);
    return u65_copy_out(word, out, out_len) == 0 ? 1 : 0;
}

int lp_cmdline_args_after(const char* line, char* out, size_t out_len) {
    if (line == nullptr || out == nullptr || out_len == 0) return 0;
    std::string t = u65_trim(line);
    if (t.empty()) {
        out[0] = '\0';
        return 1;
    }
    size_t end = t.find_first_of(" \t");
    std::string args = (end == std::string::npos)
                           ? ""
                           : u65_trim(t.substr(end + 1));
    return u65_copy_out(args, out, out_len) == 0 ? 1 : 0;
}

int lp_cmdline_command_for_word(const char* word) {
    if (word == nullptr || word[0] == '\0') return -1;
    for (int i = 0; i < LP_CMDLINE_COMMAND_COUNT; i++) {
        if (std::strcmp(word, kU65CmdLineWords[i]) == 0) return i;
    }
    return -1;
}

const char* lp_cmdline_default_word(int command) {
    if (command < 0 || command >= LP_CMDLINE_COMMAND_COUNT) return nullptr;
    return kU65CmdLineWords[command];
}

int lp_cmdline_parse_position(const char* args, float xyz[3],
                              int* has_z) {
    if (args == nullptr || xyz == nullptr || has_z == nullptr)
        return 0;
    std::vector<std::string> parts = u65_split_ws(args);
    if (parts.size() < 2 || parts.size() > 3) return 0;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (!u65_parse_float(parts[0], &x)) return 0;
    if (!u65_parse_float(parts[1], &y)) return 0;
    if (parts.size() == 3) {
        if (!u65_parse_float(parts[2], &z)) return 0;
        *has_z = 1;
    } else {
        *has_z = 0;
    }
    xyz[0] = x;
    xyz[1] = y;
    xyz[2] = z;
    return 1;
}

int lp_cmdline_parse_dice(const char* args, int* dice_out,
                          int* faces_out) {
    if (args == nullptr || dice_out == nullptr || faces_out == nullptr)
        return 0;
    std::vector<std::string> parts = u65_split_ws(args);
    if (parts.size() > 2) return 0;
    int dice = LP_CMDLINE_DICE_DEFAULT;
    int faces = LP_CMDLINE_DICE_FACES_DEFAULT;
    if (parts.size() >= 1 && !u65_parse_int(parts[0], &dice)) return 0;
    if (parts.size() == 2 && !u65_parse_int(parts[1], &faces)) return 0;
    if (dice < LP_CMDLINE_DICE_MIN || dice > LP_CMDLINE_DICE_MAX)
        return 0;
    if (faces < LP_CMDLINE_DICE_FACES_MIN ||
        faces > LP_CMDLINE_DICE_FACES_MAX)
        return 0;
    *dice_out = dice;
    *faces_out = faces;
    return 1;
}

/* The calc evaluator (CmdLine.CalcParser): numbers, + - * /,
 * parentheses, unary minus. Mirrors the core's parser shape —
 * parseExpression / parseTerm / parseFactor with the same
 * failure points (bad syntax, division by zero, trailing
 * junk). A number is digits and '.' scanned greedily, the
 * way the core scans; strtod() then converts exactly that
 * span. */
struct U65CalcParser {
    const char* text;
    size_t pos;
    size_t len;

    void skip_ws() {
        while (pos < len &&
               std::isspace(static_cast<unsigned char>(text[pos])))
            pos++;
    }
    int at_end() {
        skip_ws();
        return pos >= len ? 1 : 0;
    }
    int parse_expression(double* out) {
        double value = 0.0;
        if (!parse_term(&value)) return 0;
        while (true) {
            skip_ws();
            if (pos < len && text[pos] == '+') {
                pos++;
                double rhs = 0.0;
                if (!parse_term(&rhs)) return 0;
                value += rhs;
            } else if (pos < len && text[pos] == '-') {
                pos++;
                double rhs = 0.0;
                if (!parse_term(&rhs)) return 0;
                value -= rhs;
            } else {
                break;
            }
        }
        *out = value;
        return 1;
    }
    int parse_term(double* out) {
        double value = 0.0;
        if (!parse_factor(&value)) return 0;
        while (true) {
            skip_ws();
            if (pos < len && text[pos] == '*') {
                pos++;
                double rhs = 0.0;
                if (!parse_factor(&rhs)) return 0;
                value *= rhs;
            } else if (pos < len && text[pos] == '/') {
                pos++;
                double rhs = 0.0;
                if (!parse_factor(&rhs)) return 0;
                if (rhs == 0.0) return 0; /* division by zero */
                value /= rhs;
            } else {
                break;
            }
        }
        *out = value;
        return 1;
    }
    int parse_factor(double* out) {
        skip_ws();
        if (pos >= len) return 0;
        char c = text[pos];
        if (c == '(') {
            pos++;
            double value = 0.0;
            if (!parse_expression(&value)) return 0;
            skip_ws();
            if (pos >= len || text[pos] != ')') return 0;
            pos++;
            *out = value;
            return 1;
        }
        if (c == '-') {
            pos++;
            double value = 0.0;
            if (!parse_factor(&value)) return 0;
            *out = -value;
            return 1;
        }
        if (c == '+') {
            pos++;
            return parse_factor(out);
        }
        if (!std::isdigit(static_cast<unsigned char>(c)) && c != '.')
            return 0;
        size_t start = pos;
        while (pos < len &&
               (std::isdigit(static_cast<unsigned char>(text[pos])) ||
                text[pos] == '.'))
            pos++;
        std::string span(text + start, pos - start);
        char* end = nullptr;
        double value = std::strtod(span.c_str(), &end);
        if (end == nullptr || *end != '\0') return 0;
        *out = value;
        return 1;
    }
};

double lp_cmdline_evaluate_calc(const char* expression, int* ok) {
    if (ok == nullptr) return 0.0;
    *ok = 0;
    if (expression == nullptr) return 0.0;
    U65CalcParser parser;
    parser.text = expression;
    parser.pos = 0;
    parser.len = std::strlen(expression);
    double value = 0.0;
    if (!parser.parse_expression(&value)) return 0.0;
    if (!parser.at_end()) return 0.0;
    *ok = 1;
    return value;
}

int lp_cmdline_parse_camera_spec(const char* spec,
                                 float pos[3], float focus[3],
                                 float* roll) {
    if (spec == nullptr || pos == nullptr || focus == nullptr ||
        roll == nullptr)
        return 0;
    std::string s = spec;
    std::vector<std::string> parts;
    std::string cur;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '|') {
            parts.push_back(cur);
            cur.clear();
        } else {
            cur += s[i];
        }
    }
    parts.push_back(cur);
    if (parts.size() != 3) return 0;
    auto parse_vec = [](const std::string& text, float v[3]) -> int {
        std::vector<std::string> comps;
        std::string c;
        for (size_t i = 0; i < text.size(); i++) {
            if (text[i] == ',') {
                comps.push_back(u65_trim(c));
                c.clear();
            } else {
                c += text[i];
            }
        }
        comps.push_back(u65_trim(c));
        if (comps.size() != 3) return 0;
        for (int i = 0; i < 3; i++) {
            if (!u65_parse_float(comps[i], &v[i])) return 0;
        }
        return 1;
    };
    if (!parse_vec(parts[0], pos)) return 0;
    if (!parse_vec(parts[1], focus)) return 0;
    if (!u65_parse_float(u65_trim(parts[2]), roll)) return 0;
    return 1;
}

int lp_cmdline_format_camera_spec(const float pos[3],
                                  const float focus[3],
                                  float roll,
                                  char* out, size_t out_len) {
    if (pos == nullptr || focus == nullptr || out == nullptr ||
        out_len == 0)
        return 0;
    /* %.9g prints integral floats without a fraction ("128"),
     * the way CmdLine.formatFloat drops ".0" — equivalent for
     * the vector range (exotic exponents differ in letter case
     * from Kotlin's Float.toString; not a vector case). */
    char buf[256];
    int n = std::snprintf(buf, sizeof(buf),
                          "%.9g,%.9g,%.9g|%.9g,%.9g,%.9g|%.9g",
                          static_cast<double>(pos[0]),
                          static_cast<double>(pos[1]),
                          static_cast<double>(pos[2]),
                          static_cast<double>(focus[0]),
                          static_cast<double>(focus[1]),
                          static_cast<double>(focus[2]),
                          static_cast<double>(roll));
    if (n < 0 || static_cast<size_t>(n) >= sizeof(buf)) return 0;
    return u65_copy_out(buf, out, out_len) == 0 ? 1 : 0;
}

int lp_omnifilter_json(char* out, size_t out_len) {
    (void)out;
    (void)out_len;
    return 1; /* base_not_linked: no live document exists */
}

int lp_omnifilter_log_json(char* out, size_t out_len) {
    (void)out;
    (void)out_len;
    return 1; /* base_not_linked: no filter log exists */
}

int lp_omnifilter_capabilities_json(char* out, size_t out_len) {
    (void)out;
    (void)out_len;
    return 1; /* base_not_linked: no capability state exists */
}

int lp_omnifilter_settings_text(char* out, size_t out_len) {
    (void)out;
    (void)out_len;
    return 1; /* base_not_linked: no settings text exists */
}

int lp_cmdline_json(char* out, size_t out_len) {
    (void)out;
    (void)out_len;
    return 1; /* base_not_linked: no cmdline state exists */
}

LpStatus lp_omnifilter_set_rules(const char* json) {
    if (json == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing to replace */
}

LpStatus lp_omnifilter_load_text(const char* text) {
    if (text == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing to load into */
}

LpStatus lp_cmdline_set_enabled(int enabled) {
    if (enabled != 0 && enabled != 1) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing to toggle */
}

/* ---- E-4 Water fog — stub ------------------------------------------- */
/* PURE functions (WaterFog.kt): the stub computes them for real — no
 * session, no network — the same standing as lp_material_srgb_to_linear
 * and the lp_projector_* pure functions. There is NO session function in
 * this section (D-FOG-L1): the per-sync parameters are resolved by
 * lp_water_fog_resolve and the per-frame push into material instances
 * (the trunk's Materials.refog) is shell-side material-instance state.
 * The fog colour is linearised with the same EOTF as
 * lp_material_srgb_to_linear (srgbF.glsl:26-42) — the double-precision
 * form lives in the static helper below; no second srgb symbol is
 * declared (D-FOG-L2). Degenerate rays (frag == eye, or a horizontal ray
 * with the eye above the plane) return 1 (D-FOG-L3) instead of the
 * trunk Kotlin's Double-inf division. */
static double fog_srgb_to_linear(double c) {
    if (c <= 0.04045) return c / 12.92;
    return std::pow((c + 0.055) / 1.055, 2.4);
}

int lp_water_fog_camera_under_water(double eye_z, double water_height) {
    return eye_z < water_height ? 1 : 0;
}

double lp_water_fog_modified_density(double density, double fog_mod,
                                     int underwater) {
    if (!underwater || fog_mod <= 0.0) return density;
    double mod = fog_mod;
    if (mod < 0.0) mod = 0.0;
    if (mod > 10.0) mod = 10.0;
    double d = density;
    if (d < 0.0 && std::fmod(mod, 1.0) != 0.0) d = 1.0;
    return std::pow(d, mod);
}

double lp_water_fog_ks(double light_dir_z) {
    double z = light_dir_z;
    if (z < LP_WATER_FOG_LIGHT_CLAMP) z = LP_WATER_FOG_LIGHT_CLAMP;
    return 1.0 / z;
}

int lp_water_fog_view_no_clip(const double frag_pos[3],
                              const double eye_pos[3],
                              double water_height, double density,
                              double ks, const double fog_color[3],
                              double out_rgb[3], double* out_alpha) {
    if (frag_pos == nullptr || eye_pos == nullptr ||
        fog_color == nullptr || out_rgb == nullptr || out_alpha == nullptr)
        return 1;
    double dx = frag_pos[0] - eye_pos[0];
    double dy = frag_pos[1] - eye_pos[1];
    double dz = frag_pos[2] - eye_pos[2];
    double len = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (len == 0.0) return 1; /* the eye->fragment ray is undefined */
    double vx = dx / len, vy = dy / len, vz = dz / len;
    double es = -vz;
    double e0 = water_height - eye_pos[2];
    if (e0 < 0.0) e0 = 0.0;
    double ix, iy, iz;
    if (eye_pos[2] < water_height) {
        ix = eye_pos[0]; iy = eye_pos[1]; iz = eye_pos[2];
    } else {
        if (vz == 0.0) return 1; /* horizontal ray never meets the plane */
        double t = (water_height - eye_pos[2]) / vz;
        ix = eye_pos[0] + vx * t;
        iy = eye_pos[1] + vy * t;
        iz = eye_pos[2] + vz * t;
    }
    double ddx = frag_pos[0] - ix;
    double ddy = frag_pos[1] - iy;
    double ddz = frag_pos[2] - iz;
    double depth = std::sqrt(ddx * ddx + ddy * ddy + ddz * ddz);
    double l = depth;
    if (l < LP_WATER_FOG_MIN_PATH_LENGTH) l = LP_WATER_FOG_MIN_PATH_LENGTH;
    double kd = density;
    double f = LP_WATER_FOG_F;
    double t1 = -kd * std::pow(f, ks * e0);
    double t2 = kd + ks * es;
    double t3 = std::pow(f, t2 * l) - 1.0;
    double light = std::pow(std::min(t1 / t2 * t3, 1.0),
                            1.0 / LP_WATER_FOG_LIGHT_EXPONENT);
    double d = std::pow(f, l * kd);
    out_rgb[0] = fog_srgb_to_linear(fog_color[0]) * light;
    out_rgb[1] = fog_srgb_to_linear(fog_color[1]) * light;
    out_rgb[2] = fog_srgb_to_linear(fog_color[2]) * light;
    *out_alpha = d;
    return 0;
}

int lp_water_fog_apply(const double color[3], const double frag_pos[3],
                       const double eye_pos[3], double water_height,
                       double density, double ks,
                       const double fog_color[3], double out[3]) {
    if (color == nullptr || frag_pos == nullptr || eye_pos == nullptr ||
        fog_color == nullptr || out == nullptr)
        return 1;
    if (frag_pos[2] > water_height) {
        out[0] = color[0]; out[1] = color[1]; out[2] = color[2];
        return 0;
    }
    double fog_rgb[3];
    double alpha = 0.0;
    int rc = lp_water_fog_view_no_clip(frag_pos, eye_pos, water_height,
                                       density, ks, fog_color,
                                       fog_rgb, &alpha);
    if (rc != 0) return rc;
    out[0] = color[0] * alpha + fog_rgb[0];
    out[1] = color[1] * alpha + fog_rgb[1];
    out[2] = color[2] * alpha + fog_rgb[2];
    return 0;
}

int lp_water_fog_resolve(double density, double fog_mod, int underwater,
                         double light_dir_z, const double fog_color[3],
                         double water_height, LpWaterFog* out) {
    if (fog_color == nullptr || out == nullptr) return 1;
    out->fog_color[0] = fog_color[0];
    out->fog_color[1] = fog_color[1];
    out->fog_color[2] = fog_color[2];
    out->density = lp_water_fog_modified_density(density, fog_mod,
                                                 underwater);
    out->ks = lp_water_fog_ks(light_dir_z);
    out->water_height = water_height;
    return 0;
}

/* ---- U-66 Director — keyframed machinima camera — stub -------------- */
/* PURE functions (Director.kt / DirectorSampler.kt / DirectorPlayback.kt
 * (frame clock) / DirectorPersistence.kt / OrbitCamera.kt / Camera.kt):
 * the stub computes them for real — pure math over their inputs, the
 * same standing as the lp_water_fog_* / lp_material_* pure functions.
 * The SESSION functions (set_track, get/set_track_text, play, stop,
 * end_for_teleport, scrub_to, resume, set_live_lock, tick,
 * frame_index_at, resolve_lock) return LP_NOT_LINKED — no track, no
 * machine, no scene exists in the stub — except the pure argument
 * checks (NULL / malformed lock), which return LP_INVALID_ARGUMENT
 * even against the stub (the lp_omnifilter_set_rules precedent).
 * lp_director_playback_state echoes IDLE and lp_director_track_time
 * echoes 0.0 (the viewer defaults — no playback exists without the
 * base); the stub never parrots caller values back as stored state. */

/* ---- Director vec/quat helpers (float, mirroring core Vec3/Quat) ---- */
static void dir_v3_sub(const float a[3], const float b[3], float out[3]) {
    out[0] = a[0] - b[0]; out[1] = a[1] - b[1]; out[2] = a[2] - b[2];
}
static void dir_v3_scale(const float a[3], float s, float out[3]) {
    out[0] = a[0] * s; out[1] = a[1] * s; out[2] = a[2] * s;
}
static float dir_v3_dot(const float a[3], const float b[3]) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}
static void dir_v3_cross(const float a[3], const float b[3], float out[3]) {
    out[0] = a[1] * b[2] - a[2] * b[1];
    out[1] = a[2] * b[0] - a[0] * b[2];
    out[2] = a[0] * b[1] - a[1] * b[0];
}
static float dir_v3_len(const float a[3]) {
    return std::sqrt(dir_v3_dot(a, a));
}
static void dir_v3_normalize(const float a[3], float out[3]) {
    float len = dir_v3_len(a);
    if (len > 1e-12f) { dir_v3_scale(a, 1.0f / len, out); return; }
    out[0] = 0.0f; out[1] = 0.0f; out[2] = 0.0f;
}
static float dir_q_dot(const float a[4], const float b[4]) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
}
/* Hamilton product (a * b). */
static void dir_q_mul(const float a[4], const float b[4], float out[4]) {
    out[0] = a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1];
    out[1] = a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0];
    out[2] = a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3];
    out[3] = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];
}
/* Quaternion rotating vector v: q * (v, 0) * q^-1 (unit q). */
static void dir_q_rotate(const float q[4], const float v[3], float out[3]) {
    float u[3] = {q[0], q[1], q[2]};
    float s = q[3];
    float uv[3], uuv[3];
    dir_v3_cross(u, v, uv);
    dir_v3_cross(u, uv, uuv);
    for (int i = 0; i < 3; i++)
        out[i] = v[i] + 2.0f * (s * uv[i] + uuv[i]);
}
/* Quaternion for a rotation about `axis` (unit) by `angle` radians. */
static void dir_q_around_axis(const float axis[3], float angle, float out[4]) {
    float half = angle * 0.5f;
    float s = std::sin(half);
    out[0] = axis[0] * s; out[1] = axis[1] * s; out[2] = axis[2] * s;
    out[3] = std::cos(half);
}

/* Shepperd's method, ported from CameraState.lookAt (Camera.kt). */
static void dir_look_at_quat(const float eye[3], const float target[3],
                             float out[4]) {
    float fwd[3];
    dir_v3_sub(target, eye, fwd);
    if (dir_v3_len(fwd) < 1e-6f) {
        out[0] = 0.0f; out[1] = 0.0f; out[2] = 0.0f; out[3] = 1.0f;
        return;
    }
    float f[3];
    dir_v3_normalize(fwd, f);
    float up0[3] = {0.0f, 0.0f, 1.0f};
    if (std::fabs(f[2]) > 0.999f) { up0[0] = 0.0f; up0[1] = 1.0f; up0[2] = 0.0f; }
    float f_dot_up = dir_v3_dot(f, up0);
    float z_in[3];
    for (int i = 0; i < 3; i++) z_in[i] = up0[i] - f[i] * f_dot_up;
    float z[3], y[3];
    dir_v3_normalize(z_in, z);
    dir_v3_cross(z, f, y);
    /* Rotation matrix with columns [f | y | z]. */
    float m00 = f[0], m01 = y[0], m02 = z[0];
    float m10 = f[1], m11 = y[1], m12 = z[1];
    float m20 = f[2], m21 = y[2], m22 = z[2];
    float trace = m00 + m11 + m22;
    if (trace > 0.0f) {
        float s = std::sqrt(trace + 1.0f) * 2.0f;
        out[0] = (m21 - m12) / s; out[1] = (m02 - m20) / s;
        out[2] = (m10 - m01) / s; out[3] = 0.25f * s;
    } else if (m00 > m11 && m00 > m22) {
        float s = std::sqrt(1.0f + m00 - m11 - m22) * 2.0f;
        out[0] = 0.25f * s; out[1] = (m01 + m10) / s;
        out[2] = (m02 + m20) / s; out[3] = (m21 - m12) / s;
    } else if (m11 > m22) {
        float s = std::sqrt(1.0f + m11 - m00 - m22) * 2.0f;
        out[0] = (m01 + m10) / s; out[1] = 0.25f * s;
        out[2] = (m12 + m21) / s; out[3] = (m02 - m20) / s;
    } else {
        float s = std::sqrt(1.0f + m22 - m00 - m11) * 2.0f;
        out[0] = (m02 + m20) / s; out[1] = (m12 + m21) / s;
        out[2] = 0.25f * s; out[3] = (m10 - m01) / s;
    }
}

/* ---- Director sampler (DirectorSampler.kt) ---- */

int lp_director_catmull_rom(const float p0[3], const float p1[3],
                            const float p2[3], const float p3[3],
                            float u, float out[3]) {
    if (p0 == nullptr || p1 == nullptr || p2 == nullptr || p3 == nullptr ||
        out == nullptr) return 1;
    float u2 = u * u;
    float u3 = u2 * u;
    for (int i = 0; i < 3; i++) {
        out[i] = 0.5f * ((2.0f * p1[i]) + (-p0[i] + p2[i]) * u +
                         (2.0f * p0[i] - 5.0f * p1[i] + 4.0f * p2[i] - p3[i]) * u2 +
                         (-p0[i] + 3.0f * p1[i] - 3.0f * p2[i] + p3[i]) * u3);
    }
    return 0;
}

int lp_director_nlerp(const float a[4], const float b[4], float t,
                      float out[4]) {
    if (a == nullptr || b == nullptr || out == nullptr) return 1;
    float bb[4];
    if (dir_q_dot(a, b) < 0.0f) {
        bb[0] = -b[0]; bb[1] = -b[1]; bb[2] = -b[2]; bb[3] = -b[3];
    } else {
        bb[0] = b[0]; bb[1] = b[1]; bb[2] = b[2]; bb[3] = b[3];
    }
    float x = a[0] + (bb[0] - a[0]) * t;
    float y = a[1] + (bb[1] - a[1]) * t;
    float z = a[2] + (bb[2] - a[2]) * t;
    float w = a[3] + (bb[3] - a[3]) * t;
    float len = std::sqrt(x * x + y * y + z * z + w * w);
    if (len > 1e-6f) {
        out[0] = x / len; out[1] = y / len; out[2] = z / len; out[3] = w / len;
    } else {
        out[0] = a[0]; out[1] = a[1]; out[2] = a[2]; out[3] = a[3];
    }
    return 0;
}

static float dir_smoothstep(double u) {
    double c = u < 0.0 ? 0.0 : (u > 1.0 ? 1.0 : u);
    return static_cast<float>(c * c * (3.0 - 2.0 * c));
}

static void dir_lerp_vec(const float a[3], const float b[3], float t,
                         float out[3]) {
    for (int i = 0; i < 3; i++) out[i] = a[i] + (b[i] - a[i]) * t;
}

/* Segment length, 16-step polyline (DirectorSampler.segmentLength). */
static double dir_segment_length_impl(const LpDirectorTrack* track, int index) {
    if (track == nullptr || track->keyframes == nullptr) return 0.0;
    int n = track->keyframe_count;
    if (index < 0 || index >= n - 1) return 0.0;
    const LpDirectorKeyframe& k0 = track->keyframes[index];
    const LpDirectorKeyframe& k1 = track->keyframes[index + 1];
    double length = 0.0;
    float prev[3] = {k0.position[0], k0.position[1], k0.position[2]};
    for (int s = 1; s <= 16; s++) {
        float u = static_cast<float>(s) / 16.0f;
        float p[3];
        if (track->curve == LP_DIRECTOR_STRAIGHT) {
            dir_lerp_vec(k0.position, k1.position, u, p);
        } else {
            const float* p0 = (index - 1 >= 0)
                ? track->keyframes[index - 1].position : k0.position;
            const float* p3 = (index + 2 < n)
                ? track->keyframes[index + 2].position : k1.position;
            lp_director_catmull_rom(p0, k0.position, k1.position, p3, u, p);
        }
        float d[3];
        dir_v3_sub(p, prev, d);
        length += static_cast<double>(dir_v3_len(d));
        prev[0] = p[0]; prev[1] = p[1]; prev[2] = p[2];
    }
    return length;
}

double lp_director_segment_length(const LpDirectorTrack* track, int32_t index) {
    return dir_segment_length_impl(track, static_cast<int>(index));
}

double lp_director_total_duration(const LpDirectorTrack* track) {
    if (track == nullptr || track->keyframes == nullptr) return 0.0;
    double total = 0.0;
    for (int i = 0; i + 1 < track->keyframe_count; i++)
        total += track->keyframes[i].duration_seconds;
    return total;
}

int32_t lp_director_segment_count(const LpDirectorTrack* track) {
    if (track == nullptr) return 0;
    int n = track->keyframe_count;
    return n > 1 ? n - 1 : 0;
}

double lp_director_mean_speed(const LpDirectorTrack* track, int32_t index) {
    if (track == nullptr) return 0.0;
    int n = track->keyframe_count;
    if (index < 0 || index >= n - 1) return 0.0;
    double d = track->keyframes[index].duration_seconds;
    if (d <= 0.0) return 0.0;
    return dir_segment_length_impl(track, static_cast<int>(index)) / d;
}

int lp_director_is_stop_segment(const LpDirectorTrack* track, int32_t index) {
    if (track == nullptr || track->keyframes == nullptr) return 0;
    if (index < 0 || index >= track->keyframe_count) return 0;
    return track->keyframes[index].stop ? 1 : 0;
}

/* Builds the frame for a sampled keyframe view (DirectorSampler.frameAt). */
static void dir_frame_at(const LpDirectorTrack* track,
                         const LpDirectorKeyframe* kf, const float rotation[4],
                         float fov, LpDirectorLockResolver resolver,
                         void* resolver_ctx, LpDirectorFrame* out) {
    const LpDirectorLockTarget* lock = kf->has_lock ? &kf->lock : nullptr;
    float lock_pos[3];
    int lock_resolved = 0;
    if (lock != nullptr && resolver != nullptr)
        lock_resolved = (resolver(lock, resolver_ctx, lock_pos) == 0);
    float fwd[3];
    static const float kForwardX[3] = {1.0f, 0.0f, 0.0f};
    dir_q_rotate(rotation, kForwardX, fwd);
    float focus[3];
    float focus_distance = 0.0f;
    int has_focus_distance = 0;
    if (lock != nullptr && lock_resolved) {
        focus[0] = lock_pos[0]; focus[1] = lock_pos[1]; focus[2] = lock_pos[2];
        float d[3];
        dir_v3_sub(lock_pos, kf->position, d);
        focus_distance = dir_v3_len(d);
        has_focus_distance = 1;
    } else {
        float d = track->lens.has_focus_distance
            ? track->lens.focus_distance
            : LP_DIRECTOR_DEFAULT_FOCUS_DISTANCE_METRES;
        for (int i = 0; i < 3; i++) focus[i] = kf->position[i] + fwd[i] * d;
        if (track->lens.has_focus_distance) {
            focus_distance = track->lens.focus_distance;
            has_focus_distance = 1;
        }
    }
    for (int i = 0; i < 3; i++) {
        out->position[i] = kf->position[i];
        out->rotation[i] = rotation[i];
        out->focus[i] = focus[i];
        out->camera_state.position[i] = kf->position[i];
        out->camera_state.rotation[i] = rotation[i];
        out->camera_state.focus[i] = focus[i];
    }
    out->rotation[3] = rotation[3];
    out->camera_state.rotation[3] = rotation[3];
    out->fov_radians = fov;
    out->camera_state.fov_radians = fov;
    out->camera_state.mode = LP_CAMERA_FLYCAM;
    out->has_focus_distance = has_focus_distance;
    out->focus_distance = focus_distance;
    out->has_lock = (lock != nullptr && lock_resolved) ? 1 : 0;
    if (out->has_lock) out->lock = *lock;
}

int lp_director_sample_at(const LpDirectorTrack* track, double time_seconds,
                          LpDirectorLockResolver resolver, void* resolver_ctx,
                          LpDirectorFrame* out) {
    if (track == nullptr || out == nullptr) return 1;
    if (track->keyframes == nullptr || track->keyframe_count <= 0) return 1;
    const LpDirectorKeyframe* kfs = track->keyframes;
    int n = track->keyframe_count;
    if (n == 1) {
        dir_frame_at(track, &kfs[0], kfs[0].rotation, kfs[0].fov_radians,
                     resolver, resolver_ctx, out);
        return 0;
    }
    double total = lp_director_total_duration(track);
    double t = time_seconds < 0.0 ? 0.0 : (time_seconds > total ? total : time_seconds);
    int seg = 0;
    while (seg < n - 2 && t >= kfs[seg + 1].time_seconds) seg++;
    const LpDirectorKeyframe& k0 = kfs[seg];
    const LpDirectorKeyframe& k1 = kfs[seg + 1];
    double span = k1.time_seconds - k0.time_seconds;
    double u = span > 0.0 ? (t - k0.time_seconds) / span : 0.0;
    if (track->smooth_start_end && (seg == 0 || seg == n - 2))
        u = static_cast<double>(dir_smoothstep(u));
    float position[3];
    if (track->curve == LP_DIRECTOR_STRAIGHT) {
        dir_lerp_vec(k0.position, k1.position, static_cast<float>(u), position);
    } else {
        const float* p0 = (seg - 1 >= 0) ? kfs[seg - 1].position : k0.position;
        const float* p3 = (seg + 2 < n) ? kfs[seg + 2].position : k1.position;
        lp_director_catmull_rom(p0, k0.position, k1.position, p3,
                                static_cast<float>(u), position);
    }
    float rotation[4];
    lp_director_nlerp(k0.rotation, k1.rotation, static_cast<float>(u), rotation);
    float fov = k0.fov_radians +
        (k1.fov_radians - k0.fov_radians) * static_cast<float>(u);
    LpDirectorKeyframe sampled;
    sampled = k0;
    sampled.time_seconds = t;
    sampled.position[0] = position[0]; sampled.position[1] = position[1];
    sampled.position[2] = position[2];
    for (int i = 0; i < 4; i++) sampled.rotation[i] = rotation[i];
    sampled.fov_radians = fov;
    sampled.duration_seconds = 0.0;
    sampled.lock = k0.lock;
    sampled.has_lock = k0.has_lock;
    dir_frame_at(track, &sampled, rotation, fov, resolver, resolver_ctx, out);
    return 0;
}

/* ---- Director validation (DirectorTrack.validate) ---- */
static int dir_name_blank(const char* name) {
    if (name == nullptr) return 1;
    for (const char* p = name; *p != '\0'; p++) {
        if (*p != ' ' && *p != '\t' && *p != '\n' && *p != '\r') return 0;
    }
    return 1;
}

static int dir_lock_well_formed_impl(const LpDirectorLockTarget* lock) {
    if (lock == nullptr) return 0;
    if (lock->kind == LP_DIRECTOR_LOCK_AVATAR) return lock->joint >= 0 ? 1 : 0;
    if (lock->kind == LP_DIRECTOR_LOCK_OBJECT) return lock->joint < 0 ? 1 : 0;
    return 0;
}

static int dir_validate_impl(const LpDirectorTrack* track, char* err_out,
                             size_t err_len) {
    if (track == nullptr) return -1;
    int errors = 0;
    char first_err[512];
    first_err[0] = '\0';
    /* Check order mirrors DirectorTrack.validate. */
    if (dir_name_blank(track->name)) {
        errors++;
        if (first_err[0] == '\0')
            std::snprintf(first_err, sizeof(first_err), "track name is blank");
    }
    if (track->keyframes == nullptr || track->keyframe_count == 0) {
        if (err_out != nullptr && err_len > 0) {
            std::strncpy(err_out, first_err, err_len - 1);
            err_out[err_len - 1] = '\0';
        }
        return errors;
    }
    const LpDirectorKeyframe* kfs = track->keyframes;
    int n = track->keyframe_count;
    if (kfs[0].time_seconds != 0.0) {
        errors++;
        if (first_err[0] == '\0')
            std::snprintf(first_err, sizeof(first_err),
                          "first keyframe must be at 0");
    }
    for (int i = 0; i < n; i++) {
        const LpDirectorKeyframe& kf = kfs[i];
        if (i > 0 && kf.time_seconds <= kfs[i - 1].time_seconds) {
            errors++;
            if (first_err[0] == '\0')
                std::snprintf(first_err, sizeof(first_err),
                              "keyframe %d time %g is not after %g", i,
                              kf.time_seconds, kfs[i - 1].time_seconds);
        }
        if (i < n - 1 && kf.duration_seconds <= 0.0) {
            errors++;
            if (first_err[0] == '\0')
                std::snprintf(first_err, sizeof(first_err),
                              "keyframe %d duration %g must be > 0", i,
                              kf.duration_seconds);
        }
        if (i < n - 1) {
            double gap = kfs[i + 1].time_seconds - kf.time_seconds;
            if (std::fabs(kf.duration_seconds - gap) > 1e-6) {
                errors++;
                if (first_err[0] == '\0')
                    std::snprintf(first_err, sizeof(first_err),
                                  "keyframe %d duration %g does not match the time to the next keyframe %g",
                                  i, kf.duration_seconds, gap);
            }
        }
        if (kf.fov_radians < LP_DIRECTOR_MIN_FOV_RADIANS ||
            kf.fov_radians > LP_DIRECTOR_MAX_FOV_RADIANS) {
            errors++;
            if (first_err[0] == '\0')
                std::snprintf(first_err, sizeof(first_err),
                              "keyframe %d fov %g outside 30..120 degrees", i,
                              static_cast<double>(kf.fov_radians));
        }
        int pos_finite = 1;
        for (int c = 0; c < 3; c++)
            if (!std::isfinite(kf.position[c])) pos_finite = 0;
        if (!pos_finite) {
            errors++;
            if (first_err[0] == '\0')
                std::snprintf(first_err, sizeof(first_err),
                              "keyframe %d position is not finite", i);
        }
        int rot_finite = 1;
        for (int c = 0; c < 4; c++)
            if (!std::isfinite(kf.rotation[c])) rot_finite = 0;
        if (!rot_finite) {
            errors++;
            if (first_err[0] == '\0')
                std::snprintf(first_err, sizeof(first_err),
                              "keyframe %d rotation is not finite", i);
        }
        float len2 = kf.rotation[0] * kf.rotation[0] +
                     kf.rotation[1] * kf.rotation[1] +
                     kf.rotation[2] * kf.rotation[2] +
                     kf.rotation[3] * kf.rotation[3];
        if (len2 < 0.999f || len2 > 1.001f) {
            errors++;
            if (first_err[0] == '\0')
                std::snprintf(first_err, sizeof(first_err),
                              "keyframe %d rotation is not a unit quaternion", i);
        }
        if (kf.has_lock && !dir_lock_well_formed_impl(&kf.lock)) {
            errors++;
            if (first_err[0] == '\0')
                std::snprintf(first_err, sizeof(first_err),
                              "keyframe %d lock is malformed", i);
        }
    }
    if (err_out != nullptr && err_len > 0) {
        std::strncpy(err_out, first_err, err_len - 1);
        err_out[err_len - 1] = '\0';
    }
    return errors;
}

int lp_director_validate(const LpDirectorTrack* track, char* err_out,
                         size_t err_len) {
    return dir_validate_impl(track, err_out, err_len);
}

/* ---- Director pace model (DirectorTrack with* / add / without) ---- */
/* Scratch copies of times/durations; the pace functions write their
 * results into the caller's out arrays from these vectors. */
static void dir_read_times_durations(const LpDirectorTrack* track,
                                     std::vector<double>& times,
                                     std::vector<double>& durations) {
    int n = track->keyframe_count;
    times.assign(n, 0.0);
    durations.assign(n, 0.0);
    for (int i = 0; i < n; i++) {
        times[i] = track->keyframes[i].time_seconds;
        durations[i] = track->keyframes[i].duration_seconds;
    }
}
static void dir_times_from_durations(std::vector<double>& times,
                                     const std::vector<double>& durations) {
    double t = 0.0;
    for (size_t i = 0; i < times.size(); i++) {
        times[i] = t;
        if (i + 1 < times.size()) t += durations[i];
    }
}
static void dir_durations_from_times(const std::vector<double>& times,
                                     std::vector<double>& durations) {
    for (size_t i = 0; i + 1 < times.size(); i++)
        durations[i] = times[i + 1] - times[i];
}
static int dir_write_pace(double* out_times, double* out_durations,
                          const std::vector<double>& times,
                          const std::vector<double>& durations, int32_t count) {
    if (out_times == nullptr || out_durations == nullptr) return 1;
    for (int32_t i = 0; i < count; i++) {
        out_times[i] = times[static_cast<size_t>(i)];
        out_durations[i] = durations[static_cast<size_t>(i)];
    }
    return 0;
}

int lp_director_pace_total_duration(const LpDirectorTrack* in,
                                    double total_seconds,
                                    double* out_times, double* out_durations,
                                    int32_t count) {
    if (in == nullptr || out_times == nullptr || out_durations == nullptr ||
        count != in->keyframe_count) return 1;
    std::vector<double> times, durations;
    dir_read_times_durations(in, times, durations);
    double total = lp_director_total_duration(in);
    if (total_seconds > 0.0 && total > 0.0) {
        double factor = total_seconds / total;
        for (size_t i = 0; i + 1 < durations.size(); i++)
            durations[i] *= factor;
        dir_times_from_durations(times, durations);
    }
    return dir_write_pace(out_times, out_durations, times, durations, count);
}

int lp_director_pace_even_speed(const LpDirectorTrack* in,
                                double* out_times, double* out_durations,
                                int32_t count) {
    if (in == nullptr || out_times == nullptr || out_durations == nullptr ||
        count != in->keyframe_count) return 1;
    std::vector<double> times, durations;
    dir_read_times_durations(in, times, durations);
    int segs = lp_director_segment_count(in);
    double total = lp_director_total_duration(in);
    if (segs > 0 && total > 0.0) {
        double length = 0.0;
        for (int i = 0; i < segs; i++)
            length += dir_segment_length_impl(in, i);
        if (length > 0.0) {
            double speed = length / total;
            for (int i = 0; i < segs; i++) {
                double seg_len = dir_segment_length_impl(in, i);
                if (seg_len > 0.0) durations[static_cast<size_t>(i)] = seg_len / speed;
            }
            dir_times_from_durations(times, durations);
        }
    }
    return dir_write_pace(out_times, out_durations, times, durations, count);
}

int lp_director_pace_move_keyframe(const LpDirectorTrack* in, int32_t index,
                                   double seconds, double* out_times,
                                   double* out_durations, int32_t count) {
    if (in == nullptr || out_times == nullptr || out_durations == nullptr ||
        count != in->keyframe_count) return 1;
    std::vector<double> times, durations;
    dir_read_times_durations(in, times, durations);
    int n = in->keyframe_count;
    if (index > 0 && index < n) {
        double prev = times[static_cast<size_t>(index - 1)];
        double next = (index + 1 < n) ? times[static_cast<size_t>(index + 1)]
                                      : std::numeric_limits<double>::max();
        double clamped = seconds;
        if (clamped < prev + 1e-6) clamped = prev + 1e-6;
        if (clamped > next - 1e-6) clamped = next - 1e-6;
        double old = times[static_cast<size_t>(index)];
        if (clamped != old) {
            durations[static_cast<size_t>(index - 1)] = clamped - prev;
            if (index + 1 < n)
                durations[static_cast<size_t>(index)] = next - clamped;
            times[static_cast<size_t>(index)] = clamped;
        }
    }
    return dir_write_pace(out_times, out_durations, times, durations, count);
}

int lp_director_pace_segment_duration(const LpDirectorTrack* in, int32_t index,
                                      double seconds, double* out_times,
                                      double* out_durations, int32_t count) {
    if (in == nullptr || out_times == nullptr || out_durations == nullptr ||
        count != in->keyframe_count) return 1;
    std::vector<double> times, durations;
    dir_read_times_durations(in, times, durations);
    int segs = lp_director_segment_count(in);
    if (index >= 0 && index < segs && seconds > 0.0) {
        double delta = seconds - durations[static_cast<size_t>(index)];
        durations[static_cast<size_t>(index)] = seconds;
        for (size_t i = static_cast<size_t>(index) + 1; i < times.size(); i++)
            times[i] += delta;
    }
    return dir_write_pace(out_times, out_durations, times, durations, count);
}

int lp_director_pace_add_keyframe(const LpDirectorTrack* in, double at_seconds,
                                  double* out_times, double* out_durations,
                                  int32_t out_count) {
    if (in == nullptr || out_times == nullptr || out_durations == nullptr ||
        out_count != in->keyframe_count + 1) return 1;
    if (at_seconds < 0.0) return 1;
    int n = in->keyframe_count;
    if (n == 0 && at_seconds != 0.0) return 1;
    std::vector<double> times, durations;
    dir_read_times_durations(in, times, durations);
    for (int i = 0; i < n; i++) {
        if (std::fabs(times[static_cast<size_t>(i)] - at_seconds) < 1e-9) return 1;
    }
    /* Insert sorted; durations re-derived from times (D66.23). */
    std::vector<double> nt, nd;
    size_t pos = 0;
    while (pos < times.size() && times[pos] < at_seconds) pos++;
    for (size_t i = 0; i < pos; i++) { nt.push_back(times[i]); nd.push_back(durations[i]); }
    nt.push_back(at_seconds);
    nd.push_back(0.0); /* placeholder: re-derived below, or the caller's
                        * value when this keyframe lands last (the last
                        * duration is ignored by the model) */
    for (size_t i = pos; i < times.size(); i++) { nt.push_back(times[i]); nd.push_back(durations[i]); }
    dir_durations_from_times(nt, nd);
    /* dir_durations_from_times leaves the last duration as the
     * placeholder 0.0 when the new keyframe lands last — the model
     * ignores it; the caller assigns the real duration. */
    return dir_write_pace(out_times, out_durations, nt, nd, out_count);
}

int lp_director_pace_delete_keyframe(const LpDirectorTrack* in, int32_t index,
                                     double* out_times, double* out_durations,
                                     int32_t out_count) {
    if (in == nullptr || out_times == nullptr || out_durations == nullptr ||
        out_count != in->keyframe_count - 1) return 1;
    int n = in->keyframe_count;
    if (index < 0 || index >= n) return 1;
    std::vector<double> times, durations;
    dir_read_times_durations(in, times, durations);
    bool deleting_first = (index == 0);
    /* Core: deleting the first moves time 0 to the NEXT keyframe, so
     * the shift is the new first keyframe's time, not the deleted
     * one's (which is 0). */
    double delta = deleting_first && n > 1 ? times[1] : 0.0;
    std::vector<double> nt, nd;
    for (int i = 0; i < n; i++) {
        if (i == index) continue;
        nt.push_back(times[static_cast<size_t>(i)] - delta);
        nd.push_back(durations[static_cast<size_t>(i)]);
    }
    dir_durations_from_times(nt, nd);
    return dir_write_pace(out_times, out_durations, nt, nd, out_count);
}

/* ---- Director lock helpers ---- */

int lp_director_lock_well_formed(const LpDirectorLockTarget* lock) {
    return dir_lock_well_formed_impl(lock);
}

/* Chain sums of AvatarSkeleton parent-relative `pos` (D-DIR-L5). */
static const float kDirectorJointOffsets[6][3] = {
    {-0.025f, 0.0f, 1.683f},   /* HEAD: mHead+mNeck+mChest+mSpine4+
                                * mSpine3+mTorso+mSpine2+mSpine1+mPelvis */
    {-0.025f, 0.0f, 1.607f},   /* NECK */
    {-0.015f, 0.0f, 1.356f},   /* CHEST */
    {0.0f, 0.0f, 1.067f},      /* PELVIS */
    {-0.036f, 0.617f, 1.521f}, /* HAND_LEFT */
    {-0.036f, -0.617f, 1.521f} /* HAND_RIGHT */
};

int lp_director_lock_joint_offset(int32_t joint, float out_offset[3]) {
    if (out_offset == nullptr) return 1;
    if (joint < 0 || joint > 5) return 1;
    out_offset[0] = kDirectorJointOffsets[joint][0];
    out_offset[1] = kDirectorJointOffsets[joint][1];
    out_offset[2] = kDirectorJointOffsets[joint][2];
    return 0;
}

static const char* kDirectorJointBones[6] = {
    "mHead", "mNeck", "mChest", "mPelvis", "mWristLeft", "mWristRight"
};
static const char* kDirectorJointLabels[6] = {
    "head", "neck", "chest", "pelvis", "hand_left", "hand_right"
};

int lp_director_joint_bone_name(int32_t joint, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    if (joint < 0 || joint > 5) return 1;
    const char* name = kDirectorJointBones[joint];
    if (std::strlen(name) + 1 > out_len) return 1;
    std::strcpy(out, name);
    return 0;
}

double lp_director_lock_smoothing_factor(double dt_seconds, int32_t dancing) {
    if (dancing) return 1.0;
    double dt = dt_seconds < 0.0 ? 0.0 : dt_seconds;
    return 1.0 - std::exp(-dt / LP_DIRECTOR_LOCK_SMOOTHING_SECONDS);
}

/* ---- Director format helpers ---- */
static const double kDirectorAspects[7] = {
    16.0 / 9.0, 1.85, 2.0, 2.39, 4.0 / 3.0, 1.0, 9.0 / 16.0
};
static const char* kDirectorFormatLabels[7] = {
    "16:9", "1.85:1", "2:1", "2.39:1", "4:3", "1:1", "9:16"
};

double lp_director_format_aspect(int32_t format) {
    if (format < 0 || format > 6) return -1.0;
    return kDirectorAspects[format];
}

int lp_director_format_label(int32_t format, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    if (format < 0 || format > 6) return 1;
    const char* label = kDirectorFormatLabels[format];
    if (std::strlen(label) + 1 > out_len) return 1;
    std::strcpy(out, label);
    return 0;
}

/* ---- Director frame clock (DirectorFrameClock) ---- */

int64_t lp_director_frame_index(int64_t elapsed_ms, int32_t fps) {
    if (fps <= 0) return -1;
    return elapsed_ms * static_cast<int64_t>(fps) / 1000;
}

int64_t lp_director_frame_presentation_ms(int64_t frame_index, int32_t fps) {
    if (fps <= 0) return -1;
    return frame_index * 1000 / static_cast<int64_t>(fps);
}

/* ---- Roll-aware lookAt (Camera.kt, F368.4) ---- */

int lp_camera_look_at(const float eye[3], const float target[3],
                      float out_quat[4]) {
    if (eye == nullptr || target == nullptr || out_quat == nullptr) return 1;
    dir_look_at_quat(eye, target, out_quat);
    return 0;
}

int lp_camera_look_at_roll(const float eye[3], const float target[3],
                           float roll_radians, float out_quat[4]) {
    if (eye == nullptr || target == nullptr || out_quat == nullptr) return 1;
    float base[4];
    dir_look_at_quat(eye, target, base);
    if (roll_radians == 0.0f) {
        for (int i = 0; i < 4; i++) out_quat[i] = base[i];
        return 0;
    }
    static const float kForwardX[3] = {1.0f, 0.0f, 0.0f};
    float forward[3];
    dir_q_rotate(base, kForwardX, forward);
    float roll_q[4];
    dir_q_around_axis(forward, roll_radians, roll_q);
    dir_q_mul(roll_q, base, out_quat);
    return 0;
}

float lp_camera_roll_of(const float quat[4]) {
    if (quat == nullptr) return 0.0f;
    static const float kForwardX[3] = {1.0f, 0.0f, 0.0f};
    static const float kUpZ[3] = {0.0f, 0.0f, 1.0f};
    float forward[3], up[3];
    dir_q_rotate(quat, kForwardX, forward);
    dir_v3_normalize(forward, forward);
    dir_q_rotate(quat, kUpZ, up);
    float world_up[3] = {0.0f, 0.0f, 1.0f};
    if (std::fabs(forward[2]) > 0.999f) {
        world_up[0] = 0.0f; world_up[1] = 1.0f; world_up[2] = 0.0f;
    }
    float fd = dir_v3_dot(forward, world_up);
    float ref_in[3], meas_in[3];
    for (int i = 0; i < 3; i++) {
        ref_in[i] = world_up[i] - forward[i] * fd;
        meas_in[i] = up[i] - forward[i] * dir_v3_dot(forward, up);
    }
    float ref[3], measured[3];
    dir_v3_normalize(ref_in, ref);
    dir_v3_normalize(meas_in, measured);
    float cross[3];
    dir_v3_cross(ref, measured, cross);
    return std::atan2(dir_v3_dot(cross, forward), dir_v3_dot(ref, measured));
}

int lp_camera_with_roll(const float quat[4], float roll_radians,
                        float out_quat[4]) {
    if (quat == nullptr || out_quat == nullptr) return 1;
    if (roll_radians == 0.0f) {
        for (int i = 0; i < 4; i++) out_quat[i] = quat[i];
        return 0;
    }
    static const float kForwardX[3] = {1.0f, 0.0f, 0.0f};
    float forward[3];
    dir_q_rotate(quat, kForwardX, forward);
    float roll_q[4];
    dir_q_around_axis(forward, roll_radians, roll_q);
    dir_q_mul(roll_q, quat, out_quat);
    return 0;
}

int lp_camera_forward(const float quat[4], float out_vec[3]) {
    if (quat == nullptr || out_vec == nullptr) return 1;
    static const float kForwardX[3] = {1.0f, 0.0f, 0.0f};
    dir_q_rotate(quat, kForwardX, out_vec);
    return 0;
}

/* ---- Orbit controller (OrbitCamera.kt) ---- */

int lp_orbit_from_camera(const LpCameraState* state, LpOrbitState* out) {
    if (state == nullptr || out == nullptr) return 1;
    float offset[3];
    dir_v3_sub(state->position, state->focus, offset);
    float distance = dir_v3_len(offset);
    float elevation = 0.0f;
    if (distance > 1e-6f) {
        float s = offset[2] / distance;
        if (s > 1.0f) s = 1.0f;
        if (s < -1.0f) s = -1.0f;
        elevation = std::asin(s);
    }
    float azimuth = std::atan2(offset[1], offset[0]);
    for (int i = 0; i < 3; i++) out->focus[i] = state->focus[i];
    out->azimuth_radians = azimuth;
    out->elevation_radians = elevation;
    out->distance_meters = distance < 0.1f ? 0.1f : distance;
    return 0;
}

int lp_orbit_camera_state(const LpOrbitState* state, float fov_radians,
                          LpCameraState* out) {
    if (state == nullptr || out == nullptr) return 1;
    float ce = std::cos(state->elevation_radians);
    float ca = std::cos(state->azimuth_radians);
    float sa = std::sin(state->azimuth_radians);
    float se = std::sin(state->elevation_radians);
    float d = state->distance_meters;
    float position[3] = {
        state->focus[0] + ce * ca * d,
        state->focus[1] + ce * sa * d,
        state->focus[2] + se * d,
    };
    float rotation[4];
    dir_look_at_quat(position, state->focus, rotation);
    for (int i = 0; i < 3; i++) {
        out->position[i] = position[i];
        out->rotation[i] = rotation[i];
        out->focus[i] = state->focus[i];
    }
    out->rotation[3] = rotation[3];
    out->fov_radians = fov_radians;
    out->mode = LP_CAMERA_ORBIT;
    return 0;
}

int lp_orbit_orbit(LpOrbitState* state, float d_azimuth_radians,
                   float d_elevation_radians) {
    if (state == nullptr) return 1;
    const float max_el = 89.0f * 3.141592653589793f / 180.0f;
    state->azimuth_radians += d_azimuth_radians;
    float el = state->elevation_radians + d_elevation_radians;
    if (el > max_el) el = max_el;
    if (el < -max_el) el = -max_el;
    state->elevation_radians = el;
    return 0;
}

int lp_orbit_dolly(LpOrbitState* state, float d_distance_meters) {
    if (state == nullptr) return 1;
    float d = state->distance_meters + d_distance_meters;
    state->distance_meters = d < 0.1f ? 0.1f : d;
    return 0;
}

int lp_orbit_pan(LpOrbitState* state, float d_right, float d_up) {
    if (state == nullptr) return 1;
    LpCameraState cam;
    lp_orbit_camera_state(state, LP_DIRECTOR_DEFAULT_FOV_RADIANS, &cam);
    static const float kNegY[3] = {0.0f, -1.0f, 0.0f};
    static const float kUpZ[3] = {0.0f, 0.0f, 1.0f};
    float right[3], up[3];
    dir_q_rotate(cam.rotation, kNegY, right);
    dir_q_rotate(cam.rotation, kUpZ, up);
    for (int i = 0; i < 3; i++)
        state->focus[i] += right[i] * d_right + up[i] * d_up;
    return 0;
}

/* ---- Director persistence (DirectorPersistence.kt) ----
 * The writer emits the JSON form of the LLSD map; the parser is a
 * small structural scanner over that shape (depth-aware key search,
 * string/number/bool values). It is NOT a general JSON parser: it
 * assumes track names do not embed `"key":` sequences. The real
 * base parses LLSD properly; this stub parser exists so the harness
 * can check the format's goldens numerically. */

struct DirTextBuf {
    char* out;
    size_t len;
    size_t pos;
    int overflow;
};

static void dir_tb_printf(DirTextBuf& b, const char* fmt, ...) {
    if (b.overflow || b.len == 0) return;
    va_list ap;
    va_start(ap, fmt);
    int n = std::vsnprintf(b.out + b.pos, b.len - b.pos, fmt, ap);
    va_end(ap);
    if (n < 0 || static_cast<size_t>(n) >= b.len - b.pos) { b.overflow = 1; return; }
    b.pos += static_cast<size_t>(n);
}

static void dir_tb_json_string(DirTextBuf& b, const char* s) {
    dir_tb_printf(b, "\"");
    if (s != nullptr) {
        for (const char* p = s; *p != '\0'; p++) {
            if (*p == '"') dir_tb_printf(b, "\\\"");
            else if (*p == '\\') dir_tb_printf(b, "\\\\");
            else if (*p == '\n') dir_tb_printf(b, "\\n");
            else if (*p == '\t') dir_tb_printf(b, "\\t");
            else if (*p == '\r') dir_tb_printf(b, "\\r");
            else dir_tb_printf(b, "%c", *p);
        }
    }
    dir_tb_printf(b, "\"");
}

static const char* dir_curve_name(int32_t curve) {
    return curve == LP_DIRECTOR_STRAIGHT ? "straight" : "catmull_rom";
}
static const char* dir_focus_mode_name(int32_t mode) {
    return mode == LP_DIRECTOR_FOCUS_DISTANCE ? "distance" : "lock_target";
}
static const char* dir_isolation_mode_name(int32_t mode) {
    if (mode == LP_DIRECTOR_ISOLATION_SELF_ONLY) return "self_only";
    if (mode == LP_DIRECTOR_ISOLATION_CHOSEN) return "chosen";
    return "everything";
}
static const char* dir_background_name(int32_t bg) {
    return bg == LP_DIRECTOR_BACKGROUND_FLAT ? "flat" : "live";
}

int lp_director_track_to_text(const LpDirectorTrack* track, char* out,
                              size_t out_len) {
    if (track == nullptr || out == nullptr || out_len == 0) return 1;
    DirTextBuf b{out, out_len, 0, 0};
    dir_tb_printf(b, "{ \"format\": \"linkpoint-director\", \"version\": 1, ");
    dir_tb_printf(b, "\"name\": ");
    dir_tb_json_string(b, track->name);
    dir_tb_printf(b, ", \"curve\": \"%s\", ", dir_curve_name(track->curve));
    dir_tb_printf(b, "\"even_speed\": %s, ", track->even_speed ? "true" : "false");
    dir_tb_printf(b, "\"smooth_start_end\": %s, ",
                  track->smooth_start_end ? "true" : "false");
    dir_tb_printf(b, "\"picture_format\": \"%s\", ",
                  kDirectorFormatLabels[track->format >= 0 && track->format <= 6
                                        ? track->format : 0]);
    dir_tb_printf(b, "\"dof\": { ");
    if (track->lens.has_aperture) dir_tb_printf(b, "\"aperture\": %.9g, ", static_cast<double>(track->lens.aperture));
    else dir_tb_printf(b, "\"aperture\": null, ");
    dir_tb_printf(b, "\"focus_mode\": \"%s\", ", dir_focus_mode_name(track->lens.focus_mode));
    if (track->lens.has_focus_distance) dir_tb_printf(b, "\"focus_distance\": %.9g ", static_cast<double>(track->lens.focus_distance));
    else dir_tb_printf(b, "\"focus_distance\": null ");
    dir_tb_printf(b, "}, \"isolation\": { ");
    dir_tb_printf(b, "\"mode\": \"%s\", ", dir_isolation_mode_name(track->isolation.mode));
    dir_tb_printf(b, "\"targets\": [");
    for (int i = 0; i < track->isolation.target_count; i++) {
        if (i > 0) dir_tb_printf(b, ", ");
        dir_tb_json_string(b, track->isolation.targets[i]);
    }
    dir_tb_printf(b, "], \"background\": \"%s\", ", dir_background_name(track->isolation.background));
    dir_tb_printf(b, "\"key_color\": ");
    dir_tb_json_string(b, track->isolation.key_color);
    dir_tb_printf(b, " }, \"keyframes\": [");
    for (int i = 0; i < track->keyframe_count; i++) {
        const LpDirectorKeyframe& kf = track->keyframes[i];
        if (i > 0) dir_tb_printf(b, ", ");
        dir_tb_printf(b, "{ \"id\": ");
        dir_tb_json_string(b, kf.id);
        dir_tb_printf(b, ", \"time\": %.17g, ", kf.time_seconds);
        dir_tb_printf(b, "\"position\": [%.9g, %.9g, %.9g], ",
                      static_cast<double>(kf.position[0]),
                      static_cast<double>(kf.position[1]),
                      static_cast<double>(kf.position[2]));
        dir_tb_printf(b, "\"rotation\": [%.9g, %.9g, %.9g, %.9g], ",
                      static_cast<double>(kf.rotation[0]),
                      static_cast<double>(kf.rotation[1]),
                      static_cast<double>(kf.rotation[2]),
                      static_cast<double>(kf.rotation[3]));
        dir_tb_printf(b, "\"fov\": %.9g, ", static_cast<double>(kf.fov_radians));
        dir_tb_printf(b, "\"duration\": %.17g, ", kf.duration_seconds);
        dir_tb_printf(b, "\"stop\": %s", kf.stop ? "true" : "false");
        if (kf.has_lock) {
            dir_tb_printf(b, ", \"lock\": { \"kind\": \"%s\", \"id\": ",
                          kf.lock.kind == LP_DIRECTOR_LOCK_OBJECT ? "object" : "avatar");
            dir_tb_json_string(b, kf.lock.id);
            if (kf.lock.joint >= 0)
                dir_tb_printf(b, ", \"joint\": \"%s\" }", kDirectorJointLabels[kf.lock.joint]);
            else
                dir_tb_printf(b, " }");
        } else {
            dir_tb_printf(b, ", \"lock\": null");
        }
        dir_tb_printf(b, " }");
    }
    dir_tb_printf(b, "] }");
    if (b.overflow) return 1;
    out[b.pos] = '\0';
    return 0;
}

/* -- Minimal structural JSON scanner (stub parser only) -- */
static void dir_json_skip_ws(const char*& p, const char* end) {
    while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) p++;
}
/* Finds the matching close for the object/array at *p (p points at
 * '{' or '['); on success *span_end points just past the close. */
static int dir_json_span(const char* p, const char* end, const char*& span_end) {
    if (p >= end || (*p != '{' && *p != '[')) return 1;
    char open = *p, close = (*p == '{') ? '}' : ']';
    int depth = 0;
    bool in_str = false, esc = false;
    for (const char* q = p; q < end; q++) {
        char c = *q;
        if (in_str) {
            if (esc) esc = false;
            else if (c == '\\') esc = true;
            else if (c == '"') in_str = false;
            continue;
        }
        if (c == '"') { in_str = true; continue; }
        if (c == open) depth++;
        else if (c == close) {
            depth--;
            if (depth == 0) { span_end = q + 1; return 0; }
        }
    }
    return 1;
}
/* Finds "key": at depth 1 inside the object [obj_start, obj_end) and
 * sets *value to the first non-ws char of the value. */
static int dir_json_find_key(const char* obj_start, const char* obj_end,
                             const char* key, const char*& value) {
    size_t klen = std::strlen(key);
    int depth = 0;
    bool in_str = false, esc = false;
    for (const char* q = obj_start; q < obj_end; q++) {
        char c = *q;
        if (in_str) {
            if (esc) esc = false;
            else if (c == '\\') esc = true;
            else if (c == '"') in_str = false;
            continue;
        }
        if (c == '"') {
            if (depth == 1 && static_cast<size_t>(obj_end - q) > klen + 1 &&
                std::strncmp(q + 1, key, klen) == 0 && q[1 + klen] == '"') {
                const char* r = q + 1 + klen + 1;
                dir_json_skip_ws(r, obj_end);
                if (r < obj_end && *r == ':') {
                    r++;
                    dir_json_skip_ws(r, obj_end);
                    value = r;
                    return 0;
                }
            }
            in_str = true;
            continue;
        }
        if (c == '{' || c == '[') depth++;
        else if (c == '}' || c == ']') depth--;
    }
    return 1;
}
static int dir_json_parse_string(const char* p, const char* end, char* out,
                                 size_t out_len) {
    dir_json_skip_ws(p, end);
    if (p >= end || *p != '"') return 1;
    p++;
    size_t n = 0;
    while (p < end && *p != '"') {
        char c = *p++;
        if (c == '\\' && p < end) {
            char e = *p++;
            if (e == 'n') c = '\n';
            else if (e == 't') c = '\t';
            else if (e == 'r') c = '\r';
            else c = e; /* \" \\ \/ and anything else: the char itself */
        }
        if (out != nullptr && n + 1 < out_len) out[n] = c;
        n++;
    }
    if (p >= end) return 1;
    if (out != nullptr && out_len > 0) out[n < out_len ? n : out_len - 1] = '\0';
    return (out != nullptr && n + 1 > out_len) ? 1 : 0;
}
static int dir_json_parse_number(const char* p, const char* end, double& num) {
    dir_json_skip_ws(p, end);
    if (p >= end) return 1;
    char* e = nullptr;
    num = std::strtod(p, &e);
    if (e == p || e > end) return 1;
    return 0;
}
static int dir_json_parse_bool(const char* p, const char* end, int& b) {
    dir_json_skip_ws(p, end);
    if (end - p >= 4 && std::strncmp(p, "true", 4) == 0) { b = 1; return 0; }
    if (end - p >= 5 && std::strncmp(p, "false", 5) == 0) { b = 0; return 0; }
    return 1;
}
static int dir_json_is_null(const char* p, const char* end) {
    dir_json_skip_ws(p, end);
    return (end - p >= 4 && std::strncmp(p, "null", 4) == 0) ? 1 : 0;
}
static int dir_uuid_shape_ok(const char* s) {
    if (s == nullptr || std::strlen(s) != 36) return 0;
    for (int i = 0; i < 36; i++) {
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (s[i] != '-') return 0;
        } else if (!std::isxdigit(static_cast<unsigned char>(s[i]))) {
            return 0;
        }
    }
    return 1;
}
static int dir_curve_from_name(const char* s, int32_t& curve) {
    if (std::strcmp(s, "catmull_rom") == 0) { curve = LP_DIRECTOR_CATMULL_ROM; return 0; }
    if (std::strcmp(s, "straight") == 0) { curve = LP_DIRECTOR_STRAIGHT; return 0; }
    return 1;
}
static int dir_format_from_label(const char* s, int32_t& format) {
    for (int i = 0; i < 7; i++) {
        if (std::strcmp(s, kDirectorFormatLabels[i]) == 0) {
            format = i;
            return 0;
        }
    }
    return 1;
}
static int dir_joint_from_label(const char* s, int32_t& joint) {
    for (int i = 0; i < 6; i++) {
        if (std::strcmp(s, kDirectorJointLabels[i]) == 0) {
            joint = i;
            return 0;
        }
    }
    return 1;
}

/* Parses one keyframe object span into kf (id/time/position/rotation/
 * fov/duration/stop/lock). Returns 0 on success. */
static int dir_parse_keyframe(const char* ks, const char* ke,
                              LpDirectorKeyframe& kf) {
    std::memset(&kf, 0, sizeof(kf));
    kf.fov_radians = LP_DIRECTOR_DEFAULT_FOV_RADIANS;
    kf.duration_seconds = LP_DIRECTOR_DEFAULT_SEGMENT_SECONDS;
    const char* v = nullptr;
    char tmp[512];
    /* id (absent -> generated placeholder, the core's Uuid.random()). */
    if (dir_json_find_key(ks, ke, "id", v) == 0) {
        if (dir_json_parse_string(v, ke, tmp, sizeof(tmp)) != 0) return 1;
        std::strncpy(kf.id, tmp, sizeof(kf.id) - 1);
        kf.id[sizeof(kf.id) - 1] = '\0';
    } else {
        std::strcpy(kf.id, "00000000-0000-4000-8000-000000000000");
    }
    /* time (required). */
    if (dir_json_find_key(ks, ke, "time", v) != 0) return 1;
    if (dir_json_parse_number(v, ke, kf.time_seconds) != 0) return 1;
    /* position (required, 3 numbers). */
    if (dir_json_find_key(ks, ke, "position", v) != 0) return 1;
    {
        dir_json_skip_ws(v, ke);
        if (v >= ke || *v != '[') return 1;
        const char* p = v + 1;
        for (int i = 0; i < 3; i++) {
            double d = 0.0;
            if (dir_json_parse_number(p, ke, d) != 0) return 1;
            kf.position[i] = static_cast<float>(d);
            dir_json_skip_ws(p, ke);
            /* Advance past the parsed number: strtod already consumed
             * it in dir_json_parse_number's local copy — re-scan. */
            while (p < ke && *p != ',' && *p != ']') p++;
            if (p < ke && *p == ',') p++;
        }
    }
    /* rotation (required, 4 numbers). */
    if (dir_json_find_key(ks, ke, "rotation", v) != 0) return 1;
    {
        dir_json_skip_ws(v, ke);
        if (v >= ke || *v != '[') return 1;
        const char* p = v + 1;
        for (int i = 0; i < 4; i++) {
            double d = 0.0;
            if (dir_json_parse_number(p, ke, d) != 0) return 1;
            kf.rotation[i] = static_cast<float>(d);
            while (p < ke && *p != ',' && *p != ']') p++;
            if (p < ke && *p == ',') p++;
        }
    }
    /* fov (absent -> default). */
    if (dir_json_find_key(ks, ke, "fov", v) == 0) {
        double d = 0.0;
        if (dir_json_parse_number(v, ke, d) != 0) return 1;
        kf.fov_radians = static_cast<float>(d);
    }
    /* duration (absent -> default segment). */
    if (dir_json_find_key(ks, ke, "duration", v) == 0) {
        if (dir_json_parse_number(v, ke, kf.duration_seconds) != 0) return 1;
    }
    /* stop (absent -> false). */
    if (dir_json_find_key(ks, ke, "stop", v) == 0) {
        int b = 0;
        if (dir_json_parse_bool(v, ke, b) != 0) return 1;
        kf.stop = b;
    }
    /* lock (absent/null -> none). */
    if (dir_json_find_key(ks, ke, "lock", v) == 0 && !dir_json_is_null(v, ke)) {
        dir_json_skip_ws(v, ke);
        if (v >= ke || *v != '{') return 1;
        const char* ls_end = nullptr;
        if (dir_json_span(v, ke, ls_end) != 0) return 1;
        const char* lv = nullptr;
        char kind_s[32] = "", id_s[LP_DIRECTOR_UUID_LEN] = "", joint_s[32] = "";
        int has_joint = 0;
        if (dir_json_find_key(v, ls_end, "kind", lv) != 0) return 1;
        if (dir_json_parse_string(lv, ls_end, kind_s, sizeof(kind_s)) != 0) return 1;
        if (dir_json_find_key(v, ls_end, "id", lv) != 0) return 1;
        if (dir_json_parse_string(lv, ls_end, id_s, sizeof(id_s)) != 0) return 1;
        if (!dir_uuid_shape_ok(id_s)) return 1;
        if (dir_json_find_key(v, ls_end, "joint", lv) == 0) {
            if (dir_json_parse_string(lv, ls_end, joint_s, sizeof(joint_s)) != 0) return 1;
            has_joint = 1;
        }
        if (std::strcmp(kind_s, "avatar") == 0) kf.lock.kind = LP_DIRECTOR_LOCK_AVATAR;
        else if (std::strcmp(kind_s, "object") == 0) kf.lock.kind = LP_DIRECTOR_LOCK_OBJECT;
        else return 1;
        std::strncpy(kf.lock.id, id_s, sizeof(kf.lock.id) - 1);
        kf.lock.id[sizeof(kf.lock.id) - 1] = '\0';
        if (has_joint) {
            int32_t j = -1;
            if (dir_joint_from_label(joint_s, j) != 0) return 1;
            kf.lock.joint = j;
        } else {
            kf.lock.joint = -1;
        }
        kf.has_lock = 1;
    }
    return 0;
}

int lp_director_track_from_text(const char* text, LpDirectorTrack* out,
                                LpDirectorKeyframe* kf_buf, int32_t kf_cap) {
    if (text == nullptr || out == nullptr || kf_buf == nullptr) return 1;
    const char* end = text + std::strlen(text);
    const char* doc_end = nullptr;
    {
        const char* p = text;
        dir_json_skip_ws(p, end);
        if (p >= end || *p != '{') return 1;
        if (dir_json_span(p, end, doc_end) != 0) return 1;
    }
    LpDirectorTrack parsed;
    std::memset(&parsed, 0, sizeof(parsed));
    parsed.curve = LP_DIRECTOR_CATMULL_ROM;
    parsed.format = LP_DIRECTOR_FORMAT_16_9;
    parsed.lens.focus_mode = LP_DIRECTOR_FOCUS_LOCK_TARGET;
    parsed.isolation.mode = LP_DIRECTOR_ISOLATION_EVERYTHING;
    parsed.isolation.background = LP_DIRECTOR_BACKGROUND_LIVE;
    std::strcpy(parsed.isolation.key_color, LP_DIRECTOR_KEY_COLOR_DEFAULT);
    const char* v = nullptr;
    char tmp[512];
    /* format (required, must be linkpoint-director). */
    if (dir_json_find_key(text, doc_end, "format", v) != 0) return 1;
    if (dir_json_parse_string(v, doc_end, tmp, sizeof(tmp)) != 0) return 1;
    if (std::strcmp(tmp, LP_DIRECTOR_FORMAT) != 0) return 1;
    /* version (required, must be 1). */
    if (dir_json_find_key(text, doc_end, "version", v) != 0) return 1;
    double ver = 0.0;
    if (dir_json_parse_number(v, doc_end, ver) != 0) return 1;
    if (ver != 1.0) return 1;
    /* name (required). */
    if (dir_json_find_key(text, doc_end, "name", v) != 0) return 1;
    if (dir_json_parse_string(v, doc_end, tmp, sizeof(tmp)) != 0) return 1;
    std::strncpy(parsed.name, tmp, sizeof(parsed.name) - 1);
    parsed.name[sizeof(parsed.name) - 1] = '\0';
    /* curve (absent/null -> default; unknown -> fail). */
    if (dir_json_find_key(text, doc_end, "curve", v) == 0 &&
        !dir_json_is_null(v, doc_end)) {
        if (dir_json_parse_string(v, doc_end, tmp, sizeof(tmp)) != 0) return 1;
        if (dir_curve_from_name(tmp, parsed.curve) != 0) return 1;
    }
    /* even_speed / smooth_start_end (absent -> false). */
    if (dir_json_find_key(text, doc_end, "even_speed", v) == 0) {
        int b = 0;
        if (dir_json_parse_bool(v, doc_end, b) != 0) return 1;
        parsed.even_speed = b;
    }
    if (dir_json_find_key(text, doc_end, "smooth_start_end", v) == 0) {
        int b = 0;
        if (dir_json_parse_bool(v, doc_end, b) != 0) return 1;
        parsed.smooth_start_end = b;
    }
    /* picture_format (absent/null -> 16:9; unknown -> fail). */
    if (dir_json_find_key(text, doc_end, "picture_format", v) == 0 &&
        !dir_json_is_null(v, doc_end)) {
        if (dir_json_parse_string(v, doc_end, tmp, sizeof(tmp)) != 0) return 1;
        if (dir_format_from_label(tmp, parsed.format) != 0) return 1;
    }
    /* dof (absent/null -> defaults). */
    if (dir_json_find_key(text, doc_end, "dof", v) == 0 &&
        !dir_json_is_null(v, doc_end)) {
        dir_json_skip_ws(v, doc_end);
        if (v >= doc_end || *v != '{') return 1;
        const char* ds_end = nullptr;
        if (dir_json_span(v, doc_end, ds_end) != 0) return 1;
        const char* dv = nullptr;
        if (dir_json_find_key(v, ds_end, "aperture", dv) == 0 &&
            !dir_json_is_null(dv, ds_end)) {
            double d = 0.0;
            if (dir_json_parse_number(dv, ds_end, d) != 0) return 1;
            parsed.lens.has_aperture = 1;
            parsed.lens.aperture = static_cast<float>(d);
        }
        if (dir_json_find_key(v, ds_end, "focus_mode", dv) == 0 &&
            !dir_json_is_null(dv, ds_end)) {
            if (dir_json_parse_string(dv, ds_end, tmp, sizeof(tmp)) != 0) return 1;
            if (std::strcmp(tmp, "lock_target") == 0) parsed.lens.focus_mode = LP_DIRECTOR_FOCUS_LOCK_TARGET;
            else if (std::strcmp(tmp, "distance") == 0) parsed.lens.focus_mode = LP_DIRECTOR_FOCUS_DISTANCE;
            else return 1;
        }
        if (dir_json_find_key(v, ds_end, "focus_distance", dv) == 0 &&
            !dir_json_is_null(dv, ds_end)) {
            double d = 0.0;
            if (dir_json_parse_number(dv, ds_end, d) != 0) return 1;
            parsed.lens.has_focus_distance = 1;
            parsed.lens.focus_distance = static_cast<float>(d);
        }
    }
    /* isolation (absent/null -> defaults). */
    if (dir_json_find_key(text, doc_end, "isolation", v) == 0 &&
        !dir_json_is_null(v, doc_end)) {
        dir_json_skip_ws(v, doc_end);
        if (v >= doc_end || *v != '{') return 1;
        const char* is_end = nullptr;
        if (dir_json_span(v, doc_end, is_end) != 0) return 1;
        const char* iv = nullptr;
        if (dir_json_find_key(v, is_end, "mode", iv) == 0 &&
            !dir_json_is_null(iv, is_end)) {
            if (dir_json_parse_string(iv, is_end, tmp, sizeof(tmp)) != 0) return 1;
            if (std::strcmp(tmp, "everything") == 0) parsed.isolation.mode = LP_DIRECTOR_ISOLATION_EVERYTHING;
            else if (std::strcmp(tmp, "self_only") == 0) parsed.isolation.mode = LP_DIRECTOR_ISOLATION_SELF_ONLY;
            else if (std::strcmp(tmp, "chosen") == 0) parsed.isolation.mode = LP_DIRECTOR_ISOLATION_CHOSEN;
            else return 1;
        }
        if (dir_json_find_key(v, is_end, "targets", iv) == 0 &&
            !dir_json_is_null(iv, is_end)) {
            dir_json_skip_ws(iv, is_end);
            if (iv >= is_end || *iv != '[') return 1;
            const char* p = iv + 1;
            int count = 0;
            while (true) {
                dir_json_skip_ws(p, is_end);
                if (p < is_end && *p == ']') break;
                if (count >= LP_DIRECTOR_ISOLATION_MAX_TARGETS) return 1;
                char id_s[LP_DIRECTOR_UUID_LEN] = "";
                if (dir_json_parse_string(p, is_end, id_s, sizeof(id_s)) != 0) return 1;
                if (!dir_uuid_shape_ok(id_s)) return 1;
                std::strncpy(parsed.isolation.targets[count], id_s,
                            sizeof(parsed.isolation.targets[count]) - 1);
                parsed.isolation.targets[count][sizeof(parsed.isolation.targets[count]) - 1] = '\0';
                count++;
                /* Advance past the parsed string: re-scan to the
                 * closing quote. */
                p++; /* opening quote consumed by the parser's local copy */
                while (p < is_end && *p != '"') {
                    if (*p == '\\') p++;
                    if (p < is_end) p++;
                }
                if (p < is_end) p++; /* closing quote */
                dir_json_skip_ws(p, is_end);
                if (p < is_end && *p == ',') { p++; continue; }
                if (p < is_end && *p == ']') break;
                return 1;
            }
            parsed.isolation.target_count = count;
        }
        if (dir_json_find_key(v, is_end, "background", iv) == 0 &&
            !dir_json_is_null(iv, is_end)) {
            if (dir_json_parse_string(iv, is_end, tmp, sizeof(tmp)) != 0) return 1;
            if (std::strcmp(tmp, "live") == 0) parsed.isolation.background = LP_DIRECTOR_BACKGROUND_LIVE;
            else if (std::strcmp(tmp, "flat") == 0) parsed.isolation.background = LP_DIRECTOR_BACKGROUND_FLAT;
            else return 1;
        }
        if (dir_json_find_key(v, is_end, "key_color", iv) == 0 &&
            !dir_json_is_null(iv, is_end)) {
            if (dir_json_parse_string(iv, is_end, tmp, sizeof(tmp)) != 0) return 1;
            if (std::strlen(tmp) >= sizeof(parsed.isolation.key_color)) return 1;
            std::strcpy(parsed.isolation.key_color, tmp);
        }
    }
    /* keyframes (required). */
    if (dir_json_find_key(text, doc_end, "keyframes", v) != 0) return 1;
    dir_json_skip_ws(v, doc_end);
    if (v >= doc_end || *v != '[') return 1;
    const char* p = v + 1;
    int kf_count = 0;
    while (true) {
        dir_json_skip_ws(p, doc_end);
        if (p < doc_end && *p == ']') break;
        if (p >= doc_end || *p != '{') return 1;
        if (kf_count >= kf_cap) return 1;
        const char* ks_end = nullptr;
        if (dir_json_span(p, doc_end, ks_end) != 0) return 1;
        if (dir_parse_keyframe(p, ks_end, kf_buf[kf_count]) != 0) return 1;
        kf_count++;
        p = ks_end;
        dir_json_skip_ws(p, doc_end);
        if (p < doc_end && *p == ',') { p++; continue; }
        if (p < doc_end && *p == ']') break;
        return 1;
    }
    parsed.keyframes = kf_buf;
    parsed.keyframe_count = kf_count;
    /* All-or-nothing: the loaded track must validate. */
    char err[512];
    if (dir_validate_impl(&parsed, err, sizeof(err)) != 0) return 1;
    *out = parsed;
    return 0;
}

/* ---- Director session functions — stub: no base, no session ---- */

LpStatus lp_director_set_track(const LpDirectorTrack* track) {
    if (track == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_director_get_track_text(char* out, size_t out_len) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    if (out_len > 0) out[0] = '\0';
    return LP_NOT_LINKED;
}

LpStatus lp_director_set_track_text(const char* text) {
    if (text == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_director_play(const LpCameraState* view, int32_t loop,
                          int64_t start_delay_ms) {
    (void)loop;
    (void)start_delay_ms;
    if (view == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_director_stop(LpCameraState* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_director_end_for_teleport(LpCameraState* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

int32_t lp_director_playback_state(void) {
    return LP_DIRECTOR_IDLE;
}

double lp_director_track_time(void) {
    return 0.0;
}

LpStatus lp_director_scrub_to(double time_seconds, const LpCameraState* current,
                              LpCameraState* out) {
    (void)time_seconds;
    if (current == nullptr || out == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_director_resume(void) {
    return LP_NOT_LINKED;
}

LpStatus lp_director_set_live_lock(const LpDirectorLockTarget* target) {
    if (target != nullptr && !dir_lock_well_formed_impl(target))
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_director_tick(const LpCameraState* current, LpCameraState* out,
                          int32_t* changed) {
    if (current == nullptr || out == nullptr || changed == nullptr)
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

int64_t lp_director_frame_index_at(int64_t now_ms, int32_t fps) {
    (void)now_ms;
    (void)fps;
    return -1;
}

LpStatus lp_director_resolve_lock(const LpDirectorLockTarget* target,
                                  float out_pos[3]) {
    if (target == nullptr || out_pos == nullptr) return LP_INVALID_ARGUMENT;
    if (!dir_lock_well_formed_impl(target)) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

/* ---- Automated bug / log reporting (mirror cycle 34) ---------- */
/* Session verbs fail honestly (LP_NOT_LINKED) with the usual
 * echoes: capture leaves the id empty, pending_count /
 * log_tail_count echo 0, flush_state echoes 0/0,
 * endpoint_get echoes the default URL, auto_send_get echoes
 * the default ON. Pure validation (NULL outs, out-of-range
 * enums, empty endpoint) returns LP_INVALID_ARGUMENT
 * without a session — the same rule as the other sections.
 * lp_diagnostics_redact is PURE: the stub computes it for
 * real from the core's two patterns (ReportRedactor.kt),
 * no session, no network. */

LpStatus lp_diagnostics_capture(LpBugReportKind kind, const char* title,
                                const char* detail,
                                const char* context_json,
                                char* id_out, size_t id_out_len) {
    (void)detail;
    (void)context_json;
    if (kind < LP_BUG_REPORT_CRASH || kind > LP_BUG_REPORT_MANUAL)
        return LP_INVALID_ARGUMENT;
    if (title == nullptr || id_out == nullptr || id_out_len == 0)
        return LP_INVALID_ARGUMENT;
    id_out[0] = '\0'; /* no report exists against the stub */
    return LP_NOT_LINKED;
}

LpStatus lp_diagnostics_pending_count(int* count_out) {
    if (count_out == nullptr) return LP_INVALID_ARGUMENT;
    *count_out = 0;
    return LP_NOT_LINKED;
}

int lp_diagnostics_pending_json(int index, char* out, size_t out_len) {
    (void)index;
    (void)out;
    (void)out_len;
    return 1; /* no queue exists against the stub */
}

LpStatus lp_diagnostics_restore_pending(const char* json) {
    if (json == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_diagnostics_flush(int* sent_out) {
    if (sent_out == nullptr) return LP_INVALID_ARGUMENT;
    *sent_out = 0;
    return LP_NOT_LINKED;
}

LpStatus lp_diagnostics_flush_state(int* sent_total_out,
                                    int* pending_out) {
    if (sent_total_out == nullptr || pending_out == nullptr)
        return LP_INVALID_ARGUMENT;
    *sent_total_out = 0;
    *pending_out = 0;
    return LP_NOT_LINKED;
}

int lp_diagnostics_endpoint_get(char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    const char* def = LP_DIAGNOSTICS_DEFAULT_ENDPOINT;
    if (std::strlen(def) + 1 > out_len) return 1;
    std::strncpy(out, def, out_len - 1);
    out[out_len - 1] = '\0';
    return 1; /* echo, never a live endpoint — LP_NOT_LINKED */
}

LpStatus lp_diagnostics_endpoint_set(const char* url) {
    if (url == nullptr || url[0] == '\0') return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_diagnostics_auto_send_get(int* auto_send_out) {
    if (auto_send_out == nullptr) return LP_INVALID_ARGUMENT;
    *auto_send_out = LP_DIAGNOSTICS_AUTO_SEND_DEFAULT;
    return LP_NOT_LINKED;
}

LpStatus lp_diagnostics_auto_send_set(int value) {
    if (value != 0 && value != 1) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_diagnostics_log_add(LpLogLevel level, const char* tag,
                                const char* message) {
    if (level < LP_LOG_INFO || level > LP_LOG_ERROR)
        return LP_INVALID_ARGUMENT;
    if (tag == nullptr || message == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_diagnostics_log_tail_count(int* count_out) {
    if (count_out == nullptr) return LP_INVALID_ARGUMENT;
    *count_out = 0;
    return LP_NOT_LINKED;
}

int lp_diagnostics_log_tail_line(int index, char* out, size_t out_len) {
    (void)index;
    (void)out;
    (void)out_len;
    return 1; /* no buffer exists against the stub */
}

/* PURE — ReportRedactor.kt, computed for real. The two
 * patterns, transcribed from the core (icase via the
 * regex flag, not an inline (?i) — libstdc++ ECMAScript):
 *   assignment: (password|passwd|pwd|token|secret|
 *     api[-_ ]?key|session[-_ ]?id|secure[-_ ]?session[-_ ]?id)
 *     (\s*["']?\s*[:=]\s*["']?|\s+["'])([^\s"'&,\]]+)
 *   auth header: (authorization\s*:\s*)(\S+(\s+\S+)?)
 * Replacement keeps the key + separator and writes
 * REDACTED over the value. Deliberately narrow: a bare
 * "password hunter2" (space, no quote, no = or :) is NOT
 * redacted — the core does not match it either. */
int lp_diagnostics_redact(const char* in, char* out, size_t out_len) {
    if (in == nullptr || out == nullptr || out_len == 0) return 1;
    static const std::regex assignment(
        "(password|passwd|pwd|token|secret|api[-_ ]?key|"
        "session[-_ ]?id|secure[-_ ]?session[-_ ]?id)"
        "(\\s*[\"']?\\s*[:=]\\s*[\"']?|\\s+[\"'])"
        "([^\\s\"'&,\\]]+)",
        std::regex_constants::icase);
    static const std::regex auth_header(
        "(authorization\\s*:\\s*)(\\S+(\\s+\\S+)?)",
        std::regex_constants::icase);
    std::string s(in);
    s = std::regex_replace(s, assignment, "$1$2REDACTED");
    s = std::regex_replace(s, auth_header, "$1REDACTED");
    if (s.size() + 1 > out_len) return 1;
    std::strncpy(out, s.c_str(), out_len - 1);
    out[out_len - 1] = '\0';
    return 0;
}

/* ---- Diagnostics — THE AUTOBUGREPORTER SURFACE (cycle 73). ------- */
/* The severity -> kind mapping and the endpoint rule are PURE and
 * computed for real. The fingerprint is NOT computed here: no
 * SHA-256 lives in the stub, so valid arguments fail honestly
 * (LP_NOT_LINKED) and only the validation is real. */
LpBugReportKind lp_diagnostics_severity_to_kind(
        LpBugReportSeverity severity) {
    switch (severity) {
        case LP_BUG_SEVERITY_FATAL_CRASH:
        case LP_BUG_SEVERITY_NATIVE_OR_ANR:
            return LP_BUG_REPORT_CRASH;
        case LP_BUG_SEVERITY_RENDERER_ERROR:
        case LP_BUG_SEVERITY_NETWORK_ERROR:
        case LP_BUG_SEVERITY_NON_FATAL_ERROR:
            return LP_BUG_REPORT_ERROR;
        case LP_BUG_SEVERITY_USER_FEEDBACK:
            return LP_BUG_REPORT_MANUAL;
        default:
            return LP_BUG_REPORT_ERROR;
    }
}

int32_t lp_diagnostics_endpoint_valid(const char* url) {
    /* AutoBugReporter.isValidEndpoint, verbatim: https://, or
     * http://127.0.0.1 / http://localhost only. */
    if (url == nullptr || url[0] == '\0') return 0;
    static const char kHttps[] = "https://";
    static const char kLoopback[] = "http://127.0.0.1";
    static const char kLocalhost[] = "http://localhost";
    if (std::strncmp(url, kHttps, sizeof(kHttps) - 1) == 0) return 1;
    if (std::strncmp(url, kLoopback, sizeof(kLoopback) - 1) == 0) {
        return 1;
    }
    if (std::strncmp(url, kLocalhost, sizeof(kLocalhost) - 1) == 0) {
        return 1;
    }
    return 0;
}

LpStatus lp_diagnostics_fingerprint(
        LpBugReportSeverity severity,
        const char* exception_class,
        const char* title,
        const char* stack_trace,
        char* out, size_t out_len) {
    (void)severity;
    (void)exception_class;
    (void)stack_trace;
    /* A NULL exception_class is legal (it falls back to the
     * title); a NULL title / stack_trace / out, or a buffer
     * below 25 bytes (24 hex chars + NUL), is not. */
    if (title == nullptr || stack_trace == nullptr ||
        out == nullptr || out_len < 25) {
        return LP_INVALID_ARGUMENT;
    }
    /* No SHA-256 in the stub: the fingerprint is a real-.so
     * computation (seed "SEVERITY|class-or-title|top-5 'at '
     * frames", SHA-256, first 12 bytes hex). Fail honestly. */
    return LP_NOT_LINKED;
}

/* ---- Diagnostics — POST-CRASH GITHUB POPUP (cycle 84) ---------- */
/* The encoding, issue-title, URL-composition, popup-decision
 * and button-label helpers are PURE and computed for real.
 * The tiered builder needs the stored report + the Markdown
 * render, so only its validation is real (like the
 * fingerprint, above); the send / dismiss / reopen / prompt /
 * unacknowledged-id verbs are session verbs and fail honestly
 * (LP_NOT_LINKED) with the usual echoes (empty ids / urls,
 * truncated flag -1). */

static const char* kBugSeverityLabels[6] = {
    "Fatal Crash", "Native / ANR", "Renderer / Shader",
    "Network / Grid", "Non-Fatal Error", "User Report",
};

/* UTF-8 code-point length at p (1–4), 1 for a bad byte. */
static size_t utf8_step(const unsigned char* p) {
    if ((*p & 0x80) == 0) return 1;
    if ((*p & 0xE0) == 0xC0) return 2;
    if ((*p & 0xF0) == 0xE0) return 3;
    if ((*p & 0xF8) == 0xF0) return 4;
    return 1;
}

int lp_diagnostics_github_encode_query_component(const char* raw,
                                                 char* out,
                                                 size_t out_len) {
    static const char kHex[] = "0123456789ABCDEF";
    if (raw == nullptr || out == nullptr || out_len == 0) return 1;
    size_t need = 0;
    for (const unsigned char* p =
             reinterpret_cast<const unsigned char*>(raw);
         *p != '\0'; ++p) {
        unsigned char c = *p;
        bool unreserved =
            (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' ||
            c == '.' || c == '~';
        need += unreserved ? 1 : 3;
    }
    if (need + 1 > out_len) {
        out[0] = '\0';
        return 1;
    }
    size_t o = 0;
    for (const unsigned char* p =
             reinterpret_cast<const unsigned char*>(raw);
         *p != '\0'; ++p) {
        unsigned char c = *p;
        bool unreserved =
            (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' ||
            c == '.' || c == '~';
        if (unreserved) {
            out[o++] = static_cast<char>(c);
        } else {
            out[o++] = '%';
            out[o++] = kHex[(c >> 4) & 0xF];
            out[o++] = kHex[c & 0xF];
        }
    }
    out[o] = '\0';
    return 0;
}

int lp_diagnostics_github_issue_title(
        LpBugReportSeverity severity, const char* title,
        const char* exception_class, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    if (severity < LP_BUG_SEVERITY_FATAL_CRASH ||
        severity > LP_BUG_SEVERITY_USER_FEEDBACK) {
        return 1;
    }
    /* Summary = title, else exception class, else "Bug report"
     * (blank = empty or all whitespace, as the trunk's
     * isBlank). */
    const char* summary = title;
    auto blank = [](const char* s) {
        if (s == nullptr) return true;
        for (const char* p = s; *p != '\0'; ++p) {
            if (*p != ' ' && *p != '\t' && *p != '\n' &&
                *p != '\r') {
                return false;
            }
        }
        return true;
    };
    if (blank(summary)) summary = exception_class;
    if (blank(summary)) summary = "Bug report";
    std::string full = std::string("[") +
                       kBugSeverityLabels[severity] + "] " + summary;
    /* safeSlice to 110 chars on a UTF-8 code-point boundary
     * (the Kotlin safeSlice cuts on a UTF-16 surrogate-pair
     * boundary; same rule, different encoding). */
    size_t chars = 0;
    size_t cut = 0;
    const unsigned char* bytes =
        reinterpret_cast<const unsigned char*>(full.c_str());
    while (bytes[cut] != '\0' &&
           chars < LP_DIAGNOSTICS_GITHUB_ISSUE_TITLE_MAX) {
        size_t step = utf8_step(bytes + cut);
        cut += step;
        ++chars;
    }
    if (cut + 1 > out_len) {
        out[0] = '\0';
        return 1;
    }
    std::memcpy(out, full.c_str(), cut);
    out[cut] = '\0';
    return 0;
}

int lp_diagnostics_github_compose_issue_url(const char* title,
                                            const char* body,
                                            char* out,
                                            size_t out_len) {
    if (title == nullptr || body == nullptr || out == nullptr ||
        out_len == 0) {
        return 1;
    }
    std::string base =
        std::string(LP_DIAGNOSTICS_GITHUB_ISSUES_NEW_URL) +
        "?title=";
    std::string enc_title;
    enc_title.resize(std::strlen(title) * 3 + 1);
    if (lp_diagnostics_github_encode_query_component(
            title, enc_title.data(), enc_title.size()) != 0) {
        return 1;
    }
    enc_title.resize(std::strlen(enc_title.c_str()));
    std::string enc_body;
    enc_body.resize(std::strlen(body) * 3 + 1);
    if (lp_diagnostics_github_encode_query_component(
            body, enc_body.data(), enc_body.size()) != 0) {
        return 1;
    }
    enc_body.resize(std::strlen(enc_body.c_str()));
    std::string url = base + enc_title + "&body=" + enc_body;
    if (url.size() + 1 > out_len) {
        out[0] = '\0';
        return 1;
    }
    std::memcpy(out, url.c_str(), url.size() + 1);
    return 0;
}

int lp_diagnostics_should_show_post_crash_popup(
        int has_pending_crash, LpBugReportSeverity severity,
        int reviewed, LpBugReportStatus status,
        int is_login_working, int is_overlay_open) {
    /* LoginCrashPromptLogic.shouldShowPostCrashPopup, verbatim:
     * no crash -> no; login working or overlay open -> no;
     * severity must be FATAL_CRASH or NATIVE_OR_ANR; reviewed
     * -> no; DISMISSED or SENT -> no. */
    if (!has_pending_crash) return 0;
    if (is_login_working || is_overlay_open) return 0;
    if (severity != LP_BUG_SEVERITY_FATAL_CRASH &&
        severity != LP_BUG_SEVERITY_NATIVE_OR_ANR) {
        return 0;
    }
    if (reviewed) return 0;
    if (status == LP_BUG_STATUS_DISMISSED ||
        status == LP_BUG_STATUS_SENT) {
        return 0;
    }
    return 1;
}

int lp_diagnostics_login_send_button_label(int saved_crash_count,
                                           char* out,
                                           size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    std::string label = "Send bug report";
    if (saved_crash_count > 0) {
        label += " (" + std::to_string(saved_crash_count) +
                 " saved)";
    }
    if (label.size() + 1 > out_len) {
        out[0] = '\0';
        return 1;
    }
    std::memcpy(out, label.c_str(), label.size() + 1);
    return 0;
}

LpStatus lp_diagnostics_github_build(
        const char* report_id, const char* additional_notes,
        int max_encoded_url_length, char* url_out,
        size_t url_len, int* truncated_out) {
    (void)additional_notes;
    (void)max_encoded_url_length;
    if (report_id == nullptr || report_id[0] == '\0' ||
        url_out == nullptr || url_len == 0 ||
        truncated_out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* The tiered builder (T1–T4) needs the stored report +
     * the Markdown render — a real-.so computation. Fail
     * honestly; the truncation flag echoes -1 (unknown). */
    url_out[0] = '\0';
    *truncated_out = -1;
    return LP_NOT_LINKED;
}

LpStatus lp_diagnostics_send_to_github(const char* report_id,
                                       const char* notes,
                                       char* url_out,
                                       size_t url_len) {
    (void)notes;
    if (report_id == nullptr || report_id[0] == '\0' ||
        url_out == nullptr || url_len == 0) {
        return LP_INVALID_ARGUMENT;
    }
    url_out[0] = '\0'; /* no URL launched against the stub */
    return LP_NOT_LINKED;
}

LpStatus lp_diagnostics_create_manual_github_report(
        const char* summary, const char* notes, char* url_out,
        size_t url_len) {
    (void)summary;
    (void)notes;
    if (url_out == nullptr || url_len == 0) {
        return LP_INVALID_ARGUMENT;
    }
    url_out[0] = '\0'; /* no URL launched against the stub */
    return LP_NOT_LINKED;
}

LpStatus lp_diagnostics_dismiss_crash_prompt(const char* report_id) {
    if (report_id == nullptr || report_id[0] == '\0') {
        return LP_INVALID_ARGUMENT;
    }
    return LP_NOT_LINKED;
}

LpStatus lp_diagnostics_reopen_crash_prompt(const char* report_id) {
    if (report_id == nullptr || report_id[0] == '\0') {
        return LP_INVALID_ARGUMENT;
    }
    return LP_NOT_LINKED;
}

LpStatus lp_diagnostics_pending_crash_prompt(char* id_out,
                                             size_t id_len) {
    if (id_out == nullptr || id_len == 0) {
        return LP_INVALID_ARGUMENT;
    }
    id_out[0] = '\0'; /* no crash pending against the stub */
    return LP_NOT_LINKED;
}

LpStatus lp_diagnostics_unacknowledged_crash_id_get(char* out,
                                                    size_t out_len) {
    if (out == nullptr || out_len == 0) {
        return LP_INVALID_ARGUMENT;
    }
    out[0] = '\0'; /* no unacknowledged crash against the stub */
    return LP_NOT_LINKED;
}

LpStatus lp_diagnostics_unacknowledged_crash_id_set_sync(
        const char* report_id) {
    (void)report_id; /* NULL/empty clears; any id stores — but
                      * there is no settings file against the
                      * stub, so the sync write cannot land. */
    return LP_NOT_LINKED;
}

/* ---- Layout packs + theme support (mirror cycle 35) ----------- */
/* Session verbs fail honestly (LP_NOT_LINKED) with the usual
 * echoes: layout_get echoes "modern_glass", palette_get
 * echoes "ink", selection_json echoes the default pair.
 * Pure validation (NULL outs, empty keys, out-of-range
 * indices, unknown token keys) returns LP_INVALID_ARGUMENT
 * without a session — the same rule as the other sections.
 * The contrast helpers and the catalogue lookups are PURE:
 * the stub computes them FOR REAL from ColorContrast.kt /
 * LayoutPacks.kt / Palettes.kt at Android 4c7ea6f7. The
 * palette token table below was MECHANICALLY transcribed
 * from Palettes.kt (never hand-typed); the layout table
 * pins the 6 Android-landed packs exactly and the 3
 * design-only packs from layout-variations.json with
 * LP_THEME_VALUE_UNPINNED geometry (D-L-THEME-1). */

/* Token keys, in the test's required-token order. */
static const char* kThemeTokenKeys[LP_THEME_TOKEN_COUNT] = {
    "bg",
    "surf",
    "surf2",
    "ink",
    "ink2",
    "pri",
    "onpri",
    "priC",
    "onpriC",
    "sec",
    "onsec",
    "sec2",
    "bdg",
    "onbdg",
    "info",
    "outv",
    "ok",
    "err",
    "warn",
    "sky1",
    "sky2",
    "gnd",
    "gnd2"
};

/* Layout catalogue: design order (layout-variations.json). */
static const LpLayoutPack kThemeLayouts[LP_THEME_LAYOUT_PACK_COUNT] = {
    { "metro", "Metro", LP_NAV_MODEL_TILES, LP_CORNER_SHARP, LP_DENSITY_COMFORTABLE, LP_NAV_CHROME_TOP_PIVOT, LP_FONT_SANS, LP_FONT_SANS, "Segoe UI", "Segoe UI", 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 12.0f, -0.25f, LP_HEADLINE_LIGHT, 1 },
    { "lcars", "LCARS", LP_NAV_MODEL_SWEEP, LP_CORNER_PILLED, LP_DENSITY_COMPACT, LP_NAV_CHROME_LCARS_SPLIT_FRAME, LP_FONT_SANS, LP_FONT_SANS, "Antonio", "Nunito Sans", 12.0f, 20.0f, 28.0f, 0.0f, 1, 1, 8.0f, 1.50f, LP_HEADLINE_BOLD, 1 },
    { "frutiger_aero", "Frutiger Aero", LP_NAV_MODEL_TABS, LP_CORNER_ROUNDED, LP_DENSITY_COMFORTABLE, LP_NAV_CHROME_NONE, LP_FONT_SANS, LP_FONT_SANS, "Nunito Sans", "Nunito Sans", 12.0f, -1.0f, 18.0f, -1.0f, 0, 0, -1.0f, -1.00f, LP_HEADLINE_SEMIBOLD, 0 },
    { "art_deco", "Art Deco", LP_NAV_MODEL_RAIL, LP_CORNER_SHARP, LP_DENSITY_COMPACT, LP_NAV_CHROME_LEFT_RAIL, LP_FONT_SANS, LP_FONT_SANS, "Jost", "Jost", 4.0f, 6.0f, 8.0f, 1.0f, 0, 1, 10.0f, 1.40f, LP_HEADLINE_SEMIBOLD, 1 },
    { "terminal", "Terminal", LP_NAV_MODEL_TABS, LP_CORNER_SHARP, LP_DENSITY_COMPACT, LP_NAV_CHROME_BOTTOM_TERMINAL, LP_FONT_MONO, LP_FONT_MONO, "JetBrains Mono", "JetBrains Mono", 2.0f, 2.0f, 4.0f, 1.0f, 0, 1, 8.0f, 1.20f, LP_HEADLINE_BOLD, 1 },
    { "modern_glass", "Modern Glass", LP_NAV_MODEL_TABS, LP_CORNER_ROUNDED, LP_DENSITY_STANDARD, LP_NAV_CHROME_BOTTOM_DOCK, LP_FONT_SANS, LP_FONT_SANS, "SF Pro", "SF Pro", 10.0f, 16.0f, 22.0f, 1.0f, 0, 0, 12.0f, 0.25f, LP_HEADLINE_SEMIBOLD, 1 },
    { "material3", "Material3", LP_NAV_MODEL_TABS, LP_CORNER_ROUNDED, LP_DENSITY_STANDARD, LP_NAV_CHROME_NONE, LP_FONT_SANS, LP_FONT_SANS, "Roboto", "Roboto", -1.0f, -1.0f, -1.0f, -1.0f, 0, 0, -1.0f, -1.00f, LP_HEADLINE_SEMIBOLD, 0 },
    { "cyberpunk", "Cyberpunk", LP_NAV_MODEL_RAIL, LP_CORNER_SHARP, LP_DENSITY_COMPACT, LP_NAV_CHROME_NONE, LP_FONT_MONO, LP_FONT_MONO, "JetBrains Mono", "JetBrains Mono", -1.0f, -1.0f, -1.0f, -1.0f, 0, 0, -1.0f, -1.00f, LP_HEADLINE_SEMIBOLD, 0 },
    { "press", "Press", LP_NAV_MODEL_TABS, LP_CORNER_SHARP, LP_DENSITY_COMFORTABLE, LP_NAV_CHROME_BOTTOM_EDITORIAL, LP_FONT_SERIF, LP_FONT_SANS, "Source Serif 4", "Jost", 0.0f, 2.0f, 4.0f, 1.0f, 0, 0, 12.0f, 0.40f, LP_HEADLINE_SEMIBOLD, 1 },
};

/* Palette catalogue: trunk order (Palettes.kt at 4c7ea6f7). */
static const LpPaletteDef kThemePalettes[LP_THEME_PALETTE_COUNT] = {
    { "ink", "Ink Terminal", 0, LP_PALETTE_FAMILY_TERMINAL_NEON, "ink-terminal-modern, phosphor green on near-black" },
    { "lcars", "LCARS Amber", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER, "lcars, amber + violet + mauve on aubergine" },
    { "metro", "Metro Cyan", 0, LP_PALETTE_FAMILY_TERMINAL_NEON, "windows-phone-metro, flat cyan on deep blue" },
    { "aero", "Frutiger Aero", 1, LP_PALETTE_FAMILY_DAYLIGHT, "frutiger-aero, sky and nature, light-first" },
    { "navy", "Navy Gold", 0, LP_PALETTE_FAMILY_METAL_JEWEL, "navy-gold, metallic gold on navy" },
    { "paper", "Paper & Ink", 1, LP_PALETTE_FAMILY_DAYLIGHT, "paper-ink, hueless, maximum legibility" },
    { "deco", "Art Deco", 0, LP_PALETTE_FAMILY_METAL_JEWEL, "art-deco, gold hairlines on ivory-black" },
    { "noir", "Neo-Noir Neon", 0, LP_PALETTE_FAMILY_TERMINAL_NEON, "neo-noir-neon, violet and cyan glow" },
    { "emerald", "Emerald Silver", 0, LP_PALETTE_FAMILY_METAL_JEWEL, "emerald-silver, silver on deep emerald" },
    { "amber", "Midnight Amber", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER, "midnight-amber, amber on midnight blue" },
    { "crimson", "Obsidian Crimson", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER, "obsidian-crimson, crimson on obsidian" },
    { "nouveau", "Art Nouveau", 1, LP_PALETTE_FAMILY_DAYLIGHT, "art-nouveau, organic curves, botanical accents, and decorative linework with a warm natural palette" },
    { "aurora", "Aurora Glass Night", 0, LP_PALETTE_FAMILY_TERMINAL_NEON, "aurora-glass-night, night-first glass aesthetic with aurora accents and disciplined blur" },
    { "burgundy", "Burgundy Rose Gold", 0, LP_PALETTE_FAMILY_METAL_JEWEL, "burgundy-rose-gold, rich burgundy with elegant rose gold metallic accents" },
    { "calm", "Calm Clinical", 1, LP_PALETTE_FAMILY_DAYLIGHT, "calm-clinical, low-stress healthcare/admin palette with clear status readability" },
    { "charcoal", "Charcoal Champagne", 0, LP_PALETTE_FAMILY_METAL_JEWEL, "charcoal-champagne, sophisticated charcoal gray with warm champagne accents" },
    { "deep", "Deep Purple Platinum", 0, LP_PALETTE_FAMILY_METAL_JEWEL, "deep-purple-platinum, deep purple background with luxurious platinum metallic accents" },
    { "forest", "Forest Copper", 0, LP_PALETTE_FAMILY_METAL_JEWEL, "forest-copper, deep forest green with warm copper metallic accents" },
    { "rose", "Rose Gold", 0, LP_PALETTE_FAMILY_METAL_JEWEL, "rose-gold, warm and elegant rose gold with burgundy undertones" },
    { "royalb", "Royal Bronze", 0, LP_PALETTE_FAMILY_METAL_JEWEL, "royal-bronze, regal deep purple with luxurious bronze metallic accents" },
    { "royals", "Royal Silver", 0, LP_PALETTE_FAMILY_METAL_JEWEL, "royal-silver, royal purple background with elegant silver metallic accents" },
    { "slatec", "Slate Cyan", 0, LP_PALETTE_FAMILY_TERMINAL_NEON, "slate-cyan, cool modern slate gray with vibrant cyan metallic accents" },
    { "slateg", "Slate Gunmetal", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER, "slate-gunmetal, industrial slate gray with gunmetal metallic accents" },
    { "solarpunk", "Solarpunk Civic", 1, LP_PALETTE_FAMILY_DAYLIGHT, "solarpunk-civic, optimistic civic palette with daylight greens and trust-building clarity" },
    /* Cycle-80 extension (Android 9caf359c, after 1440e2c4):
     * 6 new trunk palettes, appended in trunk order. */
    { "cyberv", "Cyber Violet", 0, LP_PALETTE_FAMILY_TERMINAL_NEON, "cyber-violet, electric violet and cyan glow on deep obsidian-indigo" },
    { "phosphor", "Phosphor Matrix", 0, LP_PALETTE_FAMILY_TERMINAL_NEON, "phosphor-matrix, bright lime CRT phosphor on dark forest-graphite" },
    { "obsidian_copper", "Obsidian Copper", 0, LP_PALETTE_FAMILY_CONSOLE_AMBER, "obsidian-copper, warm burnished copper and titanium on dark obsidian" },
    { "celestial", "Celestial Sapphire", 0, LP_PALETTE_FAMILY_METAL_JEWEL, "celestial-sapphire, ice-blue and pale amethyst on midnight sapphire" },
    { "frost", "Nordic Frost", 1, LP_PALETTE_FAMILY_DAYLIGHT, "nordic-frost, crisp glacial daylight surfaces with fjord cobalt and spruce" },
    { "parchment", "Parchment Warm", 1, LP_PALETTE_FAMILY_DAYLIGHT, "parchment-warm, archival linen paper with sepia ink and terracotta accents" },
};

/* Token values, same order as kThemePalettes x kThemeTokenKeys:
 * mechanically transcribed from Palettes.kt at 4c7ea6f7
 * (first 24) and at 9caf359c (cycle-80 extension: cyberv /
 * phosphor / obsidian_copper / celestial / frost /
 * parchment). FNV-1a 64 over "key|token|%08X\n" rows:
 * 0x64C7E3554BD236A4. */
static const uint32_t kThemePaletteTokens[LP_THEME_PALETTE_COUNT][LP_THEME_TOKEN_COUNT] = {
    { 0xFF0A1112u, 0xFF101A1Cu, 0xFF1B2A2Du, 0xFFD7F5E6u, 0xFFA7C8BCu, 0xFF6CFF9Au, 0xFF0A1112u, 0xFF1F6640u, 0xFFD7F5E6u, 0xFF3E4E5Eu, 0xFFD7F5E6u, 0xFF8AD0B0u, 0xFF8AD0B0u, 0xFF0A1112u, 0xFF8AD0B0u, 0xFF365047u, 0xFF6CFF9Au, 0xFFCF6679u, 0xFFFFC98Au, 0xFF1C4A5Cu, 0xFF12333Au, 0xFF10241Du, 0xFF0A1112u }, /* ink */
    { 0xFF120C1Cu, 0xFF1C132Au, 0xFF3D1F5Cu, 0xFFF3E9FFu, 0xFFD0B3E6u, 0xFFF2A65Au, 0xFF120C1Cu, 0xFFCC7A2Bu, 0xFF120C1Cu, 0xFFA485F7u, 0xFF120C1Cu, 0xFFC5678Du, 0xFFA485F7u, 0xFF120C1Cu, 0xFFC5678Du, 0xFF4D2F5Cu, 0xFFF2A65Au, 0xFFCF6679u, 0xFFFFC46Bu, 0xFF3D1F5Cu, 0xFF241338u, 0xFF1C132Au, 0xFF120C1Cu }, /* lcars */
    { 0xFF001A33u, 0xFF002448u, 0xFF3D4854u, 0xFFF0F8FFu, 0xFFB8CAD6u, 0xFF00AEEFu, 0xFF001A33u, 0xFF0070CAu, 0xFFF0F8FFu, 0xFF2D89EFu, 0xFF001A33u, 0xFF00AEEFu, 0xFF2D89EFu, 0xFF001A33u, 0xFF00AEEFu, 0xFF4D5A66u, 0xFF00AEEFu, 0xFFCF6679u, 0xFFFFC300u, 0xFF0A3A63u, 0xFF04263Fu, 0xFF062033u, 0xFF001A33u }, /* metro */
    { 0xFFEAF7FFu, 0xFFF7FCFFu, 0xFFDDF1FFu, 0xFF173A52u, 0xFF34566Eu, 0xFF39B6F0u, 0xFF173A52u, 0xFFA9E6FFu, 0xFF173A52u, 0xFF79D87Eu, 0xFF173A52u, 0xFF0A6FA0u, 0xFF0A6FA0u, 0xFFEAF7FFu, 0xFF0A6FA0u, 0xFFA9C7DAu, 0xFF0A6FA0u, 0xFFBA1A1Au, 0xFF8A5A00u, 0xFFBEEBFFu, 0xFFDAF0FFu, 0xFF79D87Eu, 0xFF3F8F57u }, /* aero */
    { 0xFF0A1630u, 0xFF1A2645u, 0xFF2A3655u, 0xFFE8E3D8u, 0xFFC9C4B9u, 0xFFD4AF37u, 0xFF0A1630u, 0xFF715F33u, 0xFFE8E3D8u, 0xFF4A90E2u, 0xFF0A1630u, 0xFF9C8970u, 0xFF4A90E2u, 0xFF0A1630u, 0xFF4A90E2u, 0xFF44483Eu, 0xFFD4AF37u, 0xFFCF6679u, 0xFFE0B84Cu, 0xFF16305Cu, 0xFF0E1F3Fu, 0xFF141F38u, 0xFF0A1630u }, /* navy */
    { 0xFFF0F0EBu, 0xFFFAF9F6u, 0xFFEBEAE4u, 0xFF2C2C2Cu, 0xFF454545u, 0xFF2C2C2Cu, 0xFFF0F0EBu, 0xFFEBEAE4u, 0xFF2C2C2Cu, 0xFF595959u, 0xFFF0F0EBu, 0xFF6B6B6Bu, 0xFF2C2C2Cu, 0xFFF0F0EBu, 0xFF454545u, 0xFFC9C9C9u, 0xFF2C6B3Fu, 0xFFBA1A1Au, 0xFF8A5A00u, 0xFFD9D9D2u, 0xFFECEAE3u, 0xFFCFCEC6u, 0xFFBFBEB6u }, /* paper */
    { 0xFF0B0A0Au, 0xFF141314u, 0xFF232124u, 0xFFF3E8D0u, 0xFFC9BDA2u, 0xFFD4AF37u, 0xFF0B0A0Au, 0xFF977B2Fu, 0xFF0B0A0Au, 0xFFF4E7CFu, 0xFF0B0A0Au, 0xFFB8A17Au, 0xFFB8A17Au, 0xFF0B0A0Au, 0xFFB8A17Au, 0xFF4B4332u, 0xFFD4AF37u, 0xFFFFB4ABu, 0xFFE0B84Cu, 0xFF1D1A14u, 0xFF12100Cu, 0xFF191712u, 0xFF0B0A0Au }, /* deco */
    { 0xFF090A10u, 0xFF111420u, 0xFF1C2130u, 0xFFE7EAF7u, 0xFFB9C0D8u, 0xFFAA43FFu, 0xFF090A10u, 0xFF4B1D73u, 0xFFE7EAF7u, 0xFF00D1FFu, 0xFF090A10u, 0xFFFF3D9Eu, 0xFF00D1FFu, 0xFF090A10u, 0xFF00D1FFu, 0xFF363D52u, 0xFF00D1FFu, 0xFFFF6B6Bu, 0xFFFF3D9Eu, 0xFF2A1140u, 0xFF12132Au, 0xFF141827u, 0xFF090A10u }, /* noir */
    { 0xFF0D3B2Eu, 0xFF1A5544u, 0xFF2A6554u, 0xFFE8F5E8u, 0xFFC9E4D9u, 0xFFC0C0C0u, 0xFF0D3B2Eu, 0xFF505050u, 0xFFE8F5E8u, 0xFF50C878u, 0xFF0D3B2Eu, 0xFF8BA888u, 0xFF50C878u, 0xFF0D3B2Eu, 0xFF50C878u, 0xFF3E4E44u, 0xFF50C878u, 0xFFCF6679u, 0xFFE0B84Cu, 0xFF14584Au, 0xFF0D3B2Eu, 0xFF123F33u, 0xFF0A2E24u }, /* emerald */
    { 0xFF0C1824u, 0xFF15202Eu, 0xFF253447u, 0xFFE8EEF5u, 0xFFB8C5D6u, 0xFFFFBF00u, 0xFF0C1824u, 0xFFCC9900u, 0xFF0C1824u, 0xFFD4A76Au, 0xFF0C1824u, 0xFFD4A76Au, 0xFFD4A76Au, 0xFF0C1824u, 0xFFD4A76Au, 0xFF3D4854u, 0xFFFFBF00u, 0xFFCF6679u, 0xFFFFBF00u, 0xFF16324Au, 0xFF0C1824u, 0xFF132234u, 0xFF0C1824u }, /* amber */
    { 0xFF0A0A0Au, 0xFF141414u, 0xFF2D2D2Du, 0xFFF5F5F5u, 0xFFD0D0D0u, 0xFFDC143Cu, 0xFFF5F5F5u, 0xFFB00F30u, 0xFFF5F5F5u, 0xFFA8505Au, 0xFFF5F5F5u, 0xFFA8505Au, 0xFFA8505Au, 0xFFF5F5F5u, 0xFFD0D0D0u, 0xFF3D3D3Du, 0xFFDC143Cu, 0xFFFF6B6Bu, 0xFFDC143Cu, 0xFF241014u, 0xFF12100Fu, 0xFF1A1414u, 0xFF0A0A0Au }, /* crimson */
    { 0xFFF6F0E6u, 0xFFFFF8EEu, 0xFFE7D8C7u, 0xFF2C2218u, 0xFF584638u, 0xFF7B5737u, 0xFFF6F0E6u, 0xFFD9C2A9u, 0xFF2C2218u, 0xFF769762u, 0xFF2C2218u, 0xFFC57C52u, 0xFF769762u, 0xFF2C2218u, 0xFFC57C52u, 0xFFCBB8A5u, 0xFF6B8F57u, 0xFFBA1A1Au, 0xFFC57C52u, 0xFFC4AF99u, 0xFFFBF4EAu, 0xFFFCF6ECu, 0xFFF6F0E6u }, /* nouveau */
    { 0xFF0A1224u, 0xFF101C33u, 0xFF1D2B4Au, 0xFFE7F0FFu, 0xFFB5C7E9u, 0xFF6DE8FFu, 0xFF0A1224u, 0xFF2A6F85u, 0xFFE7F0FFu, 0xFF8C7CFFu, 0xFF0A1224u, 0xFF7CFFD8u, 0xFF8C7CFFu, 0xFF0A1224u, 0xFF7CFFD8u, 0xFF334364u, 0xFF8C7CFFu, 0xFFCF6679u, 0xFF7CFFD8u, 0xFF2B4D6Bu, 0xFF0D172Cu, 0xFF0E192Fu, 0xFF0A1224u }, /* aurora */
    { 0xFF2D0F1Au, 0xFF3D1525u, 0xFF5C2A3Du, 0xFFFFE6EDu, 0xFFE6C0CCu, 0xFFB76E79u, 0xFF2D0F1Au, 0xFF93575Fu, 0xFFFFE6EDu, 0xFF4D1A2Au, 0xFFFFE6EDu, 0xFFC99BA5u, 0xFF4D1A2Au, 0xFFFFE6EDu, 0xFFC99BA5u, 0xFF6D3F4Du, 0xFF4D1A2Au, 0xFFFFB4ABu, 0xFFC99BA5u, 0xFF6C3648u, 0xFF351220u, 0xFF381322u, 0xFF2D0F1Au }, /* burgundy */
    { 0xFFF5FAFDu, 0xFFFFFFFFu, 0xFFE5EEF4u, 0xFF1F394Bu, 0xFF445F72u, 0xFF38779Eu, 0xFFF5FAFDu, 0xFFC4DFF2u, 0xFF1F394Bu, 0xFF61B48Bu, 0xFF1F394Bu, 0xFF7D9AB2u, 0xFF61B48Bu, 0xFF1F394Bu, 0xFF7D9AB2u, 0xFFB5C8D5u, 0xFF4DAA7Cu, 0xFFBA1A1Au, 0xFF7D9AB2u, 0xFFAECADBu, 0xFFFAFDFEu, 0xFFFCFEFEu, 0xFFF5FAFDu }, /* calm */
    { 0xFF1F1F1Fu, 0xFF2A2A2Au, 0xFF3D3D3Du, 0xFFF5F5F5u, 0xFFD0D0D0u, 0xFFF7E7CEu, 0xFF1F1F1Fu, 0xFFC5B8A5u, 0xFF1F1F1Fu, 0xFF3D3D3Du, 0xFFF5F5F5u, 0xFFD4C4A8u, 0xFF3D3D3Du, 0xFFF5F5F5u, 0xFFD4C4A8u, 0xFF4D4D4Du, 0xFF3D3D3Du, 0xFFCF6679u, 0xFFD4C4A8u, 0xFF5E5C57u, 0xFF252525u, 0xFF272727u, 0xFF1F1F1Fu }, /* charcoal */
    { 0xFF1A0F2Eu, 0xFF24153Du, 0xFF3D2A5Cu, 0xFFF0EBFFu, 0xFFD0C0E6u, 0xFFE5E4E2u, 0xFF1A0F2Eu, 0xFFB8B7B5u, 0xFF1A0F2Eu, 0xFF2E1A50u, 0xFFF0EBFFu, 0xFFC8BFE0u, 0xFF2E1A50u, 0xFFF0EBFFu, 0xFFC8BFE0u, 0xFF4D3F6Du, 0xFF2E1A50u, 0xFFCF6679u, 0xFFC8BFE0u, 0xFF5B4B74u, 0xFF1F1236u, 0xFF211339u, 0xFF1A0F2Eu }, /* deep */
    { 0xFF0D1F0Du, 0xFF152915u, 0xFF2A4D2Au, 0xFFE8F5E8u, 0xFFB8D9B8u, 0xFFB87333u, 0xFF0D1F0Du, 0xFF935E29u, 0xFFE8F5E8u, 0xFF1A3D1Au, 0xFFE8F5E8u, 0xFF8FA886u, 0xFF1A3D1Au, 0xFFE8F5E8u, 0xFF8FA886u, 0xFF3D5A3Du, 0xFF1A3D1Au, 0xFFCF6679u, 0xFF8FA886u, 0xFF44542Cu, 0xFF112411u, 0xFF132613u, 0xFF0D1F0Du }, /* forest */
    { 0xFF3D1F2Bu, 0xFF4D2F3Bu, 0xFF5D3F4Bu, 0xFFF5E5E8u, 0xFFE5D5D8u, 0xFFC1818Bu, 0xFF3D1F2Bu, 0xFF7D4A52u, 0xFFF5E5E8u, 0xFFD4A5A5u, 0xFF3D1F2Bu, 0xFFC9A9A9u, 0xFFD4A5A5u, 0xFF3D1F2Bu, 0xFFC9A9A9u, 0xFF4E3A3Eu, 0xFFD4A5A5u, 0xFFFFB4ABu, 0xFFC9A9A9u, 0xFF6D4753u, 0xFF452733u, 0xFF482A36u, 0xFF3D1F2Bu }, /* rose */
    { 0xFF1A0A30u, 0xFF220D40u, 0xFF3D1F5Cu, 0xFFF0E6FFu, 0xFFD0B3E6u, 0xFFCD7F32u, 0xFF1A0A30u, 0xFF975929u, 0xFFF0E6FFu, 0xFF2D1550u, 0xFFF0E6FFu, 0xFF9B7A5Fu, 0xFF2D1550u, 0xFFF0E6FFu, 0xFF9B7A5Fu, 0xFF4D2F5Cu, 0xFF2D1550u, 0xFFCF6679u, 0xFF9B7A5Fu, 0xFF573054u, 0xFF1E0C38u, 0xFF200C3Bu, 0xFF1A0A30u }, /* royalb */
    { 0xFF1A1535u, 0xFF211A40u, 0xFF3D2F5Cu, 0xFFF0EBFFu, 0xFFC8BFE6u, 0xFFC0C0C0u, 0xFF1A1535u, 0xFF9A9A9Au, 0xFF1A1535u, 0xFF2A1F50u, 0xFFF0EBFFu, 0xFFA89BC9u, 0xFF2A1F50u, 0xFFF0EBFFu, 0xFFA89BC9u, 0xFF4D3F66u, 0xFF2A1F50u, 0xFFCF6679u, 0xFFA89BC9u, 0xFF55496Eu, 0xFF1E183Bu, 0xFF1F193Du, 0xFF1A1535u }, /* royals */
    { 0xFF1A1F24u, 0xFF232930u, 0xFF3D4854u, 0xFFE8F0F5u, 0xFFB8CAD6u, 0xFF00D9FFu, 0xFF1A1F24u, 0xFF00A8CCu, 0xFF1A1F24u, 0xFF2A333Du, 0xFFE8F0F5u, 0xFF6BA5B8u, 0xFF2A333Du, 0xFFE8F0F5u, 0xFF6BA5B8u, 0xFF4D5A66u, 0xFF2A333Du, 0xFFCF6679u, 0xFF6BA5B8u, 0xFF326273u, 0xFF1F242Au, 0xFF20262Cu, 0xFF1A1F24u }, /* slatec */
    { 0xFF1A2029u, 0xFF232C38u, 0xFF3D4854u, 0xFFE6ECF2u, 0xFFB8C5D6u, 0xFF8F9CA8u, 0xFF1A2029u, 0xFF7D8A94u, 0xFF1A2029u, 0xFF2D3844u, 0xFFE6ECF2u, 0xFF9DAAB6u, 0xFF2D3844u, 0xFFE6ECF2u, 0xFF9DAAB6u, 0xFF4D5A66u, 0xFF2D3844u, 0xFFCF6679u, 0xFF9DAAB6u, 0xFF4C5763u, 0xFF1F2631u, 0xFF202834u, 0xFF1A2029u }, /* slateg */
    { 0xFFF2FBF4u, 0xFFFBFFFCu, 0xFFE2F2E8u, 0xFF1E3A27u, 0xFF456355u, 0xFF38B56Au, 0xFF1E3A27u, 0xFFBFEFD0u, 0xFF1E3A27u, 0xFF4FAEEAu, 0xFF1E3A27u, 0xFFF2C46Cu, 0xFF4FAEEAu, 0xFF1E3A27u, 0xFFF2C46Cu, 0xFFB3D0BFu, 0xFF4FAEEAu, 0xFFBA1A1Au, 0xFFF2C46Cu, 0xFFACDEC0u, 0xFFF7FDF8u, 0xFFF8FEFAu, 0xFFF2FBF4u }, /* solarpunk */
    /* Cycle-80 extension (Android 9caf359c, after 1440e2c4). */
    { 0xFF0A0914u, 0xFF131124u, 0xFF211E3Au, 0xFFEDE8FFu, 0xFFC0B8E8u, 0xFFD278FFu, 0xFF0A0914u, 0xFF53287Au, 0xFFEDE8FFu, 0xFF5CE1E6u, 0xFF0A0914u, 0xFFFF6EC7u, 0xFF5CE1E6u, 0xFF0A0914u, 0xFF5CE1E6u, 0xFF3C3660u, 0xFF5CE1E6u, 0xFFFF6B8Bu, 0xFFFFC86Bu, 0xFF251646u, 0xFF100E24u, 0xFF151228u, 0xFF0A0914u }, /* cyberv */
    { 0xFF061009u, 0xFF0D1B12u, 0xFF182C1Fu, 0xFFE3FCECu, 0xFFA5D1B6u, 0xFF67FF7Du, 0xFF061009u, 0xFF1B572Au, 0xFFE3FCECu, 0xFF72E5D4u, 0xFF061009u, 0xFFB8FF5Cu, 0xFF72E5D4u, 0xFF061009u, 0xFF72E5D4u, 0xFF2B4A35u, 0xFF67FF7Du, 0xFFFF758Fu, 0xFFFFD166u, 0xFF113521u, 0xFF091B11u, 0xFF0C2014u, 0xFF061009u }, /* phosphor */
    { 0xFF0E0C0Cu, 0xFF1A1616u, 0xFF2B2422u, 0xFFF7ECE6u, 0xFFD2C0B8u, 0xFFE59866u, 0xFF0E0C0Cu, 0xFF6F3E22u, 0xFFF7ECE6u, 0xFFAEC0CCu, 0xFF0E0C0Cu, 0xFFF2C17Eu, 0xFFE59866u, 0xFF0E0C0Cu, 0xFFAEC0CCu, 0xFF4D3E39u, 0xFF8CD19Du, 0xFFFF7A85u, 0xFFF2C17Eu, 0xFF332119u, 0xFF171210u, 0xFF1C1614u, 0xFF0E0C0Cu }, /* obsidian_copper */
    { 0xFF08111Eu, 0xFF101C30u, 0xFF1C2D49u, 0xFFEAF3FFu, 0xFFB6CAE6u, 0xFF6EC1FFu, 0xFF08111Eu, 0xFF1E4F7Du, 0xFFEAF3FFu, 0xFFB8A4FFu, 0xFF08111Eu, 0xFF7BE8D8u, 0xFF6EC1FFu, 0xFF08111Eu, 0xFF7BE8D8u, 0xFF324869u, 0xFF7BE8D8u, 0xFFFF7A90u, 0xFFFFC978u, 0xFF1B3A63u, 0xFF0D1D36u, 0xFF101F36u, 0xFF08111Eu }, /* celestial */
    { 0xFFEEF4FAu, 0xFFFAFCFFu, 0xFFDDE8F3u, 0xFF172A3Au, 0xFF3F586Eu, 0xFF1D63B8u, 0xFFFAFCFFu, 0xFFCFE2F7u, 0xFF172A3Au, 0xFF267A62u, 0xFFFAFCFFu, 0xFF4C7C9Eu, 0xFF1D63B8u, 0xFFFAFCFFu, 0xFF25688Cu, 0xFFB0C4D8u, 0xFF207552u, 0xFFBA1A1Au, 0xFF945700u, 0xFFB7D6F0u, 0xFFE3EFF9u, 0xFFD5E3EEu, 0xFFC1D2E0u }, /* frost */
    { 0xFFF8F3E8u, 0xFFFFFBF2u, 0xFFEBE1CEu, 0xFF2A1F18u, 0xFF5A483Bu, 0xFF9A4A28u, 0xFFFFFBF2u, 0xFFF0D4C2u, 0xFF2A1F18u, 0xFF3F6E4Au, 0xFFFFFBF2u, 0xFF8C6A32u, 0xFF9A4A28u, 0xFFFFFBF2u, 0xFF47697Eu, 0xFFCDBFA7u, 0xFF346B43u, 0xFFBA1A1Au, 0xFF8C5A00u, 0xFFDCD0BAu, 0xFFF3ECE0u, 0xFFE8DEC9u, 0xFFD5C8AFu }, /* parchment */
};

/* ---- Pure contrast math (ColorContrast.kt, ported) ------------- */
/* Channels are float triples in [0, 1] (Kotlin Color);
 * luminance / ratio are double (Kotlin Double). The final
 * ARGB conversion rounds half-up per channel, matching
 * androidx.compose.ui.graphics.Color.toArgb. */
struct ThemeRgb { float r; float g; float b; };

static void theme_argb_to_rgb(uint32_t argb, ThemeRgb* out) {
    out->r = static_cast<float>(((argb >> 16) & 0xFF) / 255.0);
    out->g = static_cast<float>(((argb >> 8) & 0xFF) / 255.0);
    out->b = static_cast<float>((argb & 0xFF) / 255.0);
}

static uint32_t theme_rgb_to_argb(const ThemeRgb* c) {
    auto byte_of = [](float v) -> uint32_t {
        if (v < 0.0f) v = 0.0f;
        if (v > 1.0f) v = 1.0f;
        return static_cast<uint32_t>(v * 255.0f + 0.5f);
    };
    return 0xFF000000u | (byte_of(c->r) << 16) | (byte_of(c->g) << 8) | byte_of(c->b);
}

static double theme_linearize(double c) {
    if (c < 0.0) c = 0.0;
    if (c > 1.0) c = 1.0;
    return (c <= 0.04045) ? (c / 12.92) : std::pow((c + 0.055) / 1.055, 2.4);
}

static double theme_luminance_rgb(const ThemeRgb* c) {
    return 0.2126 * theme_linearize(c->r) +
           0.7152 * theme_linearize(c->g) +
           0.0722 * theme_linearize(c->b);
}

static double theme_contrast_rgb(const ThemeRgb* a, const ThemeRgb* b) {
    const double la = theme_luminance_rgb(a);
    const double lb = theme_luminance_rgb(b);
    const double hi = (la > lb) ? la : lb;
    const double lo = (la > lb) ? lb : la;
    return (hi + 0.05) / (lo + 0.05);
}

static void theme_lerp_rgb(const ThemeRgb* a, const ThemeRgb* b, float t, ThemeRgb* out) {
    out->r = a->r + (b->r - a->r) * t;
    out->g = a->g + (b->g - a->g) * t;
    out->b = a->b + (b->b - a->b) * t;
}

/* Binary search toward `target` (16 steps, ColorContrast.
 * searchToward): returns 1 and fills `out` when the target
 * itself reaches min_ratio against every bg, else 0. */
static int theme_search_toward(const ThemeRgb* fg, const ThemeRgb* target,
                               const ThemeRgb* bgs, int bg_count,
                               double min_ratio, ThemeRgb* out) {
    for (int i = 0; i < bg_count; i++) {
        if (theme_contrast_rgb(target, &bgs[i]) < min_ratio) return 0;
    }
    float lo = 0.0f;
    float hi = 1.0f;
    for (int step = 0; step < LP_THEME_CONTRAST_SEARCH_STEPS; step++) {
        const float mid = (lo + hi) * 0.5f;
        ThemeRgb c;
        theme_lerp_rgb(fg, target, mid, &c);
        bool ok = true;
        for (int i = 0; i < bg_count; i++) {
            if (theme_contrast_rgb(&c, &bgs[i]) < min_ratio) { ok = false; break; }
        }
        if (ok) hi = mid; else lo = mid;
    }
    theme_lerp_rgb(fg, target, hi, out);
    return 1;
}

int lp_theme_relative_luminance(uint32_t argb, double* luminance_out) {
    if (luminance_out == nullptr) return 1;
    ThemeRgb c;
    theme_argb_to_rgb(argb, &c);
    *luminance_out = theme_luminance_rgb(&c);
    return 0;
}

int lp_theme_contrast_ratio(uint32_t a, uint32_t b, double* ratio_out) {
    if (ratio_out == nullptr) return 1;
    ThemeRgb ca;
    ThemeRgb cb;
    theme_argb_to_rgb(a, &ca);
    theme_argb_to_rgb(b, &cb);
    *ratio_out = theme_contrast_rgb(&ca, &cb);
    return 0;
}

int lp_theme_blend(uint32_t a, uint32_t b, float fraction, uint32_t* out) {
    if (out == nullptr) return 1;
    if (fraction < 0.0f) fraction = 0.0f;
    if (fraction > 1.0f) fraction = 1.0f;
    ThemeRgb ca;
    ThemeRgb cb;
    ThemeRgb c;
    theme_argb_to_rgb(a, &ca);
    theme_argb_to_rgb(b, &cb);
    theme_lerp_rgb(&ca, &cb, fraction, &c);
    *out = theme_rgb_to_argb(&c);
    return 0;
}

int lp_theme_ensure_min_contrast(uint32_t fg, uint32_t bg,
                                 double min_ratio, uint32_t* out) {
    if (out == nullptr) return 1;
    ThemeRgb f;
    ThemeRgb b;
    theme_argb_to_rgb(fg, &f);
    theme_argb_to_rgb(bg, &b);
    if (theme_contrast_rgb(&f, &b) >= min_ratio) {
        *out = fg | 0xFF000000u; /* already meets it, alpha forced opaque */
        return 0;
    }
    const ThemeRgb white = { 1.0f, 1.0f, 1.0f };
    const ThemeRgb black = { 0.0f, 0.0f, 0.0f };
    ThemeRgb toward_white;
    ThemeRgb toward_black;
    const int has_white = theme_search_toward(&f, &white, &b, 1, min_ratio, &toward_white);
    const int has_black = theme_search_toward(&f, &black, &b, 1, min_ratio, &toward_black);
    const int prefer_light = (theme_luminance_rgb(&b) < LP_THEME_PREFER_LIGHT_LUM_MAX) ? 1 : 0;
    if (prefer_light && has_white) { *out = theme_rgb_to_argb(&toward_white); return 0; }
    if (!prefer_light && has_black) { *out = theme_rgb_to_argb(&toward_black); return 0; }
    if (has_white) { *out = theme_rgb_to_argb(&toward_white); return 0; }
    if (has_black) { *out = theme_rgb_to_argb(&toward_black); return 0; }
    /* Neither direction reaches min_ratio: maximum contrast. */
    *out = (theme_contrast_rgb(&white, &b) >= theme_contrast_rgb(&black, &b))
        ? 0xFFFFFFFFu : 0xFF000000u;
    return 0;
}

int lp_theme_ensure_min_contrast_against_both(uint32_t fg, uint32_t bg1,
                                              uint32_t bg2, double min_ratio,
                                              uint32_t* out) {
    if (out == nullptr) return 1;
    ThemeRgb f;
    ThemeRgb b1;
    ThemeRgb b2;
    theme_argb_to_rgb(fg, &f);
    theme_argb_to_rgb(bg1, &b1);
    theme_argb_to_rgb(bg2, &b2);
    if (theme_contrast_rgb(&f, &b1) >= min_ratio &&
        theme_contrast_rgb(&f, &b2) >= min_ratio) {
        *out = fg | 0xFF000000u;
        return 0;
    }
    const ThemeRgb bgs[2] = { b1, b2 };
    const ThemeRgb white = { 1.0f, 1.0f, 1.0f };
    const ThemeRgb black = { 0.0f, 0.0f, 0.0f };
    ThemeRgb toward_white;
    ThemeRgb toward_black;
    const int has_white = theme_search_toward(&f, &white, bgs, 2, min_ratio, &toward_white);
    const int has_black = theme_search_toward(&f, &black, bgs, 2, min_ratio, &toward_black);
    const double avg_lum = (theme_luminance_rgb(&b1) + theme_luminance_rgb(&b2)) / 2.0;
    const int prefer_light = (avg_lum < LP_THEME_PREFER_LIGHT_LUM_MAX) ? 1 : 0;
    if (prefer_light && has_white) { *out = theme_rgb_to_argb(&toward_white); return 0; }
    if (!prefer_light && has_black) { *out = theme_rgb_to_argb(&toward_black); return 0; }
    if (has_white) { *out = theme_rgb_to_argb(&toward_white); return 0; }
    if (has_black) { *out = theme_rgb_to_argb(&toward_black); return 0; }
    const double white_min = (theme_contrast_rgb(&white, &b1) < theme_contrast_rgb(&white, &b2))
        ? theme_contrast_rgb(&white, &b1) : theme_contrast_rgb(&white, &b2);
    const double black_min = (theme_contrast_rgb(&black, &b1) < theme_contrast_rgb(&black, &b2))
        ? theme_contrast_rgb(&black, &b1) : theme_contrast_rgb(&black, &b2);
    *out = (white_min >= black_min) ? 0xFFFFFFFFu : 0xFF000000u;
    return 0;
}

int lp_theme_best_on_color(uint32_t container, uint32_t preferred,
                           uint32_t alternate, int has_alternate,
                           double min_ratio, uint32_t* out) {
    if (out == nullptr) return 1;
    ThemeRgb c;
    ThemeRgb p;
    theme_argb_to_rgb(container, &c);
    theme_argb_to_rgb(preferred, &p);
    if (theme_contrast_rgb(&p, &c) >= min_ratio) {
        *out = preferred | 0xFF000000u;
        return 0;
    }
    if (has_alternate) {
        ThemeRgb alt;
        theme_argb_to_rgb(alternate, &alt);
        if (theme_contrast_rgb(&alt, &c) >= min_ratio) {
            *out = alternate | 0xFF000000u;
            return 0;
        }
    }
    return lp_theme_ensure_min_contrast(preferred, container, min_ratio, out);
}

/* ---- Pure catalogue lookups ----------------------------------- */
static const LpLayoutPack* theme_layout_find(const char* key) {
    for (int i = 0; i < LP_THEME_LAYOUT_PACK_COUNT; i++) {
        if (std::strcmp(kThemeLayouts[i].key, key) == 0) return &kThemeLayouts[i];
    }
    return nullptr;
}

static int theme_palette_index(const char* key) {
    for (int i = 0; i < LP_THEME_PALETTE_COUNT; i++) {
        if (std::strcmp(kThemePalettes[i].key, key) == 0) return i;
    }
    return -1;
}

int lp_theme_layout_count(int* count_out) {
    if (count_out == nullptr) return 1;
    *count_out = LP_THEME_LAYOUT_PACK_COUNT;
    return 0;
}

int lp_theme_layout_by_index(int index, LpLayoutPack* out) {
    if (out == nullptr) return 1;
    if (index < 0 || index >= LP_THEME_LAYOUT_PACK_COUNT) return 1;
    *out = kThemeLayouts[index];
    return 0;
}

int lp_theme_layout_by_key(const char* key, LpLayoutPack* out) {
    if (key == nullptr || out == nullptr) return 1;
    const LpLayoutPack* found = theme_layout_find(key);
    /* Unknown key falls back to the default pack (D-L-THEME-2). */
    *out = (found != nullptr) ? *found : *theme_layout_find(LP_THEME_DEFAULT_LAYOUT);
    return 0;
}

int lp_theme_palette_count(int* count_out) {
    if (count_out == nullptr) return 1;
    *count_out = LP_THEME_PALETTE_COUNT;
    return 0;
}

int lp_theme_palette_by_index(int index, LpPaletteDef* out) {
    if (out == nullptr) return 1;
    if (index < 0 || index >= LP_THEME_PALETTE_COUNT) return 1;
    *out = kThemePalettes[index];
    return 0;
}

int lp_theme_palette_by_key(const char* key, LpPaletteDef* out) {
    if (key == nullptr || out == nullptr) return 1;
    const int i = theme_palette_index(key);
    /* Unknown key falls back to the first palette, ink (D-L-THEME-2). */
    *out = kThemePalettes[(i >= 0) ? i : 0];
    return 0;
}

int lp_theme_palette_token(const char* palette_key, const char* token_key,
                           uint32_t* argb_out) {
    if (palette_key == nullptr || token_key == nullptr || argb_out == nullptr) return 1;
    int token = -1;
    for (int i = 0; i < LP_THEME_TOKEN_COUNT; i++) {
        if (std::strcmp(kThemeTokenKeys[i], token_key) == 0) { token = i; break; }
    }
    if (token < 0) return 1; /* unknown token key */
    int pal = theme_palette_index(palette_key);
    if (pal < 0) pal = 0; /* unknown palette falls back to ink */
    *argb_out = kThemePaletteTokens[pal][token];
    return 0;
}

int lp_theme_token_count(int* count_out) {
    if (count_out == nullptr) return 1;
    *count_out = LP_THEME_TOKEN_COUNT;
    return 0;
}

int lp_theme_token_key(int index, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    if (index < 0 || index >= LP_THEME_TOKEN_COUNT) return 1;
    const char* key = kThemeTokenKeys[index];
    if (std::strlen(key) + 1 > out_len) return 1;
    std::strncpy(out, key, out_len - 1);
    out[out_len - 1] = '\0';
    return 0;
}

int lp_theme_palette_family(const char* palette_key, LpPaletteFamily* family_out) {
    if (palette_key == nullptr || family_out == nullptr) return 1;
    const int i = theme_palette_index(palette_key);
    /* Unknown key falls back to ink's family (D-L-THEME-2). */
    *family_out = kThemePalettes[(i >= 0) ? i : 0].family;
    return 0;
}

/* ---- Session selection (fail honestly) ------------------------ */
LpStatus lp_theme_layout_get(char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    const char* def = LP_THEME_DEFAULT_LAYOUT;
    if (std::strlen(def) + 1 > out_len) return LP_INVALID_ARGUMENT;
    std::strncpy(out, def, out_len - 1);
    out[out_len - 1] = '\0';
    return LP_NOT_LINKED; /* echo, never a live selection */
}

LpStatus lp_theme_layout_set(const char* key) {
    if (key == nullptr || key[0] == '\0') return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_theme_palette_get(char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    const char* def = LP_THEME_DEFAULT_PALETTE;
    if (std::strlen(def) + 1 > out_len) return LP_INVALID_ARGUMENT;
    std::strncpy(out, def, out_len - 1);
    out[out_len - 1] = '\0';
    return LP_NOT_LINKED; /* echo, never a live selection */
}

LpStatus lp_theme_palette_set(const char* key) {
    if (key == nullptr || key[0] == '\0') return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

int lp_theme_selection_json(char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    const char* json = "{\"layout\": \"modern_glass\", \"palette\": \"ink\"}";
    if (std::strlen(json) + 1 > out_len) return 1;
    std::strncpy(out, json, out_len - 1);
    out[out_len - 1] = '\0';
    return 1; /* echo, never a live selection — LP_NOT_LINKED */
}

LpStatus lp_theme_reset_defaults(void) {
    return LP_NOT_LINKED;
}

/* ---- Collapsible preset groups (mirror cycle 115) — stub ------ */
/* Pure helpers computed FOR REAL from the cycle-35 catalogue
 * tables + the trunk rules pinned in the header; session
 * verbs fail honestly (LP_NOT_LINKED) with the usual
 * echoes. The mask bit for a family is 1u << its
 * PRESET_GROUP_ORDER index. */

static const LpPaletteFamily kPresetGroupOrder[LP_PRESET_GROUP_COUNT] = {
    LP_PALETTE_FAMILY_TERMINAL_NEON,
    LP_PALETTE_FAMILY_CONSOLE_AMBER,
    LP_PALETTE_FAMILY_METAL_JEWEL,
    LP_PALETTE_FAMILY_DAYLIGHT,
};

static const char* kPresetGroupTaglines[5] = {
    /* ALL */ "All curated colour packs across every preset group",
    /* TERMINAL_NEON */ "High-contrast telemetry, phosphor & neon dark themes",
    /* CONSOLE_AMBER */ "LCARS, warm amber, crimson & tactical command palettes",
    /* METAL_JEWEL */ "Deep jewel tones paired with gold, silver, bronze & platinum",
    /* DAYLIGHT */ "High-legibility paper, aero, civic & glacial light themes",
};

static const char* kPresetGroupLabels[5] = {
    "All", "Terminal & Neon", "Console & Amber", "Metal & Jewel", "Daylight",
};

static int preset_group_order_index(LpPaletteFamily family) {
    for (int i = 0; i < LP_PRESET_GROUP_COUNT; i++) {
        if (kPresetGroupOrder[i] == family) return i;
    }
    return -1;
}

int lp_preset_group_order(int index, LpPaletteFamily* family_out) {
    if (family_out == nullptr) return 1;
    if (index < 0 || index >= LP_PRESET_GROUP_COUNT) return 1;
    *family_out = kPresetGroupOrder[index];
    return 0;
}

int lp_preset_group_count(LpPaletteFamily family, int* count_out) {
    if (count_out == nullptr) return 1;
    switch (family) {
        case LP_PALETTE_FAMILY_ALL: *count_out = LP_THEME_PALETTE_COUNT; return 0;
        case LP_PALETTE_FAMILY_TERMINAL_NEON: *count_out = LP_PRESET_GROUP_COUNT_TERMINAL_NEON; return 0;
        case LP_PALETTE_FAMILY_CONSOLE_AMBER: *count_out = LP_PRESET_GROUP_COUNT_CONSOLE_AMBER; return 0;
        case LP_PALETTE_FAMILY_METAL_JEWEL: *count_out = LP_PRESET_GROUP_COUNT_METAL_JEWEL; return 0;
        case LP_PALETTE_FAMILY_DAYLIGHT: *count_out = LP_PRESET_GROUP_COUNT_DAYLIGHT; return 0;
        default: return 1;
    }
}

int lp_preset_group_tagline(LpPaletteFamily family, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    if (family < LP_PALETTE_FAMILY_ALL || family > LP_PALETTE_FAMILY_DAYLIGHT) return 1;
    const char* s = kPresetGroupTaglines[family];
    if (std::strlen(s) + 1 > out_len) return 1;
    std::strncpy(out, s, out_len - 1);
    out[out_len - 1] = '\0';
    return 0;
}

int lp_preset_group_label(LpPaletteFamily family, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    if (family < LP_PALETTE_FAMILY_ALL || family > LP_PALETTE_FAMILY_DAYLIGHT) return 1;
    const char* s = kPresetGroupLabels[family];
    if (std::strlen(s) + 1 > out_len) return 1;
    std::strncpy(out, s, out_len - 1);
    out[out_len - 1] = '\0';
    return 0;
}

int lp_preset_group_visible(LpPaletteFamily selected_family,
                            LpPaletteFamily* out, int* count_out) {
    if (out == nullptr || count_out == nullptr) return 1;
    if (selected_family == LP_PALETTE_FAMILY_ALL) {
        for (int i = 0; i < LP_PRESET_GROUP_COUNT; i++) out[i] = kPresetGroupOrder[i];
        *count_out = LP_PRESET_GROUP_COUNT;
        return 0;
    }
    if (preset_group_order_index(selected_family) < 0) return 1;
    out[0] = selected_family;
    *count_out = 1;
    return 0;
}

int lp_preset_group_family_bit(LpPaletteFamily family, uint32_t* bit_out) {
    if (bit_out == nullptr) return 1;
    const int i = preset_group_order_index(family);
    if (i < 0) return 1; /* ALL has no bit */
    *bit_out = 1u << i;
    return 0;
}

int lp_preset_group_is_expanded(uint32_t mask, LpPaletteFamily family,
                                int* out) {
    if (out == nullptr) return 1;
    uint32_t bit = 0;
    if (lp_preset_group_family_bit(family, &bit) != 0) return 1;
    *out = ((mask & bit) != 0) ? 1 : 0;
    return 0;
}

int lp_preset_group_toggle(uint32_t mask, LpPaletteFamily family,
                          uint32_t* out) {
    if (out == nullptr) return 1;
    uint32_t bit = 0;
    if (lp_preset_group_family_bit(family, &bit) != 0) return 1;
    *out = mask ^ bit;
    return 0;
}

int lp_preset_group_expand_all(uint32_t mask, uint32_t visible_mask,
                              uint32_t* out) {
    if (out == nullptr) return 1;
    *out = mask | visible_mask;
    return 0;
}

int lp_preset_group_minimize_all(uint32_t mask, uint32_t visible_mask,
                                uint32_t* out) {
    if (out == nullptr) return 1;
    *out = mask & ~visible_mask;
    return 0;
}

int lp_preset_group_all_visible_expanded(uint32_t mask,
                                         uint32_t visible_mask,
                                         int* out) {
    if (out == nullptr) return 1;
    /* The trunk's allVisibleExpanded: non-empty AND all set. */
    *out = (visible_mask != 0 && (mask & visible_mask) == visible_mask) ? 1 : 0;
    return 0;
}

int lp_preset_group_visible_mask(const LpPaletteFamily* visible,
                                 int count, uint32_t* mask_out) {
    if (visible == nullptr || mask_out == nullptr) return 1;
    if (count < 0 || count > LP_PRESET_GROUP_COUNT) return 1;
    uint32_t m = 0;
    for (int i = 0; i < count; i++) {
        uint32_t bit = 0;
        if (lp_preset_group_family_bit(visible[i], &bit) != 0) return 1;
        m |= bit;
    }
    *mask_out = m;
    return 0;
}

int lp_preset_group_count_text(int count, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    if (count < 0) return 1;
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%d presets", count);
    if (std::strlen(buf) + 1 > out_len) return 1;
    std::strncpy(out, buf, out_len - 1);
    out[out_len - 1] = '\0';
    return 0;
}

int lp_preset_group_header(const char* active_palette_key,
                           LpPaletteFamily family, uint32_t expanded_mask,
                           LpPresetGroupHeader* out) {
    if (active_palette_key == nullptr || out == nullptr) return 1;
    if (preset_group_order_index(family) < 0) return 1;
    std::memset(out, 0, sizeof(*out));
    out->family = family;
    if (lp_preset_group_label(family, out->label, sizeof(out->label)) != 0) return 1;
    if (lp_preset_group_tagline(family, out->tagline, sizeof(out->tagline)) != 0) return 1;
    int count = 0;
    if (lp_preset_group_count(family, &count) != 0) return 1;
    out->count = count;
    int expanded = 0;
    if (lp_preset_group_is_expanded(expanded_mask, family, &expanded) != 0) return 1;
    out->expanded = expanded ? LP_PRESET_GROUP_EXPANDED_EXPANDED
                             : LP_PRESET_GROUP_EXPANDED_MINIMIZED;
    /* Active palette (fallback ink on unknown key) + its family. */
    LpPaletteDef active;
    if (lp_theme_palette_by_key(active_palette_key, &active) != 0) return 1;
    out->has_active_preset = (active.family == family) ? 1 : 0;
    if (out->has_active_preset) {
        std::strncpy(out->active_preset_name, active.name,
                     sizeof(out->active_preset_name) - 1);
        out->active_preset_name[sizeof(out->active_preset_name) - 1] = '\0';
        /* The active group previews the active palette's
         * five tokens: bg, surf, pri, sec, sec2. */
        static const char* kActiveTokens[LP_PRESET_GROUP_ACTIVE_SWATCH_COUNT] = {
            "bg", "surf", "pri", "sec", "sec2",
        };
        for (int i = 0; i < LP_PRESET_GROUP_ACTIVE_SWATCH_COUNT; i++) {
            if (lp_theme_palette_token(active.key, kActiveTokens[i],
                                       &out->preview_argb[i]) != 0) return 1;
        }
        out->preview_count = LP_PRESET_GROUP_ACTIVE_SWATCH_COUNT;
    } else {
        /* Any other group previews the first six palettes'
         * "pri" token, in trunk order. */
        int n = 0;
        for (int i = 0; i < LP_THEME_PALETTE_COUNT && n < LP_PRESET_GROUP_PREVIEW_MAX; i++) {
            if (kThemePalettes[i].family != family) continue;
            if (lp_theme_palette_token(kThemePalettes[i].key, "pri",
                                       &out->preview_argb[n]) != 0) return 1;
            n++;
        }
        out->preview_count = n;
    }
    return 0;
}

int lp_preset_group_active_summary(const char* active_palette_key,
                                   LpPresetGroupActiveSummary* out) {
    if (active_palette_key == nullptr || out == nullptr) return 1;
    std::memset(out, 0, sizeof(*out));
    LpPaletteDef active;
    if (lp_theme_palette_by_key(active_palette_key, &active) != 0) return 1;
    std::strncpy(out->palette_key, active.key, sizeof(out->palette_key) - 1);
    out->palette_key[sizeof(out->palette_key) - 1] = '\0';
    std::strncpy(out->palette_name, active.name, sizeof(out->palette_name) - 1);
    out->palette_name[sizeof(out->palette_name) - 1] = '\0';
    if (lp_preset_group_label(active.family, out->family_label,
                              sizeof(out->family_label)) != 0) return 1;
    static const char* kActiveTokens[LP_PRESET_GROUP_ACTIVE_SWATCH_COUNT] = {
        "bg", "surf", "pri", "sec", "sec2",
    };
    for (int i = 0; i < LP_PRESET_GROUP_ACTIVE_SWATCH_COUNT; i++) {
        if (lp_theme_palette_token(active.key, kActiveTokens[i],
                                   &out->swatch_argb[i]) != 0) return 1;
    }
    return 0;
}

/* ---- Session state (fail honestly) ---------------------------- */
LpStatus lp_preset_group_get_expanded_mask(uint32_t* mask_out) {
    if (mask_out == nullptr) return LP_INVALID_ARGUMENT;
    *mask_out = LP_PRESET_GROUP_DEFAULT_MASK; /* echo, all minimized */
    return LP_NOT_LINKED;
}

LpStatus lp_preset_group_set_expanded_mask(uint32_t mask) {
    if (mask & ~((1u << LP_PRESET_GROUP_COUNT) - 1u)) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_preset_group_get_selected_family(LpPaletteFamily* family_out) {
    if (family_out == nullptr) return LP_INVALID_ARGUMENT;
    *family_out = LP_PALETTE_FAMILY_ALL; /* echo */
    return LP_NOT_LINKED;
}

LpStatus lp_preset_group_set_selected_family(LpPaletteFamily family) {
    if (family < LP_PALETTE_FAMILY_ALL || family > LP_PALETTE_FAMILY_DAYLIGHT) {
        return LP_INVALID_ARGUMENT;
    }
    return LP_NOT_LINKED;
}

/* ---- PR #7 map tile grid / radar spatial summary / logo & crystal
 * accessibility + 1440e2c4 trio (mirror cycle 81) — stub ----------- */
/* All pure helpers computed FOR REAL (same standing as the theme
 * contrast math / minimap helpers). No session verbs in this
 * section: the grid, the summary, the logo gates and the trio
 * are all pure functions of their inputs. */

int lp_map_grid_description(const char* region_name, int32_t grid_x,
                            int32_t grid_y, char* out, size_t out_len) {
    char label[256];
    const char* p;
    size_t len;
    int n;
    if (out == nullptr || out_len == 0) return 1;
    out[0] = '\0';
    /* Trimmed non-empty region name, else "gridX, gridY". */
    p = region_name;
    if (p != nullptr) {
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
        if (*p != '\0') {
            size_t end = std::strlen(p);
            while (end > 0 && (p[end - 1] == ' ' || p[end - 1] == '\t' ||
                               p[end - 1] == '\n' || p[end - 1] == '\r'))
                end--;
            len = end;
            if (len >= sizeof(label)) len = sizeof(label) - 1;
            std::memcpy(label, p, len);
            label[len] = '\0';
        } else {
            std::snprintf(label, sizeof(label), "%d, %d", grid_x, grid_y);
        }
    } else {
        std::snprintf(label, sizeof(label), "%d, %d", grid_x, grid_y);
    }
    n = std::snprintf(out, out_len,
                      "5 by 5 region map centered on current region %s",
                      label);
    if (n < 0 || (size_t)n >= out_len) { out[0] = '\0'; return 1; }
    return 0;
}

int lp_map_grid_tiles(int32_t grid_x, int32_t grid_y,
                      LpMapTile* out, size_t out_len,
                      size_t* count_out) {
    size_t count = 0;
    int row, col;
    if (out == nullptr || out_len < 25 || count_out == nullptr) return 1;
    /* MapTiles.around: row-major, row 0 = north
     * (y = grid_y + radius - row), x = grid_x + col - radius;
     * tiles with x < 0 or y < 0 are filtered out. */
    for (row = 0; row < 2 * LP_MAP_GRID_RADIUS + 1; row++) {
        for (col = 0; col < 2 * LP_MAP_GRID_RADIUS + 1; col++) {
            int32_t x = grid_x + col - LP_MAP_GRID_RADIUS;
            int32_t y = grid_y + LP_MAP_GRID_RADIUS - row;
            if (x < 0 || y < 0) continue;
            out[count].x = x;
            out[count].y = y;
            out[count].column = col;
            out[count].row = row;
            out[count].center =
                (col == LP_MAP_GRID_RADIUS && row == LP_MAP_GRID_RADIUS) ? 1 : 0;
            count++;
        }
    }
    *count_out = count;
    return 0;
}

const char* lp_radar_compass_bearing(double dx, double dy) {
    static const char* kWords[8] = {"North", "North-East", "East",
                                    "South-East", "South", "South-West",
                                    "West", "North-West"};
    double deg, normalized;
    int sector;
    if (!std::isfinite(dx) || !std::isfinite(dy)) return "?";
    /* atan2(dx, dy): 0 deg = North (+Y), 90 deg = East (+X). */
    deg = std::atan2(dx, dy) * 180.0 / 3.14159265358979323846;
    normalized = std::fmod(deg, 360.0);
    if (normalized < 0.0) normalized += 360.0;
    sector = (int)(std::floor((normalized + 22.5) / 45.0)) % 8;
    return kWords[sector];
}

int lp_radar_summarize(const LpRadarAvatar* avatars, size_t count,
                       const float* self_position, size_t self_len,
                       char* out, size_t out_len) {
    int n;
    if (out == nullptr || out_len == 0) return 1;
    out[0] = '\0';
    if (avatars == nullptr && count != 0) return 1;
    if (count == 0) {
        if (std::strlen(LP_RADAR_EMPTY_SUMMARY) + 1 > out_len) return 1;
        std::strncpy(out, LP_RADAR_EMPTY_SUMMARY, out_len - 1);
        out[out_len - 1] = '\0';
        return 0;
    }
    {
        /* Effective distance per avatar, then the nearest
         * (minByOrNull keeps the first on ties). */
        const int self_known = (self_position != nullptr && self_len >= 2 &&
                                std::isfinite(self_position[0]) &&
                                std::isfinite(self_position[1])) ? 1 : 0;
        const int self_3d = (self_known && self_len >= 3 &&
                             std::isfinite(self_position[2])) ? 1 : 0;
        size_t best = 0;
        double best_d = 0.0;
        int best_has = 0;
        size_t i;
        for (i = 0; i < count; i++) {
            double d;
            int has = 0;
            if (avatars[i].has_distance &&
                std::isfinite(avatars[i].distance) &&
                avatars[i].distance >= 0.0) {
                d = avatars[i].distance;
                has = 1;
            } else if (self_known) {
                double ddx = avatars[i].x - (double)self_position[0];
                double ddy = avatars[i].y - (double)self_position[1];
                if (self_3d) {
                    double ddz = avatars[i].z - (double)self_position[2];
                    d = std::hypot(std::hypot(ddx, ddy), ddz);
                } else {
                    d = std::hypot(ddx, ddy);
                }
                has = 1;
            } else {
                d = 0.0;
                has = 0;
            }
            if (i == 0 || (has && (!best_has || d < best_d))) {
                best = i;
                best_d = d;
                best_has = has;
            }
        }
        if (!self_known) {
            if (!best_has) {
                n = std::snprintf(out, out_len,
                                  "Region radar: %zu %s nearby",
                                  count, count == 1 ? "avatar" : "avatars");
            } else {
                long meters = std::lround(best_d);
                n = std::snprintf(out, out_len,
                                  "Region radar: %zu %s nearby, nearest "
                                  "%ld %s",
                                  count, count == 1 ? "avatar" : "avatars",
                                  meters, meters == 1 ? "meter" : "meters");
            }
        } else {
            double ddx = avatars[best].x - (double)self_position[0];
            double ddy = avatars[best].y - (double)self_position[1];
            double d = best_has ? best_d : std::hypot(ddx, ddy);
            long meters = std::lround(d);
            if (ddx == 0.0 && ddy == 0.0) {
                n = std::snprintf(out, out_len,
                                  "Region radar: %zu %s nearby, nearest "
                                  "%ld %s at current position",
                                  count, count == 1 ? "avatar" : "avatars",
                                  meters, meters == 1 ? "meter" : "meters");
            } else {
                const char* bearing = lp_radar_compass_bearing(ddx, ddy);
                n = std::snprintf(out, out_len,
                                  "Region radar: %zu %s nearby, nearest "
                                  "%ld %s %s",
                                  count, count == 1 ? "avatar" : "avatars",
                                  meters, meters == 1 ? "meter" : "meters",
                                  bearing);
            }
        }
        if (n < 0 || (size_t)n >= out_len) { out[0] = '\0'; return 1; }
        return 0;
    }
}

int lp_logo_should_animate(int animated, float animator_duration_scale) {
    return (animated && animator_duration_scale > 0.0f) ? 1 : 0;
}

int lp_crystal_is_reduced_motion(float animator_duration_scale) {
    return (animator_duration_scale <= 0.0f) ? 1 : 0;
}

int lp_logo_resolve_content_description(int variant,
                                        const char* content_description,
                                        char* out, size_t out_len) {
    const char* resolved;
    int n;
    if (out == nullptr || out_len == 0) return 1;
    out[0] = '\0';
    if (content_description == nullptr) return 0; /* decorative: empty */
    resolved = content_description;
    if (variant == LP_LOGO_VARIANT_FULL &&
        std::strcmp(content_description,
                    LP_LOGO_DEFAULT_CONTENT_DESCRIPTION) == 0) {
        resolved = LP_LOGO_FULL_CONTENT_DESCRIPTION;
    }
    n = std::snprintf(out, out_len, "%s", resolved);
    if (n < 0 || (size_t)n >= out_len) { out[0] = '\0'; return 1; }
    return 0;
}

int lp_logo_lockup_font_sizes_sp(float container_width_dp,
                                 float* title_sp_out,
                                 float* subtitle_sp_out) {
    float w, title_sp, subtitle_sp;
    if (title_sp_out == nullptr || subtitle_sp_out == nullptr) return 1;
    w = container_width_dp;
    if (!std::isfinite(w) || w <= 0.0f) w = LP_LOGO_LOCKUP_FALLBACK_WIDTH_DP;
    title_sp = w * LP_LOGO_LOCKUP_TITLE_FACTOR;
    if (title_sp < LP_LOGO_LOCKUP_TITLE_MIN_SP)
        title_sp = LP_LOGO_LOCKUP_TITLE_MIN_SP;
    if (title_sp > LP_LOGO_LOCKUP_TITLE_MAX_SP)
        title_sp = LP_LOGO_LOCKUP_TITLE_MAX_SP;
    subtitle_sp = w * LP_LOGO_LOCKUP_SUBTITLE_FACTOR;
    if (subtitle_sp < LP_LOGO_LOCKUP_SUBTITLE_MIN_SP)
        subtitle_sp = LP_LOGO_LOCKUP_SUBTITLE_MIN_SP;
    if (subtitle_sp > LP_LOGO_LOCKUP_SUBTITLE_MAX_SP)
        subtitle_sp = LP_LOGO_LOCKUP_SUBTITLE_MAX_SP;
    *title_sp_out = title_sp;
    *subtitle_sp_out = subtitle_sp;
    return 0;
}

float lp_logo_scaled_text_px(float size_sp, float density,
                             float font_scale) {
    return size_sp * density * font_scale;
}

int lp_logo_lockup_text_colours(uint32_t ink, uint32_t ink2,
                                uint32_t bg, uint32_t surf,
                                uint32_t* title_out,
                                uint32_t* subtitle_out) {
    if (title_out == nullptr || subtitle_out == nullptr) return 1;
    if (lp_theme_ensure_min_contrast_against_both(
            ink, bg, surf, LP_THEME_WCAG_AA_TEXT, title_out) != 0)
        return 1;
    if (lp_theme_ensure_min_contrast_against_both(
            ink2, bg, surf, LP_THEME_WCAG_AA_TEXT, subtitle_out) != 0)
        return 1;
    return 0;
}

int lp_crystal_loader_keyframe(int index, int32_t* time_ms_out,
                               float* progress_out) {
    static const struct { int32_t ms; float value; } kKeyframes[6] = {
        {0, 0.0f}, {312, 0.0f}, {1040, 1.0f},
        {1612, 1.0f}, {2288, 0.0f}, {2600, 0.0f},
    };
    if (index < 0 || index >= LP_CRYSTAL_LOADER_KEYFRAME_COUNT ||
        time_ms_out == nullptr || progress_out == nullptr)
        return 1;
    *time_ms_out = kKeyframes[index].ms;
    *progress_out = kKeyframes[index].value;
    return 0;
}

int lp_theme_on_color_for(int accent_kind,
                          const LpThemeOnColors* on,
                          uint32_t* out) {
    if (on == nullptr || out == nullptr) return 1;
    switch (accent_kind) {
        case LP_THEME_ACCENT_SECONDARY: *out = on->on_secondary; break;
        case LP_THEME_ACCENT_TERTIARY: *out = on->on_tertiary; break;
        case LP_THEME_ACCENT_ERROR: *out = on->on_error; break;
        case LP_THEME_ACCENT_OK: *out = on->on_ok; break;
        case LP_THEME_ACCENT_WARN: *out = on->on_warn; break;
        case LP_THEME_ACCENT_INFO: *out = on->on_info; break;
        case LP_THEME_ACCENT_BADGE: *out = on->on_badge; break;
        default: *out = on->on_primary; break; /* primary/custom/unknown */
    }
    return 0;
}

int lp_theme_status_token(uint32_t raw, uint32_t bg, uint32_t surf,
                          uint32_t surf2, uint32_t* out) {
    uint32_t mid;
    if (out == nullptr) return 1;
    /* statusToken(raw) = ensureMinContrast(
     * ensureMinContrastAgainstBoth(raw, bg, surf, 3.0), surf2, 3.0). */
    if (lp_theme_ensure_min_contrast_against_both(
            raw, bg, surf, LP_THEME_WCAG_AA_CHROME, &mid) != 0)
        return 1;
    if (lp_theme_ensure_min_contrast(mid, surf2,
                                     LP_THEME_WCAG_AA_CHROME, out) != 0)
        return 1;
    return 0;
}

/* ---- HUD attachments (HUD contract, Dec 1, 2026) — stub --------- */
/* PURE helpers computed for real (contract §§1/3/4/5/6 math —
 * no session behind them, the same standing as the camera
 * presets / LOD resolver). The 9 counted verbs fail honestly
 * with LP_NOT_LINKED; getters echo the contract defaults. */

int lp_hud_decode_point(uint8_t state) {
    return ((state & 0xF0) >> 4) | ((state & 0x0F) << 4);
}

int lp_hud_is_hud_point(int32_t point) {
    return (point >= LP_HUD_POINT_MIN && point <= LP_HUD_POINT_MAX) ? 1 : 0;
}

int lp_hud_point_default(int32_t point, float out_xyz[3],
                         char* name_out, size_t name_out_len) {
    static const struct { float pos[3]; const char* name; } kHudPoints[8] = {
        {{0.0f,  0.0f,  0.0f}, "Center 2"},
        {{0.0f, -0.5f,  0.5f}, "Top Right"},
        {{0.0f,  0.0f,  0.5f}, "Top"},
        {{0.0f,  0.5f,  0.5f}, "Top Left"},
        {{0.0f,  0.0f,  0.0f}, "Center"},
        {{0.0f,  0.5f, -0.5f}, "Bottom Left"},
        {{0.0f,  0.0f, -0.5f}, "Bottom"},
        {{0.0f, -0.5f, -0.5f}, "Bottom Right"},
    };
    if (out_xyz == nullptr) return 1;
    if (!lp_hud_is_hud_point(point)) return 1;
    const auto& def = kHudPoints[point - LP_HUD_POINT_MIN];
    out_xyz[0] = def.pos[0];
    out_xyz[1] = def.pos[1];
    out_xyz[2] = def.pos[2];
    if (name_out != nullptr) {
        if (name_out_len == 0) return 1;
        if (std::strlen(def.name) + 1 > name_out_len) return 1;
        std::strncpy(name_out, def.name, name_out_len - 1);
        name_out[name_out_len - 1] = '\0';
    }
    return 0;
}

float lp_hud_clamp_scale(float scale) {
    if (!(scale >= LP_HUD_SCALE_MIN)) return LP_HUD_SCALE_MIN; /* NaN-safe */
    if (scale > LP_HUD_SCALE_MAX) return LP_HUD_SCALE_MAX;
    return scale;
}

int lp_hud_name_listed(const char* name) {
    if (name == nullptr || name[0] == '\0') return 0;
    return (name[0] == '#') ? 0 : 1;
}

int lp_hud_fit(const LpAabb* bounds, float user_scale,
               float offset_x, float offset_y, LpHudFit* out) {
    if (bounds == nullptr || out == nullptr) return 1;
    const float extent_y = bounds->max_y - bounds->min_y;
    const float extent_z = bounds->max_z - bounds->min_z;
    const float size = (extent_y > extent_z) ? extent_y : extent_z;
    const float clamped = lp_hud_clamp_scale(user_scale);
    out->size = size;
    out->s = (size > 0.001f) ? (clamped / size) : clamped;
    out->centre_y = (bounds->min_y + bounds->max_y) * 0.5f;
    out->centre_z = (bounds->min_z + bounds->max_z) * 0.5f;
    out->translate[0] = -bounds->min_x;
    out->translate[1] = -out->centre_y + offset_x;
    out->translate[2] = -out->centre_z + offset_y;
    return 0;
}

void lp_hud_axis_map(float x, float y, float z, float out[3]) {
    if (out == nullptr) return;
    out[0] = -y;
    out[1] = z;
    out[2] = -x;
}

float lp_hud_aspect(float viewport_w, float viewport_h) {
    if (!(viewport_h > 0.0f)) return 0.0f;
    return viewport_w / viewport_h;
}

int lp_hud_touch_convert(float point_y, float point_z,
                         float viewport_w,
                         float touch_x, float touch_y,
                         float* hx_out, float* hy_out) {
    if (hx_out == nullptr || hy_out == nullptr) return 1;
    if (!(viewport_w > 0.0f)) return 1;
    *hx_out = point_y + (viewport_w * 0.5f - touch_x) / viewport_w;
    *hy_out = point_z + (viewport_w * 0.5f - touch_y) / viewport_w;
    return 0;
}

int lp_hud_surface_info(const LpHudPick* pick, float hx, float hy,
                        LpHudSurfaceInfo* out) {
    if (pick == nullptr || out == nullptr) return 1;
    out->face_index = pick->face_index;
    out->position[0] = 0.0f;
    out->position[1] = hx;
    out->position[2] = hy;
    out->uv_coord[0] = pick->uv[0];
    out->uv_coord[1] = pick->uv[1];
    out->uv_coord[2] = 0.0f;
    out->st_coord[0] = pick->st[0];
    out->st_coord[1] = pick->st[1];
    out->st_coord[2] = 0.0f;
    out->normal[0] = out->normal[1] = out->normal[2] = 0.0f;
    out->binormal[0] = out->binormal[1] = out->binormal[2] = 0.0f;
    return 0;
}

/* ---- HUD: counted verbs (fail honestly) ------------------------- */
LpStatus lp_hud_worn_count(int32_t* out_count) {
    if (out_count == nullptr) return LP_INVALID_ARGUMENT;
    *out_count = 0; /* echo: no session, nothing worn */
    return LP_NOT_LINKED;
}

LpStatus lp_hud_worn_at(int32_t index, LpHudWornEntry* out) {
    if (out == nullptr || index < 0) return LP_INVALID_ARGUMENT;
    std::memset(out, 0, sizeof(*out));
    return LP_NOT_LINKED;
}

LpStatus lp_hud_displayed_get(int64_t* out_local_id) {
    if (out_local_id == nullptr) return LP_INVALID_ARGUMENT;
    *out_local_id = 0; /* echo: none displayed */
    return LP_NOT_LINKED;
}

LpStatus lp_hud_displayed_select(int64_t local_id) {
    (void)local_id; /* 0 = clear; select resets offsets/scale in core */
    return LP_NOT_LINKED;
}

LpStatus lp_hud_display_state_get(LpHudDisplayState* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    out->displayed_local_id = 0;
    out->offset_x = 0.0f;
    out->offset_y = 0.0f;
    out->scale = LP_HUD_SCALE_DEFAULT;
    return LP_NOT_LINKED;
}

LpStatus lp_hud_display_set_view(float offset_x, float offset_y,
                                 float scale) {
    if (std::isnan(offset_x) || std::isnan(offset_y) || std::isnan(scale))
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_hud_show_get(int32_t* out_on) {
    if (out_on == nullptr) return LP_INVALID_ARGUMENT;
    *out_on = 1; /* echo: "Show HUD Attachments" defaults ON */
    return LP_NOT_LINKED;
}

LpStatus lp_hud_show_set(int32_t on) {
    (void)on;
    return LP_NOT_LINKED;
}

LpStatus lp_hud_touch_send(const LpHudPick* pick, int32_t point,
                           float viewport_w, float viewport_h,
                           float touch_x, float touch_y,
                           LpHudSurfaceInfo* out_surface) {
    (void)viewport_h; /* WIDTH normalizes both axes (contract §6) */
    if (pick == nullptr) return LP_INVALID_ARGUMENT;
    if (!lp_hud_is_hud_point(point)) return LP_INVALID_ARGUMENT;
    if (!(viewport_w > 0.0f)) return LP_INVALID_ARGUMENT;
    if (out_surface != nullptr) {
        float pos[3];
        if (lp_hud_point_default(point, pos, nullptr, 0) == 0) {
            float hx = 0.0f, hy = 0.0f;
            if (lp_hud_touch_convert(pos[1], pos[2], viewport_w,
                                     touch_x, touch_y, &hx, &hy) == 0) {
                lp_hud_surface_info(pick, hx, hy, out_surface);
            }
        }
    }
    return LP_NOT_LINKED; /* filled, never sent */
}

/* ---- Filament 1.81 upgrade (mirror cycle 36) -------------------- */
/* Pure helpers, computed for real (D-L-FILAMENT-1): the pinned
 * version string, the material version a 1.81 runtime loads,
 * and the loadable predicate (81 only — 53 is NOT loadable). */
int lp_filament_version_string(char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    const char* v = LP_FILAMENT_VERSION_STRING;
    if (std::strlen(v) + 1 > out_len) return 1;
    std::strncpy(out, v, out_len - 1);
    out[out_len - 1] = '\0';
    return 0;
}

int lp_filament_material_version(int* version_out) {
    if (version_out == nullptr) return 1;
    *version_out = LP_FILAMENT_MATERIAL_VERSION;
    return 0;
}

int lp_filament_material_version_is_loadable(int material_version) {
    return material_version == LP_FILAMENT_MATERIAL_VERSION ? 1 : 0;
}

/* ---- Script dialogs (mirror cycle 37) --------------------------- */
/* PURE functions, computed for real (D-DLG-L1): the wire decode, the
 * reply builder, and the marker helpers. The queue verbs below them
 * are SESSION functions and fail honestly (LP_NOT_LINKED) — the stub
 * holds no session, so it can check only what needs no queue state.
 * Wire types (Wire.kt): little-endian ints, UUIDs as 16 raw bytes
 * most significant first, str1 = u8 length INCL. NUL + bytes, str2
 * = u16 LE length INCL. NUL + bytes. */

namespace {

struct DlgCursor {
    const uint8_t* p;
    size_t rem;
};

bool dlg_u8(DlgCursor* c, uint8_t* out) {
    if (c->rem < 1) return false;
    *out = c->p[0];
    c->p += 1; c->rem -= 1;
    return true;
}

bool dlg_u16le(DlgCursor* c, uint16_t* out) {
    if (c->rem < 2) return false;
    *out = static_cast<uint16_t>(c->p[0] | (c->p[1] << 8));
    c->p += 2; c->rem -= 2;
    return true;
}

bool dlg_s32le(DlgCursor* c, int32_t* out) {
    if (c->rem < 4) return false;
    uint32_t v = static_cast<uint32_t>(c->p[0]) |
                 (static_cast<uint32_t>(c->p[1]) << 8) |
                 (static_cast<uint32_t>(c->p[2]) << 16) |
                 (static_cast<uint32_t>(c->p[3]) << 24);
    *out = static_cast<int32_t>(v);
    c->p += 4; c->rem -= 4;
    return true;
}

bool dlg_uuid_bytes(DlgCursor* c, uint8_t out16[16]) {
    if (c->rem < 16) return false;
    std::memcpy(out16, c->p, 16);
    c->p += 16; c->rem -= 16;
    return true;
}

/* Format 16 raw bytes (MSB first) as a 36-char hyphenated UUID. */
void dlg_uuid_to_string(const uint8_t b[16], char out37[37]) {
    static const char* hex = "0123456789abcdef";
    int o = 0;
    for (int i = 0; i < 16; i++) {
        if (i == 4 || i == 6 || i == 8 || i == 10) out37[o++] = '-';
        out37[o++] = hex[(b[i] >> 4) & 0xF];
        out37[o++] = hex[b[i] & 0xF];
    }
    out37[o] = '\0';
}

/* Parse a 36-char hyphenated UUID string into 16 raw bytes (MSB
 * first). Returns false unless the shape is exactly
 * 8-4-4-4-12 hex with dashes in the right places. */
bool dlg_uuid_from_string(const char* s, uint8_t out16[16]) {
    if (s == nullptr) return false;
    if (std::strlen(s) != 36) return false;
    if (s[8] != '-' || s[13] != '-' || s[18] != '-' || s[23] != '-') return false;
    int o = 0;
    for (int i = 0; i < 36; i++) {
        if (s[i] == '-') continue;
        char ch = s[i];
        int v;
        if (ch >= '0' && ch <= '9') v = ch - '0';
        else if (ch >= 'a' && ch <= 'f') v = ch - 'a' + 10;
        else if (ch >= 'A' && ch <= 'F') v = ch - 'A' + 10;
        else return false;
        if ((o & 1) == 0) out16[o / 2] = static_cast<uint8_t>(v << 4);
        else out16[o / 2] |= static_cast<uint8_t>(v);
        o++;
    }
    return o == 32;
}

/* Read one wire string (length prefix incl. NUL + bytes) into a
 * fixed buffer. `is_str2` selects the u16 length prefix (str2) over
 * the u8 one (str1). Copies at most cap-1 content bytes, strips
 * the wire NUL, always NUL-terminates; sets *truncated when the
 * wire string held more content bytes than the buffer keeps. */
bool dlg_wire_string(DlgCursor* c, bool is_str2, char* dest, size_t cap,
                     int* truncated) {
    uint32_t n = 0;
    if (is_str2) {
        uint16_t v = 0;
        if (!dlg_u16le(c, &v)) return false;
        n = v;
    } else {
        uint8_t v = 0;
        if (!dlg_u8(c, &v)) return false;
        n = v;
    }
    if (c->rem < n) return false;
    /* The length includes the NUL terminator; content is n-1 bytes
     * when the terminator is present (n == 0 is a malformed empty
     * field — the trunk's str1/str2 always carry the NUL). */
    size_t content = (n > 0) ? (n - 1) : 0;
    size_t keep = content < cap - 1 ? content : cap - 1;
    if (content > 0) std::memcpy(dest, c->p, keep);
    dest[keep] = '\0';
    if (truncated != nullptr) *truncated = (content > cap - 1) ? 1 : 0;
    c->p += n; c->rem -= n;
    return true;
}

void dlg_write_u8(uint8_t* out, size_t* pos, uint8_t v) {
    out[*pos] = v; (*pos) += 1;
}

void dlg_write_u16le(uint8_t* out, size_t* pos, uint16_t v) {
    out[*pos] = static_cast<uint8_t>(v & 0xFF); (*pos) += 1;
    out[*pos] = static_cast<uint8_t>((v >> 8) & 0xFF); (*pos) += 1;
}

void dlg_write_s32le(uint8_t* out, size_t* pos, int32_t v) {
    uint32_t u = static_cast<uint32_t>(v);
    for (int s = 0; s < 32; s += 8) {
        out[*pos] = static_cast<uint8_t>((u >> s) & 0xFF); (*pos) += 1;
    }
}

void dlg_write_uuid(uint8_t* out, size_t* pos, const uint8_t b[16]) {
    std::memcpy(out + *pos, b, 16); (*pos) += 16;
}

} // namespace

int lp_script_dialog_decode(const uint8_t* body, size_t len,
                            LpScriptDialog* out) {
    if (body == nullptr || out == nullptr) return 1;
    LpScriptDialog d;
    std::memset(&d, 0, sizeof(d));
    DlgCursor c{body, len};
    uint8_t obj16[16], img16[16];
    char first[256], last[256];
    int msg_trunc = 0;
    if (!dlg_uuid_bytes(&c, obj16)) return 1;
    if (!dlg_wire_string(&c, false, first, sizeof(first), nullptr)) return 1;
    if (!dlg_wire_string(&c, false, last, sizeof(last), nullptr)) return 1;
    if (!dlg_wire_string(&c, false, d.object_name, sizeof(d.object_name), nullptr)) return 1;
    if (!dlg_wire_string(&c, true, d.message, sizeof(d.message), &msg_trunc)) return 1;
    if (!dlg_s32le(&c, &d.channel)) return 1;
    if (!dlg_uuid_bytes(&c, img16)) return 1;
    uint8_t count = 0;
    if (!dlg_u8(&c, &count)) return 1;
    /* The wire count is a u8 (up to 255); the carrier keeps the
     * first LP_SCRIPT_DIALOG_MAX_BUTTONS (D-DLG-L2) and still
     * consumes the rest so the OwnerData block parses. */
    d.button_count = 0;
    d.buttons_truncated = (count > LP_SCRIPT_DIALOG_MAX_BUTTONS) ? 1 : 0;
    for (int i = 0; i < count; i++) {
        char label[256];
        if (!dlg_wire_string(&c, false, label, sizeof(label), nullptr)) return 1;
        if (i < LP_SCRIPT_DIALOG_MAX_BUTTONS) {
            std::strncpy(d.buttons[d.button_count], label, sizeof(d.buttons[0]) - 1);
            d.buttons[d.button_count][sizeof(d.buttons[0]) - 1] = '\0';
            d.button_count++;
        }
    }
    /* Optional OwnerData block: u8 n, then n uuids. Older sims end
     * after the buttons (remaining == 0); both are accepted. The
     * first uuid is kept; the rest are skipped. */
    d.owner_id[0] = '\0';
    if (c.rem > 0) {
        uint8_t n = 0;
        if (!dlg_u8(&c, &n)) return 1;
        for (int i = 0; i < n; i++) {
            uint8_t oid[16];
            if (!dlg_uuid_bytes(&c, oid)) return 1;
            if (i == 0) dlg_uuid_to_string(oid, d.owner_id);
        }
    }
    dlg_uuid_to_string(obj16, d.object_id);
    dlg_uuid_to_string(img16, d.image_id);
    /* Owner name: first + " " + last with blank parts dropped (the
     * trunk's join). 255 + 1 + 255 + NUL fits the 512 buffer exactly. */
    if (first[0] != '\0' && last[0] != '\0') {
        std::snprintf(d.owner_name, sizeof(d.owner_name), "%s %s", first, last);
    } else if (first[0] != '\0') {
        std::strncpy(d.owner_name, first, sizeof(d.owner_name) - 1);
        d.owner_name[sizeof(d.owner_name) - 1] = '\0';
    } else {
        std::strncpy(d.owner_name, last, sizeof(d.owner_name) - 1);
        d.owner_name[sizeof(d.owner_name) - 1] = '\0';
    }
    d.message_truncated = msg_trunc;
    d.received_at_ms = 0; /* stamped on enqueue (D-DLG-L3) */
    *out = d;
    return 0;
}

int lp_script_dialog_reply_build(const char* agent_id,
                                 const char* session_id,
                                 const char* object_id, int32_t channel,
                                 int32_t button_index, const char* label,
                                 uint8_t* out, size_t out_len,
                                 size_t* out_written) {
    if (agent_id == nullptr || session_id == nullptr ||
        object_id == nullptr || label == nullptr ||
        out == nullptr || out_written == nullptr) return 1;
    uint8_t agent16[16], session16[16], object16[16];
    if (!dlg_uuid_from_string(agent_id, agent16)) return 1;
    if (!dlg_uuid_from_string(session_id, session16)) return 1;
    if (!dlg_uuid_from_string(object_id, object16)) return 1;
    size_t label_bytes = std::strlen(label);
    if (label_bytes > LP_SCRIPT_DIALOG_MAX_REPLY_BYTES) return 1;
    /* AgentData (32) + object (16) + channel (4) + index (4) +
     * str1 length (1) + label + NUL (1). */
    size_t need = 58 + label_bytes;
    if (out_len < need) return 1;
    size_t pos = 0;
    dlg_write_uuid(out, &pos, agent16);
    dlg_write_uuid(out, &pos, session16);
    dlg_write_uuid(out, &pos, object16);
    dlg_write_s32le(out, &pos, channel);
    dlg_write_s32le(out, &pos, button_index);
    dlg_write_u8(out, &pos, static_cast<uint8_t>(label_bytes + 1));
    std::memcpy(out + pos, label, label_bytes); pos += label_bytes;
    dlg_write_u8(out, &pos, 0);
    *out_written = pos;
    return 0;
}

int lp_script_dialog_text_box_index(const LpScriptDialog* dialog) {
    if (dialog == nullptr) return -1;
    for (int i = 0; i < dialog->button_count; i++) {
        if (std::strcmp(dialog->buttons[i],
                        LP_SCRIPT_DIALOG_TEXT_BOX_MARKER) == 0) return i;
    }
    return -1;
}

int lp_script_dialog_is_text_box(const LpScriptDialog* dialog) {
    if (dialog == nullptr) return 0;
    return lp_script_dialog_text_box_index(dialog) >= 0 ? 1 : 0;
}

int lp_script_dialog_visible_button_count(const LpScriptDialog* dialog) {
    if (dialog == nullptr) return -1;
    int idx = lp_script_dialog_text_box_index(dialog);
    return idx >= 0 ? dialog->button_count - 1 : dialog->button_count;
}

LpStatus lp_script_dialog_count(int32_t* out_count) {
    if (out_count == nullptr) return LP_INVALID_ARGUMENT;
    *out_count = 0; /* echo: no session, nothing queued */
    return LP_NOT_LINKED;
}

LpStatus lp_script_dialog_at(int32_t index, LpScriptDialog* out) {
    if (out == nullptr || index < 0) return LP_INVALID_ARGUMENT;
    std::memset(out, 0, sizeof(*out));
    return LP_NOT_LINKED;
}

LpStatus lp_script_dialog_answer(int32_t index, int32_t button_index) {
    if (index < 0 || button_index < 0) return LP_INVALID_ARGUMENT;
    /* The queue range, the label size, and the text-box refusal
     * need the session queue — real-.so checks (see header). */
    return LP_NOT_LINKED;
}

LpStatus lp_script_dialog_answer_text(int32_t index, const char* text) {
    if (index < 0 || text == nullptr) return LP_INVALID_ARGUMENT;
    if (text[0] == '\0') return LP_INVALID_ARGUMENT;
    if (std::strlen(text) > LP_SCRIPT_DIALOG_MAX_REPLY_BYTES)
        return LP_INVALID_ARGUMENT;
    /* Whether the dialog at `index` is a text box needs the
     * session queue — a real-.so check (see header). */
    return LP_NOT_LINKED;
}

LpStatus lp_script_dialog_dismiss(int32_t index) {
    if (index < 0) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

/* ---- PBR water glint + underwater surface variant (mirror cycle 37) ---- */
/* PURE functions, computed for real (D-GLINT-L1): the bind, the probe
 * lod, the specular colour, the flattened normal, the GGX CPU
 * reference, and the two per-sync resolvers. Double throughout,
 * mirroring WaterGlint.kt (D-GLINT-L2). */

namespace {

double glint_clamp(double v, double lo, double hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

double glint_dot3(const double a[3], const double b[3]) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

bool glint_norm3(const double a[3], double out[3]) {
    double len = std::sqrt(glint_dot3(a, a));
    if (!(len > 0.0)) return false;
    out[0] = a[0] / len; out[1] = a[1] / len; out[2] = a[2] / len;
    return true;
}

} // namespace

double lp_water_glint_roughness(double blur_multiplier) {
    double r = 2.0 * (blur_multiplier > 0.0 ? blur_multiplier : 0.0);
    return glint_clamp(r, 0.0, 1.0);
}

double lp_water_glint_probe_lod(double roughness, int levels) {
    if (levels < 1) return -1.0; /* D-GLINT-L5 */
    return roughness * (levels - 1);
}

int lp_water_glint_cubemap_levels(int size) {
    if (size < 1) return -1; /* D-GLINT-L5 */
    if ((size & (size - 1)) != 0) return -1; /* not a power of two */
    int l = 0;
    while ((1 << l) < size) l++;
    return l + 1; /* log2(size) + 1 */
}

int lp_water_glint_specular(const double light_diffuse[3],
                            const double light_direction[3],
                            double out_specular[3]) {
    if (light_diffuse == nullptr || light_direction == nullptr ||
        out_specular == nullptr) return 1;
    double len = std::sqrt(glint_dot3(light_diffuse, light_diffuse));
    if (!(len > 0.0)) {
        out_specular[0] = 0.0; out_specular[1] = 0.0; out_specular[2] = 0.0;
        return 0;
    }
    double dir_len = std::sqrt(glint_dot3(light_direction, light_direction));
    double ground_proj_sq = 0.0;
    if (dir_len > 0.0) {
        double x = light_direction[0] / dir_len;
        double y = light_direction[1] / dir_len;
        ground_proj_sq = x * x + y * y;
    }
    double scale = (1.5 + 6.0 * ground_proj_sq) / len;
    out_specular[0] = light_diffuse[0] * scale;
    out_specular[1] = light_diffuse[1] * scale;
    out_specular[2] = light_diffuse[2] * scale;
    return 0;
}

int lp_water_glint_punctual_normal(const double normal[3],
                                   double distance, double view_dir_z,
                                   double out_normal[3]) {
    if (normal == nullptr || out_normal == nullptr) return 1;
    double vdu = glint_clamp(2.0 * view_dir_z, 0.0, 1.0);
    double dist = distance > 32.0 ? distance : 32.0;
    double factor = dist / 32.0 * (1.0 - vdu);
    double flat[3] = {normal[0], normal[1], normal[2] + factor};
    if (!glint_norm3(flat, out_normal)) return 1; /* D-GLINT-L4 */
    return 0;
}

int lp_water_glint_punctual_spec(const double specular_color[3],
                                 double roughness,
                                 const double n[3], const double v[3],
                                 const double l[3],
                                 double out_spec[3], double* out_nl) {
    if (specular_color == nullptr || n == nullptr || v == nullptr ||
        l == nullptr || out_spec == nullptr || out_nl == nullptr) return 1;
    double rough = roughness > LP_WATER_GLINT_ROUGHNESS_FLOOR
                       ? roughness : LP_WATER_GLINT_ROUGHNESS_FLOOR;
    double alpha_rough = rough * rough;
    double reflectance = specular_color[0];
    if (specular_color[1] > reflectance) reflectance = specular_color[1];
    if (specular_color[2] > reflectance) reflectance = specular_color[2];
    double reflectance90 = glint_clamp(reflectance * 25.0, 0.0, 1.0);
    double sum[3] = {l[0] + v[0], l[1] + v[1], l[2] + v[2]};
    double h[3];
    if (!glint_norm3(sum, h)) return 1; /* D-GLINT-L4: l + v is zero */
    double n_dot_l = glint_clamp(glint_dot3(n, l), 0.001, 1.0);
    double n_dot_v = glint_clamp(std::fabs(glint_dot3(n, v)), 0.001, 1.0);
    double n_dot_h = glint_clamp(glint_dot3(n, h), 0.0, 1.0);
    double v_dot_h = glint_clamp(glint_dot3(v, h), 0.0, 1.0);
    /* Schlick Fresnel (pow 5 on 1 - VdotH). */
    double fresnel_pow = std::pow(1.0 - v_dot_h, 5.0);
    double f[3];
    for (int i = 0; i < 3; i++)
        f[i] = specular_color[i] + (reflectance90 - specular_color[i]) * fresnel_pow;
    /* Smith-Schlick-GGX geometric occlusion. */
    double r = alpha_rough;
    double att_l = 2.0 * n_dot_l /
        (n_dot_l + std::sqrt(r * r + (1.0 - r * r) * (n_dot_l * n_dot_l)));
    double att_v = 2.0 * n_dot_v /
        (n_dot_v + std::sqrt(r * r + (1.0 - r * r) * (n_dot_v * n_dot_v)));
    double g = att_l * att_v;
    /* GGX / Trowbridge-Reitz microfacet distribution. */
    double roughness_sq = alpha_rough * alpha_rough;
    double ff = (n_dot_h * roughness_sq - n_dot_h) * n_dot_h + 1.0;
    double d = roughness_sq / (3.141592653589793 * ff * ff);
    double denom = 4.0 * n_dot_l * n_dot_v;
    for (int i = 0; i < 3; i++)
        out_spec[i] = f[i] * g * d / denom;
    *out_nl = n_dot_l;
    return 0;
}

int lp_water_glint_resolve(double blur_multiplier,
                           const double light_diffuse[3],
                           const double light_direction[3],
                           int cubemap_levels, LpWaterGlint* out) {
    if (light_diffuse == nullptr || light_direction == nullptr ||
        out == nullptr) return 1;
    if (cubemap_levels < 1) return 1;
    double rough = lp_water_glint_roughness(blur_multiplier);
    out->roughness = rough;
    out->reflection_lod = lp_water_glint_probe_lod(rough, cubemap_levels);
    return lp_water_glint_specular(light_diffuse, light_direction,
                                   out->specular);
}

int lp_water_underwater_resolve(const double fog_color[3],
                                double fog_density, double fog_ks,
                                double water_height,
                                const double camera_pos[3],
                                const double surface_ambient[3],
                                const double light_color[3],
                                LpWaterUnderwaterParams* out) {
    if (fog_color == nullptr || camera_pos == nullptr ||
        surface_ambient == nullptr || light_color == nullptr ||
        out == nullptr) return 1;
    for (int i = 0; i < 3; i++) {
        out->fog_color[i] = fog_color[i];
        out->camera_pos[i] = camera_pos[i];
        out->surface_ambient[i] = surface_ambient[i];
        out->light_color[i] = light_color[i];
    }
    out->fog_density = fog_density;
    out->fog_ks = fog_ks;
    out->water_height = water_height;
    return 0;
}

/* ---- Sun shadows (design section 6, E-7; mirror cycle 39) --------
 * Pure functions computed FOR REAL from SunShadow.kt, float
 * arithmetic mirroring the trunk's Float (D-SUN-L2). The session
 * functions fail honestly as LP_NOT_LINKED: no .so, no session.
 * The Filament shadow-map application (setShadowOptions /
 * setShadowCaster on the light instance) is the renderer
 * remainder — specified in docs/E7-SUN-SHADOWS-PARAMETERS.md,
 * not implemented here. */

namespace {

float sun_clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

float sun_dot3f(const float a[3], const float b[3]) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

float sun_absf(float v) { return v < 0.0f ? -v : v; }

} // namespace

int lp_sun_shadow_resolve_splits(float near_clip, float far_clip,
                                 float camera_far,
                                 const float split_exponent[3],
                                 const float light_dir[3],
                                 const float up[3],
                                 const float left_axis[3],
                                 LpSunShadowSplits* out) {
    if (split_exponent == nullptr || light_dir == nullptr ||
        up == nullptr || left_axis == nullptr || out == nullptr)
        return 1;
    float near_plane = sun_clampf(near_clip, 0.01f, 4.0f);
    float far_plane = sun_clampf(far_clip, 16.0f, 512.0f);
    if (far_plane > camera_far) far_plane = camera_far;
    float range = far_plane - near_plane;
    float da = 1.0f - std::fmax(sun_absf(sun_dot3f(light_dir, up)),
                                sun_absf(sun_dot3f(light_dir, left_axis)));
    da = sun_clampf(da, 0.0f, 1.0f);
    float sxp = split_exponent[1] +
        (split_exponent[0] - split_exponent[1]) *
            std::pow(da, split_exponent[2]);
    for (int i = 0; i < LP_SUN_CASCADES; i++) {
        float x = std::pow(((float)(i + 1)) / (float)LP_SUN_CASCADES, sxp);
        out->clip_planes[i] = near_plane + range * x;
    }
    out->clip_planes[0] *= LP_SUN_FIRST_SPLIT_PADDING;
    for (int i = 0; i < LP_SUN_CASCADES - 1; i++)
        out->fractions[i] = (out->clip_planes[i] - near_plane) / range;
    out->near_plane = near_plane;
    out->far_plane = far_plane;
    return 0;
}

int lp_sun_shadow_blur_happy_size(int x, float scale) {
    if (x < 0 || scale < 0.0f) return -1;
    return ((int)((float)x * scale + 16.0f)) & ~0xF;
}

int lp_sun_shadow_enabled(int shadow_detail) {
    return shadow_detail >= LP_SUN_SHADOW_DETAIL_MIN ? 1 : 0;
}

int lp_sun_shadow_split_count(int shadow_splits) {
    int count = shadow_splits + 1;
    if (count < 1) count = 1;
    if (count > LP_SUN_CASCADES) count = LP_SUN_CASCADES;
    return count;
}

int lp_sun_shadow_resolve_options(int viewport_width,
                                  int viewport_height,
                                  float near_clip, float far_clip,
                                  float camera_far,
                                  const float split_exponent[3],
                                  const float light_dir[3],
                                  const float up[3],
                                  const float left_axis[3],
                                  float resolution_scale,
                                  LpSunShadowOptions* out) {
    if (split_exponent == nullptr || light_dir == nullptr ||
        up == nullptr || left_axis == nullptr || out == nullptr)
        return 1;
    if (viewport_width < 0 || viewport_height < 0 ||
        resolution_scale < 0.0f) return 1;
    LpSunShadowSplits splits;
    if (lp_sun_shadow_resolve_splits(near_clip, far_clip, camera_far,
                                     split_exponent, light_dir, up,
                                     left_axis, &splits) != 0) return 1;
    int w = lp_sun_shadow_blur_happy_size(viewport_width,
                                          resolution_scale);
    int h = lp_sun_shadow_blur_happy_size(viewport_height,
                                          resolution_scale);
    out->map_size = w > h ? w : h;
    for (int i = 0; i < LP_SUN_CASCADES - 1; i++)
        out->split_fractions[i] = splits.fractions[i];
    return 0;
}

int lp_sun_shadow_needs_apply(const LpSunShadowOptions* applied,
                              const LpSunShadowOptions* options,
                              float epsilon) {
    if (options == nullptr || epsilon < 0.0f) return -1;
    if (applied == nullptr) return 1; /* nothing ever applied */
    if (applied->map_size != options->map_size) return 1;
    for (int i = 0; i < LP_SUN_CASCADES - 1; i++) {
        float d = applied->split_fractions[i] - options->split_fractions[i];
        if (d < 0.0f) d = -d;
        if (d > epsilon) return 1;
    }
    return 0;
}

int lp_sun_shadow_default_settings(LpSunShadowSettings* out) {
    if (out == nullptr) return 1;
    out->detail = LP_SHADOW_DETAIL_DEFAULT;
    out->splits = LP_SHADOW_SPLITS_DEFAULT;
    out->split_exponent[0] = LP_SHADOW_SPLIT_EXPONENT_X;
    out->split_exponent[1] = LP_SHADOW_SPLIT_EXPONENT_Y;
    out->split_exponent[2] = LP_SHADOW_SPLIT_EXPONENT_Z;
    out->resolution_scale = LP_SHADOW_RESOLUTION_SCALE_DEFAULT;
    out->bias = LP_SHADOW_BIAS;
    out->offset = LP_SHADOW_OFFSET;
    out->bias_error = LP_SHADOW_BIAS_ERROR;
    out->offset_error = LP_SHADOW_OFFSET_ERROR;
    out->noise = LP_SHADOW_NOISE;
    out->error_cutoff = LP_SHADOW_ERROR_CUTOFF;
    out->fov_cutoff = LP_SHADOW_FOV_CUTOFF;
    out->gaussian[0] = LP_SHADOW_GAUSSIAN_X;
    out->gaussian[1] = LP_SHADOW_GAUSSIAN_Y;
    out->gaussian[2] = LP_SHADOW_GAUSSIAN_Z;
    out->blur_size = LP_SHADOW_BLUR_SIZE;
    out->blur_samples = LP_SHADOW_BLUR_SAMPLES;
    out->blur_dist_factor = LP_SHADOW_BLUR_DIST_FACTOR;
    out->proj_offset = LP_SHADOW_PROJ_OFFSET;
    out->proj_exponent = LP_SHADOW_PROJ_EXPONENT;
    out->far_clip = LP_SHADOW_FAR_CLIP;
    return 0;
}

LpStatus lp_sun_shadow_sync(int viewport_width, int viewport_height,
                            float near_clip, float far_clip,
                            float camera_far,
                            const float split_exponent[3],
                            const float light_dir[3],
                            const float up[3],
                            const float left_axis[3],
                            float resolution_scale, int shadow_detail,
                            LpSunShadowOptions* out_applied) {
    (void)shadow_detail;
    (void)out_applied; /* left untouched: nothing was applied */
    (void)near_clip;
    (void)far_clip;
    (void)camera_far;
    if (split_exponent == nullptr || light_dir == nullptr ||
        up == nullptr || left_axis == nullptr)
        return LP_INVALID_ARGUMENT;
    if (viewport_width < 0 || viewport_height < 0 ||
        resolution_scale < 0.0f) return LP_INVALID_ARGUMENT;
    /* The Filament application (setShadowOptions / setShadowCaster
     * on the light instance) is the renderer remainder — no .so,
     * no session, no shadow map is ever touched here. */
    return LP_NOT_LINKED;
}

LpStatus lp_sun_shadow_set_detail(int shadow_detail) {
    if (shadow_detail < 0) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_sun_shadow_get_detail(int* out_detail) {
    if (out_detail == nullptr) return LP_INVALID_ARGUMENT;
    *out_detail = LP_SHADOW_DETAIL_DEFAULT; /* echo, never a live value */
    return LP_NOT_LINKED;
}

/* ---- Accessibility pack (U-74) — stub. ----------------------------- */
/* Pure helpers are computed for real (no session, no network).
 * The two counted session verbs fail honestly: the getter echoes
 * the DEFAULT serialisation (never a live value) and returns
 * LP_NOT_LINKED; the setter never stores the caller's text and
 * returns LP_NOT_LINKED. Argument errors take precedence over
 * not-linked, the sun-shadow pattern. */

int lp_accessibility_default_settings(LpAccessibilitySettings* out) {
    if (out == nullptr) return 1;
    out->colourblind = LP_ACCESSIBILITY_COLOURBLIND_OFF;
    out->high_contrast = 0;
    out->text_scale = LP_ACCESSIBILITY_TEXT_SCALE_SYSTEM;
    out->reduce_motion = 0;
    out->captions_mode = LP_ACCESSIBILITY_CAPTIONS_UNAVAILABLE;
    return 0;
}

int lp_accessibility_settings_valid(const LpAccessibilitySettings* settings) {
    if (settings == nullptr) return 0;
    if (settings->colourblind < LP_ACCESSIBILITY_COLOURBLIND_OFF ||
        settings->colourblind > LP_ACCESSIBILITY_COLOURBLIND_TRITAN)
        return 0;
    if (settings->text_scale < LP_ACCESSIBILITY_TEXT_SCALE_SYSTEM ||
        settings->text_scale > LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE)
        return 0;
    if (settings->captions_mode != LP_ACCESSIBILITY_CAPTIONS_UNAVAILABLE)
        return 0;
    if (settings->high_contrast != 0 && settings->high_contrast != 1)
        return 0;
    if (settings->reduce_motion != 0 && settings->reduce_motion != 1)
        return 0;
    return 1;
}

float lp_accessibility_text_scale_factor(int32_t text_scale) {
    if (text_scale == LP_ACCESSIBILITY_TEXT_SCALE_LARGE)
        return LP_ACCESSIBILITY_TEXT_SCALE_LARGE_FACTOR;
    if (text_scale == LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE)
        return LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE_FACTOR;
    /* system and anything out of range fail safe to 1.0x. */
    return 1.0f;
}

float lp_accessibility_scaled_pt(float base_pt, int32_t text_scale) {
    if (base_pt < 0.0f) return -1.0f;
    return base_pt * lp_accessibility_text_scale_factor(text_scale);
}

/* One Okabe-Ito mapping for all three presets in v1 (D-A11Y-L3):
 * the preset selects the mapping, it does not pick between three
 * mappings that do not exist yet. */
int lp_accessibility_cue_colour(int32_t colourblind, int32_t cue,
                                char out_hex[8]) {
    const char* hex = nullptr;
    if (out_hex == nullptr) return 0;
    if (colourblind == LP_ACCESSIBILITY_COLOURBLIND_OFF) return 0;
    if (colourblind < LP_ACCESSIBILITY_COLOURBLIND_OFF ||
        colourblind > LP_ACCESSIBILITY_COLOURBLIND_TRITAN)
        return 0;
    switch (cue) {
        case LP_ACCESSIBILITY_CUE_CHAT_OTHER:
            hex = LP_ACCESSIBILITY_OKABE_BLUE; break;
        case LP_ACCESSIBILITY_CUE_CHAT_SELF:
            hex = LP_ACCESSIBILITY_OKABE_BLUISH_GREEN; break;
        case LP_ACCESSIBILITY_CUE_CHAT_OBJECT:
            hex = LP_ACCESSIBILITY_OKABE_ORANGE; break;
        case LP_ACCESSIBILITY_CUE_RADAR_FRIEND:
            hex = LP_ACCESSIBILITY_OKABE_BLUISH_GREEN; break;
        case LP_ACCESSIBILITY_CUE_RADAR_STRANGER:
            hex = LP_ACCESSIBILITY_OKABE_VERMILLION; break;
        case LP_ACCESSIBILITY_CUE_SPEAKING:
            hex = LP_ACCESSIBILITY_OKABE_ORANGE; break;
        case LP_ACCESSIBILITY_CUE_VOICE_METER:
            hex = LP_ACCESSIBILITY_OKABE_SKY_BLUE; break;
        case LP_ACCESSIBILITY_CUE_NAME_TAG:
            hex = LP_ACCESSIBILITY_OKABE_BLUE; break;
        case LP_ACCESSIBILITY_CUE_CAMERA_PRESET:
            hex = LP_ACCESSIBILITY_OKABE_BLUISH_GREEN; break;
        /* CHAT_SYSTEM: the cue is italic type, never colour.
         * MINIMAP: no host until U-79 lands. Both return 0. */
        default:
            return 0;
    }
    std::strncpy(out_hex, hex, 7);
    out_hex[7] = '\0';
    return 1;
}

static int a11y_parse_bool(const char* value, int* out) {
    if (std::strcmp(value, "true") == 0) {
        *out = 1;
        return 1;
    }
    if (std::strcmp(value, "false") == 0) {
        *out = 0;
        return 1;
    }
    return 0; /* unparseable: caller fails safe to the default */
}

static int a11y_parse_colourblind(const char* value, int32_t* out) {
    if (std::strcmp(value, "off") == 0) {
        *out = LP_ACCESSIBILITY_COLOURBLIND_OFF;
        return 1;
    }
    if (std::strcmp(value, "protan") == 0) {
        *out = LP_ACCESSIBILITY_COLOURBLIND_PROTAN;
        return 1;
    }
    if (std::strcmp(value, "deutan") == 0) {
        *out = LP_ACCESSIBILITY_COLOURBLIND_DEUTAN;
        return 1;
    }
    if (std::strcmp(value, "tritan") == 0) {
        *out = LP_ACCESSIBILITY_COLOURBLIND_TRITAN;
        return 1;
    }
    return 0;
}

static int a11y_parse_text_scale(const char* value, int32_t* out) {
    if (std::strcmp(value, "system") == 0) {
        *out = LP_ACCESSIBILITY_TEXT_SCALE_SYSTEM;
        return 1;
    }
    if (std::strcmp(value, "large") == 0) {
        *out = LP_ACCESSIBILITY_TEXT_SCALE_LARGE;
        return 1;
    }
    if (std::strcmp(value, "extra_large") == 0) {
        *out = LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE;
        return 1;
    }
    return 0;
}

int lp_accessibility_parse(const char* text,
                           LpAccessibilitySettings* out) {
    const char* p;
    if (text == nullptr || out == nullptr) return 0;
    /* Start from the defaults: a missing key IS its default, and
     * a bad value fails safe to it. The parse itself never fails
     * — even garbage yields the defaults. */
    lp_accessibility_default_settings(out);
    p = text;
    while (*p != '\0') {
        const char* line_end = std::strchr(p, '\n');
        size_t line_len = line_end != nullptr
            ? (size_t)(line_end - p) : std::strlen(p);
        /* Skip blank lines and `#` comments; a line with no '='
         * is an unknown key and is ignored. */
        if (line_len > 0 && p[0] != '#') {
            const char* eq = nullptr;
            size_t i;
            for (i = 0; i < line_len; i++) {
                if (p[i] == '=') { eq = p + i; break; }
            }
            if (eq != nullptr) {
                size_t key_len = (size_t)(eq - p);
                const char* value = eq + 1;
                size_t value_len = line_len - key_len - 1;
                /* Values are short; copy into a scratch buffer
                 * (a value over the scratch is unparseable by
                 * construction and fails safe). */
                char value_buf[64];
                if (value_len < sizeof(value_buf)) {
                    std::memcpy(value_buf, value, value_len);
                    value_buf[value_len] = '\0';
                    if (key_len == 11 &&
                        std::strncmp(p, "colourblind", 11) == 0) {
                        int32_t v = 0;
                        if (a11y_parse_colourblind(value_buf, &v))
                            out->colourblind = v;
                    } else if (key_len == 13 &&
                               std::strncmp(p, "high_contrast", 13) == 0) {
                        int v = 0;
                        if (a11y_parse_bool(value_buf, &v))
                            out->high_contrast = v;
                    } else if (key_len == 10 &&
                               std::strncmp(p, "text_scale", 10) == 0) {
                        int32_t v = 0;
                        if (a11y_parse_text_scale(value_buf, &v))
                            out->text_scale = v;
                    } else if (key_len == 13 &&
                               std::strncmp(p, "reduce_motion", 13) == 0) {
                        int v = 0;
                        if (a11y_parse_bool(value_buf, &v))
                            out->reduce_motion = v;
                    } else if (key_len == 13 &&
                               std::strncmp(p, "captions_mode", 13) == 0) {
                        /* The only v1 value is "unavailable"; anything
                         * else fails safe to it. */
                        if (std::strcmp(value_buf, "unavailable") != 0)
                            out->captions_mode =
                                LP_ACCESSIBILITY_CAPTIONS_UNAVAILABLE;
                    }
                    /* Any other key is unknown and ignored — that
                     * includes `largeType` (the migration is
                     * shell-side, never in this parse). */
                }
            }
        }
        if (line_end == nullptr) break;
        p = line_end + 1;
    }
    return 1;
}

int lp_accessibility_serialize(const LpAccessibilitySettings* settings,
                               char* out, size_t capacity) {
    /* Written with snprintf into a scratch buffer first so the
     * capacity check is exact: the caller never gets a truncated
     * serialisation. */
    char buf[256];
    int n;
    if (settings == nullptr || out == nullptr) return 0;
    n = std::snprintf(buf, sizeof(buf),
                      "%s\n"
                      "colourblind=%s\n"
                      "high_contrast=%s\n"
                      "text_scale=%s\n"
                      "reduce_motion=%s\n"
                      "captions_mode=%s\n",
                      LP_ACCESSIBILITY_FORMAT_HEADER,
                      settings->colourblind ==
                          LP_ACCESSIBILITY_COLOURBLIND_PROTAN
                          ? "protan"
                          : settings->colourblind ==
                                  LP_ACCESSIBILITY_COLOURBLIND_DEUTAN
                              ? "deutan"
                              : settings->colourblind ==
                                      LP_ACCESSIBILITY_COLOURBLIND_TRITAN
                                  ? "tritan"
                                  : "off",
                      settings->high_contrast ? "true" : "false",
                      settings->text_scale ==
                              LP_ACCESSIBILITY_TEXT_SCALE_LARGE
                          ? "large"
                          : settings->text_scale ==
                                  LP_ACCESSIBILITY_TEXT_SCALE_EXTRA_LARGE
                              ? "extra_large"
                              : "system",
                      settings->reduce_motion ? "true" : "false",
                      "unavailable");
    if (n < 0 || (size_t)n >= capacity) return 0;
    std::memcpy(out, buf, (size_t)n + 1);
    return 1;
}

int lp_accessibility_action_toggleable(int32_t action) {
    switch (action) {
        case LP_ACCESSIBILITY_ACTION_WALK_FORWARD:
        case LP_ACCESSIBILITY_ACTION_WALK_BACK:
        case LP_ACCESSIBILITY_ACTION_FLY_UP:
        case LP_ACCESSIBILITY_ACTION_FLY_DOWN:
        case LP_ACCESSIBILITY_ACTION_RUN:
        case LP_ACCESSIBILITY_ACTION_MOUSELOOK:
        case LP_ACCESSIBILITY_ACTION_CAMERA_ORBIT:
        case LP_ACCESSIBILITY_ACTION_PUSH_TO_TALK:
            return 1;
        default:
            return 0;
    }
}

int lp_accessibility_resolve_hold_toggle(int32_t action,
                                         int32_t requested) {
    if (requested != LP_ACCESSIBILITY_TOGGLE) return LP_ACCESSIBILITY_HOLD;
    if (!lp_accessibility_action_toggleable(action))
        return LP_ACCESSIBILITY_HOLD;
    return LP_ACCESSIBILITY_TOGGLE;
}

const char* lp_accessibility_default_key(int32_t action) {
    switch (action) {
        case LP_ACCESSIBILITY_ACTION_WALK_FORWARD: return "KeyW";
        case LP_ACCESSIBILITY_ACTION_WALK_BACK: return "KeyS";
        case LP_ACCESSIBILITY_ACTION_STRAFE_LEFT: return "KeyA";
        case LP_ACCESSIBILITY_ACTION_STRAFE_RIGHT: return "KeyD";
        case LP_ACCESSIBILITY_ACTION_TURN_LEFT: return "KeyQ";
        case LP_ACCESSIBILITY_ACTION_TURN_RIGHT: return "KeyE";
        /* Jump / fly / run / mouselook / camera orbit /
         * push-to-talk / sit-stand have no default pinned in this
         * contract — the shell's keyboard handler keeps its
         * existing key (D-A11Y-L6). */
        default: return "";
    }
}

int lp_accessibility_binding_conflicts(int32_t action_a,
                                       const char* key_a,
                                       int32_t action_b,
                                       const char* key_b) {
    if (key_a == nullptr || key_b == nullptr) return 0;
    if (key_a[0] == '\0' || key_b[0] == '\0') return 0;
    if (action_a == action_b) return 0;
    return std::strcmp(key_a, key_b) == 0 ? 1 : 0;
}

int lp_accessibility_capability(const char* key) {
    if (key == nullptr) return -1;
    if (std::strcmp(key, "accessibility_text_scale") == 0) return 1;
    if (std::strcmp(key, "accessibility_colourblind") == 0) return 1;
    if (std::strcmp(key, "accessibility_high_contrast") == 0) return 0;
    if (std::strcmp(key, "accessibility_reduce_motion") == 0) return 1;
    if (std::strcmp(key, "accessibility_remap") == 0) return 1;
    if (std::strcmp(key, "accessibility_comfort_fov") == 0) return 1;
    if (std::strcmp(key, "accessibility_captions") == 0) return 0;
    /* "large_type" is STRUCK (spec §8) — it returns -1 like any
     * unknown key, never a stale live value. */
    return -1;
}

float lp_accessibility_fov_degrees(int32_t fov) {
    if (fov == LP_ACCESSIBILITY_FOV_STANDARD)
        return LP_ACCESSIBILITY_FOV_STANDARD_DEGREES;
    /* Narrow is unpinned (D-A11Y-L7); unknown values too. */
    return -1.0f;
}

float lp_accessibility_director_smoothing_factor(int32_t reduce_motion,
                                                 float frame_dt_seconds) {
    if (reduce_motion) return 0.0f;
    if (frame_dt_seconds <= 0.0f) return 0.0f;
    /* 0.15 s smoothing (Director lock blend): 1 - exp(-dt/0.15).
     * 0.1052 at 60 fps (spec §10 T10, computed live). */
    return 1.0f - std::exp(-frame_dt_seconds / 0.15f);
}

LpStatus lp_accessibility_get_settings(char* out, size_t capacity,
                                       size_t* required) {
    LpAccessibilitySettings defaults{};
    char buf[256];
    size_t needed = 0;
    if (out == nullptr || required == nullptr)
        return LP_INVALID_ARGUMENT;
    /* Echo the DEFAULT serialisation (never a live value), the
     * text-mode getter's echo convention. */
    lp_accessibility_default_settings(&defaults);
    if (!lp_accessibility_serialize(&defaults, buf, sizeof(buf)))
        return LP_NOT_LINKED; /* cannot happen: fixed-size text */
    needed = std::strlen(buf);
    *required = needed;
    if (capacity <= needed) return LP_INVALID_ARGUMENT;
    std::memcpy(out, buf, needed + 1);
    return LP_NOT_LINKED; /* no session: no live settings */
}

LpStatus lp_accessibility_set_settings(const char* text) {
    if (text == nullptr) return LP_INVALID_ARGUMENT;
    /* Never refuses on content: fail-safe parse IS the
     * validation (D-U74-C4). The stub never stores the text
     * and never parses it — the parse is a pure helper, tested
     * separately against the stub. */
    (void)text;
    return LP_NOT_LINKED; /* no session: nothing is set */
}

/* ---- Live minimap + waypoints (U-79, design §14) ----------------- */
/* Pure helpers are computed FOR REAL here (shell-side math pinned
 * by the spec's survey vectors T1–T7). The four counted session
 * verbs fail honestly (LP_NOT_LINKED) until the export lands;
 * the capabilities getter echoes the all-false JSON, never a
 * live value. */

float lp_minimap_zoom_span_m(int32_t zoom) {
    switch (zoom) {
        case LP_MINIMAP_ZOOM_CLOSE: return LP_MINIMAP_ZOOM_CLOSE_SPAN_M;
        case LP_MINIMAP_ZOOM_MEDIUM: return LP_MINIMAP_ZOOM_MEDIUM_SPAN_M;
        case LP_MINIMAP_ZOOM_FAR: return LP_MINIMAP_ZOOM_FAR_SPAN_M;
        default: return -1.0f;
    }
}

float lp_minimap_bearing_degrees(float dx, float dy) {
    float b;
    if (std::isnan(dx) || std::isnan(dy)) return -1.0f;
    /* atan2(dx, dy) from north, clockwise (spec §4.1, T4). */
    b = std::atan2(dx, dy) * 180.0f / 3.14159265358979323846f;
    if (b < 0.0f) b += 360.0f;
    return b;
}

float lp_minimap_distance_m(float dx, float dy) {
    if (std::isnan(dx) || std::isnan(dy)) return -1.0f;
    return std::hypot(dx, dy);
}

const char* lp_minimap_direction_word(float bearing_deg) {
    /* 8-way, 22.5° sectors, N centred on 0° (spec §10). */
    static const char* kWords[8] = {"N", "NE", "E", "SE",
                                    "S", "SW", "W", "NW"};
    int idx;
    if (std::isnan(bearing_deg) || bearing_deg < 0.0f ||
        bearing_deg >= 360.0f)
        return "?";
    idx = (int)((bearing_deg + 22.5f) / 45.0f) % 8;
    return kWords[idx];
}

int lp_minimap_project(float dx, float dy, float span_m,
                       float canvas_px, float* px, float* py) {
    float centre, scale;
    if (px == nullptr || py == nullptr || span_m <= 0.0f ||
        canvas_px <= 0.0f || std::isnan(dx) || std::isnan(dy))
        return -1;
    centre = canvas_px / 2.0f;
    scale = canvas_px / span_m;
    /* North-up: px = centre + dx*scale, py = centre − dy*scale. */
    *px = centre + dx * scale;
    *py = centre - dy * scale;
    return std::hypot(dx, dy) <= span_m / 2.0f ? 1 : 0;
}

int lp_minimap_edge_clamp(float px, float py, float canvas_px,
                          float* cx, float* cy) {
    float centre, radius, ox, oy, dist;
    if (cx == nullptr || cy == nullptr || canvas_px <= 0.0f ||
        std::isnan(px) || std::isnan(py))
        return -1;
    centre = canvas_px / 2.0f;
    radius = canvas_px / 2.0f;
    ox = px - centre;
    oy = py - centre;
    dist = std::hypot(ox, oy);
    if (dist <= radius) {
        *cx = px;
        *cy = py;
        return 0;
    }
    *cx = centre + ox * radius / dist;
    *cy = centre + oy * radius / dist;
    return 1;
}

int64_t lp_minimap_region_handle(int32_t block_x, int32_t block_y) {
    /* ((blockX * 256L) << 32) | (blockY * 256L)
     * (ViewerSession.kt:5075). */
    return (((int64_t)block_x * 256) << 32) |
           ((int64_t)block_y * 256);
}

int lp_minimap_arrival(float distance_m) {
    if (std::isnan(distance_m) || distance_m < 0.0f) return -1;
    return distance_m < LP_MINIMAP_ARRIVAL_RADIUS_M ? 1 : 0;
}

int32_t lp_minimap_altitude_mark(float dz) {
    if (std::isnan(dz)) return 0;
    if (dz >= LP_MINIMAP_ALTITUDE_THRESHOLD_M) return '^';
    if (dz <= -LP_MINIMAP_ALTITUDE_THRESHOLD_M) return 'v';
    return 0;
}

static const char* lp_minimap_source_name(int32_t source) {
    switch (source) {
        case LP_MINIMAP_WAYPOINT_MAP_TAP: return "map-tap";
        case LP_MINIMAP_WAYPOINT_CHAT_LINK: return "chat-link";
        case LP_MINIMAP_WAYPOINT_PROMOTED_PING: return "promoted-ping";
        default: return nullptr;
    }
}

int lp_minimap_waypoint_serialize(const LpMinimapWaypoint* wp,
                                  char* out, size_t capacity,
                                  size_t* required) {
    const char* source;
    char buf[1024];
    int n;
    if (wp == nullptr || out == nullptr || required == nullptr)
        return -1;
    source = lp_minimap_source_name(wp->source);
    if (source == nullptr) return -1;
    n = std::snprintf(buf, sizeof(buf),
                      "# linkpoint-waypoint v1\n"
                      "region_handle=%lld\n"
                      "region_name=%s\n"
                      "x=%f\n"
                      "y=%f\n"
                      "z=%f\n"
                      "source=%s\n"
                      "sender=%s\n"
                      "type=%s\n"
                      "created_ms=%lld\n",
                      (long long)wp->region_handle, wp->region_name,
                      (double)wp->x, (double)wp->y, (double)wp->z,
                      source, wp->sender, wp->type,
                      (long long)wp->created_ms);
    if (n < 0) return -1;
    *required = (size_t)n;
    if (capacity <= (size_t)n) return 1;
    std::memcpy(out, buf, (size_t)n + 1);
    return 0;
}

int lp_minimap_waypoint_parse(const char* text,
                              LpMinimapWaypoint* wp) {
    LpMinimapWaypoint parsed{};
    int have_handle = 0, have_x = 0, have_y = 0, have_z = 0;
    const char* p;
    if (text == nullptr || wp == nullptr) return -1;
    /* Fail-safe: any corrupt line fails the whole parse — a
     * corrupt file means NO waypoint, never a guessed
     * position. Unknown fields are ignored. */
    p = text;
    while (*p != '\0') {
        const char* eol = std::strchr(p, '\n');
        size_t len = eol != nullptr ? (size_t)(eol - p)
                                    : std::strlen(p);
        char line[512];
        char* eq;
        if (len >= sizeof(line)) return 1;
        std::memcpy(line, p, len);
        line[len] = '\0';
        p = eol != nullptr ? eol + 1 : p + len;
        if (line[0] == '#' || line[0] == '\0') continue;
        eq = std::strchr(line, '=');
        if (eq == nullptr) return 1;
        *eq = '\0';
        const char* value = eq + 1;
        if (std::strcmp(line, "region_handle") == 0) {
            char* end = nullptr;
            long long v = std::strtoll(value, &end, 10);
            if (end == value || *end != '\0') return 1;
            parsed.region_handle = (int64_t)v;
            have_handle = 1;
        } else if (std::strcmp(line, "region_name") == 0) {
            std::strncpy(parsed.region_name, value,
                         sizeof(parsed.region_name) - 1);
        } else if (std::strcmp(line, "x") == 0 ||
                   std::strcmp(line, "y") == 0 ||
                   std::strcmp(line, "z") == 0) {
            char* end = nullptr;
            float v = std::strtof(value, &end);
            if (end == value || *end != '\0' || std::isnan(v))
                return 1;
            if (line[0] == 'x') { parsed.x = v; have_x = 1; }
            if (line[0] == 'y') { parsed.y = v; have_y = 1; }
            if (line[0] == 'z') { parsed.z = v; have_z = 1; }
        } else if (std::strcmp(line, "source") == 0) {
            if (std::strcmp(value, "map-tap") == 0)
                parsed.source = LP_MINIMAP_WAYPOINT_MAP_TAP;
            else if (std::strcmp(value, "chat-link") == 0)
                parsed.source = LP_MINIMAP_WAYPOINT_CHAT_LINK;
            else if (std::strcmp(value, "promoted-ping") == 0)
                parsed.source = LP_MINIMAP_WAYPOINT_PROMOTED_PING;
            else
                return 1;
        } else if (std::strcmp(line, "sender") == 0) {
            std::strncpy(parsed.sender, value,
                         sizeof(parsed.sender) - 1);
        } else if (std::strcmp(line, "type") == 0) {
            std::strncpy(parsed.type, value,
                         sizeof(parsed.type) - 1);
        } else if (std::strcmp(line, "created_ms") == 0) {
            char* end = nullptr;
            long long v = std::strtoll(value, &end, 10);
            if (end == value || *end != '\0') return 1;
            parsed.created_ms = (int64_t)v;
        }
        /* Unknown fields are ignored. */
    }
    if (!have_handle || !have_x || !have_y || !have_z) return 1;
    *wp = parsed;
    return 0;
}

LpStatus lp_minimap_capabilities_json(char* out, size_t out_len) {
    /* Echo the all-false JSON (never a live value), the
     * text-mode getter's echo convention. M2 honest values
     * once landed: minimap/waypoint_set/edge_indicator/
     * markers/party_markers/ping_pins true, waypoint_teleport
     * false (claim-gated), rotate false (M3-gated). */
    const char* json =
        "{\"minimap\":false,\"waypoint_set\":false,"
        "\"waypoint_teleport\":false,\"rotate\":false,"
        "\"edge_indicator\":false,\"markers\":false,"
        "\"party_markers\":false,\"ping_pins\":false}";
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    if (out_len <= std::strlen(json)) return LP_INVALID_ARGUMENT;
    std::strcpy(out, json);
    return LP_NOT_LINKED; /* no session: no live capabilities */
}

LpStatus lp_minimap_waypoint_set(int64_t region_handle,
                                 const char* region_name,
                                 float x, float y, float z,
                                 int32_t source) {
    (void)region_handle;
    (void)x;
    (void)y;
    (void)z;
    if (region_name == nullptr || region_name[0] == '\0')
        return LP_INVALID_ARGUMENT;
    if (source < LP_MINIMAP_WAYPOINT_MAP_TAP ||
        source > LP_MINIMAP_WAYPOINT_PROMOTED_PING)
        return LP_INVALID_ARGUMENT;
    if (std::isnan(x) || std::isnan(y) || std::isnan(z))
        return LP_INVALID_ARGUMENT;
    /* The stub never stores the waypoint — the store is the
     * base's (lp_ping_json, U-75) once the export lands. */
    return LP_NOT_LINKED; /* no session: nothing is set */
}

LpStatus lp_minimap_waypoint_clear(void) {
    return LP_NOT_LINKED; /* no session: nothing to clear */
}

LpStatus lp_minimap_waypoint_teleport(void) {
    /* Claim-gated (D-U79-8): until the claim lands the
     * direct-handle verb the row never offers TELEPORT. */
    return LP_NOT_LINKED; /* no session / verb not landed */
}

/* ---- Glow / bloom (E-5, design §6) ------------------------------- */
/* Pure helpers are computed FOR REAL here (the viewer formulas
 * pinned by Glow.kt — buffer resolution, kernel pass count,
 * blur delta, extract luminance/warmth/alpha, the Filament
 * resolver). The two counted session verbs fail honestly
 * (LP_NOT_LINKED) until the export lands; the getter echoes
 * the twelve viewer defaults, never a live value. */

static float lp_glow_smoothstep(float edge0, float edge1,
                                float x) {
    float t;
    if (x < edge0) x = edge0;
    if (x > edge1) x = edge1;
    t = (x - edge0) / (edge1 - edge0);
    return t * t * (3.0f - 2.0f * t);
}

int lp_glow_defaults(LpGlowSettings* out) {
    if (out == nullptr) return -1;
    out->enabled = LP_GLOW_ENABLED_DEFAULT;
    out->iterations = LP_GLOW_ITERATIONS_DEFAULT;
    out->lum_weights[0] = LP_GLOW_LUM_WEIGHT_R_DEFAULT;
    out->lum_weights[1] = LP_GLOW_LUM_WEIGHT_G_DEFAULT;
    out->lum_weights[2] = LP_GLOW_LUM_WEIGHT_B_DEFAULT;
    out->max_extract_alpha = LP_GLOW_MAX_EXTRACT_ALPHA_DEFAULT;
    out->min_luminance = LP_GLOW_MIN_LUMINANCE_DEFAULT;
    out->resolution_pow = LP_GLOW_RESOLUTION_POW_DEFAULT;
    out->hdr = LP_GLOW_HDR_DEFAULT;
    out->strength = LP_GLOW_STRENGTH_DEFAULT;
    out->warmth_amount = LP_GLOW_WARMTH_AMOUNT_DEFAULT;
    out->warmth_weights[0] = LP_GLOW_WARMTH_WEIGHT_R_DEFAULT;
    out->warmth_weights[1] = LP_GLOW_WARMTH_WEIGHT_G_DEFAULT;
    out->warmth_weights[2] = LP_GLOW_WARMTH_WEIGHT_B_DEFAULT;
    out->width = LP_GLOW_WIDTH_DEFAULT;
    out->noise = LP_GLOW_NOISE_DEFAULT;
    return 0;
}

int lp_glow_buffer_resolution(int32_t resolution_pow) {
    int res;
    if (resolution_pow < 0 || resolution_pow > 30) return -1;
    /* glow_res = llmax(1, llmin(512, 1 << pow)). */
    res = 1 << resolution_pow;
    if (res > 512) res = 512;
    if (res < 1) res = 1;
    return res;
}

int lp_glow_blur_pass_count(int32_t iterations) {
    if (iterations < 0) return -1;
    /* kernel = RenderGlowIterations * 2. */
    return iterations * 2;
}

float lp_glow_blur_delta(float width, int32_t resolution_pow) {
    int glow_res;
    float delta;
    if (resolution_pow < 0 || resolution_pow > 30) return -1.0f;
    if (!(width > 0.0f) || std::isnan(width)) return -1.0f;
    /* glow_res here uses the generateGlow clamp (1024), not
     * the buffer clamp (512). */
    glow_res = 1 << resolution_pow;
    if (glow_res > 1024) glow_res = 1024;
    if (glow_res < 1) glow_res = 1;
    delta = width / (float)glow_res;
    if (resolution_pow < 9) delta *= 0.5f;
    return delta;
}

float lp_glow_extract_luminance(const float colour[3],
                                const float lum_weights[3],
                                float min_luminance) {
    float dot;
    if (colour == nullptr || lum_weights == nullptr) return -1.0f;
    if (std::isnan(min_luminance)) return -1.0f;
    dot = colour[0] * lum_weights[0] +
          colour[1] * lum_weights[1] +
          colour[2] * lum_weights[2];
    if (std::isnan(dot)) return -1.0f;
    /* lum = smoothstep(minLuminance, minLuminance + 1, dot). */
    return lp_glow_smoothstep(min_luminance, min_luminance + 1.0f,
                              dot);
}

float lp_glow_extract_warmth(const float colour[3],
                             const float warmth_weights[3],
                             float min_luminance) {
    float weighted;
    if (colour == nullptr || warmth_weights == nullptr)
        return -1.0f;
    if (std::isnan(min_luminance)) return -1.0f;
    weighted = colour[0] * warmth_weights[0];
    if (colour[1] * warmth_weights[1] > weighted)
        weighted = colour[1] * warmth_weights[1];
    if (colour[2] * warmth_weights[2] > weighted)
        weighted = colour[2] * warmth_weights[2];
    if (std::isnan(weighted)) return -1.0f;
    /* warmth = smoothstep(minLuminance, minLuminance + 1,
     * max weighted channel). */
    return lp_glow_smoothstep(min_luminance, min_luminance + 1.0f,
                              weighted);
}

float lp_glow_extract_alpha(float image_alpha,
                            float luminance, float warmth,
                            float max_extract_alpha,
                            float warmth_amount) {
    float mixed;
    if (std::isnan(image_alpha) || std::isnan(luminance) ||
        std::isnan(warmth) || std::isnan(max_extract_alpha) ||
        std::isnan(warmth_amount))
        return -1.0f;
    /* frag_color.a = max(col.a, mix(lum, warmth,
     * warmthAmount) * maxExtractAlpha). */
    mixed = luminance + (warmth - luminance) * warmth_amount;
    {
        float v = mixed * max_extract_alpha;
        return image_alpha > v ? image_alpha : v;
    }
}

int lp_glow_resolve_bloom(const LpGlowSettings* settings,
                          int32_t enabled,
                          LpGlowBloomOptions* out) {
    int levels;
    if (settings == nullptr || out == nullptr) return -1;
    out->enabled = enabled;
    out->strength = settings->strength;
    if (out->strength < 0.0f) out->strength = 0.0f;
    if (out->strength > 1.0f) out->strength = 1.0f;
    out->resolution =
        lp_glow_buffer_resolution(settings->resolution_pow);
    levels = lp_glow_blur_pass_count(settings->iterations);
    /* Out-of-domain settings (the trunk coerces pow into
     * [0, 30] before resolving) fail here rather than
     * resolving to a nonsense resolution/level. */
    if (out->resolution < 0 || levels < 0) return -1;
    if (levels < LP_GLOW_FILAMENT_LEVELS_MIN)
        levels = LP_GLOW_FILAMENT_LEVELS_MIN;
    if (levels > LP_GLOW_FILAMENT_LEVELS_MAX)
        levels = LP_GLOW_FILAMENT_LEVELS_MAX;
    out->levels = levels;
    /* threshold is always true; blend is always additive. */
    out->threshold = 1;
    out->blend_additive = 1;
    return 0;
}

LpStatus lp_glow_get_settings(LpGlowSettings* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* Echo the twelve viewer defaults, never a live value. */
    (void)lp_glow_defaults(out);
    return LP_NOT_LINKED; /* no session: no live settings */
}

LpStatus lp_glow_set_settings(const LpGlowSettings* settings) {
    int i;
    if (settings == nullptr) return LP_INVALID_ARGUMENT;
    if (settings->iterations < 0) return LP_INVALID_ARGUMENT;
    if (settings->resolution_pow < 0 ||
        settings->resolution_pow > 30)
        return LP_INVALID_ARGUMENT;
    if (std::isnan(settings->max_extract_alpha) ||
        std::isnan(settings->min_luminance) ||
        std::isnan(settings->strength) ||
        std::isnan(settings->warmth_amount) ||
        std::isnan(settings->width))
        return LP_INVALID_ARGUMENT;
    for (i = 0; i < 3; i++) {
        if (std::isnan(settings->lum_weights[i]) ||
            std::isnan(settings->warmth_weights[i]))
            return LP_INVALID_ARGUMENT;
    }
    /* The stub never stores the settings — the store is the
     * base's once the export lands. The stored min_luminance
     * is inert by design; setting it changes nothing. */
    return LP_NOT_LINKED; /* no session: nothing is set */
}

/* ---- Emissive-alpha + PASS_GLOW (E-5 remainder, design §6) ---- */
/* Pure helpers are computed FOR REAL here (the viewer
 * formulas / the trunk routing rule pinned by Glow.kt +
 * LitMaterial + prim_lit.mat). No session verb: the lit
 * routing + the instance key are shell-side. */

int lp_glow_is_glow_face(int32_t is_alpha, int32_t glow_on,
                         float glow) {
    /* !is_alpha && glow_on && glow > 0
     * (llvovolume.cpp:6940-6950). NaN glow fails the
     * `> 0` leg, exactly as in the trunk. */
    return (!is_alpha && glow_on && glow > 0.0f) ? 1 : 0;
}

int lp_glow_alpha_byte(float glow) {
    int byte;
    if (std::isnan(glow)) return 0;
    /* (S32) truncates toward zero: 0.5 * 255 = 127.5 -> 127. */
    byte = (int)(glow * 255.0f);
    if (byte < 0) byte = 0;
    if (byte > 255) byte = 255;
    return byte;
}

int lp_glow_can_render_as_mask(float glow) {
    /* The glow leg only: glow == 0 (llface.cpp:1192-1194). */
    return glow == 0.0f ? 1 : 0;
}

LpGlowLitVariant lp_glow_lit_variant(int32_t fullbright,
                                    float glow,
                                    LpGlowAlphaMode alpha_mode,
                                    int32_t blend,
                                    float color_alpha) {
    if (fullbright) return LP_GLOW_LIT_UNLIT;
    switch (alpha_mode) {
        case LP_GLOW_ALPHA_MASK:
            /* Glowing masks are hard to implement - don't mask. */
            return glow > 0.0f ? LP_GLOW_LIT_UNLIT
                               : LP_GLOW_LIT_MASKED;
        case LP_GLOW_ALPHA_BLEND:
            return LP_GLOW_LIT_UNLIT;
        case LP_GLOW_ALPHA_OPAQUE:
            return (!blend && color_alpha >= 0.99f)
                       ? LP_GLOW_LIT_OPAQUE
                       : LP_GLOW_LIT_UNLIT;
        default:
            return LP_GLOW_LIT_UNLIT;
    }
}

int lp_glow_emissive_additive(const float face_rgb[3],
                              float glow, float out[3]) {
    int i;
    if (face_rgb == nullptr || out == nullptr) return -1;
    /* emissive += c.rgb * uGlow (prim_lit.mat). */
    for (i = 0; i < 3; i++) out[i] = face_rgb[i] * glow;
    return 0;
}

int lp_glow_lit_key_shares(float glow_a, float glow_b) {
    uint32_t bits_a;
    uint32_t bits_b;
    /* The trunk key is a string ("lit|${app.glow}|..."), so
     * the comparison is bitwise: 0.0 and -0.0 do NOT share. */
    std::memcpy(&bits_a, &glow_a, sizeof(bits_a));
    std::memcpy(&bits_b, &glow_b, sizeof(bits_b));
    return bits_a == bits_b ? 1 : 0;
}

float lp_glow_legacy_emissive_alpha(float diffuse_alpha,
                                    float vertex_alpha) {
    if (std::isnan(diffuse_alpha) || std::isnan(vertex_alpha))
        return -1.0f;
    /* a = diffuse texture alpha x vertex alpha
     * (lldrawpoolsimple.cpp:45-71). */
    return diffuse_alpha * vertex_alpha;
}

float lp_glow_pbr_glow_alpha(const float emissive_color[3],
                             const float emissive_map_srgb[3],
                             float vertex_alpha) {
    float m;
    int i;
    if (emissive_color == nullptr || emissive_map_srgb == nullptr)
        return -1.0f;
    if (std::isnan(vertex_alpha)) return -1.0f;
    /* frag alpha = max-channel of emissiveColor x
     * srgb(emissiveMap) x vertex alpha (pbrglowF.glsl:57-61,
     * :65-66). */
    m = 0.0f;
    for (i = 0; i < 3; i++) {
        float v = emissive_color[i] * emissive_map_srgb[i];
        if (std::isnan(v)) return -1.0f;
        if (v > m) m = v;
    }
    return m * vertex_alpha;
}

/* ---- Area Search + permanent derender (U-51, design §14) ---------- */
/* PURE helpers (AreaQuery defaults, blacklist line format):
 * the stub computes them for real — no session, no network.
 * The twelve session verbs below fail honestly
 * (LP_NOT_LINKED); the getters echo the defined empty form,
 * never a live value. */

/* A bare UUID is 36 chars: 8-4-4-4-12 hex with hyphens at
 * 8, 13, 18, 23. Used by the tolerant deserialize and by the
 * id-argument checks of the session verbs. */
static int u51_is_bare_uuid(const char* s) {
    int i;
    if (s == nullptr) return 0;
    if (std::strlen(s) != 36) return 0;
    for (i = 0; i < 36; i++) {
        char c = s[i];
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (c != '-') return 0;
        } else if (!((c >= '0' && c <= '9') ||
                     (c >= 'a' && c <= 'f') ||
                     (c >= 'A' && c <= 'F'))) {
            return 0;
        }
    }
    return 1;
}

int lp_area_query_defaults(LpAreaQuery* out) {
    if (out == nullptr) return -1;
    std::memset(out, 0, sizeof(*out));
    out->root_only = 1; /* the default: whole objects only */
    return 0;
}

int lp_blacklist_serialize(const char* const* asset_ids,
                           int32_t count, char* out, size_t out_len) {
    std::vector<std::string> sorted;
    std::string text;
    int32_t i;
    if (asset_ids == nullptr || out == nullptr || count < 0)
        return -1;
    for (i = 0; i < count; i++) {
        if (asset_ids[i] == nullptr || asset_ids[i][0] == '\0')
            return -1;
        sorted.push_back(asset_ids[i]);
    }
    /* Sorted so the file is stable across saves. */
    std::sort(sorted.begin(), sorted.end());
    text = LP_AREA_SEARCH_BLACKLIST_HEADER;
    text += '\n';
    for (size_t k = 0; k < sorted.size(); k++) {
        text += sorted[k];
        text += '\n';
    }
    if (text.size() + 1 > out_len) return -2; /* nothing written */
    std::memcpy(out, text.c_str(), text.size() + 1);
    return 0;
}

int lp_blacklist_deserialize(const char* text,
                             char (*asset_ids)[64], int32_t capacity,
                             int32_t* out_count) {
    int32_t total = 0;
    int32_t written = 0;
    const char* p;
    if (text == nullptr || asset_ids == nullptr ||
        out_count == nullptr || capacity < 0)
        return -1;
    /* Tolerant: blank lines, `#` comments and malformed lines
     * are skipped; a foreign header yields an empty set. */
    p = text;
    while (*p != '\0') {
        const char* eol = std::strchr(p, '\n');
        size_t len = eol != nullptr
                         ? (size_t)(eol - p)
                         : std::strlen(p);
        /* Trim leading/trailing whitespace of this line. */
        while (len > 0 && (p[0] == ' ' || p[0] == '\t' ||
                           p[0] == '\r')) {
            p++;
            len--;
        }
        while (len > 0 && (p[len - 1] == ' ' || p[len - 1] == '\t' ||
                           p[len - 1] == '\r'))
            len--;
        if (len > 0 && p[0] != '#') {
            std::string line(p, len);
            if (u51_is_bare_uuid(line.c_str())) {
                if (written < capacity) {
                    std::strncpy(asset_ids[written], line.c_str(),
                                 63);
                    asset_ids[written][63] = '\0';
                    written++;
                }
                total++;
            }
            /* Anything else is skipped, never an error. */
        }
        if (eol == nullptr) break;
        p = eol + 1;
    }
    *out_count = total;
    return total > capacity ? -2 : 0;
}

LpStatus lp_properties_request(const char* const* object_ids,
                               int32_t count, int64_t request_flags,
                               LpObjectProperties* out,
                               int32_t out_capacity,
                               int32_t* out_count) {
    (void)request_flags;
    if (object_ids == nullptr || out == nullptr ||
        out_count == nullptr || count < 0 || out_capacity < 0)
        return LP_INVALID_ARGUMENT;
    /* No session: nothing answered, nothing written. The
     * caller re-requests on its next pass — ids are never
     * invented here. */
    *out_count = 0;
    return LP_NOT_LINKED;
}

LpStatus lp_area_search(const LpAreaQuery* query, LpAreaHit* out,
                        int32_t out_capacity, int32_t* out_count) {
    if (query == nullptr || out == nullptr || out_count == nullptr ||
        out_capacity < 0)
        return LP_INVALID_ARGUMENT;
    /* No session: no snapshot, no hits. */
    *out_count = 0;
    return LP_NOT_LINKED;
}

LpStatus lp_derender(const char* object_id) {
    if (object_id == nullptr || object_id[0] == '\0')
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is hidden */
}

LpStatus lp_underender(const char* object_id) {
    if (object_id == nullptr || object_id[0] == '\0')
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is shown */
}

int lp_is_derendered(const char* object_id) {
    if (object_id == nullptr || object_id[0] == '\0') return -1;
    return -1; /* no session: unknown */
}

LpStatus lp_blacklist_asset(const char* asset_id) {
    if (asset_id == nullptr || asset_id[0] == '\0')
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is blacklisted */
}

LpStatus lp_unblacklist_asset(const char* asset_id) {
    if (asset_id == nullptr || asset_id[0] == '\0')
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is unblacklisted */
}

int lp_is_blacklisted(const char* asset_id) {
    if (asset_id == nullptr || asset_id[0] == '\0') return -1;
    return -1; /* no session: unknown */
}

int lp_is_hidden(const char* object_id,
                 const char* const* candidate_asset_ids,
                 int32_t asset_count) {
    int32_t i;
    if (object_id == nullptr || object_id[0] == '\0') return -1;
    if (candidate_asset_ids == nullptr && asset_count != 0)
        return -1;
    if (asset_count < 0) return -1;
    for (i = 0; i < asset_count; i++) {
        if (candidate_asset_ids[i] == nullptr) return -1;
    }
    return -1; /* no session: unknown */
}

LpStatus lp_blacklist_load(const char* text) {
    if (text == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is loaded */
}

LpStatus lp_blacklist_text(char* out, size_t out_len) {
    const char* empty_form = LP_AREA_SEARCH_BLACKLIST_HEADER "\n";
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    /* Echo the EMPTY form — header only, never a live value. */
    if (std::strlen(empty_form) + 1 > out_len)
        return LP_INVALID_ARGUMENT;
    std::strcpy(out, empty_form);
    return LP_NOT_LINKED; /* no session: no live set */
}

LpStatus lp_blacklist_list(char (*asset_ids)[64], int32_t capacity,
                           int32_t* out_count) {
    if (asset_ids == nullptr || out_count == nullptr || capacity < 0)
        return LP_INVALID_ARGUMENT;
    /* No session: the set is empty. */
    *out_count = 0;
    return LP_NOT_LINKED;
}

/* ---- Animation Override (U-52) — stub ---------------------------- */
/* PURE helpers (the built-in UUID table, the state lookups, the
 * folder-name encodings): computed for real. The ten session
 * verbs fail honestly (LP_NOT_LINKED; lp_ao_set_text echoes
 * the defined empty form, never a live value). */

namespace {

/* Case-insensitive ASCII compare (the core's equals(..., ignoreCase
 * = true) on the ZHAO-II names; UUIDs are canonical lowercase
 * but compared case-insensitively here so a mixed-case caller
 * still resolves). */
bool ao_name_equal(const char* a, const char* b) {
    size_t i;
    if (a == nullptr || b == nullptr) return false;
    for (i = 0;; i++) {
        unsigned char ca = static_cast<unsigned char>(a[i]);
        unsigned char cb = static_cast<unsigned char>(b[i]);
        if (std::tolower(ca) != std::tolower(cb)) return false;
        if (ca == '\0') return true;
    }
}

bool ao_is_zero_uuid(const char* uuid) {
    static const char* kZero = "00000000-0000-0000-0000-000000000000";
    return uuid != nullptr && ao_name_equal(uuid, kZero);
}

struct AoBuiltinEntry {
    const char* name;
    const char* uuid;
};

/* The 37-entry table, value-for-value against the official
 * viewer's llanimationstates.cpp @ cf586871 (the core's
 * AnimationOverrideTest builtInUuidTableMatchesOfficialViewer
 * asserts all 37). */
const AoBuiltinEntry kAoBuiltins[] = {
    { "STAND", LP_AO_BUILTIN_STAND },
    { "STAND_1", LP_AO_BUILTIN_STAND_1 },
    { "STAND_2", LP_AO_BUILTIN_STAND_2 },
    { "STAND_3", LP_AO_BUILTIN_STAND_3 },
    { "STAND_4", LP_AO_BUILTIN_STAND_4 },
    { "WALK", LP_AO_BUILTIN_WALK },
    { "WALK_NEW", LP_AO_BUILTIN_WALK_NEW },
    { "FEMALE_WALK", LP_AO_BUILTIN_FEMALE_WALK },
    { "FEMALE_WALK_NEW", LP_AO_BUILTIN_FEMALE_WALK_NEW },
    { "RUN", LP_AO_BUILTIN_RUN },
    { "RUN_NEW", LP_AO_BUILTIN_RUN_NEW },
    { "FEMALE_RUN_NEW", LP_AO_BUILTIN_FEMALE_RUN_NEW },
    { "SIT", LP_AO_BUILTIN_SIT },
    { "SIT_FEMALE", LP_AO_BUILTIN_SIT_FEMALE },
    { "SIT_GENERIC", LP_AO_BUILTIN_SIT_GENERIC },
    { "SIT_GROUND", LP_AO_BUILTIN_SIT_GROUND },
    { "SIT_GROUND_CONSTRAINED", LP_AO_BUILTIN_SIT_GROUND_CONSTRAINED },
    { "SIT_TO_STAND", LP_AO_BUILTIN_SIT_TO_STAND },
    { "CROUCH", LP_AO_BUILTIN_CROUCH },
    { "CROUCHWALK", LP_AO_BUILTIN_CROUCHWALK },
    { "LAND", LP_AO_BUILTIN_LAND },
    { "MEDIUM_LAND", LP_AO_BUILTIN_MEDIUM_LAND },
    { "STANDUP", LP_AO_BUILTIN_STANDUP },
    { "FALLDOWN", LP_AO_BUILTIN_FALLDOWN },
    { "FLY", LP_AO_BUILTIN_FLY },
    { "FLYSLOW", LP_AO_BUILTIN_FLYSLOW },
    { "HOVER", LP_AO_BUILTIN_HOVER },
    { "HOVER_DOWN", LP_AO_BUILTIN_HOVER_DOWN },
    { "HOVER_UP", LP_AO_BUILTIN_HOVER_UP },
    { "JUMP", LP_AO_BUILTIN_JUMP },
    { "PRE_JUMP", LP_AO_BUILTIN_PRE_JUMP },
    { "TURNLEFT", LP_AO_BUILTIN_TURNLEFT },
    { "TURNRIGHT", LP_AO_BUILTIN_TURNRIGHT },
    { "TYPE", LP_AO_BUILTIN_TYPE },
    { "AWAY", LP_AO_BUILTIN_AWAY },
    { "DO_NOT_DISTURB", LP_AO_BUILTIN_DO_NOT_DISTURB },
    { "SNAPSHOT", LP_AO_BUILTIN_SNAPSHOT },
};

/* The remap id of each state, in LpAoState order (AoState.remapId).
 * Shared ids appear twice (HOVER for HOVERING + FLOATING, FLY for
 * FLYING + SWIMMING_FORWARD, HOVER_UP / HOVER_DOWN for the flying
 * and swimming states); the lookup scans in order and returns the
 * FIRST match, exactly like Firestorm's getStateByRemapID. ALWAYS
 * has a null remap id and never maps. */
const char* kAoStateRemapIds[LP_AO_STATE_COUNT] = {
    LP_AO_BUILTIN_STAND,                    /* STANDING */
    LP_AO_BUILTIN_WALK,                     /* WALKING */
    LP_AO_BUILTIN_RUN,                      /* RUNNING */
    LP_AO_BUILTIN_SIT,                      /* SITTING */
    LP_AO_BUILTIN_SIT_GROUND_CONSTRAINED,   /* SITTING_ON_GROUND */
    LP_AO_BUILTIN_CROUCH,                   /* CROUCHING */
    LP_AO_BUILTIN_CROUCHWALK,               /* CROUCH_WALKING */
    LP_AO_BUILTIN_LAND,                     /* LANDING */
    LP_AO_BUILTIN_MEDIUM_LAND,              /* SOFT_LANDING */
    LP_AO_BUILTIN_STANDUP,                  /* STANDING_UP */
    LP_AO_BUILTIN_FALLDOWN,                 /* FALLING */
    LP_AO_BUILTIN_HOVER_DOWN,               /* FLYING_DOWN */
    LP_AO_BUILTIN_HOVER_UP,                 /* FLYING_UP */
    LP_AO_BUILTIN_FLY,                      /* FLYING */
    LP_AO_BUILTIN_FLYSLOW,                  /* FLYING_SLOW */
    LP_AO_BUILTIN_HOVER,                    /* HOVERING */
    LP_AO_BUILTIN_JUMP,                     /* JUMPING */
    LP_AO_BUILTIN_PRE_JUMP,                 /* PRE_JUMPING */
    LP_AO_BUILTIN_TURNRIGHT,                /* TURNING_RIGHT */
    LP_AO_BUILTIN_TURNLEFT,                 /* TURNING_LEFT */
    LP_AO_BUILTIN_TYPE,                     /* TYPING */
    LP_AO_BUILTIN_HOVER,                    /* FLOATING */
    LP_AO_BUILTIN_FLY,                      /* SWIMMING_FORWARD */
    LP_AO_BUILTIN_HOVER_UP,                 /* SWIMMING_UP */
    LP_AO_BUILTIN_HOVER_DOWN,               /* SWIMMING_DOWN */
    nullptr,                                /* ALWAYS: null remap id */
};

/* The display name + ZHAO-II alternates of each state, in LpAoState
 * order (AoState displayName / alternates, display name first). */
const char* kAoStateNames[LP_AO_STATE_COUNT][4] = {
    { "Standing", "Stand.1", "Stand.2", "Stand.3" },
    { "Walking", "Walk.N", nullptr, nullptr },
    { "Running", nullptr, nullptr, nullptr },
    { "Sitting", "Sit.N", nullptr, nullptr },
    { "Sitting On Ground", "Sit.G", nullptr, nullptr },
    { "Crouching", "Crouch", nullptr, nullptr },
    { "Crouch Walking", "Walk.C", nullptr, nullptr },
    { "Landing", "Land.N", nullptr, nullptr },
    { "Soft Landing", nullptr, nullptr, nullptr },
    { "Standing Up", "Stand.U", nullptr, nullptr },
    { "Falling", nullptr, nullptr, nullptr },
    { "Flying Down", "Hover.D", nullptr, nullptr },
    { "Flying Up", "Hover.U", nullptr, nullptr },
    { "Flying", "Fly.N", nullptr, nullptr },
    { "Flying Slow", nullptr, nullptr, nullptr },
    { "Hovering", "Hover.N", nullptr, nullptr },
    { "Jumping", "Jump.N", nullptr, nullptr },
    { "Pre Jumping", "Jump.P", nullptr, nullptr },
    { "Turning Right", "Turn.R", nullptr, nullptr },
    { "Turning Left", "Turn.L", nullptr, nullptr },
    { "Typing", nullptr, nullptr, nullptr },
    { "Floating", "Swim.H", nullptr, nullptr },
    { "Swimming Forward", "Swim.N", nullptr, nullptr },
    { "Swimming Up", "Swim.U", nullptr, nullptr },
    { "Swimming Down", "Swim.D", nullptr, nullptr },
    { "Always", nullptr, nullptr, nullptr },
};

/* BuiltInAnimations.TRANSIENT: SIT_GROUND, SIT_GROUND_CONSTRAINED,
 * PRE_JUMP, STANDUP, LAND, MEDIUM_LAND. */
bool ao_uuid_is_transient(const char* uuid) {
    static const char* kTransient[] = {
        LP_AO_BUILTIN_SIT_GROUND,
        LP_AO_BUILTIN_SIT_GROUND_CONSTRAINED,
        LP_AO_BUILTIN_PRE_JUMP,
        LP_AO_BUILTIN_STANDUP,
        LP_AO_BUILTIN_LAND,
        LP_AO_BUILTIN_MEDIUM_LAND,
    };
    size_t i;
    for (i = 0; i < sizeof(kTransient) / sizeof(kTransient[0]); i++) {
        if (ao_name_equal(uuid, kTransient[i])) return true;
    }
    return false;
}

bool ao_uuid_is_known_builtin(const char* uuid) {
    size_t i;
    for (i = 0; i < sizeof(kAoBuiltins) / sizeof(kAoBuiltins[0]); i++) {
        if (ao_name_equal(uuid, kAoBuiltins[i].uuid)) return true;
    }
    return false;
}

/* Copy `text` into `out` (NUL-terminated); -1 when out_len is too
 * small (nothing is written then). */
int ao_copy_text(const std::string& text, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return -1;
    if (text.size() + 1 > out_len) return -1;
    std::memcpy(out, text.c_str(), text.size() + 1);
    return 0;
}

} // namespace

int lp_ao_builtin_uuid(const char* name, char* out, size_t out_len) {
    size_t i;
    if (name == nullptr || name[0] == '\0' || out == nullptr ||
        out_len == 0)
        return -1;
    for (i = 0; i < sizeof(kAoBuiltins) / sizeof(kAoBuiltins[0]); i++) {
        if (ao_name_equal(name, kAoBuiltins[i].name))
            return ao_copy_text(kAoBuiltins[i].uuid, out, out_len);
    }
    return -1; /* unknown name: nothing written */
}

int lp_ao_state_by_remap_id(const char* uuid) {
    int i;
    const char* remap;
    if (uuid == nullptr || uuid[0] == '\0') return -1;
    if (ao_is_zero_uuid(uuid)) return -1; /* a null id never maps */
    /* SIT_GROUND normalises to SIT_GROUND_CONSTRAINED first. */
    remap = ao_name_equal(uuid, LP_AO_BUILTIN_SIT_GROUND)
                ? LP_AO_BUILTIN_SIT_GROUND_CONSTRAINED
                : uuid;
    for (i = 0; i < LP_AO_STATE_COUNT; i++) {
        if (kAoStateRemapIds[i] != nullptr &&
            ao_name_equal(remap, kAoStateRemapIds[i]))
            return i; /* first match in enum order wins */
    }
    return -1;
}

int lp_ao_state_by_name(const char* name) {
    int i;
    int j;
    if (name == nullptr || name[0] == '\0') return -1;
    for (i = 0; i < LP_AO_STATE_COUNT; i++) {
        for (j = 0; j < 4; j++) {
            if (kAoStateNames[i][j] != nullptr &&
                ao_name_equal(name, kAoStateNames[i][j]))
                return i;
        }
    }
    return -1;
}

int lp_ao_is_transient(const char* uuid) {
    if (uuid == nullptr || uuid[0] == '\0') return -1;
    if (!ao_uuid_is_known_builtin(uuid)) return -1;
    return ao_uuid_is_transient(uuid) ? 1 : 0;
}

int lp_ao_is_cleanup_state(int32_t state) {
    /* BuiltInAnimations.CLEANUP_STATES (lazy): the 20 posture
     * states. NOT covered: LANDING, SOFT_LANDING, STANDING_UP,
     * PRE_JUMPING (transient), TYPING (overlay) and ALWAYS. */
    static const int32_t kCleanup[] = {
        LP_AO_STATE_STANDING, LP_AO_STATE_WALKING, LP_AO_STATE_RUNNING,
        LP_AO_STATE_SITTING, LP_AO_STATE_SITTING_ON_GROUND,
        LP_AO_STATE_CROUCHING, LP_AO_STATE_CROUCH_WALKING,
        LP_AO_STATE_FALLING, LP_AO_STATE_FLYING_DOWN,
        LP_AO_STATE_FLYING_UP, LP_AO_STATE_FLYING,
        LP_AO_STATE_FLYING_SLOW, LP_AO_STATE_HOVERING,
        LP_AO_STATE_JUMPING, LP_AO_STATE_TURNING_RIGHT,
        LP_AO_STATE_TURNING_LEFT, LP_AO_STATE_FLOATING,
        LP_AO_STATE_SWIMMING_FORWARD, LP_AO_STATE_SWIMMING_UP,
        LP_AO_STATE_SWIMMING_DOWN,
    };
    size_t i;
    if (state < 0 || state >= LP_AO_STATE_COUNT) return -1;
    for (i = 0; i < sizeof(kCleanup) / sizeof(kCleanup[0]); i++) {
        if (kCleanup[i] == state) return 1;
    }
    return 0;
}

int lp_ao_format_two_decimals(float value, char* out, size_t out_len) {
    /* AoInventoryLayout.formatTwoDecimals: (value * 100).roundToInt,
     * then whole.frac with a zero-padded fraction. Negative values
     * keep their sign (the core never emits one). */
    long scaled = std::lround(static_cast<double>(value) * 100.0);
    long whole;
    long frac;
    std::string text;
    char buf[64]; /* max output is 39 bytes (long range); no truncation */
    if (out == nullptr || out_len == 0) return -1;
    whole = scaled / 100;
    frac = scaled % 100;
    if (frac < 0) frac = -frac;
    std::snprintf(buf, sizeof(buf), "%ld.%02ld", whole, frac);
    text = buf;
    return ao_copy_text(text, out, out_len);
}

int lp_ao_set_folder_name(const LpAoSet* set, char* out, size_t out_len) {
    std::string text;
    if (set == nullptr || out == nullptr || out_len == 0) return -1;
    text = set->name;
    if (set->sit_override) text += LP_AO_SET_SIT_OVERRIDE_SUFFIX;
    if (set->smart) text += LP_AO_SET_SMART_SUFFIX;
    if (set->mouselook_stand_disable)
        text += LP_AO_SET_MOUSELOOK_STAND_DISABLE_SUFFIX;
    return ao_copy_text(text, out, out_len);
}

int lp_ao_state_folder_name(const LpAoStateConfig* config, char* out,
                            size_t out_len) {
    std::string text;
    char time_buf[32];
    if (config == nullptr || out == nullptr || out_len == 0) return -1;
    if (config->state < 0 || config->state >= LP_AO_STATE_COUNT)
        return -1;
    text = kAoStateNames[config->state][0];
    if (config->cycle_time > 0.0f) {
        if (lp_ao_format_two_decimals(config->cycle_time, time_buf,
                                      sizeof(time_buf)) != 0)
            return -1;
        text += ":CT";
        text += time_buf;
    }
    if (config->cycle) text += ":CY";
    if (config->random) text += ":RN";
    return ao_copy_text(text, out, out_len);
}

int lp_ao_track_folder_name(const LpAoTrack* track, char* out,
                            size_t out_len) {
    std::string text;
    char time_buf[32];
    if (track == nullptr || out == nullptr || out_len == 0) return -1;
    text = track->name;
    text += LP_AO_TRACK_SUFFIX;
    if (track->cycle_time > 0.0f) {
        if (lp_ao_format_two_decimals(track->cycle_time, time_buf,
                                      sizeof(time_buf)) != 0)
            return -1;
        text += ":CT";
        text += time_buf;
    }
    if (track->cycle) text += ":CY";
    if (track->random) text += ":RN";
    return ao_copy_text(text, out, out_len);
}

int lp_ao_group_folder_name(const LpAoGroup* group, char* out,
                            size_t out_len) {
    std::string text;
    char num_buf[32];
    if (group == nullptr || out == nullptr || out_len == 0) return -1;
    text = group->name;
    text += LP_AO_GROUP_SUFFIX;
    std::snprintf(num_buf, sizeof(num_buf), "%d", group->sort_order);
    text += num_buf;
    return ao_copy_text(text, out, out_len);
}

LpStatus lp_ao_enable(void) {
    return LP_NOT_LINKED; /* no session: nothing is enabled */
}

LpStatus lp_ao_disable(void) {
    return LP_NOT_LINKED; /* no session: nothing is disabled */
}

LpStatus lp_ao_select_set(const LpAoSet* set) {
    (void)set; /* NULL deselects; either way there is no session */
    return LP_NOT_LINKED;
}

LpStatus lp_ao_update_state(int32_t state, const LpAoStateConfig* config) {
    if (config == nullptr) return LP_INVALID_ARGUMENT;
    if (state < 0 || state >= LP_AO_STATE_COUNT)
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: no state is updated */
}

LpStatus lp_ao_cycle_next(void) {
    return LP_NOT_LINKED; /* no session: no step is cycled */
}

LpStatus lp_ao_cycle_previous(void) {
    return LP_NOT_LINKED; /* no session: no step is cycled */
}

LpStatus lp_ao_reassert_always(void) {
    return LP_NOT_LINKED; /* no session: nothing to re-assert */
}

LpStatus lp_ao_effective_playlist(const LpAoSignaled* signaled,
                                  int32_t count,
                                  LpAoPlaylistEntry* out,
                                  int32_t out_capacity,
                                  int32_t* out_count) {
    if (out == nullptr || out_count == nullptr || count < 0 ||
        out_capacity < 0)
        return LP_INVALID_ARGUMENT;
    if (signaled == nullptr && count != 0) return LP_INVALID_ARGUMENT;
    /* No session: the playlist is empty. */
    *out_count = 0;
    return LP_NOT_LINKED;
}

LpStatus lp_ao_set_text(char* out, size_t out_len) {
    /* The LLSD-XML of AoSet(name = "") — AoSetSerial.toXml over
     * Llsd.toXml (no whitespace; <boolean>0</boolean> for false;
     * Uuid.ZERO in canonical form; empty states map). */
    static const char* kEmptySetText =
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?><llsd><map>"
        "<key>version</key><integer>1</integer>"
        "<key>name</key><string></string>"
        "<key>inventory_id</key>"
        "<uuid>00000000-0000-0000-0000-000000000000</uuid>"
        "<key>sit_override</key><boolean>0</boolean>"
        "<key>smart</key><boolean>0</boolean>"
        "<key>mouselook_stand_disable</key><boolean>0</boolean>"
        "<key>states</key><map></map></map></llsd>";
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    /* Echo the EMPTY form — header only, never a live value. */
    if (std::strlen(kEmptySetText) + 1 > out_len)
        return LP_INVALID_ARGUMENT;
    std::strcpy(out, kEmptySetText);
    return LP_NOT_LINKED; /* no session: no live set */
}

LpStatus lp_ao_load_set_text(const char* text) {
    if (text == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is loaded */
}

/* ---- Photo studio / poser (U-53, design §14) ---------------------- */
/* Quaternion inverse (Math.kt Quat.inversed): conjugate / norm^2.
 * Unit quats (the only ones the poser stores) reduce to the
 * conjugate. A zero quat inverts to zero (never NaN). */
static void poser_q_inverse(const float q[4], float out[4]) {
    float n2 = q[0] * q[0] + q[1] * q[1] + q[2] * q[2] + q[3] * q[3];
    if (n2 < 1e-12f) {
        /* Math.kt Quat.inversed(): a zero quaternion inverts to
         * IDENTITY, never NaN — the stub matches the core here. */
        out[0] = 0.0f; out[1] = 0.0f; out[2] = 0.0f; out[3] = 1.0f;
        return;
    }
    out[0] = -q[0] / n2; out[1] = -q[1] / n2;
    out[2] = -q[2] / n2; out[3] = q[3] / n2;
}

static int poser_is_empty_id(const char* id) {
    return id != nullptr && id[0] == '\0';
}

int lp_poser_bone_is_identity(const LpPoserBone* bone) {
    if (bone == nullptr) return 0;
    /* JointOverride.isIdentity: identity rotation, no
     * position/scale delta. Exact float equality, as in the
     * core (Quat.IDENTITY is exactly (0,0,0,1)). */
    return bone->rotation_delta[0] == 0.0f &&
           bone->rotation_delta[1] == 0.0f &&
           bone->rotation_delta[2] == 0.0f &&
           bone->rotation_delta[3] == 1.0f &&
           bone->has_position == 0 && bone->has_scale == 0;
}

float lp_poser_interpolation_factor(double dt_seconds) {
    if (dt_seconds <= 0.0) return 0.0f;
    if (!std::isfinite(dt_seconds)) return 1.0f; /* first call */
    /* 1 - exp(-dt / 0.25), Poser.posedPose. */
    return static_cast<float>(1.0 - std::exp(-dt_seconds / LP_POSER_INTERPOLATION_TIME));
}

int lp_poser_is_snapped(double dt_seconds) {
    /* (1 - factor) < CLOSE_ENOUGH. */
    return (1.0 - static_cast<double>(
        lp_poser_interpolation_factor(dt_seconds))) < LP_POSER_CLOSE_ENOUGH;
}

void lp_poser_mirror_rotation(const float quat_xyzw[4],
                              float out_xyzw[4]) {
    if (quat_xyzw == nullptr || out_xyzw == nullptr) return;
    /* FSJointState::reflectRotation: negate x and z. */
    out_xyzw[0] = -quat_xyzw[0];
    out_xyzw[1] = quat_xyzw[1];
    out_xyzw[2] = -quat_xyzw[2];
    out_xyzw[3] = quat_xyzw[3];
}

void lp_poser_rotation_delta_for(const float target_xyzw[4],
                                 const float base_xyzw[4],
                                 float out_xyzw[4]) {
    if (target_xyzw == nullptr || base_xyzw == nullptr ||
        out_xyzw == nullptr)
        return;
    /* target * inverse(base) — Poser.rotationDeltaFor. */
    float inv[4];
    poser_q_inverse(base_xyzw, inv);
    dir_q_mul(target_xyzw, inv, out_xyzw);
}

void lp_poser_target_rotation(const float delta_xyzw[4],
                              const float base_xyzw[4],
                              int32_t zero_base,
                              float out_xyzw[4]) {
    if (delta_xyzw == nullptr || base_xyzw == nullptr ||
        out_xyzw == nullptr)
        return;
    if (zero_base) {
        for (int i = 0; i < 4; i++) out_xyzw[i] = delta_xyzw[i];
        return;
    }
    dir_q_mul(delta_xyzw, base_xyzw, out_xyzw);
}

LpStatus lp_photo_tools_defaults(LpPhotoTools* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* PhotoSettings.DEFAULT: everything off / unset. */
    std::memset(out, 0, sizeof(*out));
    return LP_OK;
}

LpStatus lp_photo_tools_validate(const LpPhotoTools* settings) {
    if (settings == nullptr) return LP_INVALID_ARGUMENT;
    /* The init-block rules of PhotoTools.kt, present fields only. */
    if (settings->has_focus_distance &&
        !(settings->focus_distance >= 0.0f))
        return LP_INVALID_ARGUMENT;
    if (settings->has_coc_scale && !(settings->coc_scale >= 0.0f))
        return LP_INVALID_ARGUMENT;
    if (settings->has_max_aperture_diameter &&
        !(settings->max_aperture_diameter > 0.0f))
        return LP_INVALID_ARGUMENT;
    if (settings->has_ring_count && !(settings->ring_count > 0))
        return LP_INVALID_ARGUMENT;
    if (settings->has_max_coc && !(settings->max_coc >= 0.0f))
        return LP_INVALID_ARGUMENT;
    if (settings->has_ghost_count && !(settings->ghost_count >= 0))
        return LP_INVALID_ARGUMENT;
    if (settings->has_ghost_spacing &&
        !(settings->ghost_spacing >= 0.0f))
        return LP_INVALID_ARGUMENT;
    if (settings->has_halo_thickness &&
        !(settings->halo_thickness >= 0.0f))
        return LP_INVALID_ARGUMENT;
    if (settings->has_halo_radius &&
        !(settings->halo_radius >= 0.0f))
        return LP_INVALID_ARGUMENT;
    if (settings->has_halo_threshold &&
        !(settings->halo_threshold >= 0.0f &&
          settings->halo_threshold <= 1.0f))
        return LP_INVALID_ARGUMENT;
    if (settings->has_chromatic_aberration &&
        !(settings->chromatic_aberration >= 0.0f))
        return LP_INVALID_ARGUMENT;
    if (settings->has_mid_point &&
        !(settings->mid_point >= 0.0f && settings->mid_point <= 1.0f))
        return LP_INVALID_ARGUMENT;
    if (settings->has_roundness &&
        !(settings->roundness >= -1.0f && settings->roundness <= 1.0f))
        return LP_INVALID_ARGUMENT;
    if (settings->has_feather &&
        !(settings->feather >= 0.0f && settings->feather <= 1.0f))
        return LP_INVALID_ARGUMENT;
    if (settings->has_motion_blur_strength &&
        !(settings->motion_blur_strength >= 0.0f &&
          settings->motion_blur_strength <= 1.0f))
        return LP_INVALID_ARGUMENT;
    if (settings->has_shadow_far && !(settings->shadow_far > 0.0f))
        return LP_INVALID_ARGUMENT;
    if (settings->has_cascade_splits) {
        const float* s = settings->cascade_splits;
        if (!(s[0] > 0.0f && s[0] < 1.0f &&
              s[1] > 0.0f && s[1] < 1.0f &&
              s[2] > 0.0f && s[2] < 1.0f &&
              s[0] < s[1] && s[1] < s[2]))
            return LP_INVALID_ARGUMENT;
    }
    return LP_OK;
}

LpStatus lp_poser_start_posing(const char* subject_id) {
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is posed */
}

LpStatus lp_poser_stop_posing(const char* subject_id) {
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is posed */
}

int lp_poser_is_posing(const char* subject_id) {
    if (poser_is_empty_id(subject_id)) return -1;
    return -1; /* no session: unknown */
}

LpStatus lp_poser_set_bone_override(const char* subject_id,
                                    const LpPoserBone* bone) {
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    if (bone == nullptr) return LP_INVALID_ARGUMENT;
    if (bone->name[0] == '\0') return LP_INVALID_ARGUMENT;
    /* The core refuses unknown joint names; the stub knows no
     * bone table, so it cannot accept any name honestly. */
    return LP_NOT_LINKED; /* no session: no override is set */
}

LpStatus lp_poser_clear_bone_override(const char* subject_id,
                                      const char* joint_name) {
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    if (joint_name == nullptr || joint_name[0] == '\0')
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: no override is cleared */
}

LpStatus lp_poser_clear_all_bone_overrides(const char* subject_id) {
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is cleared */
}

LpStatus lp_poser_mirror(const char* subject_id,
                         const char* from_joint,
                         const char* to_joint) {
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    if (from_joint == nullptr || from_joint[0] == '\0' ||
        to_joint == nullptr || to_joint[0] == '\0')
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is mirrored */
}

LpStatus lp_poser_clone(const char* subject_id,
                        const char* from_joint,
                        const char* to_joint) {
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    if (from_joint == nullptr || from_joint[0] == '\0' ||
        to_joint == nullptr || to_joint[0] == '\0')
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is cloned */
}

LpStatus lp_poser_swap(const char* subject_id,
                       const char* a_joint,
                       const char* b_joint) {
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    if (a_joint == nullptr || a_joint[0] == '\0' ||
        b_joint == nullptr || b_joint[0] == '\0')
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is swapped */
}

LpStatus lp_poser_undo(const char* subject_id) {
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing to undo */
}

LpStatus lp_poser_redo(const char* subject_id) {
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing to redo */
}

LpStatus lp_poser_t_pose(const char* subject_id) {
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: no T-pose */
}

LpStatus lp_poser_capture_motion_states(const char* subject_id) {
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is captured */
}

LpStatus lp_poser_motion_states_json(const char* subject_id,
                                     char* out, size_t out_len) {
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    /* Echo the defined empty form — no motion states captured. */
    static const char* kEmptyStates = "[]";
    if (std::strlen(kEmptyStates) + 1 > out_len)
        return LP_INVALID_ARGUMENT;
    std::strcpy(out, kEmptyStates);
    return LP_NOT_LINKED; /* no session: no live states */
}

LpStatus lp_poser_save_pose_text(const char* subject_id,
                                 char* out, size_t out_len) {
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    /* The LLSD-XML of Poser.savePose with no overrides and no
     * motion states — Llsd.toXml over the record map in
     * insertion order (format / version / delta_save / joints /
     * motion_states); <boolean>1</boolean> for true; empty
     * arrays as <array></array>. */
    static const char* kEmptyPoseText =
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?><llsd><map>"
        "<key>format</key><string>linkpoint-pose</string>"
        "<key>version</key><integer>1</integer>"
        "<key>delta_save</key><boolean>1</boolean>"
        "<key>joints</key><array></array>"
        "<key>motion_states</key><array></array>"
        "</map></llsd>";
    if (std::strlen(kEmptyPoseText) + 1 > out_len)
        return LP_INVALID_ARGUMENT;
    std::strcpy(out, kEmptyPoseText);
    return LP_NOT_LINKED; /* no session: no live pose */
}

LpStatus lp_poser_load_pose_text(const char* subject_id,
                                 const char* text) {
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    if (text == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is loaded */
}

LpStatus lp_poser_start_pose_animations(const char* subject_id) {
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing starts */
}

LpStatus lp_poser_set_legacy_animation(const char* id) {
    (void)id; /* NULL / empty clears the pose; either way no session. */
    return LP_NOT_LINKED; /* no session: no pose animation */
}

LpStatus lp_poser_legacy_animation(char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    /* Echo the empty form — no legacy pose animation started. */
    out[0] = '\0';
    return LP_NOT_LINKED; /* no session: no live pose */
}

LpStatus lp_poser_save_preset(const char* name,
                              const char* subject_id) {
    if (name == nullptr || name[0] == '\0')
        return LP_INVALID_ARGUMENT;
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: no preset is saved */
}

LpStatus lp_poser_load_preset(const char* name,
                              const char* subject_id) {
    if (name == nullptr || name[0] == '\0')
        return LP_INVALID_ARGUMENT;
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: no preset is loaded */
}

LpStatus lp_poser_delete_preset(const char* name) {
    if (name == nullptr || name[0] == '\0')
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: no preset is deleted */
}

LpStatus lp_poser_presets(char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    /* Echo the defined empty form — no presets in session. */
    static const char* kEmptyPresets = "[]";
    if (std::strlen(kEmptyPresets) + 1 > out_len)
        return LP_INVALID_ARGUMENT;
    std::strcpy(out, kEmptyPresets);
    return LP_NOT_LINKED; /* no session: no live presets */
}

LpStatus lp_poser_pose(const char* subject_id, double now,
                       char* out, size_t out_len) {
    (void)now; /* the stub has no player clock */
    if (poser_is_empty_id(subject_id)) return LP_INVALID_ARGUMENT;
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    /* Echo the defined empty form — no subject is posed. */
    static const char* kEmptyPose = "{}";
    if (std::strlen(kEmptyPose) + 1 > out_len)
        return LP_INVALID_ARGUMENT;
    std::strcpy(out, kEmptyPose);
    return LP_NOT_LINKED; /* no session: no live pose */
}

LpStatus lp_photo_tools_get(LpPhotoTools* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* Echo PhotoSettings.DEFAULT — everything off / unset. */
    lp_photo_tools_defaults(out);
    return LP_NOT_LINKED; /* no session: no live settings */
}

LpStatus lp_photo_tools_set(const LpPhotoTools* settings) {
    if (settings == nullptr) return LP_INVALID_ARGUMENT;
    if (lp_photo_tools_validate(settings) != LP_OK)
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is applied */
}

/* ---- Cross-device chat history (U-54) — stub. --------------------- */
/* Every session call fails honestly. The pure helpers are computed
 * for real (conversation id, persisted-dialog set, CSV quoting,
 * archive name, header, row serialisation); the text getters echo
 * the defined empty form — the archive header line only (no rows
 * held, no live lines) — and the latest-key getter echoes the
 * empty string (the zero key formats as ""). A caller that
 * ignores the return code gets an empty history, never a live
 * one. The created_at shape check below matches the core's
 * normalizeCreatedAt (full calendar validity incl. leap years;
 * fractions and offsets are NOT accepted here — the core
 * normalizes those to the second-precision UTC form, and this
 * helper only ever sees the already-normalized form). */

static bool chat_history_is_canonical_uuid(const char* s) {
    if (s == nullptr) return false;
    if (std::strlen(s) != 36) return false;
    for (int i = 0; i < 36; i++) {
        char c = s[i];
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (c != '-') return false;
        } else if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) {
            return false; /* lowercase hex only — canonical form */
        }
    }
    return true;
}

/* The viewer's quoteCsv: quote only when the value contains `,`
 * `"` CR or LF, doubling embedded quotes. */
static void chat_history_csv_quote_into(const char* value,
                                        std::string& out) {
    bool needs = false;
    for (const char* p = value; *p != '\0'; p++) {
        if (*p == ',' || *p == '"' || *p == '\r' || *p == '\n') {
            needs = true;
            break;
        }
    }
    if (!needs) {
        out += value;
        return;
    }
    out += '"';
    for (const char* p = value; *p != '\0'; p++) {
        out += *p;
        if (*p == '"') out += '"';
    }
    out += '"';
}

static bool chat_history_created_at_is_normalized(const char* s) {
    if (s == nullptr) return false;
    if (std::strlen(s) != 20) return false; /* YYYY-MM-DDTHH:MM:SSZ */
    if (s[4] != '-' || s[7] != '-' || s[10] != 'T' || s[13] != ':' ||
        s[16] != ':' || s[19] != 'Z')
        return false;
    for (int i = 0; i < 20; i++) {
        if (i == 4 || i == 7 || i == 10 || i == 13 || i == 16 || i == 19)
            continue;
        if (s[i] < '0' || s[i] > '9') return false;
    }
    int year = (s[0] - '0') * 1000 + (s[1] - '0') * 100 +
               (s[2] - '0') * 10 + (s[3] - '0');
    int month = (s[5] - '0') * 10 + (s[6] - '0');
    int day = (s[8] - '0') * 10 + (s[9] - '0');
    int hour = (s[11] - '0') * 10 + (s[12] - '0');
    int minute = (s[14] - '0') * 10 + (s[15] - '0');
    int second = (s[17] - '0') * 10 + (s[18] - '0');
    if (year == 0 || month < 1 || month > 12 || day < 1) return false;
    static const int kDaysInMonth[] = {31, 28, 31, 30, 31, 30,
                                       31, 31, 30, 31, 30, 31};
    int days = kDaysInMonth[month - 1];
    bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    if (month == 2 && leap) days = 29;
    if (day > days) return false;
    if (hour > 23 || minute > 59 || second > 59) return false;
    return true;
}

/* Fill `out` with the archive header line; LP_OK, or
 * LP_INVALID_ARGUMENT when the buffer cannot hold it. */
static LpStatus chat_history_fill_header(char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    static const char* kHeader = LP_CHAT_HISTORY_CSV_HEADER;
    if (std::strlen(kHeader) + 1 > out_len) return LP_INVALID_ARGUMENT;
    std::strcpy(out, kHeader);
    return LP_OK;
}

LpStatus lp_chat_history_conversation_id(const char* agent_id,
                                         const char* resident_id,
                                         char* out, size_t out_len) {
    if (!chat_history_is_canonical_uuid(agent_id) ||
        !chat_history_is_canonical_uuid(resident_id))
        return LP_INVALID_ARGUMENT;
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    /* 36 + 1 + 36 + NUL = 74 bytes. */
    if (out_len < 74) return LP_INVALID_ARGUMENT;
    const char* first = agent_id;
    const char* second = resident_id;
    if (std::strcmp(agent_id, resident_id) > 0) {
        first = resident_id;
        second = agent_id;
    }
    std::strcpy(out, first);
    out[36] = '_';
    std::strcpy(out + 37, second);
    return LP_OK;
}

int lp_chat_history_is_persisted_dialog(int32_t dialog) {
    switch (dialog) {
        case LP_CHAT_HISTORY_DIALOG_MESSAGE_FROM_AGENT:
        case LP_CHAT_HISTORY_DIALOG_GROUP_INVITATION:
        case LP_CHAT_HISTORY_DIALOG_INVENTORY_OFFERED:
        case LP_CHAT_HISTORY_DIALOG_BUSY_AUTO_RESPONSE:
        case LP_CHAT_HISTORY_DIALOG_REQUEST_TELEPORT:
        case LP_CHAT_HISTORY_DIALOG_REQUEST_LURE:
        case LP_CHAT_HISTORY_DIALOG_FRIENDSHIP_OFFERED:
            return 1;
        default:
            return 0;
    }
}

LpStatus lp_chat_history_csv_quote(const char* value,
                                   char* out, size_t out_len) {
    if (value == nullptr) return LP_INVALID_ARGUMENT;
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    std::string quoted;
    chat_history_csv_quote_into(value, quoted);
    if (quoted.size() + 1 > out_len) return LP_INVALID_ARGUMENT;
    std::strcpy(out, quoted.c_str());
    return LP_OK;
}

LpStatus lp_chat_history_archive_name(const char* resident_id,
                                      char* out, size_t out_len) {
    if (!chat_history_is_canonical_uuid(resident_id))
        return LP_INVALID_ARGUMENT;
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    /* "chat_service_" (13) + 36 + ".csv" (4) + NUL = 54 bytes. */
    if (out_len < 54) return LP_INVALID_ARGUMENT;
    std::strcpy(out, "chat_service_");
    std::strcat(out, resident_id);
    std::strcat(out, ".csv");
    return LP_OK;
}

LpStatus lp_chat_history_csv_header(char* out, size_t out_len) {
    return chat_history_fill_header(out, out_len);
}

LpStatus lp_chat_history_row_to_csv(const LpChatHistoryRow* row,
                                    char* out, size_t out_len) {
    if (row == nullptr) return LP_INVALID_ARGUMENT;
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    /* conversation_id shape: 73 chars, underscore at 36, both
     * halves canonical UUIDs. */
    if (std::strlen(row->conversation_id) != 73 ||
        row->conversation_id[36] != '_')
        return LP_INVALID_ARGUMENT;
    char first_half[37];
    char second_half[37];
    std::strncpy(first_half, row->conversation_id, 36);
    first_half[36] = '\0';
    std::strncpy(second_half, row->conversation_id + 37, 36);
    second_half[36] = '\0';
    if (!chat_history_is_canonical_uuid(first_half) ||
        !chat_history_is_canonical_uuid(second_half))
        return LP_INVALID_ARGUMENT;
    if (!chat_history_is_canonical_uuid(row->msg_id)) return LP_INVALID_ARGUMENT;
    if (!chat_history_is_canonical_uuid(row->from_id)) return LP_INVALID_ARGUMENT;
    if (std::strlen(row->from_name) > 256) return LP_INVALID_ARGUMENT;
    if (std::strlen(row->message) > 1024) return LP_INVALID_ARGUMENT;
    if (!lp_chat_history_is_persisted_dialog(row->dialog))
        return LP_INVALID_ARGUMENT;
    if (!chat_history_created_at_is_normalized(row->created_at))
        return LP_INVALID_ARGUMENT;
    std::string line;
    chat_history_csv_quote_into(row->conversation_id, line);
    line += ',';
    chat_history_csv_quote_into(row->msg_id, line);
    line += ',';
    chat_history_csv_quote_into(row->from_id, line);
    line += ',';
    chat_history_csv_quote_into(row->from_name, line);
    line += ',';
    chat_history_csv_quote_into(row->message, line);
    line += ',';
    line += std::to_string(row->dialog);
    line += ',';
    chat_history_csv_quote_into(row->created_at, line);
    if (line.size() + 1 > out_len) return LP_INVALID_ARGUMENT;
    std::strcpy(out, line.c_str());
    return LP_OK;
}

LpStatus lp_chat_history_request(const char* resident_id) {
    if (!chat_history_is_canonical_uuid(resident_id))
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is fetched */
}

LpStatus lp_chat_history_entries(const char* resident_id, int32_t limit,
                                 char* out, size_t out_len) {
    if (!chat_history_is_canonical_uuid(resident_id))
        return LP_INVALID_ARGUMENT;
    if (limit < 0) return LP_INVALID_ARGUMENT;
    if (chat_history_fill_header(out, out_len) != LP_OK)
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: no rows held, no live lines */
}

LpStatus lp_chat_history_rows(const char* resident_id,
                              char* out, size_t out_len) {
    if (!chat_history_is_canonical_uuid(resident_id))
        return LP_INVALID_ARGUMENT;
    if (chat_history_fill_header(out, out_len) != LP_OK)
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: no rows held */
}

int lp_chat_history_needs_sync(const char* resident_id) {
    if (!chat_history_is_canonical_uuid(resident_id)) return -1;
    return -1; /* base not linked: no advertised token is known */
}

LpStatus lp_chat_history_latest_key(const char* resident_id,
                                    char* out, size_t out_len) {
    if (!chat_history_is_canonical_uuid(resident_id))
        return LP_INVALID_ARGUMENT;
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    /* The zero key formats as the empty string. */
    out[0] = '\0';
    return LP_NOT_LINKED; /* no session: no service key is known */
}

LpStatus lp_chat_history_set_consent(int32_t consent) {
    if (consent != 0 && consent != 1) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is gated */
}

int lp_chat_history_consent(void) {
    return -1; /* base not linked: no live flag to read */
}

LpStatus lp_chat_history_set_suppressed(int32_t suppressed) {
    if (suppressed != 0 && suppressed != 1) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is suppressed */
}

LpStatus lp_chat_history_set_cutoff(uint64_t ticks) {
    (void)ticks; /* 0 = no cutoff; any value is accepted */
    return LP_NOT_LINKED; /* no session: no cutoff is stored */
}

LpStatus lp_chat_history_apply_csv(const char* resident_id,
                                   const char* csv_text) {
    if (!chat_history_is_canonical_uuid(resident_id))
        return LP_INVALID_ARGUMENT;
    if (csv_text == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is loaded */
}

LpStatus lp_chat_history_archive_text(const char* resident_id,
                                      char* out, size_t out_len) {
    if (!chat_history_is_canonical_uuid(resident_id))
        return LP_INVALID_ARGUMENT;
    if (chat_history_fill_header(out, out_len) != LP_OK)
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: no rows held */
}

/* ---- Game controller / joystick support (U-55) — stub. ------------- */
/* Every session call fails honestly (LP_NOT_LINKED; the int getters
 * return -1). The nine pure helpers are computed for real from the
 * core's own values (calibration, trigger fan-out/merge, semantic
 * slot counts, mode wire values, run hysteresis, the verbatim
 * default mode mappings); the state getters fill the defined empty
 * form — mode AVATAR, all zeros — and still return LP_NOT_LINKED,
 * so a caller that ignores the return code gets an empty state,
 * never a live one. The three SHELL-LOCAL rumble functions are
 * implemented here only so the harness link-checks: with no
 * gamepad device in this VM they return LP_NOT_LINKED, and the
 * toggles getter echoes the shell default (all OFF, opt-in).
 * The default-mapping tables below are verbatim from
 * LLGameControllerManager::buildDefaultModeMappings
 * (llgamecontrol.cpp:713-885) via core/input/GameControl.kt
 * defaultGameControlMappings(); action labels are the viewer's
 * exact strings. Captive reuses Avatar's mapping. */

static bool game_control_is_canonical_uuid(const char* s) {
    if (s == nullptr) return false;
    if (std::strlen(s) != 36) return false;
    for (int i = 0; i < 36; i++) {
        char c = s[i];
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (c != '-') return false;
        } else if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) {
            return false; /* lowercase hex only — canonical form */
        }
    }
    return true;
}

/* Axis binding kind: 0 = None, 1..6 = canonical axis (index + 1),
 * 7 = Triggers. button: canonical button bit, or -1 when the
 * default mapping leaves the action unbound. */
struct GameControlDefaultBinding {
    int32_t mode; /* LpGameControlMode value; CAPTIVE shares Avatar's rows */
    const char* label;
    int32_t axis_kind;
    int32_t button;
    int32_t invert; /* 0/1 */
};

/* Avatar (and Captive) rows. */
static const GameControlDefaultBinding kGameControlAvatar[] = {
    {0, "Strafe left/right", 1, -1, 1},
    {0, "Advance forward/back", 2, -1, 1},
    {0, "Turn left/right", 3, -1, 1},
    {0, "Look up/down", 4, -1, 0},
    {0, "Fly up/down", 7, -1, 0},
    {0, "Zoom +/-", 0, -1, 0},
    {0, "Scroll +/-", 0, -1, 0},
    {0, "Jump", 0, 0, 0},
    {0, "Crouch", 0, 1, 0},
    {0, "Toggle sit", 0, 2, 0},
    {0, "Toggle mouse cursor", 0, 4, 0},
    {0, "Toggle speak", 0, 5, 0},
    {0, "Toggle mouselook", 0, 6, 0},
    {0, "Toggle flycam", 0, 8, 0},
    {0, "Advance forward", 0, 11, 0},
    {0, "Advance back", 0, 12, 0},
    {0, "Strafe left", 0, 13, 0},
    {0, "Strafe right", 0, 14, 0},
    {0, "Scroll +", 0, -1, 0},
    {0, "Scroll -", 0, -1, 0},
};
/* Mouselook: Avatar's rows + mouse clicks on the shoulders + ESC. */
static const GameControlDefaultBinding kGameControlMouselook[] = {
    {1, "Strafe left/right", 1, -1, 1},
    {1, "Advance forward/back", 2, -1, 1},
    {1, "Turn left/right", 3, -1, 1},
    {1, "Look up/down", 4, -1, 0},
    {1, "Fly up/down", 7, -1, 0},
    {1, "Zoom +/-", 0, -1, 0},
    {1, "Scroll +/-", 0, -1, 0},
    {1, "Jump", 0, 0, 0},
    {1, "Crouch", 0, 1, 0},
    {1, "Toggle sit", 0, 2, 0},
    {1, "Toggle mouse cursor", 0, 4, 0},
    {1, "Toggle speak", 0, 5, 0},
    {1, "Toggle mouselook", 0, 6, 0},
    {1, "Toggle flycam", 0, 8, 0},
    {1, "Advance forward", 0, 11, 0},
    {1, "Advance back", 0, 12, 0},
    {1, "Strafe left", 0, 13, 0},
    {1, "Strafe right", 0, 14, 0},
    {1, "Scroll +", 0, -1, 0},
    {1, "Scroll -", 0, -1, 0},
    {1, "Mouse click left", 0, 9, 0},
    {1, "Mouse click right", 0, 10, 0},
    {1, "ESC", 0, -1, 0},
};
/* Cursor: left stick drives the cursor; buttons are Mouselook's. */
static const GameControlDefaultBinding kGameControlCursor[] = {
    {4, "Mouse left/right", 1, -1, 1},
    {4, "Mouse up/down", 2, -1, 1},
    {4, "Turn left/right", 3, -1, 1},
    {4, "Look up/down", 4, -1, 0},
    {4, "Fly up/down", 7, -1, 0},
    {4, "Jump", 0, 0, 0},
    {4, "Crouch", 0, 1, 0},
    {4, "Toggle sit", 0, 2, 0},
    {4, "Toggle mouse cursor", 0, 4, 0},
    {4, "Toggle speak", 0, 5, 0},
    {4, "Toggle mouselook", 0, 6, 0},
    {4, "Toggle flycam", 0, 8, 0},
    {4, "Advance forward", 0, 11, 0},
    {4, "Advance back", 0, 12, 0},
    {4, "Strafe left", 0, 13, 0},
    {4, "Strafe right", 0, 14, 0},
    {4, "Scroll +", 0, -1, 0},
    {4, "Scroll -", 0, -1, 0},
    {4, "Mouse click left", 0, 9, 0},
    {4, "Mouse click right", 0, 10, 0},
    {4, "ESC", 0, -1, 0},
};
/* Flycam. */
static const GameControlDefaultBinding kGameControlFlycam[] = {
    {2, "Truck left/right", 1, -1, 1},
    {2, "Dolly forward/back", 2, -1, 1},
    {2, "Pan left/right", 3, -1, 1},
    {2, "Tilt up/down", 4, -1, 0},
    {2, "Boom up/down", 7, -1, 0},
    {2, "Roll CCW/CW", 0, -1, 0},
    {2, "Zoom out", 0, 0, 0},
    {2, "Zoom in", 0, 3, 0},
    {2, "Toggle mouse cursor", 0, 4, 0},
    {2, "Toggle flycam", 0, 8, 0},
    {2, "Unroll", 0, -1, 0},
    {2, "Roll CCW", 0, -1, 0},
    {2, "Roll CW", 0, -1, 0},
    {2, "Orbit", 0, 10, 0},
    {2, "ESC", 0, -1, 0},
};

static const GameControlDefaultBinding* game_control_default_lookup(
    int32_t mode, const char* label) {
    if (label == nullptr) return nullptr;
    /* Captive (3) reuses Avatar's mapping. */
    int32_t table_mode = (mode == 3) ? 0 : mode;
    const GameControlDefaultBinding* table = nullptr;
    size_t count = 0;
    switch (table_mode) {
        case 0:
            table = kGameControlAvatar;
            count = sizeof(kGameControlAvatar) /
                    sizeof(kGameControlAvatar[0]);
            break;
        case 1:
            table = kGameControlMouselook;
            count = sizeof(kGameControlMouselook) /
                    sizeof(kGameControlMouselook[0]);
            break;
        case 2:
            table = kGameControlFlycam;
            count = sizeof(kGameControlFlycam) /
                    sizeof(kGameControlFlycam[0]);
            break;
        case 4:
            table = kGameControlCursor;
            count = sizeof(kGameControlCursor) /
                    sizeof(kGameControlCursor[0]);
            break;
        default:
            return nullptr;
    }
    for (size_t i = 0; i < count; i++) {
        if (std::strcmp(table[i].label, label) == 0) return &table[i];
    }
    return nullptr;
}

int32_t lp_game_control_calibrate(
    const LpGameControlAxisOptions* options, int32_t raw) {
    if (options == nullptr) return 0;
    if (options->dead_zone < 0 ||
        options->dead_zone > LP_GAME_CONTROL_MAX_DEAD_ZONE)
        return 0;
    if (options->offset < -LP_GAME_CONTROL_MAX_AXIS_OFFSET ||
        options->offset > LP_GAME_CONTROL_MAX_AXIS_OFFSET)
        return 0;
    long v = ((long)raw + options->offset) * options->multiplier;
    if (v > LP_GAME_CONTROL_MAX_AXIS_VALUE)
        v = LP_GAME_CONTROL_MAX_AXIS_VALUE;
    if (v < LP_GAME_CONTROL_MIN_AXIS_VALUE)
        v = LP_GAME_CONTROL_MIN_AXIS_VALUE;
    if (v < 0 ? -v < options->dead_zone : v < options->dead_zone)
        return 0;
    return (int32_t)v;
}

LpStatus lp_game_control_fan_out_trigger_pair(
    int32_t value, int32_t* left_trigger, int32_t* right_trigger) {
    if (left_trigger == nullptr || right_trigger == nullptr)
        return LP_INVALID_ARGUMENT;
    if (value < 0) {
        *left_trigger = (-value > LP_GAME_CONTROL_MAX_AXIS_VALUE)
                            ? LP_GAME_CONTROL_MAX_AXIS_VALUE
                            : -value;
        *right_trigger = 0;
    } else {
        *left_trigger = 0;
        *right_trigger = (value > LP_GAME_CONTROL_MAX_AXIS_VALUE)
                             ? LP_GAME_CONTROL_MAX_AXIS_VALUE
                             : value;
    }
    return LP_OK;
}

int32_t lp_game_control_merge_triggers(int32_t left_trigger,
                                       int32_t right_trigger) {
    int32_t v = right_trigger - left_trigger;
    if (v > LP_GAME_CONTROL_MAX_AXIS_VALUE)
        v = LP_GAME_CONTROL_MAX_AXIS_VALUE;
    if (v < LP_GAME_CONTROL_MIN_AXIS_VALUE)
        v = LP_GAME_CONTROL_MIN_AXIS_VALUE;
    return v;
}

int32_t lp_game_control_num_semantic_axes(int32_t mode) {
    switch (mode) {
        case 0: case 1: case 3: return 5;
        case 2: return 7;
        case 4: return 6;
        case -1: return 0;
        default: return -1;
    }
}

int32_t lp_game_control_mode_wire(int32_t mode) {
    switch (mode) {
        case 0: return 0;
        case 1: return 1;
        case 2: return 2;
        case 3: return 3;
        case 4: return 4;
        default: return -1;
    }
}

int32_t lp_game_control_run_update(int32_t running,
                                   int32_t movement_magnitude) {
    /* 0.9 engage / 0.7 release over MAX_AXIS_VALUE 32767:
     * engage past 29490 (0.9 * 32767 = 29490.3), release
     * below 22937 (0.7 * 32767 = 22936.9). The core compares
     * fractions (float), so the boundary is the float
     * comparison, not an integer cut — the stub uses the
     * same float comparison. */
    float fraction = (float)movement_magnitude /
                     (float)LP_GAME_CONTROL_MAX_AXIS_VALUE;
    if (fraction > LP_GAME_CONTROL_RUN_ENGAGE_FRACTION) return 1;
    if (fraction < LP_GAME_CONTROL_RUN_RELEASE_FRACTION) return 0;
    return running ? 1 : 0;
}

int32_t lp_game_control_default_axis(int32_t mode,
                                     const char* label) {
    const GameControlDefaultBinding* b =
        game_control_default_lookup(mode, label);
    if (b == nullptr) return -1;
    return b->axis_kind;
}

int32_t lp_game_control_default_button(int32_t mode,
                                       const char* label) {
    const GameControlDefaultBinding* b =
        game_control_default_lookup(mode, label);
    if (b == nullptr) return -1;
    return b->button;
}

int32_t lp_game_control_default_invert(int32_t mode,
                                       const char* label) {
    const GameControlDefaultBinding* b =
        game_control_default_lookup(mode, label);
    if (b == nullptr) return -1;
    return b->invert;
}

LpStatus lp_game_control_feed_input(const float* axes,
                                    uint32_t buttons) {
    (void)buttons; /* no engine: the axes are never read */
    if (axes == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is fed */
}

LpStatus lp_game_control_feed_keyboard(uint64_t action_flags,
                                       int32_t is_running) {
    (void)action_flags;
    if (is_running != 0 && is_running != 1)
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is fed */
}

LpStatus lp_game_control_set_mode(int32_t mode) {
    if (mode < -1 || mode > 4) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: no mode is set */
}

int32_t lp_game_control_mode(void) {
    return -1; /* base not linked: no live mode to read */
}

int32_t lp_game_control_enabled(void) {
    return -1; /* base not linked: no live gate to read */
}

LpStatus lp_game_control_set_cursor_position(
    int32_t pixel_x, int32_t pixel_y, int32_t rect_width,
    int32_t rect_height) {
    (void)pixel_x; (void)pixel_y;
    if (rect_width < 0 || rect_height < 0)
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: no cursor is fed */
}

LpStatus lp_game_control_set_cursor_buttons(int32_t left_down,
                                            int32_t right_down) {
    if ((left_down != 0 && left_down != 1) ||
        (right_down != 0 && right_down != 1))
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: no buttons are fed */
}

LpStatus lp_game_control_sit_on_ground(void) {
    return LP_NOT_LINKED; /* no session: no AgentUpdate sent */
}

LpStatus lp_game_control_stand_up(void) {
    return LP_NOT_LINKED; /* no session: no AgentUpdate sent */
}

LpStatus lp_game_control_request_sit_on_object(
    const char* target_id, const float* offset_xyz) {
    (void)offset_xyz; /* NULL = 0, 0, 0; any values are accepted */
    if (!game_control_is_canonical_uuid(target_id))
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: no AgentRequestSit sent */
}

LpStatus lp_game_control_server_state(
    LpGameControlServerState* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* The defined empty form: mode AVATAR, all zeros. */
    out->mode = LP_GAME_CONTROL_MODE_AVATAR;
    for (int i = 0; i < LP_GAME_CONTROL_AXIS_COUNT; i++)
        out->axes[i] = 0;
    out->buttons = 0;
    for (int i = 0; i < 7; i++) out->semantic_axes[i] = 0;
    out->semantic_buttons = 0;
    return LP_NOT_LINKED; /* no session: no live state held */
}

LpStatus lp_game_control_actions(LpGameControlActions* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* The defined empty form: all zeros. */
    out->control_flags = 0;
    out->is_running = 0;
    out->yaw_amplitude = 0.0f;
    out->pitch_amplitude = 0.0f;
    out->mouse_dx = 0.0f;
    out->mouse_dy = 0.0f;
    out->zoom_amplitude = 0.0f;
    out->scroll_amplitude = 0.0f;
    out->misc_bits = 0;
    out->mouse_button_bits = 0;
    for (int i = 0; i < 7; i++) out->flycam_channels[i] = 0.0f;
    out->flycam_misc_bits = 0;
    out->flycam_orbit = 0;
    return LP_NOT_LINKED; /* no session: no live actions held */
}

LpStatus lp_game_control_set_server_frame_rate(float fps) {
    if (fps != fps) return LP_INVALID_ARGUMENT; /* NaN */
    (void)fps; /* <= 0 restores the 45 Hz default in the core */
    return LP_NOT_LINKED; /* no session: no rate is set */
}

LpStatus lp_game_control_set_send_to_server(int32_t enabled) {
    if (enabled != 0 && enabled != 1) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing is gated */
}

int32_t lp_game_control_send_to_server(void) {
    return -1; /* base not linked: no live flag to read */
}

LpStatus lp_game_control_clear(void) {
    return LP_NOT_LINKED; /* no session: no engine state held */
}

int32_t lp_game_control_next_packet(void) {
    return -1; /* base not linked: no engine sequence to read */
}

/* ---- Rumble (Games extension) — SHELL-LOCAL stub. ------------- */
/* These are NOT base symbols: the shell's gamepad adapter
 * implements them against the device. This stub exists only
 * so the harness link-checks; with no gamepad device in this
 * VM every trigger returns LP_NOT_LINKED, and the toggles
 * getter echoes the shell default (all OFF, opt-in). */

LpStatus lp_game_control_rumble_trigger(int32_t action) {
    if (action < 0 || action > 2) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no gamepad device present */
}

LpStatus lp_game_control_rumble_set_toggles(
    const LpGameControlRumbleSettings* settings) {
    if (settings == nullptr) return LP_INVALID_ARGUMENT;
    if ((settings->teleport != 0 && settings->teleport != 1) ||
        (settings->im_arrival != 0 && settings->im_arrival != 1) ||
        (settings->collision != 0 && settings->collision != 1))
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no gamepad device present */
}

LpStatus lp_game_control_rumble_toggles(
    LpGameControlRumbleSettings* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* The shell default: all OFF (opt-in). */
    out->teleport = 0;
    out->im_arrival = 0;
    out->collision = 0;
    return LP_NOT_LINKED; /* no gamepad device present */
}

/* ---- Simplified / onboarding mode (U-56) — stub ---------------- */
/* PURE functions (ViewerMode.parse / storedName / defaults /
 * ViewerModeState.fresh / serialize / parse) compute FOR REAL
 * here — they are pure Kotlin logic with no session behind
 * them, and the harness checks them against the base's own
 * ViewerModeTest vectors. The session verbs fail honestly
 * with LP_NOT_LINKED (no .so, no session); getters fill the
 * viewer defaults (fresh install: Simplified, first run
 * pending, far 64 m; first_login unknown), never the caller's
 * set values. Trim/lowercase are ASCII-only (std::tolower /
 * std::isspace); the core's trim()/lowercase() are
 * Unicode-aware — vectors are ASCII, and the difference is
 * recorded here, not hidden. */

static std::string u56_trim(const std::string& s) {
    size_t first = 0;
    while (first < s.size() &&
           std::isspace(static_cast<unsigned char>(s[first])))
        first++;
    size_t last = s.size();
    while (last > first &&
           std::isspace(static_cast<unsigned char>(s[last - 1])))
        last--;
    return s.substr(first, last - first);
}

static std::string u56_lower_ascii(const std::string& s) {
    std::string out = s;
    for (size_t i = 0; i < out.size(); i++)
        out[i] = static_cast<char>(
            std::tolower(static_cast<unsigned char>(out[i])));
    return out;
}

LpViewerMode lp_viewer_mode_parse(const char* value) {
    if (value == nullptr) return LP_VIEWER_MODE_EXTENDED;
    /* Fail OPEN to Extended (D56.2): only "simplified"
     * (case-insensitive, trimmed) selects Simplified. */
    if (u56_lower_ascii(u56_trim(std::string(value))) == "simplified")
        return LP_VIEWER_MODE_SIMPLIFIED;
    return LP_VIEWER_MODE_EXTENDED;
}

const char* lp_viewer_mode_name(LpViewerMode mode) {
    switch (mode) {
        case LP_VIEWER_MODE_SIMPLIFIED: return "simplified";
        case LP_VIEWER_MODE_EXTENDED: return "extended";
        default: return "extended"; /* unknown mode names Extended */
    }
}

int lp_viewer_mode_defaults(LpViewerMode mode, LpModeDefaults* out) {
    if (out == nullptr) return 1;
    switch (mode) {
        case LP_VIEWER_MODE_SIMPLIFIED:
            out->draw_distance_meters =
                LP_VIEWER_MODE_SIMPLIFIED_FAR_METERS;
            out->first_person_avatar_visible = 1;
            out->camera_offset_rear_view[0] = -2.0f;
            out->camera_offset_rear_view[1] = 0.0f;
            out->camera_offset_rear_view[2] = -0.4f;
            out->camera_offset_scale = 1.3f;
            return 0;
        case LP_VIEWER_MODE_EXTENDED:
            out->draw_distance_meters =
                LP_VIEWER_MODE_EXTENDED_FAR_METERS;
            out->first_person_avatar_visible = 0;
            out->camera_offset_rear_view[0] = -3.0f;
            out->camera_offset_rear_view[1] = 0.0f;
            out->camera_offset_rear_view[2] = 0.75f;
            out->camera_offset_scale = 1.0f;
            return 0;
        default:
            return 1;
    }
}

int lp_viewer_mode_state_fresh(LpViewerModeState* out) {
    if (out == nullptr) return 1;
    out->mode = LP_VIEWER_MODE_SIMPLIFIED;
    out->first_run = 1;
    return 0;
}

int lp_viewer_mode_serialize(const LpViewerModeState* state,
                             char* out, size_t out_len) {
    if (state == nullptr || out == nullptr) return 1;
    const char* name = lp_viewer_mode_name(state->mode);
    const int needed = std::snprintf(
        nullptr, 0, "%s\nmode=%s\nfirst_run=%s\n",
        LP_VIEWER_MODE_FILE_HEADER, name,
        state->first_run ? "true" : "false");
    if (needed < 0 || static_cast<size_t>(needed) + 1 > out_len)
        return 2;
    std::snprintf(out, out_len, "%s\nmode=%s\nfirst_run=%s\n",
                  LP_VIEWER_MODE_FILE_HEADER, name,
                  state->first_run ? "true" : "false");
    return 0;
}

int lp_viewer_mode_parse_state(const char* text,
                               LpViewerModeState* out) {
    if (out == nullptr) return 1;
    if (text == nullptr) {
        /* No stored preference at all (fresh install) is NOT
         * the same as a corrupt file: it is the fresh default
         * (Simplified, first run pending) — the base's
         * loadViewerMode(null) -> ViewerModeState.fresh(),
         * distinct from parse(text) with no `mode` line, which
         * fails open to Extended below. */
        out->mode = LP_VIEWER_MODE_SIMPLIFIED;
        out->first_run = 1;
        return 0;
    }
    /* Faithful port of ViewerModeState.parse: a missing `mode`
     * line leaves mode null -> Extended; an unparseable
     * `first_run` fails safe to true; blank lines, `#`
     * comments and unknown keys are ignored. */
    LpViewerMode mode = LP_VIEWER_MODE_EXTENDED;
    int have_mode = 0;
    int first_run = 1;
    {
        std::string body(text);
        size_t pos = 0;
        while (pos <= body.size()) {
            size_t eol = body.find('\n', pos);
            if (eol == std::string::npos) eol = body.size();
            std::string line = u56_trim(body.substr(pos, eol - pos));
            pos = eol + 1;
            if (line.empty() || line[0] == '#') continue;
            size_t eq = line.find('=');
            if (eq == std::string::npos) continue;
            std::string key = u56_trim(line.substr(0, eq));
            std::string value = u56_trim(line.substr(eq + 1));
            if (key == "mode") {
                mode = lp_viewer_mode_parse(value.c_str());
                have_mode = 1;
            } else if (key == "first_run") {
                std::string v = u56_lower_ascii(value);
                if (v == "true" || v == "1") first_run = 1;
                else if (v == "false" || v == "0") first_run = 0;
                else first_run = 1; /* unparseable -> safe true */
            }
            if (pos > body.size()) break;
        }
    }
    out->mode = have_mode ? mode : LP_VIEWER_MODE_EXTENDED;
    out->first_run = first_run;
    return 0;
}

LpStatus lp_viewer_mode_get(LpViewerModeState* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* No session: echo the fresh default, never caller values. */
    out->mode = LP_VIEWER_MODE_SIMPLIFIED;
    out->first_run = 1;
    return LP_NOT_LINKED;
}

LpStatus lp_viewer_mode_set(LpViewerMode mode) {
    if (mode != LP_VIEWER_MODE_SIMPLIFIED &&
        mode != LP_VIEWER_MODE_EXTENDED)
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* no session: nothing to flip */
}

LpStatus lp_viewer_mode_load(const char* text) {
    (void)text; /* NULL = fresh default; any text parses — but
                   there is no session to load it into. */
    return LP_NOT_LINKED;
}

LpStatus lp_viewer_mode_text(char* out, size_t out_len) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* No session: echo the fresh-default text. */
    LpViewerModeState fresh;
    lp_viewer_mode_state_fresh(&fresh);
    if (lp_viewer_mode_serialize(&fresh, out, out_len) != 0)
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_viewer_mode_far(float* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* No session: the fresh-install Simplified far. */
    *out = LP_VIEWER_MODE_SIMPLIFIED_FAR_METERS;
    return LP_NOT_LINKED;
}

LpStatus lp_viewer_mode_clear_first_run(void) {
    return LP_NOT_LINKED; /* no session: nothing to clear */
}

int lp_login_first_login(void) {
    return -1; /* unknown: no session, and OpenSim never sends
                  first_login anyway — the parse half rests on
                  the base's LoginTest unit test. */
}

/* ---- Render-others-as / avatar complexity (U-57) — stub --------- */
/* PURE helpers compute for real (they are the base's own pure
 * functions, ported verbatim — see the header); session verbs fail
 * honestly with LP_NOT_LINKED / -1 until the base exports the ABI. */

static int u57_is_complexity_mode(int v) {
    return v == LP_RENDER_COMPLEXITY_LIMIT_BY_COMPLEXITY ||
           v == LP_RENDER_COMPLEXITY_ALWAYS_SHOW_FRIENDS ||
           v == LP_RENDER_COMPLEXITY_ONLY_SHOW_FRIENDS;
}

int lp_render_settings_defaults(LpRenderSettings* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    out->complexity_mode = LP_RENDER_COMPLEXITY_LIMIT_BY_COMPLEXITY;
    out->max_complexity = LP_RENDER_MAX_COMPLEXITY_DISABLED;
    out->max_non_impostors = LP_RENDER_MAX_NON_IMPOSTORS_DEFAULT;
    out->max_art_ms = LP_RENDER_MAX_ART_MS;
    out->friends_only = 0;
    out->lod_factor = LP_RENDER_LOD_FACTOR_DEFAULT;
    out->physics_lod_factor = LP_RENDER_PHYSICS_LOD_FACTOR_DEFAULT;
    out->auto_tune_impostor_by_dist = 0;
    out->auto_tune_impostor_far_away_distance =
        LP_RENDER_AUTO_TUNE_IMPOSTOR_FAR_AWAY_DISTANCE;
    out->allow_self_impostor = 0;
    out->max_attachment_complexity =
        LP_RENDER_MAX_ATTACHMENT_COMPLEXITY_DEFAULT;
    out->auto_mute_surface_area_limit =
        LP_RENDER_AUTO_MUTE_SURFACE_AREA_LIMIT;
    out->show_my_complexity_changes = LP_RENDER_SHOW_MY_COMPLEXITY_CHANGES;
    out->complexity_changes_pop_up_delay = LP_RENDER_COMPLEXITY_POPUP_DELAY;
    out->colorize_jellydolls = 0;
    out->friends_always_full = 1;
    out->nearby_exceptions = 0;
    out->nearby_range_meters = LP_RENDER_NEARBY_RANGE_METERS;
    out->others_mode = LP_RENDER_OTHERS_EVERYONE;
    return 0;
}

static int u57_render_friend(const LpRenderDecisionInputs* in,
                             const LpRenderSettings* s) {
    return in->is_friend && u57_is_complexity_mode(s->complexity_mode) &&
           s->complexity_mode != LP_RENDER_COMPLEXITY_LIMIT_BY_COMPLEXITY;
}

int lp_render_is_too_complex(const LpRenderDecisionInputs* inputs,
                             const LpRenderSettings* settings) {
    if (inputs == nullptr || settings == nullptr) return 0;
    if (inputs->is_self || u57_render_friend(inputs, settings) ||
        inputs->setting == LP_VISUAL_MUTE_ALWAYS_RENDER)
        return 0;
    if (settings->complexity_mode ==
            LP_RENDER_COMPLEXITY_ONLY_SHOW_FRIENDS &&
        !inputs->is_control_avatar)
        return 1;
    return settings->max_complexity > 0 &&
           (inputs->complexity > settings->max_complexity ||
            (settings->auto_mute_surface_area_limit > 0.0f &&
             inputs->attachment_surface_area >
                 settings->auto_mute_surface_area_limit));
}

int lp_render_is_too_slow(const LpRenderDecisionInputs* inputs,
                          const LpRenderSettings* settings) {
    if (inputs == nullptr || settings == nullptr) return 0;
    if (inputs->is_control_avatar) return inputs->too_slow ? 1 : 0;
    if (u57_render_friend(inputs, settings) ||
        inputs->setting == LP_VISUAL_MUTE_ALWAYS_RENDER)
        return 0;
    if (settings->complexity_mode ==
        LP_RENDER_COMPLEXITY_ONLY_SHOW_FRIENDS)
        return 1;
    if (!inputs->is_friend && settings->friends_only) return 1;
    return inputs->too_slow ? 1 : 0;
}

int lp_render_is_visually_muted(const LpRenderDecisionInputs* inputs,
                                const LpRenderSettings* settings) {
    if (inputs == nullptr || settings == nullptr) return 0;
    if (inputs->is_self && !settings->allow_self_impostor) return 0;
    if (inputs->setting == LP_VISUAL_MUTE_ALWAYS_RENDER) return 0;
    if (inputs->setting == LP_VISUAL_MUTE_DO_NOT_RENDER) return 1;
    if (inputs->is_muted) return 1;
    if (inputs->is_control_avatar)
        return lp_render_is_too_slow(inputs, settings);
    return lp_render_is_too_complex(inputs, settings) ||
           lp_render_is_too_slow(inputs, settings);
}

int lp_render_compute_too_slow(float gpu_render_time_ms,
                               const LpRenderSettings* settings,
                               const LpRenderDecisionInputs* inputs,
                               int32_t ignore_tune,
                               int32_t* too_slow,
                               int32_t* too_slow_without_shadows) {
    if (settings == nullptr || inputs == nullptr ||
        too_slow == nullptr || too_slow_without_shadows == nullptr)
        return LP_INVALID_ARGUMENT;
    int exceeds = settings->max_art_ms > 0.0f &&
                  gpu_render_time_ms >= settings->max_art_ms;
    if (!exceeds || ignore_tune) {
        *too_slow = 0;
        *too_slow_without_shadows = 0;
        return 0;
    }
    *too_slow = 1;
    int render_friend_or_exception =
        (u57_is_complexity_mode(settings->complexity_mode) &&
         settings->complexity_mode !=
             LP_RENDER_COMPLEXITY_LIMIT_BY_COMPLEXITY &&
         inputs->is_friend) ||
        inputs->setting == LP_VISUAL_MUTE_ALWAYS_RENDER;
    if ((!inputs->is_self || settings->allow_self_impostor) &&
        !render_friend_or_exception) {
        *too_slow_without_shadows =
            (gpu_render_time_ms * 2.0f >= settings->max_art_ms ||
             (settings->complexity_mode ==
                  LP_RENDER_COMPLEXITY_ONLY_SHOW_FRIENDS &&
              !inputs->is_control_avatar))
                ? 1
                : 0;
    } else {
        *too_slow_without_shadows = 0;
    }
    return 0;
}

int lp_render_update_impostor_rendering(int32_t max_non_impostors,
                                        int32_t* budget,
                                        int32_t* limited) {
    if (budget == nullptr || limited == nullptr)
        return LP_INVALID_ARGUMENT;
    if (max_non_impostors >= LP_RENDER_NON_IMPOSTORS_MAX_SLIDER) {
        *budget = 0;
        *limited = 0;
    } else {
        *budget = max_non_impostors;
        *limited = 1;
    }
    return 0;
}

int lp_render_should_impostor(const LpRenderDecisionInputs* inputs,
                              const LpRenderSettings* settings,
                              int32_t visibility_rank,
                              float rank_factor) {
    if (inputs == nullptr || settings == nullptr) return 0;
    if (inputs->is_self && !settings->allow_self_impostor) return 0;
    if (lp_render_is_visually_muted(inputs, settings)) return 1;
    int32_t budget = 0, limited = 0;
    lp_render_update_impostor_rendering(settings->max_non_impostors,
                                        &budget, &limited);
    return limited &&
           (float)visibility_rank > (float)budget * rank_factor;
}

int lp_render_decide(const LpRenderDecisionInputs* inputs,
                     const LpRenderSettings* settings,
                     int32_t visibility_rank) {
    if (inputs == nullptr || settings == nullptr) return -1;
    if (inputs->is_self && !settings->allow_self_impostor)
        return LP_RENDER_DECISION_FULL;
    if (inputs->is_muted) return LP_RENDER_DECISION_HIDDEN;
    if (inputs->setting == LP_VISUAL_MUTE_ALWAYS_RENDER)
        return LP_RENDER_DECISION_FULL;
    if (inputs->setting == LP_VISUAL_MUTE_DO_NOT_RENDER)
        return LP_RENDER_DECISION_SILHOUETTE;
    int mode = settings->others_mode;
    if (mode == LP_RENDER_OTHERS_ONLY_SELF && !inputs->is_control_avatar)
        return LP_RENDER_DECISION_HIDDEN;
    if (mode == LP_RENDER_OTHERS_SELF_AND_EXCEPTIONS &&
        !inputs->is_exception && !inputs->is_control_avatar)
        return LP_RENDER_DECISION_HIDDEN;
    if (mode == LP_RENDER_OTHERS_IMPOSTERS && !inputs->is_exception)
        return LP_RENDER_DECISION_IMPOSTER;
    if (mode == LP_RENDER_OTHERS_SILHOUETTES && !inputs->is_exception)
        return LP_RENDER_DECISION_SILHOUETTE;
    int muted = inputs->is_control_avatar
                    ? lp_render_is_too_slow(inputs, settings)
                    : (lp_render_is_too_complex(inputs, settings) ||
                       lp_render_is_too_slow(inputs, settings));
    if (muted) return LP_RENDER_DECISION_SILHOUETTE;
    if (lp_render_should_impostor(inputs, settings, visibility_rank, 1.0f))
        return LP_RENDER_DECISION_IMPOSTER;
    return LP_RENDER_DECISION_FULL;
}

static int u57_hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

int lp_render_jelly_color(const char* avatar_id,
                          LpJellyReason reason,
                          int32_t colorize,
                          float rgb[3]) {
    if (avatar_id == nullptr || rgb == nullptr)
        return LP_INVALID_ARGUMENT;
    switch (reason) {
        case LP_JELLY_DO_NOT_RENDER:
        case LP_JELLY_MUTE_LIST:
            rgb[0] = rgb[1] = rgb[2] = LP_RENDER_JELLY_GREY;
            return 0;
        case LP_JELLY_SIMPLE_IMPOSTER:
            rgb[0] = rgb[1] = rgb[2] = LP_RENDER_JELLY_WHITE;
            return 0;
        case LP_JELLY_TOO_COMPLEX:
        case LP_JELLY_TOO_SLOW:
            break;
        default:
            return LP_INVALID_ARGUMENT;
    }
    if (!colorize) {
        rgb[0] = rgb[1] = rgb[2] = LP_RENDER_JELLY_GREY;
        return 0;
    }
    /* Colourised path: the UUID's first byte picks a spectrum colour. */
    int hi = u57_hex_val(avatar_id[0]);
    int lo = u57_hex_val(avatar_id[1]);
    if (hi < 0 || lo < 0) return LP_INVALID_ARGUMENT;
    float spectrum = (float)(hi * 16 + lo) / 256.0f * 6.0f;
    int index1 = (int)spectrum;
    int index2 = index1 + 1;
    float fract = spectrum - (float)index1;
    static const float kColors[7][3] = {
        {1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f},
        {0.0f, 1.0f, 1.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 1.0f, 0.0f},
        {1.0f, 0.0f, 0.0f},
    };
    if (index1 < 0 || index1 > 5) return LP_INVALID_ARGUMENT;
    float lerped[3];
    for (int i = 0; i < 3; i++)
        lerped[i] = kColors[index1][i] +
                    (kColors[index2][i] - kColors[index1][i]) * fract;
    float len = std::sqrt(lerped[0] * lerped[0] + lerped[1] * lerped[1] +
                          lerped[2] * lerped[2]);
    if (len <= 0.0f) return LP_INVALID_ARGUMENT;
    for (int i = 0; i < 3; i++)
        rgb[i] = (lerped[i] / len) * LP_RENDER_JELLY_COLORIZE_ALPHA;
    return 0;
}

int lp_render_compute_update_period(const LpRenderDecisionInputs* inputs,
                                    const LpRenderSettings* settings,
                                    int32_t visibility_rank,
                                    float distance_to_camera,
                                    float half_extents_diagonal,
                                    int32_t rezzed_status,
                                    int32_t is_visible,
                                    int32_t is_ui_avatar,
                                    int32_t needs_anim_update) {
    if (inputs == nullptr || settings == nullptr) return -1;
    int visually_muted = lp_render_is_visually_muted(inputs, settings);
    int32_t budget = 0, limited = 0;
    lp_render_update_impostor_rendering(settings->max_non_impostors,
                                        &budget, &limited);
    if (is_visible && (!inputs->is_self || visually_muted) &&
        !is_ui_avatar && (limited || visually_muted) &&
        !needs_anim_update) {
        if (visually_muted) return 64;
        if (!lp_render_should_impostor(inputs, settings, visibility_rank,
                                       1.0f) ||
            distance_to_camera < 1.0f + half_extents_diagonal)
            return 1;
        if (lp_render_should_impostor(inputs, settings, visibility_rank,
                                      4.0f))
            return 64;
        if (rezzed_status <= 0) return 64;
        if (lp_render_should_impostor(inputs, settings, visibility_rank,
                                      3.0f))
            return 48;
        return 32;
    }
    return 1;
}

int lp_render_should_notify_region(int32_t reporting,
                                   int32_t overlimit,
                                   int32_t previous_reporting,
                                   int32_t previous_overlimit) {
    if (reporting == 0 && previous_reporting != 0) return 1;
    if (reporting != 0 && previous_reporting == 0) return 1;
    if (overlimit == 0 && previous_overlimit != 0) return 1;
    if (overlimit != 0 && previous_overlimit == 0) return 1;
    if (previous_reporting > 0) {
        float change = std::fabs((float)(reporting - previous_reporting)) /
                       (float)previous_reporting;
        if (change > LP_RENDER_NOTIFY_CHANGE_PCT) return 1;
    }
    if (previous_overlimit > 0) {
        float change = std::fabs((float)(overlimit - previous_overlimit)) /
                       (float)previous_overlimit;
        if (change > LP_RENDER_NOTIFY_CHANGE_PCT) return 1;
    }
    return 0;
}

/* Canonical UUID check (36 chars, hyphens at 8/13/18/23, hex else). */
static int u57_valid_uuid(const char* s) {
    if (s == nullptr || std::strlen(s) != 36) return 0;
    for (int i = 0; i < 36; i++) {
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (s[i] != '-') return 0;
        } else if (u57_hex_val(s[i]) < 0) {
            return 0;
        }
    }
    return 1;
}

static int u57_trim_line(const std::string& raw, std::string& out) {
    size_t b = raw.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return 0;
    size_t e = raw.find_last_not_of(" \t\r\n");
    out = raw.substr(b, e - b + 1);
    return 1;
}

int lp_render_exceptions_parse(const char* text,
                               LpRenderExceptionEntry* out,
                               size_t capacity,
                               size_t* count_out) {
    if (out == nullptr || count_out == nullptr)
        return LP_INVALID_ARGUMENT;
    *count_out = 0;
    if (text == nullptr) return 0;
    std::string body(text);
    size_t pos = 0;
    while (pos <= body.size()) {
        size_t eol = body.find('\n', pos);
        std::string line = (eol == std::string::npos)
                               ? body.substr(pos)
                               : body.substr(pos, eol - pos);
        pos = (eol == std::string::npos) ? body.size() + 1 : eol + 1;
        std::string t;
        if (!u57_trim_line(line, t)) continue;
        if (t[0] == '#') continue;
        /* Split on spaces/tabs into exactly two parts. */
        std::vector<std::string> parts;
        size_t i = 0;
        while (i < t.size()) {
            while (i < t.size() && (t[i] == ' ' || t[i] == '\t')) i++;
            if (i >= t.size()) break;
            size_t j = t.find_first_of(" \t", i);
            if (j == std::string::npos) j = t.size();
            parts.push_back(t.substr(i, j - i));
            i = j;
        }
        if (parts.size() != 2) continue;
        if (!u57_valid_uuid(parts[0].c_str())) continue;
        int v = 0;
        try {
            size_t used = 0;
            v = std::stoi(parts[1], &used);
            if (used != parts[1].size()) continue;
        } catch (...) {
            continue;
        }
        if (v < 0 || v > 2) continue;
        if (v == LP_VISUAL_MUTE_NORMALLY) {
            /* NORMALLY removes the entry. */
            for (size_t k = 0; k < *count_out; k++) {
                if (std::strcmp(out[k].agent_id, parts[0].c_str()) == 0) {
                    out[k] = out[*count_out - 1];
                    (*count_out)--;
                    break;
                }
            }
            continue;
        }
        /* Replace in place, else append (capacity drops the rest). */
        int done = 0;
        for (size_t k = 0; k < *count_out; k++) {
            if (std::strcmp(out[k].agent_id, parts[0].c_str()) == 0) {
                out[k].setting = v;
                done = 1;
                break;
            }
        }
        if (!done && *count_out < capacity) {
            std::strncpy(out[*count_out].agent_id, parts[0].c_str(), 36);
            out[*count_out].agent_id[36] = '\0';
            out[*count_out].setting = v;
            (*count_out)++;
        }
    }
    return 0;
}

static int u57_exception_cmp(const void* a, const void* b) {
    return std::strcmp(((const LpRenderExceptionEntry*)a)->agent_id,
                       ((const LpRenderExceptionEntry*)b)->agent_id);
}

int lp_render_exceptions_serialize(const LpRenderExceptionEntry* entries,
                                   size_t count,
                                   char* out,
                                   size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    if (count > 0 && entries == nullptr) return LP_INVALID_ARGUMENT;
    std::vector<LpRenderExceptionEntry> sorted;
    for (size_t i = 0; i < count; i++) {
        if (entries[i].setting == LP_VISUAL_MUTE_NORMALLY) continue;
        sorted.push_back(entries[i]);
    }
    if (!sorted.empty())
        std::qsort(sorted.data(), sorted.size(),
                   sizeof(LpRenderExceptionEntry), u57_exception_cmp);
    std::string text = std::string(LP_RENDER_EXCEPTIONS_FILE_HEADER) + "\n";
    for (size_t i = 0; i < sorted.size(); i++) {
        text += sorted[i].agent_id;
        text += " ";
        text += std::to_string(sorted[i].setting);
        text += "\n";
    }
    if (text.size() + 1 > out_len) return LP_INVALID_ARGUMENT;
    std::strncpy(out, text.c_str(), out_len - 1);
    out[out_len - 1] = '\0';
    return 0;
}

int lp_render_exceptions_setting_for(const LpRenderExceptionEntry* entries,
                                     size_t count,
                                     const char* avatar_id) {
    if (entries == nullptr || avatar_id == nullptr)
        return LP_VISUAL_MUTE_NORMALLY;
    for (size_t i = 0; i < count; i++) {
        if (std::strcmp(entries[i].agent_id, avatar_id) == 0)
            return entries[i].setting;
    }
    return LP_VISUAL_MUTE_NORMALLY;
}

int lp_render_texture_cost(const char* texture_id,
                           int32_t width,
                           int32_t height) {
    if (texture_id == nullptr) return -1;
    if (strcasecmp(texture_id, LP_IMG_ALPHA_GRAD_ID) == 0 ||
        strcasecmp(texture_id, LP_IMG_ALPHA_GRAD_2D_ID) == 0)
        return LP_RENDER_ALPHA_GRAD_TEXTURE_COST;
    return LP_RENDER_TEXTURE_COST_UNKNOWN +
           (int)(16.0f * ((float)height / 128.0f +
                          (float)width / 128.0f));
}

int lp_render_body_parts_cost(int32_t defined_slots,
                              int32_t skirt_defined,
                              int32_t wearing_skirt) {
    if (defined_slots < 0 || skirt_defined < 0 || wearing_skirt < 0)
        return -1;
    int slots = defined_slots +
                ((skirt_defined && wearing_skirt) ? 1 : 0);
    return slots * LP_RENDER_BODY_PART_COST;
}

int64_t lp_render_avatar_complexity(int32_t body_parts,
                                    const int32_t* attachments,
                                    size_t attachment_count,
                                    int32_t control_avatar) {
    if (attachment_count > 0 && attachments == nullptr) return -1;
    int64_t total = (int64_t)body_parts + (int64_t)control_avatar;
    for (size_t i = 0; i < attachment_count; i++)
        total += (int64_t)attachments[i];
    return total;
}

int lp_render_mesh_cost_tris(const int32_t lod_sizes[4],
                             float tris_out[4]) {
    if (lod_sizes == nullptr || tris_out == nullptr)
        return -1;
    if (lod_sizes[3] <= 0) return 0;
    int32_t filled[4];
    filled[3] = lod_sizes[3];
    filled[2] = lod_sizes[2] == 0 ? filled[3] : lod_sizes[2];
    filled[1] = lod_sizes[1] == 0 ? filled[2] : lod_sizes[1];
    filled[0] = lod_sizes[0] == 0 ? filled[1] : lod_sizes[0];
    for (int i = 0; i < 4; i++) {
        float v = (float)filled[i] - (float)LP_RENDER_MESH_META_DATA_DISCOUNT;
        if (v < (float)LP_RENDER_MESH_MINIMUM_BYTE_SIZE)
            v = (float)LP_RENDER_MESH_MINIMUM_BYTE_SIZE;
        tris_out[i] = v / (float)LP_RENDER_MESH_BYTES_PER_TRIANGLE;
    }
    return 1;
}

float lp_render_mesh_radius_weighted_tris(const float tris[4],
                                          float radius) {
    if (tris == nullptr) return -1.0f;
    const float kPi = 3.141592653589793f;
    const float max_distance = 512.0f;
    float dlowest = std::fmin(radius / 0.03f, max_distance);
    float dlow = std::fmin(radius / 0.06f, max_distance);
    float dmid = std::fmin(radius / 0.24f, max_distance);
    const float max_area = 102944.0f;
    const float min_area = 1.0f;
    float high_area = std::fmin(kPi * dmid * dmid, max_area);
    float mid_area = std::fmin(kPi * dlow * dlow, max_area);
    float low_area = std::fmin(kPi * dlowest * dlowest, max_area);
    float lowest_area = max_area - low_area;
    float low_area2 = low_area - mid_area;
    float mid_area2 = mid_area - high_area;
    float high_clamped = std::fmin(std::fmax(high_area, min_area), max_area);
    float mid_clamped = std::fmin(std::fmax(mid_area2, min_area), max_area);
    float low_clamped = std::fmin(std::fmax(low_area2, min_area), max_area);
    float lowest_clamped =
        std::fmin(std::fmax(lowest_area, min_area), max_area);
    float total = high_clamped + mid_clamped + low_clamped + lowest_clamped;
    return tris[3] * (high_clamped / total) +
           tris[2] * (mid_clamped / total) +
           tris[1] * (low_clamped / total) +
           tris[0] * (lowest_clamped / total);
}

float lp_render_mesh_est_tris_streaming(const float tris[4]) {
    if (tris == nullptr) return -1.0f;
    float charged = tris[3];
    float allowed = tris[3];
    const float enforce_floor = LP_RENDER_STREAMING_TRI_FLOOR;
    for (int i = 2; i >= 0; i--) {
        allowed = std::fmin(std::fmax(allowed / 2.0f, enforce_floor),
                            tris[i]);
        float excess = tris[i] - allowed;
        if (excess > 0.0f) charged += excess;
    }
    return charged;
}

/* ---- U-57 session verbs: fail honestly, base not linked -------- */

LpStatus lp_render_get_settings(LpRenderSettings* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* No session: echo the viewer defaults. */
    lp_render_settings_defaults(out);
    return LP_NOT_LINKED;
}

LpStatus lp_render_set_settings(const LpRenderSettings* settings) {
    if (settings == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_render_set_avatar_setting(const char* avatar_id,
                                      LpVisualMuteSetting setting) {
    (void)setting;
    if (avatar_id == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_render_clear_avatar_setting(const char* avatar_id) {
    if (avatar_id == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_render_load_exceptions(const char* text) {
    (void)text; /* NULL = empty load; still no session to load into. */
    return LP_NOT_LINKED;
}

LpStatus lp_render_exceptions_text(char* out, size_t out_len) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* No session: echo the empty form — header line only. */
    std::string text = std::string(LP_RENDER_EXCEPTIONS_FILE_HEADER) + "\n";
    if (text.size() + 1 > out_len) return LP_INVALID_ARGUMENT;
    std::strncpy(out, text.c_str(), out_len - 1);
    out[out_len - 1] = '\0';
    return LP_NOT_LINKED;
}

LpStatus lp_render_set_avatar_render_time(const char* avatar_id,
                                          float ms) {
    (void)ms; /* Negative clears the feed; still no session. */
    if (avatar_id == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_render_recompute_avatar_complexity(void) {
    return LP_NOT_LINKED; /* no session: nothing to recompute */
}

int lp_render_decision_for(const char* avatar_id,
                           int32_t visibility_rank) {
    (void)avatar_id;
    (void)visibility_rank;
    return -1; /* unknown: no session / base not linked */
}

int lp_render_reported_complexity_for(const char* avatar_id) {
    (void)avatar_id;
    return -1; /* the region has not reported it / base not linked */
}

int lp_render_info_region_report(LpRenderInfoRegionReport* out) {
    if (out == nullptr) return -1;
    out->reporting_limit = 0;
    out->overlimit = 0;
    return 1; /* no report has arrived yet / base not linked */
}

int lp_render_info_entries_count(void) {
    return -1; /* base not linked */
}

int lp_render_info_entry_at(int32_t index, LpRenderInfoEntry* out) {
    (void)index;
    (void)out;
    return 1; /* out of range / base not linked */
}

int lp_render_info_loop_running(void) {
    return 0; /* the cap was not offered / base not linked */
}

float lp_render_draw_distance_meters(void) {
    /* No session: echo the fresh-install Simplified far, the same
     * echo rule as lp_viewer_mode_far. */
    return LP_VIEWER_MODE_SIMPLIFIED_FAR_METERS;
}

/* ---- Per-face media / ObjectMedia (Phase 5, design §6) ------------- */
/* Pure helpers compute for real (the ObjectMediaTest vectors); the
 * session verbs fail honestly — the base does not export this ABI
 * yet. */

int lp_media_parse_version(const char* raw, LpMediaVersion* out) {
    if (raw == nullptr || out == nullptr) return 0;
    const char* prefix = LP_MEDIA_VERSION_PREFIX;
    size_t plen = std::strlen(prefix);
    if (std::strncmp(raw, prefix, plen) != 0) return 0;
    const char* rest = raw + plen;
    const char* slash = std::strchr(rest, '/');
    if (slash == nullptr || slash == rest) return 0; /* no version */
    /* Version: Kotlin toLongOrNull — the whole field must be an
     * integer (optional sign, digits only, no trailing junk). */
    char* end = nullptr;
    errno = 0;
    long long v = std::strtoll(rest, &end, 10);
    if (errno == ERANGE || end != slash) return 0;
    if (!u57_valid_uuid(slash + 1)) return 0;
    out->version = (int64_t)v;
    std::strncpy(out->update_id, slash + 1, sizeof(out->update_id) - 1);
    out->update_id[sizeof(out->update_id) - 1] = '\0';
    return 1;
}

int lp_media_is_newer_version(const LpMediaVersion* fetched, int fetched_present,
                              const LpMediaVersion* last_fetched, int last_present) {
    if (!fetched_present || fetched == nullptr) return 0;
    if (!last_present || last_fetched == nullptr) return 1;
    return fetched->version > last_fetched->version ? 1 : 0;
}

int lp_media_is_null_id(const char* uuid) {
    if (uuid == nullptr) return 0;
    return std::strcmp(uuid, LP_MEDIA_NULL_UUID) == 0 ? 1 : 0;
}

int lp_media_next_texture_ids(const int* has_media, size_t face_count,
                              const char (*previous)[37], size_t previous_count,
                              const char (*fresh)[37],
                              char (*out)[37], size_t out_capacity) {
    if (has_media == nullptr || fresh == nullptr || out == nullptr) return 0;
    if (out_capacity < face_count) return 0;
    if (previous_count > 0 && previous == nullptr) return 0;
    for (size_t i = 0; i < face_count; i++) {
        if (!has_media[i]) {
            /* Exactly 36 chars, no NUL in the source; [36] is set
             * below. memcpy, not strncpy, so -Wall stays silent. */
            std::memcpy(out[i], LP_MEDIA_NULL_UUID, 36);
        } else if (i < previous_count && !lp_media_is_null_id(previous[i])) {
            std::strncpy(out[i], previous[i], 36); /* keep the stable id */
        } else {
            std::strncpy(out[i], fresh[i], 36); /* face gaining media */
        }
        out[i][36] = '\0';
    }
    return 1;
}

LpStatus lp_media_apply(const char* object_id,
                        const LpMediaEntry* entries,
                        const int* has_media, size_t face_count,
                        const char* version_string) {
    (void)object_id;
    (void)entries;
    (void)has_media;
    (void)face_count;
    (void)version_string;
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_media_version_for(const char* object_id, char* out, size_t out_len) {
    (void)object_id;
    if (out != nullptr && out_len > 0) out[0] = '\0';
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_media_texture_ids_for(const char* object_id,
                                  char (*out)[37], size_t capacity,
                                  size_t* count_out) {
    (void)object_id;
    (void)out;
    (void)capacity;
    if (count_out != nullptr) *count_out = 0;
    return LP_NOT_LINKED; /* base not linked */
}

int lp_media_faces_count(const char* object_id) {
    (void)object_id;
    return -1; /* base not linked */
}

LpStatus lp_media_entry_at(const char* object_id, int32_t face, LpMediaEntry* out) {
    (void)object_id;
    (void)face;
    if (out != nullptr) {
        std::memset(out, 0, sizeof(*out));
        /* The trunk's fresh-entry default, NOT zero: the viewer's
         * LLMediaEntry ctor sets mPermsInteract/mPermsControl to
         * PERM_ALL and parseEntry reads missing keys with
         * intOr(..., PERM_ALL). A 0 here (PERM_NONE) would
         * wrongly lock everyone out of a fresh entry. */
        out->perms_interact = LP_MEDIA_PERM_ALL;
        out->perms_control = LP_MEDIA_PERM_ALL;
    }
    return LP_NOT_LINKED; /* base not linked */
}

int lp_media_whitelist_count(const char* object_id, int32_t face) {
    (void)object_id;
    (void)face;
    return -1; /* base not linked */
}

LpStatus lp_media_whitelist_at(const char* object_id, int32_t face, int32_t index,
                               char* out, size_t out_len) {
    (void)object_id;
    (void)face;
    (void)index;
    if (out != nullptr && out_len > 0) out[0] = '\0';
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_media_last_fetched(const char* object_id, LpMediaVersion* out) {
    (void)object_id;
    if (out != nullptr) {
        out->version = 0;
        out->update_id[0] = '\0';
    }
    return LP_NOT_LINKED; /* base not linked */
}

int lp_media_has_pending(const char* object_id) {
    (void)object_id;
    return 0; /* no pending response / base not linked */
}

LpStatus lp_media_check(void) {
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_media_fetch(const char* object_id) {
    (void)object_id;
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_media_clear_on_region_change(void) {
    return LP_NOT_LINKED; /* base not linked */
}

/* ---- ObjectMedia playback (Phase 5, design §6) ------------------- */
/* Pure helpers compute for real (the MediaPlaybackTest vectors);
 * the session verbs fail honestly — the base does not export
 * this ABI yet. */

int lp_media_playback_next_power_of_two(int n) {
    if (n <= 1) return 1;
    int p = 1;
    while (p < n) p <<= 1;
    return p;
}

int lp_media_playback_is_valid_entry_size(int32_t width_px,
                                          int32_t height_px) {
    return width_px >= 0 && width_px <= LP_MEDIA_PLAYBACK_MAX_TEXTURE_SIZE &&
           height_px >= 0 && height_px <= LP_MEDIA_PLAYBACK_MAX_TEXTURE_SIZE
               ? 1 : 0;
}

void lp_media_playback_resolve_texture_size(
    int32_t entry_width, int32_t entry_height,
    int32_t natural_width, int32_t natural_height,
    int32_t low_priority, int32_t* out_width, int32_t* out_height) {
    int w = entry_width > 0 ? entry_width
          : (natural_width > 0 ? natural_width
                               : LP_MEDIA_PLAYBACK_DEFAULT_TEXTURE_SIZE);
    int h = entry_height > 0 ? entry_height
          : (natural_height > 0 ? natural_height
                                : LP_MEDIA_PLAYBACK_DEFAULT_TEXTURE_SIZE);
    if (low_priority) {
        while (w > LP_MEDIA_PLAYBACK_LOW_PRIORITY_MAX_SIZE ||
               h > LP_MEDIA_PLAYBACK_LOW_PRIORITY_MAX_SIZE) {
            w = w / 2 < 1 ? 1 : w / 2;
            h = h / 2 < 1 ? 1 : h / 2;
        }
    }
    int pw = lp_media_playback_next_power_of_two(w);
    int ph = lp_media_playback_next_power_of_two(h);
    if (pw > LP_MEDIA_PLAYBACK_MAX_TEXTURE_SIZE)
        pw = LP_MEDIA_PLAYBACK_MAX_TEXTURE_SIZE;
    if (ph > LP_MEDIA_PLAYBACK_MAX_TEXTURE_SIZE)
        ph = LP_MEDIA_PLAYBACK_MAX_TEXTURE_SIZE;
    if (out_width != nullptr) *out_width = pw;
    if (out_height != nullptr) *out_height = ph;
}

int lp_media_playback_is_auto_playable(int32_t entry_auto_play,
                                       int32_t parcel_auto_play,
                                       int32_t tentative_auto_play) {
    return entry_auto_play && parcel_auto_play && tentative_auto_play
               ? 1 : 0;
}

int lp_media_playback_effective_url(const char* current_url,
                                    const char* home_url,
                                    char* out, size_t out_len) {
    const char* chosen = nullptr;
    if (current_url != nullptr && current_url[0] != '\0') {
        chosen = current_url;
    } else if (home_url != nullptr && home_url[0] != '\0') {
        chosen = home_url;
    }
    if (chosen == nullptr) {
        if (out != nullptr && out_len > 0) out[0] = '\0';
        return 0;
    }
    if (out != nullptr && out_len > 0) {
        std::strncpy(out, chosen, out_len - 1);
        out[out_len - 1] = '\0';
    }
    return 1;
}

int lp_media_playback_should_navigate(
    int32_t entry_auto_play, const char* current_url,
    const char* home_url, const char* previous_url,
    int32_t was_loaded, int32_t update_from_self,
    int32_t parcel_auto_play, int32_t tentative_auto_play) {
    if (update_from_self) return 0;
    const char* cur = current_url != nullptr ? current_url : "";
    const char* home = home_url != nullptr ? home_url : "";
    if (cur[0] == '\0' && home[0] == '\0') return 0;
    if (!was_loaded) {
        return lp_media_playback_is_auto_playable(
            entry_auto_play, parcel_auto_play, tentative_auto_play);
    }
    /* Already loaded: navigate only when the effective URL
     * changed. */
    char effective[2048];
    if (!lp_media_playback_effective_url(cur, home, effective,
                                         sizeof(effective))) {
        return 0;
    }
    const char* prev = previous_url != nullptr ? previous_url : "";
    return std::strcmp(effective, prev) != 0 ? 1 : 0;
}

/* Lower-case ASCII compare of `s` (length `n`) against `word`;
 * 1 on a match. */
static int media_playback_word_equals(const char* s, size_t n,
                                      const char* word) {
    size_t wlen = std::strlen(word);
    if (n != wlen) return 0;
    for (size_t i = 0; i < n; i++) {
        char a = s[i];
        if (a >= 'A' && a <= 'Z') a = static_cast<char>(a - 'A' + 'a');
        if (a != word[i]) return 0;
    }
    return 1;
}

/* 1 when `s` (length `n`, already lower-cased in place by the
 * caller into `lower`) starts with `prefix`. */
static int media_playback_starts_with(const char* s, size_t n,
                                      const char* prefix) {
    size_t plen = std::strlen(prefix);
    if (n < plen) return 0;
    for (size_t i = 0; i < plen; i++) {
        if (s[i] != prefix[i]) return 0;
    }
    return 1;
}

LpMediaPlugin lp_media_playback_resolve_plugin(
    const char* url, const char* content_type) {
    if (content_type != nullptr) {
        /* The type before any ';' parameter, trimmed and
         * lower-cased (the trunk: substringBefore(';').trim().
         * lowercase()). */
        const char* semi = std::strchr(content_type, ';');
        size_t n = semi != nullptr
                       ? static_cast<size_t>(semi - content_type)
                       : std::strlen(content_type);
        while (n > 0 && (content_type[n - 1] == ' ' ||
                         content_type[n - 1] == '\t')) {
            n--;
        }
        size_t start = 0;
        while (start < n && (content_type[start] == ' ' ||
                             content_type[start] == '\t')) {
            start++;
        }
        char lower[256];
        size_t m = n - start;
        if (m >= sizeof(lower)) m = sizeof(lower) - 1;
        for (size_t i = 0; i < m; i++) {
            char c = content_type[start + i];
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
            lower[i] = c;
        }
        lower[m] = '\0';
        if (media_playback_word_equals(lower, m, "text/html")) {
            return LP_MEDIA_PLUGIN_WEB;
        }
        if (media_playback_starts_with(lower, m, "video/") ||
            media_playback_starts_with(lower, m, "audio/")) {
            return LP_MEDIA_PLUGIN_VIDEO;
        }
        return LP_MEDIA_PLUGIN_UNKNOWN;
    }
    if (url == nullptr) return LP_MEDIA_PLUGIN_UNKNOWN;
    /* Scheme before the first ':', lower-cased. */
    const char* colon = std::strchr(url, ':');
    size_t n = colon != nullptr ? static_cast<size_t>(colon - url)
                                : std::strlen(url);
    char scheme[64];
    size_t m = n < sizeof(scheme) - 1 ? n : sizeof(scheme) - 1;
    for (size_t i = 0; i < m; i++) {
        char c = url[i];
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        scheme[i] = c;
    }
    scheme[m] = '\0';
    if (m == 0 || media_playback_word_equals(scheme, m, "http") ||
        media_playback_word_equals(scheme, m, "https")) {
        return LP_MEDIA_PLUGIN_UNKNOWN;
    }
    if (media_playback_word_equals(scheme, m, "data") ||
        media_playback_word_equals(scheme, m, "file") ||
        media_playback_word_equals(scheme, m, "about")) {
        return LP_MEDIA_PLUGIN_WEB;
    }
    if (media_playback_word_equals(scheme, m, "libvlc")) {
        return LP_MEDIA_PLUGIN_VIDEO;
    }
    return LP_MEDIA_PLUGIN_UNKNOWN;
}

int lp_media_playback_permits_interact(int32_t perms_interact,
                                       int32_t is_owner,
                                       int32_t is_group_member) {
    if (perms_interact & LP_MEDIA_PERM_ANYONE) return 1;
    if (is_owner && (perms_interact & LP_MEDIA_PERM_OWNER)) return 1;
    if (is_group_member && (perms_interact & LP_MEDIA_PERM_GROUP)) {
        return 1;
    }
    return 0;
}

int lp_media_playback_first_click_interact(
    int32_t focused, int32_t first_click_interact,
    int32_t setting_allows) {
    if (focused) return 1;
    return first_click_interact && setting_allows ? 1 : 0;
}

int lp_media_frame_is_valid(const LpMediaFrame* frame) {
    if (frame == nullptr) return 0;
    if (frame->texture_width <= 0 || frame->texture_height <= 0) {
        return 0;
    }
    if (frame->dirty_width <= 0 || frame->dirty_height <= 0) {
        return 0;
    }
    if (frame->dirty_x < 0 || frame->dirty_y < 0) return 0;
    if (frame->dirty_x + frame->dirty_width > frame->texture_width) {
        return 0;
    }
    if (frame->dirty_y + frame->dirty_height > frame->texture_height) {
        return 0;
    }
    size_t want = static_cast<size_t>(frame->dirty_width) *
                  static_cast<size_t>(frame->dirty_height) * 4;
    if (frame->rgba == nullptr || frame->rgba_len != want) return 0;
    return 1;
}

LpStatus lp_media_impl_for(const char* object_id, int32_t face,
                           LpMediaImplState* out) {
    (void)object_id;
    (void)face;
    if (out != nullptr) std::memset(out, 0, sizeof(*out));
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_media_play(const char* object_id, int32_t face) {
    (void)object_id;
    (void)face;
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_media_pause(const char* object_id, int32_t face) {
    (void)object_id;
    (void)face;
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_media_stop(const char* object_id, int32_t face) {
    (void)object_id;
    (void)face;
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_media_seek(const char* object_id, int32_t face,
                       float time_seconds) {
    (void)object_id;
    (void)face;
    (void)time_seconds;
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_media_navigate(const char* object_id, int32_t face,
                           const char* url,
                           const char* content_type) {
    (void)object_id;
    (void)face;
    (void)url;
    (void)content_type;
    return LP_NOT_LINKED; /* base not linked */
}

int lp_media_submit_frame(const char* object_id, int32_t face,
                          const LpMediaFrame* frame) {
    (void)object_id;
    (void)face;
    (void)frame;
    return -1; /* base not linked */
}

LpStatus lp_media_drain_frames(LpMediaFrameEvent* out,
                               size_t capacity, size_t* count_out) {
    (void)out;
    (void)capacity;
    if (count_out != nullptr) *count_out = 0;
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_media_mark_texture_created(const char* object_id,
                                      int32_t face) {
    (void)object_id;
    (void)face;
    return LP_NOT_LINKED; /* base not linked */
}

LpMediaNavigateResult lp_media_on_location_changed(
    const char* object_id, int32_t face, const char* new_url,
    int32_t is_owner, int32_t is_group_member,
    char* bounce_url_buf, size_t bounce_url_len) {
    (void)object_id;
    (void)face;
    (void)new_url;
    (void)is_owner;
    (void)is_group_member;
    if (bounce_url_buf != nullptr && bounce_url_len > 0) {
        bounce_url_buf[0] = '\0';
    }
    return LP_MEDIA_NAV_FAILED; /* base not linked */
}

LpStatus lp_media_post_navigate(const char* object_id, int32_t face,
                                const char* new_url) {
    (void)object_id;
    (void)face;
    (void)new_url;
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_media_start_on_fetch(const char* object_id) {
    (void)object_id;
    return LP_NOT_LINKED; /* base not linked */
}

int lp_media_register_frame(const char* media_texture_id,
                            const LpMediaFrame* frame,
                            uint32_t background_argb,
                            int32_t needs_new_texture) {
    (void)media_texture_id;
    (void)frame;
    (void)background_argb;
    (void)needs_new_texture;
    return -1; /* base not linked */
}

int lp_media_prune(int64_t now_ms) {
    (void)now_ms;
    return -1; /* base not linked */
}

int lp_media_get_texture(const char* media_texture_id,
                         LpMediaTexture* out) {
    (void)media_texture_id;
    (void)out;
    return -1; /* base not linked */
}

LpStatus lp_media_autoplay_get(LpMediaAutoplaySettings* out) {
    if (out != nullptr) {
        /* Echo the viewer defaults (both true), never caller
         * values — the same echo rule as the other settings
         * getters in this stub. */
        out->parcel_auto_play_enable = LP_MEDIA_AUTOPLAY_PARCEL_DEFAULT;
        out->tentative_auto_play = LP_MEDIA_AUTOPLAY_TENTATIVE_DEFAULT;
    }
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_media_autoplay_set(
    const LpMediaAutoplaySettings* settings) {
    (void)settings;
    return LP_NOT_LINKED; /* base not linked */
}

/* ---- U-10 voice signaling (WebRTC) + U-62 moderation/processing -- */
/* The pure parts are computed here (the parcel veto, the SDP
 * munging, the SLData frame builders / conversions / level
 * curve / inbound parse, the grid STUN defaults) — they are
 * pure logic transcribed from the base's Kotlin, in the same
 * way the mesh-LOD resolver, the light-fade visibility and
 * the camera presets are computed by the stub. Every
 * stateful call fails honestly as LP_NOT_LINKED: no session
 * exists, no cap was ever granted, no POST was ever sent,
 * no engine is installed. The stub never touches the
 * network and never opens an audio device.
 *
 * Rounding: Kotlin's roundToInt() (half-to-even) is
 * std::rint here, not std::lround (half-away) — the
 * gain/position/heading vectors never hit a tie, but the
 * rule is the core's, not the viewer's ll_round.
 *
 * The munge below is SdpMunger.mungeSecondLifeOpusSdp in C:
 * split on \r?\n, rewrite the Opus rtpmap line to
 * opus/48000/2 and its fmtp line to LP_SL_OPUS_FMTP
 * (appending the fmtp when the offer omits it), leaving
 * non-audio m-lines untouched. The rtpmap match is
 * case-insensitive, as in the Kotlin regex; the fmtp
 * prefix match is case-sensitive, as in the Kotlin code.
 *
 * The inbound parser below is SlData.parseInbound in C: a
 * minimal JSON reader over the documented shapes only.
 * Unknown keys and malformed entries are skipped, never
 * thrown; garbage input yields zero events, never an
 * error. A non-canonical agent-id key is skipped like any
 * malformed entry (canonical = 8-4-4-4-12 lowercase hex,
 * as Uuid.parse prints it). */

static void voice_fill_parcel_defaults(LpParcelVoiceInfo* out) {
    if (out == nullptr) return;
    out->parcel_local_id = 0;
    out->region_name[0] = '\0';
    out->channel_uri[0] = '\0';
    out->channel_credentials[0] = '\0';
    out->voice_server_type[0] = '\0';
}

static void voice_fill_provision_defaults(LpProvisionAnswer* out) {
    if (out == nullptr) return;
    out->viewer_session[0] = '\0';
    out->answer_sdp[0] = '\0';
    out->ice_server_count = 0;
    for (int i = 0; i < 8; i++) {
        out->ice_servers[i].url_count = 0;
        out->ice_servers[i].urls[0][0] = '\0';
        out->ice_servers[i].username[0] = '\0';
        out->ice_servers[i].has_username = 0;
        out->ice_servers[i].credential[0] = '\0';
        out->ice_servers[i].has_credential = 0;
    }
}

LpStatus lp_voice_fetch_features(const char* seed_url,
                                 char* voice_server_type,
                                 size_t out_len) {
    if (seed_url == nullptr || seed_url[0] == '\0') return LP_INVALID_ARGUMENT;
    if (voice_server_type == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    voice_server_type[0] = '\0'; /* no data — the base is not linked */
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_parcel_voice_info(const char* cap_url,
                                    LpParcelVoiceInfo* out) {
    if (cap_url == nullptr || cap_url[0] == '\0') return LP_INVALID_ARGUMENT;
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    voice_fill_parcel_defaults(out);
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_provision(const char* cap_url,
                            const char* channel_type,
                            int32_t parcel_local_id,
                            const char* channel,
                            const char* credentials,
                            const char* offer_sdp,
                            LpProvisionAnswer* out) {
    if (cap_url == nullptr || cap_url[0] == '\0') return LP_INVALID_ARGUMENT;
    if (channel_type == nullptr) return LP_INVALID_ARGUMENT;
    if (std::strcmp(channel_type, "local") != 0 &&
        std::strcmp(channel_type, "multiagent") != 0) return LP_INVALID_ARGUMENT;
    if (offer_sdp == nullptr || offer_sdp[0] == '\0') return LP_INVALID_ARGUMENT;
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    (void)parcel_local_id;
    (void)channel;
    (void)credentials;
    voice_fill_provision_defaults(out);
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_trickle(const char* cap_url,
                          const char* viewer_session,
                          const LpVoiceCandidate* candidates,
                          int32_t candidate_count) {
    if (cap_url == nullptr || cap_url[0] == '\0') return LP_INVALID_ARGUMENT;
    if (viewer_session == nullptr || viewer_session[0] == '\0') return LP_INVALID_ARGUMENT;
    if (candidates == nullptr || candidate_count <= 0) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_trickle_complete(const char* cap_url,
                                   const char* viewer_session) {
    if (cap_url == nullptr || cap_url[0] == '\0') return LP_INVALID_ARGUMENT;
    if (viewer_session == nullptr || viewer_session[0] == '\0') return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_logout(const char* cap_url,
                         const char* viewer_session) {
    if (cap_url == nullptr || cap_url[0] == '\0') return LP_INVALID_ARGUMENT;
    if (viewer_session == nullptr || viewer_session[0] == '\0') return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_state(LpVoiceSessionState* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    *out = LP_VOICE_SESSION_IDLE; /* no session — the stub echoes IDLE */
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_failure(char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    out[0] = '\0'; /* no failure recorded */
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_join_local(int32_t parcel_local_id,
                             int32_t primary) {
    if (parcel_local_id < -1) return LP_INVALID_ARGUMENT;
    (void)primary;
    return LP_NOT_LINKED; /* base not linked: no engine installed */
}

LpStatus lp_voice_join_multiagent(const char* channel,
                                  const char* credentials) {
    if (channel == nullptr || channel[0] == '\0') return LP_INVALID_ARGUMENT;
    if (credentials == nullptr || credentials[0] == '\0') return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* base not linked: no engine installed */
}

LpStatus lp_voice_leave(void) {
    return LP_NOT_LINKED; /* base not linked: no session to leave */
}

LpStatus lp_voice_set_primary(int32_t primary) {
    (void)primary;
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_set_microphone_muted(int32_t muted) {
    (void)muted;
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_set_peer_muted(const char* agent_id,
                                 int32_t muted) {
    if (agent_id == nullptr || agent_id[0] == '\0') return LP_INVALID_ARGUMENT;
    (void)muted;
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_set_peer_volume(const char* agent_id,
                                  float volume,
                                  int32_t initial_join) {
    if (agent_id == nullptr || agent_id[0] == '\0') return LP_INVALID_ARGUMENT;
    if (!std::isfinite(volume)) return LP_INVALID_ARGUMENT;
    (void)initial_join;
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_update_spatial(const int32_t sp[3],
                                 const int32_t sh[4],
                                 const int32_t lp[3],
                                 const int32_t lh[4]) {
    if (sp == nullptr || sh == nullptr || lp == nullptr || lh == nullptr)
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_refresh_parcel_voice(LpParcelVoiceInfo* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    voice_fill_parcel_defaults(out);
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_parcel_voice(LpParcelVoiceInfo* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    voice_fill_parcel_defaults(out);
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_is_spatial_channel(int32_t* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    *out = 0;
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_engine_installed(int32_t* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    *out = 0; /* no engine exists here; U-32 is a later chunk */
    return LP_OK;
}

LpStatus lp_voice_on_region_entered(const char* seed_url) {
    if (seed_url == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_on_disconnected(void) {
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_set_local_agent_id(const char* agent_id) {
    (void)agent_id; /* NULL/empty clears it; no session exists here */
    return LP_NOT_LINKED; /* base not linked */
}

LpStatus lp_voice_set_grid_key(const char* grid_key) {
    if (grid_key == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED; /* base not linked */
}

/* --- Pure: the parcel veto. --- */

int32_t lp_voice_parcel_join_allowed(const char* voice_server_type,
                                     int32_t channel_uri_present) {
    if (voice_server_type == nullptr) return -1;
    if (!channel_uri_present) return 0; /* empty channel_uri vetoes */
    if (voice_server_type[0] == '\0') return 1; /* absent type: Pailistia allows */
    if (std::strcmp(voice_server_type, LP_VOICE_SERVER_TYPE_WEBRTC) == 0) return 1;
    return 0; /* non-WebRTC type vetoes before any engine work */
}

/* --- Pure: SDP munging. --- */

static int voice_ascii_ieq(char a, char b) {
    if (a >= 'A' && a <= 'Z') a = static_cast<char>(a - 'A' + 'a');
    if (b >= 'A' && b <= 'Z') b = static_cast<char>(b - 'A' + 'a');
    return a == b;
}

static int voice_starts_with_ci(const char* s, const char* prefix) {
    while (*prefix != '\0') {
        if (*s == '\0' || !voice_ascii_ieq(*s, *prefix)) return 0;
        s++;
        prefix++;
    }
    return 1;
}

/* Match `a=rtpmap:<digits><ws>opus/48000[/digits]` (case-insensitive,
 * prefix match as in the Kotlin find()); on match, write the payload
 * type digits into pt_out and return 1. */
static int voice_opus_rtpmap_pt(const char* line, char* pt_out, size_t pt_len) {
    if (!voice_starts_with_ci(line, "a=rtpmap:")) return 0;
    const char* p = line + 9;
    const char* digits = p;
    while (*p >= '0' && *p <= '9') p++;
    if (p == digits) return 0;
    if (*p != ' ' && *p != '\t') return 0;
    while (*p == ' ' || *p == '\t') p++;
    if (!voice_starts_with_ci(p, "opus/48000")) return 0;
    p += 10;
    if (*p == '/') {
        p++;
        const char* d2 = p;
        while (*p >= '0' && *p <= '9') p++;
        if (p == d2) return 0;
    }
    size_t len = 0;
    /* p now points past the optional /digits; recompute the pt length
     * from the first digit run only. */
    const char* q = digits;
    while (*q >= '0' && *q <= '9') q++;
    len = static_cast<size_t>(q - digits);
    if (len + 1 > pt_len) return 0;
    std::memcpy(pt_out, digits, len);
    pt_out[len] = '\0';
    return 1;
}

LpStatus lp_voice_munge_sdp(const char* sdp, char* out,
                            size_t out_len) {
    if (sdp == nullptr) return LP_INVALID_ARGUMENT;
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    /* Split on \n, stripping a trailing \r per line (the Kotlin
     * split on \r?\n); a trailing newline yields a trailing empty
     * piece, which the join below re-emits as a trailing \r\n. */
    std::vector<std::string> lines;
    {
        std::string cur;
        for (const char* p = sdp; ; p++) {
            if (*p == '\n' || *p == '\0') {
                if (!cur.empty() && cur[cur.size() - 1] == '\r') cur.erase(cur.size() - 1);
                lines.push_back(cur);
                cur.clear();
                if (*p == '\0') break;
            } else {
                cur.push_back(*p);
            }
        }
    }
    std::string result;
    int in_audio = 0;
    char opus_pt[16];
    opus_pt[0] = '\0';
    int wrote_fmtp = 0;
    for (size_t i = 0; i < lines.size(); i++) {
        const std::string& line = lines[i];
        if (line.compare(0, 8, "m=audio ") == 0) {
            in_audio = 1;
            opus_pt[0] = '\0';
            wrote_fmtp = 0;
            if (!result.empty()) result += "\r\n";
            result += line;
            continue;
        }
        if (in_audio && line.compare(0, 2, "m=") == 0) {
            if (opus_pt[0] != '\0' && !wrote_fmtp) {
                result += "\r\n";
                result += "a=fmtp:";
                result += opus_pt;
                result += " ";
                result += LP_SL_OPUS_FMTP;
            }
            in_audio = 0;
            if (!result.empty()) result += "\r\n";
            result += line;
            continue;
        }
        if (in_audio) {
            char pt[16];
            if (voice_opus_rtpmap_pt(line.c_str(), pt, sizeof(pt))) {
                std::strncpy(opus_pt, pt, sizeof(opus_pt) - 1);
                opus_pt[sizeof(opus_pt) - 1] = '\0';
                if (!result.empty()) result += "\r\n";
                result += "a=rtpmap:";
                result += opus_pt;
                result += " opus/48000/2";
                continue;
            }
            if (opus_pt[0] != '\0') {
                std::string prefix = "a=fmtp:";
                prefix += opus_pt;
                prefix += " ";
                if (line.compare(0, prefix.size(), prefix) == 0) {
                    if (!result.empty()) result += "\r\n";
                    result += "a=fmtp:";
                    result += opus_pt;
                    result += " ";
                    result += LP_SL_OPUS_FMTP;
                    wrote_fmtp = 1;
                    continue;
                }
            }
        }
        if (!result.empty()) result += "\r\n";
        result += line;
    }
    if (in_audio && opus_pt[0] != '\0' && !wrote_fmtp) {
        result += "\r\n";
        result += "a=fmtp:";
        result += opus_pt;
        result += " ";
        result += LP_SL_OPUS_FMTP;
    }
    if (result.size() + 1 > out_len) return LP_INVALID_ARGUMENT;
    std::memcpy(out, result.c_str(), result.size() + 1);
    return LP_OK;
}

/* --- Pure: SLData frame builders. --- */

static LpStatus sldata_copy_frame(const std::string& frame, char* out,
                                  size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    if (frame.size() + 1 > out_len) return LP_INVALID_ARGUMENT;
    std::memcpy(out, frame.c_str(), frame.size() + 1);
    return LP_OK;
}

LpStatus lp_sldata_join_frame(int32_t primary, char* out,
                              size_t out_len) {
    return sldata_copy_frame(primary ? "{\"j\":{\"p\":true}}"
                                     : "{\"j\":{\"p\":false}}",
                             out, out_len);
}

LpStatus lp_sldata_leave_frame(char* out, size_t out_len) {
    return sldata_copy_frame("{\"l\":true}", out, out_len);
}

LpStatus lp_sldata_ping_frame(char* out, size_t out_len) {
    return sldata_copy_frame("{\"ping\":true}", out, out_len);
}

static void sldata_append_pos(std::string& sb, const int32_t p[3]) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "{\"x\":%d,\"y\":%d,\"z\":%d}",
                  p[0], p[1], p[2]);
    sb += buf;
}

static void sldata_append_heading(std::string& sb, const int32_t h[4]) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "{\"x\":%d,\"y\":%d,\"z\":%d,\"w\":%d}",
                  h[0], h[1], h[2], h[3]);
    sb += buf;
}

LpStatus lp_sldata_spatial_frame(const int32_t sp[3],
                                 const int32_t sh[4],
                                 const int32_t lp[3],
                                 const int32_t lh[4],
                                 char* out, size_t out_len) {
    if (sp == nullptr || sh == nullptr || lp == nullptr || lh == nullptr)
        return LP_INVALID_ARGUMENT;
    std::string frame = "{\"sp\":";
    sldata_append_pos(frame, sp);
    frame += ",\"sh\":";
    sldata_append_heading(frame, sh);
    frame += ",\"lp\":";
    sldata_append_pos(frame, lp);
    frame += ",\"lh\":";
    sldata_append_heading(frame, lh);
    frame += "}";
    return sldata_copy_frame(frame, out, out_len);
}

LpStatus lp_sldata_mute_frame(const char* agent_id,
                              int32_t muted, char* out,
                              size_t out_len) {
    if (agent_id == nullptr || agent_id[0] == '\0') return LP_INVALID_ARGUMENT;
    std::string frame = "{\"m\":{\"";
    frame += agent_id;
    frame += muted ? "\":true}}" : "\":false}}";
    return sldata_copy_frame(frame, out, out_len);
}

LpStatus lp_sldata_gain_frame(const char* agent_id,
                              float volume, int32_t initial_join,
                              char* out, size_t out_len) {
    if (agent_id == nullptr || agent_id[0] == '\0') return LP_INVALID_ARGUMENT;
    if (!std::isfinite(volume)) return LP_INVALID_ARGUMENT;
    int scale = initial_join ? LP_SLDATA_JOIN_GAIN_SCALE
                             : LP_SLDATA_SET_GAIN_SCALE;
    /* Kotlin roundToInt(): half-to-even — std::rint, not lround. */
    int value = static_cast<int>(std::rint(static_cast<double>(volume) * scale));
    char num[32];
    std::snprintf(num, sizeof(num), "%d", value);
    std::string frame = "{\"ug\":{\"";
    frame += agent_id;
    frame += "\":";
    frame += num;
    frame += "}}";
    return sldata_copy_frame(frame, out, out_len);
}

/* --- Pure: SLData conversions + level curve. --- */

LpStatus lp_sldata_global_pos(double region_origin_x_m,
                              double region_origin_y_m,
                              float local_x, float local_y,
                              float local_z, int32_t out_xyz[3]) {
    if (out_xyz == nullptr) return LP_INVALID_ARGUMENT;
    if (!std::isfinite(region_origin_x_m) || !std::isfinite(region_origin_y_m) ||
        !std::isfinite(local_x) || !std::isfinite(local_y) ||
        !std::isfinite(local_z)) return LP_INVALID_ARGUMENT;
    out_xyz[0] = static_cast<int32_t>(std::rint((region_origin_x_m + local_x) * 100.0));
    out_xyz[1] = static_cast<int32_t>(std::rint((region_origin_y_m + local_y) * 100.0));
    out_xyz[2] = static_cast<int32_t>(std::rint(static_cast<double>(local_z) * 100.0));
    return LP_OK;
}

LpStatus lp_sldata_heading(const float q[4],
                           int32_t out_xyzw[4]) {
    if (q == nullptr || out_xyzw == nullptr) return LP_INVALID_ARGUMENT;
    for (int i = 0; i < 4; i++) {
        if (!std::isfinite(q[i])) return LP_INVALID_ARGUMENT;
        out_xyzw[i] = static_cast<int32_t>(std::rint(static_cast<double>(q[i]) * 100.0));
    }
    return LP_OK;
}

float lp_sldata_compute_level(float power_raw, int32_t vad) {
    if (std::isnan(power_raw)) return 0.0f;
    if (!vad && power_raw <= 0.0f) return 0.0f;
    float level = LP_SLDATA_LEVEL_START_POINT + power_raw * LP_SLDATA_LEVEL_SCALE;
    if (level < 0.0f) level = 0.0f;
    if (level > 1.0f) level = 1.0f;
    return level;
}

int32_t lp_sldata_is_speaking(float level, int32_t vad) {
    if (vad) return 1;
    return level >= LP_SLDATA_SPEAKING_AUDIO_LEVEL ? 1 : 0;
}

/* --- Pure: SLData inbound parse (minimal JSON reader). --- */

struct SlDataJson {
    const char* p;
    int failed;
};

static void sldata_json_ws(SlDataJson* j) {
    while (*j->p == ' ' || *j->p == '\t' || *j->p == '\n' || *j->p == '\r') j->p++;
}

/* Parse a JSON string into `out` (unescaping \" and \\ only — keys
 * here are UUIDs and the fixed "m"/"ug"/"j"/"l"/"p"/"V" names).
 * Returns 1 on success. */
static int sldata_json_string(SlDataJson* j, std::string* out) {
    if (*j->p != '"') { j->failed = 1; return 0; }
    j->p++;
    out->clear();
    while (*j->p != '\0' && *j->p != '"') {
        if (*j->p == '\\') {
            j->p++;
            if (*j->p == '"') out->push_back('"');
            else if (*j->p == '\\') out->push_back('\\');
            else if (*j->p == '/') out->push_back('/');
            else if (*j->p == 'n') out->push_back('\n');
            else if (*j->p == 't') out->push_back('\t');
            else if (*j->p == 'r') out->push_back('\r');
            else if (*j->p == 'b') out->push_back('\b');
            else if (*j->p == 'f') out->push_back('\f');
            else if (*j->p == 'u') {
                /* \uXXXX: not a UUID character — emit a placeholder
                 * so the key fails canonical validation below. */
                for (int i = 0; i < 4 && *j->p != '\0'; i++) j->p++;
                out->push_back('?');
                continue;
            } else { j->failed = 1; return 0; }
            if (*j->p != '\0') j->p++;
        } else {
            out->push_back(*j->p);
            j->p++;
        }
    }
    if (*j->p != '"') { j->failed = 1; return 0; }
    j->p++;
    return 1;
}

static void sldata_json_skip_value(SlDataJson* j);

static void sldata_json_skip_object(SlDataJson* j) {
    j->p++; /* '{' */
    sldata_json_ws(j);
    if (*j->p == '}') { j->p++; return; }
    while (1) {
        std::string key;
        sldata_json_ws(j);
        if (!sldata_json_string(j, &key)) return;
        sldata_json_ws(j);
        if (*j->p != ':') { j->failed = 1; return; }
        j->p++;
        sldata_json_skip_value(j);
        if (j->failed) return;
        sldata_json_ws(j);
        if (*j->p == ',') { j->p++; continue; }
        if (*j->p == '}') { j->p++; return; }
        j->failed = 1;
        return;
    }
}

static void sldata_json_skip_array(SlDataJson* j) {
    j->p++; /* '[' */
    sldata_json_ws(j);
    if (*j->p == ']') { j->p++; return; }
    while (1) {
        sldata_json_skip_value(j);
        if (j->failed) return;
        sldata_json_ws(j);
        if (*j->p == ',') { j->p++; continue; }
        if (*j->p == ']') { j->p++; return; }
        j->failed = 1;
        return;
    }
}

static void sldata_json_skip_value(SlDataJson* j) {
    sldata_json_ws(j);
    if (*j->p == '{') { sldata_json_skip_object(j); return; }
    if (*j->p == '[') { sldata_json_skip_array(j); return; }
    if (*j->p == '"') { std::string s; sldata_json_string(j, &s); return; }
    if (std::strncmp(j->p, "true", 4) == 0) { j->p += 4; return; }
    if (std::strncmp(j->p, "false", 5) == 0) { j->p += 5; return; }
    if (std::strncmp(j->p, "null", 4) == 0) { j->p += 4; return; }
    /* Number: JSON number grammar, loosely. */
    if (*j->p == '-' || (*j->p >= '0' && *j->p <= '9')) {
        if (*j->p == '-') j->p++;
        while ((*j->p >= '0' && *j->p <= '9') || *j->p == '.' ||
               *j->p == 'e' || *j->p == 'E' || *j->p == '+' || *j->p == '-') j->p++;
        return;
    }
    j->failed = 1;
}

static int sldata_uuid_canonical(const char* s) {
    if (std::strlen(s) != 36) return 0;
    for (int i = 0; i < 36; i++) {
        char c = s[i];
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (c != '-') return 0;
        } else if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) {
            return 0;
        }
    }
    return 1;
}

static void sldata_push_event(std::vector<LpSlDataInboundEvent>* events,
                              int32_t kind, const char* agent_id) {
    LpSlDataInboundEvent e;
    e.kind = kind;
    std::memset(e.agent_id, 0, sizeof(e.agent_id));
    std::strncpy(e.agent_id, agent_id, sizeof(e.agent_id) - 1);
    e.primary = 0;
    e.level = 0.0f;
    e.speaking = 0;
    e.muted = 0;
    e.gain = 0;
    events->push_back(e);
}

LpStatus lp_sldata_parse_inbound(const char* text,
                                 LpSlDataInboundEvent* out,
                                 size_t capacity,
                                 size_t* out_count) {
    if (text == nullptr) return LP_INVALID_ARGUMENT;
    if (out == nullptr || out_count == nullptr) return LP_INVALID_ARGUMENT;
    std::vector<LpSlDataInboundEvent> events;
    SlDataJson j;
    j.p = text;
    j.failed = 0;
    sldata_json_ws(&j);
    if (*j.p != '{') {
        *out_count = 0; /* not JSON / not an object: zero events */
        return LP_OK;
    }
    j.p++; /* '{' */
    sldata_json_ws(&j);
    if (*j.p == '}') {
        j.p++;
        *out_count = 0;
        return LP_OK;
    }
    while (1) {
        std::string key;
        sldata_json_ws(&j);
        if (!sldata_json_string(&j, &key)) break;
        sldata_json_ws(&j);
        if (*j.p != ':') { j.failed = 1; break; }
        j.p++;
        sldata_json_ws(&j);
        if (key == "m" || key == "ug") {
            /* Map form: {"<uuid>": bool/int}. */
            int is_mute = (key == "m");
            if (*j.p != '{') { sldata_json_skip_value(&j); }
            else {
                j.p++;
                sldata_json_ws(&j);
                if (*j.p == '}') { j.p++; }
                else {
                    while (1) {
                        std::string id;
                        sldata_json_ws(&j);
                        if (!sldata_json_string(&j, &id)) break;
                        sldata_json_ws(&j);
                        if (*j.p != ':') { j.failed = 1; break; }
                        j.p++;
                        sldata_json_ws(&j);
                        int ok = sldata_uuid_canonical(id.c_str());
                        if (is_mute) {
                            int muted = 0;
                            if (std::strncmp(j.p, "true", 4) == 0) { muted = 1; j.p += 4; }
                            else if (std::strncmp(j.p, "false", 5) == 0) { j.p += 5; }
                            else sldata_json_skip_value(&j);
                            if (ok && !j.failed) {
                                sldata_push_event(&events, LP_SLDATA_MODERATOR_MUTE, id.c_str());
                                events.back().muted = muted;
                            }
                        } else {
                            int gain = 0;
                            if (*j.p == '"') {
                                std::string s;
                                if (sldata_json_string(&j, &s)) gain = std::atoi(s.c_str());
                            } else {
                                char* end = nullptr;
                                long v = std::strtol(j.p, &end, 10);
                                if (end != j.p) { gain = static_cast<int>(v); j.p = end; }
                                else sldata_json_skip_value(&j);
                            }
                            if (ok && !j.failed) {
                                sldata_push_event(&events, LP_SLDATA_MODERATOR_GAIN, id.c_str());
                                events.back().gain = gain;
                            }
                        }
                        if (j.failed) break;
                        sldata_json_ws(&j);
                        if (*j.p == ',') { j.p++; continue; }
                        if (*j.p == '}') { j.p++; break; }
                        j.failed = 1;
                        break;
                    }
                }
            }
        } else if (sldata_uuid_canonical(key.c_str())) {
            /* Peer entry: {"j":{"p":bool}, "l":bool, "p":num, "V":bool}. */
            if (*j.p != '{') { sldata_json_skip_value(&j); }
            else {
                j.p++;
                sldata_json_ws(&j);
                int has_join = 0, join_primary = 0;
                int has_leave = 0;
                int has_level = 0;
                double power = 0.0;
                int vad = 0;
                if (*j.p == '}') { j.p++; }
                else {
                    while (1) {
                        std::string pk;
                        sldata_json_ws(&j);
                        if (!sldata_json_string(&j, &pk)) break;
                        sldata_json_ws(&j);
                        if (*j.p != ':') { j.failed = 1; break; }
                        j.p++;
                        sldata_json_ws(&j);
                        if (pk == "j") {
                            if (*j.p == '{') {
                                j.p++;
                                sldata_json_ws(&j);
                                if (*j.p == '}') { j.p++; }
                                else {
                                    while (1) {
                                        std::string jk;
                                        sldata_json_ws(&j);
                                        if (!sldata_json_string(&j, &jk)) break;
                                        sldata_json_ws(&j);
                                        if (*j.p != ':') { j.failed = 1; break; }
                                        j.p++;
                                        sldata_json_ws(&j);
                                        if (jk == "p") {
                                            if (std::strncmp(j.p, "true", 4) == 0) { join_primary = 1; j.p += 4; }
                                            else if (std::strncmp(j.p, "false", 5) == 0) { j.p += 5; }
                                            else sldata_json_skip_value(&j);
                                        } else sldata_json_skip_value(&j);
                                        if (j.failed) break;
                                        sldata_json_ws(&j);
                                        if (*j.p == ',') { j.p++; continue; }
                                        if (*j.p == '}') { j.p++; break; }
                                        j.failed = 1;
                                        break;
                                    }
                                }
                                has_join = 1;
                            } else sldata_json_skip_value(&j);
                        } else if (pk == "l") {
                            if (std::strncmp(j.p, "true", 4) == 0) { has_leave = 1; j.p += 4; }
                            else if (std::strncmp(j.p, "false", 5) == 0) { j.p += 5; }
                            else sldata_json_skip_value(&j);
                        } else if (pk == "p") {
                            has_level = 1;
                            char* end = nullptr;
                            double v = std::strtod(j.p, &end);
                            if (end != j.p) { power = v; j.p = end; }
                            else sldata_json_skip_value(&j);
                        } else if (pk == "V") {
                            has_level = 1;
                            if (std::strncmp(j.p, "true", 4) == 0) { vad = 1; j.p += 4; }
                            else if (std::strncmp(j.p, "false", 5) == 0) { j.p += 5; }
                            else sldata_json_skip_value(&j);
                        } else sldata_json_skip_value(&j);
                        if (j.failed) break;
                        sldata_json_ws(&j);
                        if (*j.p == ',') { j.p++; continue; }
                        if (*j.p == '}') { j.p++; break; }
                        j.failed = 1;
                        break;
                    }
                }
                if (!j.failed) {
                    if (has_join) {
                        sldata_push_event(&events, LP_SLDATA_PEER_JOINED, key.c_str());
                        events.back().primary = join_primary;
                    }
                    if (has_leave) {
                        sldata_push_event(&events, LP_SLDATA_PEER_LEFT, key.c_str());
                    }
                    if (has_level) {
                        float level = lp_sldata_compute_level(static_cast<float>(power), vad);
                        sldata_push_event(&events, LP_SLDATA_PEER_LEVEL, key.c_str());
                        events.back().level = level;
                        events.back().speaking = lp_sldata_is_speaking(level, vad);
                    }
                }
            }
        } else {
            sldata_json_skip_value(&j);
        }
        if (j.failed) break;
        sldata_json_ws(&j);
        if (*j.p == ',') { j.p++; continue; }
        if (*j.p == '}') { j.p++; break; }
        j.failed = 1;
        break;
    }
    if (j.failed) {
        /* Malformed JSON overall: the core returns empty, never throws. */
        *out_count = 0;
        return LP_OK;
    }
    if (events.size() > capacity) return LP_INVALID_ARGUMENT;
    for (size_t i = 0; i < events.size(); i++) out[i] = events[i];
    *out_count = events.size();
    return LP_OK;
}

/* --- Pure: grid STUN defaults. --- */

static std::string voice_grid_key_norm(const char* grid_key) {
    std::string g;
    if (grid_key == nullptr) return g;
    const char* p = grid_key;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    const char* end = p + std::strlen(p);
    while (end > p && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\n' || end[-1] == '\r')) end--;
    for (const char* q = p; q < end; q++) {
        char c = *q;
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        g.push_back(c);
    }
    return g;
}

int32_t lp_voice_default_stun_count(const char* grid_key) {
    std::string g = voice_grid_key_norm(grid_key);
    if (g.empty()) return 0;
    return g == "agni" ? 3 : 2;
}

LpStatus lp_voice_default_stun_server(const char* grid_key,
                                      int32_t index, char* out,
                                      size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    std::string g = voice_grid_key_norm(grid_key);
    if (g.empty()) return LP_INVALID_ARGUMENT;
    int32_t count = lp_voice_default_stun_count(grid_key);
    if (index < 0 || index >= count) return LP_INVALID_ARGUMENT;
    std::string url = "stun:stun";
    url += static_cast<char>('1' + index);
    url += ".";
    url += g;
    url += ".secondlife.io:3478";
    if (url.size() + 1 > out_len) return LP_INVALID_ARGUMENT;
    std::memcpy(out, url.c_str(), url.size() + 1);
    return LP_OK;
}

/* ---- U-32 voice media engine: the pure APM resolver — stub. ------ */
/* The four lp_voice_apm_* / lp_voice_engine_* functions are pure
 * (VoiceApmConfig.fromSettings, session 272), so the stub computes
 * them for real and the harness checks the trunk's
 * VoiceApmConfigTest vectors against them. There is no engine here:
 * lp_voice_processing_apply (cycle 18) still returns LP_NOT_LINKED,
 * lp_voice_engine_installed (cycle 69) still writes 0 with LP_OK,
 * and joins still fail cleanly as LP_NOT_LINKED — the resolver is
 * the plan, not the engine. */
static void u32_fill_apm(LpVoiceApmConfig* out, int32_t echo,
                         int32_t agc, int32_t ns_level) {
    out->echo_canceller_enabled = echo ? 1 : 0;
    out->echo_canceller_mobile_mode = 0; /* viewer never enables it */
    out->gain_controller1_enabled = 0;   /* AGC2 replaces AGC1 */
    out->gain_controller2_enabled = agc ? 1 : 0;
    out->gain_controller2_adaptive_digital = 1; /* always true */
    out->high_pass_filter_enabled = 1;          /* always true */
    out->transient_suppression_enabled = 1;     /* always true */
    out->noise_suppression_enabled = (ns_level != LP_APM_NS_NONE) ? 1 : 0;
    out->noise_suppression_level =
        static_cast<LpVoiceApmNsLevel>(ns_level);
    out->pipeline_multi_channel_render = 1;  /* always multi-channel */
    out->pipeline_multi_channel_capture = 1; /* always multi-channel */
    out->sample_rate_hz = LP_VOICE_APM_SAMPLE_RATE_HZ;
    out->channels = LP_VOICE_APM_CHANNELS;
}

LpStatus lp_voice_apm_from_settings(
        const LpVoiceProcessingSettings* settings,
        LpVoiceApmConfig* out) {
    if (settings == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* Defensive coerce into 0..4, like the trunk's coerceIn: the
     * U-62 parse already clamps, so an out-of-range level can only
     * arrive from a hand-built struct. Below -> NONE (disabled),
     * above -> VERY_HIGH. */
    int32_t level = settings->noise_suppression_level;
    if (level < LP_VOICE_NS_NONE) level = LP_VOICE_NS_NONE;
    if (level > LP_VOICE_NS_VERY_HIGH) level = LP_VOICE_NS_VERY_HIGH;
    u32_fill_apm(out, settings->echo_cancellation,
                 settings->automatic_gain_control, level);
    return LP_OK;
}

LpStatus lp_voice_apm_defaults(LpVoiceApmConfig* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* The viewer initial Config: echo on, AGC on, NS VeryHigh. */
    u32_fill_apm(out, 1, 1, LP_APM_NS_VERY_HIGH);
    return LP_OK;
}

int32_t lp_voice_engine_requires_max_bundle(void) {
    /* Platform-neutral obligation: the engine must set
     * max-bundle-equivalent bundling explicitly; never rely on a
     * platform default. The Java-SDK BALANCED trap does not
     * transfer — only the obligation does. */
    return 1;
}

int32_t lp_voice_apm_hardware_processing_off(void) {
    /* Viewer line: built-in hardware NS/AGC/AEC disabled entirely,
     * software APM only + custom capture post-processor. */
    return 1;
}

/* ---- U-32 voice media engine — THE ADAPTER (mirror cycle 73). --- */
/* Pure contract pins only — no engine exists here, so every pin is
 * a constant the real engine must honour. The ADM hardware-flag
 * divergence (the Android adapter passes the processing settings
 * into the JavaAudioDeviceModule; the viewer line disables hardware
 * processing entirely) is recorded in the header, not resolved
 * here: the Linux engine follows the viewer line. */
int32_t lp_voice_adapter_ice_gather_once(void) {
    /* GATHER_ONCE, set explicitly at peer-connection creation. */
    return 1;
}

int32_t lp_voice_adapter_listen_only_without_mic(void) {
    /* No mic permission: skip the mic track, still negotiate
     * audio receive — the join proceeds listen-only. */
    return 1;
}

int32_t lp_voice_adapter_data_channel_ordered(void) {
    /* "SLData": ordered = true, negotiated = false, created
     * before createOffer, text frames only. */
    return 1;
}

/* ---- Phase 6 XR seam (design §9 / U-33), mirror cycle 71. -------- */
/* The seam is pure (XrCameraRig + XrSessionController + the probe
 * surface, session 274), so the stub computes it for real and the
 * harness checks the trunk's XrCameraRigTest / XrSessionTest
 * vectors against it. There is no runtime here: lp_xr_probe_no_runtime
 * answers Absent honestly, and no native session / swapchain /
 * controller-profile / loader symbol exists anywhere in this repo —
 * bridge step 2 is device-gated and still to build. */
static int xr_all_finite(const double* v, int n) {
    for (int i = 0; i < n; i++) {
        if (!std::isfinite(v[i])) return 0;
    }
    return 1;
}

/* v' = v + w·t + q.xyz × t, t = 2·(q.xyz × v) — the trunk formula.
 * q is normalised first; a zero-norm quaternion is the identity. */
static void xr_rotate(const double q[4], const double v[3],
                      double out[3]) {
    double n = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] +
                         q[3] * q[3]);
    if (n < 1e-9) {
        out[0] = v[0];
        out[1] = v[1];
        out[2] = v[2];
        return;
    }
    double x = q[0] / n;
    double y = q[1] / n;
    double z = q[2] / n;
    double w = q[3] / n;
    double tx = 2.0 * (y * v[2] - z * v[1]);
    double ty = 2.0 * (z * v[0] - x * v[2]);
    double tz = 2.0 * (x * v[1] - y * v[0]);
    out[0] = v[0] + w * tx + (y * tz - z * ty);
    out[1] = v[1] + w * ty + (z * tx - x * tz);
    out[2] = v[2] + w * tz + (x * ty - y * tx);
}

LpXrGraphicsBinding lp_xr_graphics_binding(void) {
    return LP_XR_GRAPHICS_BINDING_VULKAN;
}

LpXrReferenceSpace lp_xr_reference_space(void) {
    return LP_XR_REFERENCE_SPACE_LOCAL;
}

LpStatus lp_xr_rotate_vector(const double q[4], const double v[3],
                             double out[3]) {
    if (q == nullptr || v == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    if (!xr_all_finite(q, 4) || !xr_all_finite(v, 3)) {
        return LP_INVALID_ARGUMENT;
    }
    xr_rotate(q, v, out);
    return LP_OK;
}

LpStatus lp_xr_eye_view(const double head_position[3],
                        const double head_orientation[4],
                        LpXrEye eye, double ipd_meters,
                        LpXrEyeView* out) {
    if (head_position == nullptr || head_orientation == nullptr ||
        out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    if (!xr_all_finite(head_position, 3) ||
        !xr_all_finite(head_orientation, 4)) {
        return LP_INVALID_ARGUMENT;
    }
    if (!std::isfinite(ipd_meters) || ipd_meters < 0.0) {
        return LP_INVALID_ARGUMENT;
    }
    if (eye != LP_XR_EYE_LEFT && eye != LP_XR_EYE_RIGHT) {
        return LP_INVALID_ARGUMENT;
    }
    static const double kForward[3] = {1.0, 0.0, 0.0};
    static const double kUp[3] = {0.0, 0.0, 1.0};
    static const double kRight[3] = {0.0, 1.0, 0.0};
    double forward[3];
    double up[3];
    double right[3];
    xr_rotate(head_orientation, kForward, forward);
    xr_rotate(head_orientation, kUp, up);
    xr_rotate(head_orientation, kRight, right);
    double half = ipd_meters / 2.0;
    double sign = (eye == LP_XR_EYE_LEFT) ? -1.0 : 1.0;
    for (int i = 0; i < 3; i++) {
        out->eye[i] = head_position[i] + sign * half * right[i];
        out->target[i] = out->eye[i] + forward[i];
        out->up[i] = up[i];
    }
    return LP_OK;
}

LpStatus lp_xr_flat_eye_views(const double eye[3],
                              const double target[3],
                              const double up[3],
                              LpXrEyeView* out_left,
                              LpXrEyeView* out_right) {
    if (eye == nullptr || target == nullptr || up == nullptr ||
        out_left == nullptr || out_right == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    if (!xr_all_finite(eye, 3) || !xr_all_finite(target, 3) ||
        !xr_all_finite(up, 3)) {
        return LP_INVALID_ARGUMENT;
    }
    for (int i = 0; i < 3; i++) {
        out_left->eye[i] = eye[i];
        out_left->target[i] = target[i];
        out_left->up[i] = up[i];
        out_right->eye[i] = eye[i];
        out_right->target[i] = target[i];
        out_right->up[i] = up[i];
    }
    return LP_OK;
}

/* Shared asymmetric-frustum builder: row-major 4x4, OpenGL clip
 * convention (near -> NDC z -1, far -> +1). */
static void xr_frustum(double left, double right, double bottom,
                       double top, double near, double far,
                       double out[16]) {
    for (int i = 0; i < 16; i++) out[i] = 0.0;
    out[0] = 2.0 * near / (right - left);
    out[2] = (right + left) / (right - left);
    out[5] = 2.0 * near / (top - bottom);
    out[6] = (top + bottom) / (top - bottom);
    out[10] = -(far + near) / (far - near);
    out[11] = -2.0 * far * near / (far - near);
    out[14] = -1.0;
}

LpStatus lp_xr_fov_to_projection(const LpXrFov* fov, double near,
                                 double far, double out[16]) {
    if (fov == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    if (!std::isfinite(fov->angle_left) ||
        !std::isfinite(fov->angle_right) ||
        !std::isfinite(fov->angle_up) ||
        !std::isfinite(fov->angle_down)) {
        return LP_INVALID_ARGUMENT;
    }
    if (!(near > 0.0) || !std::isfinite(near) || !(far > near) ||
        !std::isfinite(far)) {
        return LP_INVALID_ARGUMENT;
    }
    double left = near * std::tan(fov->angle_left);
    double right = near * std::tan(fov->angle_right);
    double bottom = near * std::tan(fov->angle_down);
    double top = near * std::tan(fov->angle_up);
    if (!(right > left && top > bottom)) {
        return LP_INVALID_ARGUMENT;
    }
    xr_frustum(left, right, bottom, top, near, far, out);
    return LP_OK;
}

LpStatus lp_xr_symmetric_projection(double vertical_fov_radians,
                                    double aspect, double near,
                                    double far, double out[16]) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    if (!(vertical_fov_radians > 0.0) ||
        !(vertical_fov_radians < 3.14159265358979323846) ||
        !std::isfinite(vertical_fov_radians)) {
        return LP_INVALID_ARGUMENT;
    }
    if (!(aspect > 0.0) || !std::isfinite(aspect)) {
        return LP_INVALID_ARGUMENT;
    }
    if (!(near > 0.0) || !std::isfinite(near) || !(far > near) ||
        !std::isfinite(far)) {
        return LP_INVALID_ARGUMENT;
    }
    double top = near * std::tan(vertical_fov_radians / 2.0);
    double right = top * aspect;
    xr_frustum(-right, right, -top, top, near, far, out);
    return LP_OK;
}

LpStatus lp_xr_project(const double m[16], double x, double y,
                       double z, double out_ndc[3]) {
    if (m == nullptr || out_ndc == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    if (!xr_all_finite(m, 16) || !std::isfinite(x) ||
        !std::isfinite(y) || !std::isfinite(z)) {
        return LP_INVALID_ARGUMENT;
    }
    double w = m[12] * x + m[13] * y + m[14] * z + m[15];
    if (w == 0.0 || !std::isfinite(w)) {
        return LP_INVALID_ARGUMENT;
    }
    out_ndc[0] = (m[0] * x + m[1] * y + m[2] * z + m[3]) / w;
    out_ndc[1] = (m[4] * x + m[5] * y + m[6] * z + m[7]) / w;
    out_ndc[2] = (m[8] * x + m[9] * y + m[10] * z + m[11]) / w;
    return LP_OK;
}

LpStatus lp_xr_probe_no_runtime(LpXrProbeResult* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    out->kind = LP_XR_PROBE_ABSENT;
    out->runtime_name[0] = '\0';
    std::strncpy(out->reason, LP_XR_NO_RUNTIME_REASON,
                 sizeof(out->reason) - 1);
    out->reason[sizeof(out->reason) - 1] = '\0';
    /* No native probe ran on this machine, so no XrResult code is
     * invented — exactly the trunk's NoRuntimeXrProbe. */
    out->has_xr_result = 0;
    out->xr_result = 0;
    return LP_OK;
}

/* The controller: pure state machine, no native handle. The struct
 * lives here (opaque to callers) because the stub IS the stand-in
 * .so; the real base export will own the same shape behind the
 * same ABI. */
struct LpXrSessionController {
    LpXrProbeFn probe;
    void* probe_ctx;
    LpXrSessionState state;
    char runtime_name[256];
    char last_error[512];
};

LpStatus lp_xr_controller_create(LpXrProbeFn probe, void* probe_ctx,
                                 LpXrSessionController** out) {
    if (probe == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    LpXrSessionController* c =
        static_cast<LpXrSessionController*>(std::malloc(sizeof(*c)));
    if (c == nullptr) return LP_NOT_LINKED; /* allocation failure */
    c->probe = probe;
    c->probe_ctx = probe_ctx;
    c->state = LP_XR_STATE_IDLE;
    c->runtime_name[0] = '\0';
    c->last_error[0] = '\0';
    *out = c;
    return LP_OK;
}

LpStatus lp_xr_controller_destroy(LpXrSessionController* controller) {
    if (controller == nullptr) return LP_OK;
    std::free(controller);
    return LP_OK;
}

LpStatus lp_xr_controller_probe_runtime(
        LpXrSessionController* controller) {
    if (controller == nullptr) return LP_INVALID_ARGUMENT;
    if (controller->state != LP_XR_STATE_IDLE) {
        return LP_ILLEGAL_STATE;
    }
    controller->state = LP_XR_STATE_PROBING;
    LpXrProbeResult result = controller->probe(controller->probe_ctx);
    switch (result.kind) {
        case LP_XR_PROBE_PRESENT:
            std::strncpy(controller->runtime_name, result.runtime_name,
                         sizeof(controller->runtime_name) - 1);
            controller->runtime_name[sizeof(controller->runtime_name) -
                                     1] = '\0';
            controller->state = LP_XR_STATE_READY;
            break;
        case LP_XR_PROBE_ABSENT:
        case LP_XR_PROBE_LOADER_MISSING:
            controller->runtime_name[0] = '\0';
            controller->state = LP_XR_STATE_NO_RUNTIME;
            break;
        case LP_XR_PROBE_ERROR:
        default:
            /* A probe that throws is latched as ERROR with the
             * failure kept in last_error — state, never thrown. */
            std::strncpy(controller->last_error, result.reason,
                         sizeof(controller->last_error) - 1);
            controller->last_error[sizeof(controller->last_error) - 1] =
                '\0';
            controller->state = LP_XR_STATE_ERROR;
            break;
    }
    return LP_OK;
}

LpStatus lp_xr_controller_begin_session(
        LpXrSessionController* controller) {
    if (controller == nullptr) return LP_INVALID_ARGUMENT;
    if (controller->state != LP_XR_STATE_READY) {
        return LP_ILLEGAL_STATE;
    }
    controller->state = LP_XR_STATE_SESSION_RUNNING;
    return LP_OK;
}

LpStatus lp_xr_controller_end_session(
        LpXrSessionController* controller) {
    if (controller == nullptr) return LP_INVALID_ARGUMENT;
    if (controller->state != LP_XR_STATE_SESSION_RUNNING) {
        return LP_ILLEGAL_STATE;
    }
    controller->state = LP_XR_STATE_SESSION_STOPPED;
    return LP_OK;
}

LpStatus lp_xr_controller_reset(LpXrSessionController* controller) {
    if (controller == nullptr) return LP_INVALID_ARGUMENT;
    if (controller->state != LP_XR_STATE_NO_RUNTIME &&
        controller->state != LP_XR_STATE_SESSION_STOPPED &&
        controller->state != LP_XR_STATE_ERROR) {
        return LP_ILLEGAL_STATE;
    }
    controller->state = LP_XR_STATE_IDLE;
    controller->runtime_name[0] = '\0';
    controller->last_error[0] = '\0';
    return LP_OK;
}

LpStatus lp_xr_controller_state(const LpXrSessionController* controller,
                                LpXrSessionState* out) {
    if (controller == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    *out = controller->state;
    return LP_OK;
}

LpStatus lp_xr_controller_runtime_name(
        const LpXrSessionController* controller,
        char* buf, size_t buf_len) {
    if (controller == nullptr || buf == nullptr || buf_len == 0) {
        return LP_INVALID_ARGUMENT;
    }
    std::strncpy(buf, controller->runtime_name, buf_len - 1);
    buf[buf_len - 1] = '\0';
    return LP_OK;
}

LpStatus lp_xr_controller_last_error(
        const LpXrSessionController* controller,
        char* buf, size_t buf_len) {
    if (controller == nullptr || buf == nullptr || buf_len == 0) {
        return LP_INVALID_ARGUMENT;
    }
    std::strncpy(buf, controller->last_error, buf_len - 1);
    buf[buf_len - 1] = '\0';
    return LP_OK;
}

/* ---- Phase 6 XR spike, step 2 — THE SESSION MANAGER (cycle 73). - */
/* Pure quaternion / status helpers only — the manager's runtime
 * probe, sensor, session creation, swapchain and frame loop need
 * a loader + a runtime, neither of which exists here. */
LpStatus lp_xr_quat_multiply(const double a[4], const double b[4],
                             double out[4]) {
    if (a == nullptr || b == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    if (!xr_all_finite(a, 4) || !xr_all_finite(b, 4)) {
        return LP_INVALID_ARGUMENT;
    }
    /* Hamilton product a (x) b, [x, y, z, w]. */
    out[0] = a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1];
    out[1] = a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0];
    out[2] = a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3];
    out[3] = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];
    return LP_OK;
}

LpStatus lp_xr_quat_conjugate(const double q[4], double out[4]) {
    if (q == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    if (!xr_all_finite(q, 4)) {
        return LP_INVALID_ARGUMENT;
    }
    out[0] = -q[0];
    out[1] = -q[1];
    out[2] = -q[2];
    out[3] = q[3];
    return LP_OK;
}

LpStatus lp_xr_head_yaw_pitch(const double q[4],
                              double* yaw_deg_out,
                              double* pitch_deg_out) {
    if (q == nullptr || yaw_deg_out == nullptr ||
        pitch_deg_out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    if (!xr_all_finite(q, 4)) {
        return LP_INVALID_ARGUMENT;
    }
    /* The trunk's onSensorChanged formulas, in degrees. The
     * quaternion is normalised first (the same rule as
     * lp_xr_rotate_vector); a zero-norm quaternion reads as
     * (0, 0). */
    double n = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2] +
                         q[3] * q[3]);
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    double w = 1.0;
    if (n >= 1e-9) {
        x = q[0] / n;
        y = q[1] / n;
        z = q[2] / n;
        w = q[3] / n;
    }
    double sin_p = 2.0 * (w * y - z * x);
    if (sin_p > 1.0) sin_p = 1.0;
    if (sin_p < -1.0) sin_p = -1.0;
    double yaw;
    if (sin_p == 1.0 || sin_p == -1.0) {
        /* Gimbal lock (pitch exactly +/-90deg): the atan2
         * denominator vanishes and its 0-vs-180 answer flips on
         * floating-point rounding, so yaw is DEFINED as 0 here —
         * the trunk has no test for this edge and the raw
         * formula's answer is not portable. */
        yaw = 0.0;
    } else {
        yaw = std::atan2(2.0 * (w * z + x * y),
                         1.0 - 2.0 * (y * y + z * z));
    }
    double pitch = std::asin(sin_p);
    const double kRadToDeg = 180.0 / 3.14159265358979323846;
    *yaw_deg_out = yaw * kRadToDeg;
    *pitch_deg_out = pitch * kRadToDeg;
    return LP_OK;
}

LpStatus lp_xr_runtime_status_no_runtime(LpXrRuntimeStatus* out) {
    if (out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    out->openxr_detected = 0;
    std::strncpy(out->runtime_name, LP_XR_NO_RUNTIME_REASON,
                 sizeof(out->runtime_name) - 1);
    out->runtime_name[sizeof(out->runtime_name) - 1] = '\0';
    /* No phone IMU on Linux — head tracking comes from the
     * runtime through the loader, never from a sensor. */
    out->has_rotation_sensor = 0;
    out->tracking_active = 0;
    out->head_yaw_deg = 0.0f;
    out->head_pitch_deg = 0.0f;
    return LP_OK;
}

/* ---- SLurl link + coordinate parsing (mirror cycle 74) — stub. --- */
/* The parser is PURE, so the stub computes it for real — transcribed
 * function-for-function from SlurlParser.kt (Android remote main
 * 9fc18230, blob f7bc67808c29), in the same way the mesh-LOD
 * resolver, the light-fade visibility and the camera presets are
 * computed by the stub. The four trunk tests (ToolsTest.kt,
 * blob d32a71d61d18) are reproduced vector-for-vector by
 * tools/cycle74_harness.cpp. Only lp_slurl_teleport is a session
 * verb: it fails honestly as LP_NOT_LINKED (1) until the real
 * .so exists — no session, no MapNameRequest, no TeleportLocation
 * -Request was ever sent. A caller that mistakes a stub return
 * for a live login or teleport is wrong about every destination:
 * nothing reached the grid. */

namespace {

bool slurl_is_space(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' ||
           c == '\f';
}

bool slurl_is_digit(char c) { return c >= '0' && c <= '9'; }

std::string slurl_trim(const std::string& s) {
    size_t begin = 0;
    while (begin < s.size() && slurl_is_space(s[begin])) begin++;
    size_t end = s.size();
    while (end > begin && slurl_is_space(s[end - 1])) end--;
    return s.substr(begin, end - begin);
}

std::string slurl_trim_slashes(const std::string& s) {
    size_t begin = 0;
    while (begin < s.size() && s[begin] == '/') begin++;
    size_t end = s.size();
    while (end > begin && s[end - 1] == '/') end--;
    return s.substr(begin, end - begin);
}

std::string slurl_lower(const std::string& s) {
    std::string out = s;
    for (char& c : out) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return out;
}

bool slurl_starts_with_ci(const std::string& s, const char* prefix) {
    const size_t n = std::strlen(prefix);
    if (s.size() < n) return false;
    for (size_t i = 0; i < n; i++) {
        char a = s[i], b = prefix[i];
        if (a >= 'A' && a <= 'Z') a = static_cast<char>(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z') b = static_cast<char>(b - 'A' + 'a');
        if (a != b) return false;
    }
    return true;
}

bool slurl_equals_ci(const std::string& a, const char* b) {
    return a.size() == std::strlen(b) && slurl_starts_with_ci(a, b);
}

bool slurl_ends_with(const std::string& s, const char* suffix) {
    const size_t n = std::strlen(suffix);
    if (s.size() < n) return false;
    return s.compare(s.size() - n, n, suffix) == 0;
}

std::string slurl_strip_query_fragment(const std::string& s) {
    size_t cut = s.find_first_of("?#");
    return cut == std::string::npos ? s : s.substr(0, cut);
}

std::vector<std::string> slurl_split(const std::string& s, char sep) {
    std::vector<std::string> parts;
    size_t start = 0;
    while (true) {
        size_t at = s.find(sep, start);
        if (at == std::string::npos) {
            parts.push_back(s.substr(start));
            break;
        }
        parts.push_back(s.substr(start, at - start));
        start = at + 1;
    }
    return parts;
}

int slurl_hex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* Strict UTF-8 validation (the trunk's decoder REPORTs on
 * malformed input): overlong forms, surrogates and code points
 * past U+10FFFF all fail. The bytes are kept as-is once valid —
 * the region check below admits ASCII only, so a decoded
 * non-ASCII letter fails there, exactly as in the trunk. */
bool slurl_utf8_valid(const std::string& s) {
    size_t i = 0;
    while (i < s.size()) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            i++;
            continue;
        }
        size_t extra;
        uint32_t cp, min_cp;
        if ((c & 0xE0) == 0xC0) {
            extra = 1;
            cp = c & 0x1F;
            min_cp = 0x80;
        } else if ((c & 0xF0) == 0xE0) {
            extra = 2;
            cp = c & 0x0F;
            min_cp = 0x800;
        } else if ((c & 0xF8) == 0xF0) {
            extra = 3;
            cp = c & 0x07;
            min_cp = 0x10000;
        } else {
            return false;
        }
        if (i + extra >= s.size()) return false;
        for (size_t k = 1; k <= extra; k++) {
            unsigned char cc = static_cast<unsigned char>(s[i + k]);
            if ((cc & 0xC0) != 0x80) return false;
            cp = (cp << 6) | (cc & 0x3F);
        }
        if (cp < min_cp) return false; /* overlong */
        if (cp >= 0xD800 && cp <= 0xDFFF) return false; /* surrogate */
        if (cp > 0x10FFFF) return false;
        i += extra + 1;
    }
    return true;
}

bool slurl_decode_percent_utf8(const std::string& value,
                               std::string* out) {
    if (value.find('%') == std::string::npos) {
        *out = value;
        return true;
    }
    std::string bytes;
    for (size_t i = 0; i < value.size();) {
        char ch = value[i];
        if (ch == '%') {
            if (i + 2 >= value.size()) return false;
            int hi = slurl_hex(value[i + 1]);
            int lo = slurl_hex(value[i + 2]);
            if (hi < 0 || lo < 0) return false;
            bytes.push_back(static_cast<char>((hi << 4) | lo));
            i += 3;
        } else {
            bytes.push_back(ch);
            i++;
        }
    }
    if (!slurl_utf8_valid(bytes)) return false;
    *out = bytes;
    return true;
}

/* HOST_AUTHORITY_REGEX: (\[[0-9a-fA-F:]+\]|[A-Za-z0-9.-]+)
 * (:\d{1,5})? — full match. */
bool slurl_host_authority(const std::string& host) {
    if (host.empty()) return false;
    size_t i = 0;
    if (host[0] == '[') {
        size_t close = host.find(']');
        if (close == std::string::npos || close == 1) return false;
        for (size_t k = 1; k < close; k++) {
            char c = host[k];
            bool ok = slurl_is_digit(c) ||
                      (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F') ||
                      c == ':';
            if (!ok) return false;
        }
        i = close + 1;
    } else {
        while (i < host.size()) {
            char c = host[i];
            bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                      slurl_is_digit(c) || c == '.' || c == '-';
            if (!ok) break;
            i++;
        }
        if (i == 0) return false;
    }
    if (i == host.size()) return true;
    if (host[i] != ':') return false;
    i++;
    size_t digits = 0;
    while (i < host.size() && slurl_is_digit(host[i])) {
        i++;
        digits++;
    }
    return digits >= 1 && digits <= 5 && i == host.size();
}

/* REGION_NAME_REGEX: [\w .'-]{1,64} with ASCII \w. */
bool slurl_region_name_ok(const std::string& region) {
    if (region.size() < 1 ||
        region.size() > static_cast<size_t>(LP_SLURL_REGION_MAX_LEN)) {
        return false;
    }
    for (unsigned char c : region) {
        bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                  (c >= '0' && c <= '9') || c == '_' || c == ' ' ||
                  c == '.' || c == '\'' || c == '-';
        if (!ok) return false;
    }
    return true;
}

/* parseCoordinate: an integer, else a finite double rounded to
 * the nearest integer (Kotlin roundToInt — ties toward
 * +infinity; std::round agrees on every value that survives
 * the caller's clamp, and a negative tie differs pre-clamp
 * only, both forms clamping to 0). The token shape is
 * validated first: strtod would accept "0x10", "NaN" and
 * "Infinity", all of which the trunk rejects. */
bool slurl_parse_coordinate(const std::string& token, long* value_out) {
    std::string s = slurl_trim(token);
    if (s.empty()) return false;
    size_t i = 0;
    if (s[i] == '+' || s[i] == '-') i++;
    bool digits = false;
    while (i < s.size() && slurl_is_digit(s[i])) {
        i++;
        digits = true;
    }
    if (i < s.size() && s[i] == '.') {
        i++;
        while (i < s.size() && slurl_is_digit(s[i])) {
            i++;
            digits = true;
        }
    }
    if (!digits) return false;
    if (i < s.size() && (s[i] == 'e' || s[i] == 'E')) {
        i++;
        if (i < s.size() && (s[i] == '+' || s[i] == '-')) i++;
        bool exp_digits = false;
        while (i < s.size() && slurl_is_digit(s[i])) {
            i++;
            exp_digits = true;
        }
        if (!exp_digits) return false;
    }
    if (i != s.size()) return false;
    double d = std::strtod(s.c_str(), nullptr);
    if (!std::isfinite(d)) return false;
    double r = std::round(d);
    long v;
    if (r >= 2147483647.0) {
        v = 2147483647L;
    } else if (r <= -2147483648.0) {
        v = -2147483648L;
    } else {
        v = static_cast<long>(r);
    }
    *value_out = v;
    return true;
}

bool slurl_parse_region_segments(
    const std::vector<std::string>& segments,
    const std::string& grid_host, LpSlurlDestination* out) {
    if (segments.empty() || segments.size() > 4) return false;
    for (const auto& seg : segments) {
        if (seg.empty()) return false;
    }
    std::string decoded;
    if (!slurl_decode_percent_utf8(segments[0], &decoded)) return false;
    std::string region = slurl_trim(decoded);
    if (!slurl_region_name_ok(region)) return false;
    long x = LP_SLURL_DEFAULT_X, y = LP_SLURL_DEFAULT_Y,
         z = LP_SLURL_DEFAULT_Z;
    if (segments.size() >= 2) {
        long v;
        if (!slurl_parse_coordinate(segments[1], &v)) return false;
        x = std::max<long>(LP_SLURL_MIN_XY,
                           std::min<long>(LP_SLURL_MAX_XY, v));
    }
    if (segments.size() >= 3) {
        long v;
        if (!slurl_parse_coordinate(segments[2], &v)) return false;
        y = std::max<long>(LP_SLURL_MIN_XY,
                           std::min<long>(LP_SLURL_MAX_XY, v));
    }
    if (segments.size() >= 4) {
        long v;
        if (!slurl_parse_coordinate(segments[3], &v)) return false;
        z = std::max<long>(LP_SLURL_MIN_Z,
                           std::min<long>(LP_SLURL_MAX_Z, v));
    }
    std::strncpy(out->region, region.c_str(), sizeof(out->region) - 1);
    out->region[sizeof(out->region) - 1] = '\0';
    out->x = static_cast<int32_t>(x);
    out->y = static_cast<int32_t>(y);
    out->z = static_cast<int32_t>(z);
    std::strncpy(out->grid_host, grid_host.c_str(),
                 sizeof(out->grid_host) - 1);
    out->grid_host[sizeof(out->grid_host) - 1] = '\0';
    return true;
}

bool slurl_parse_viewer_scheme(const std::string& body,
                               LpSlurlDestination* out) {
    std::string trimmed = slurl_trim(body);
    if (trimmed.empty()) return false;
    /* trimStart('/') — Kotlin trims leading slashes only here. */
    size_t begin = 0;
    while (begin < trimmed.size() && trimmed[begin] == '/') begin++;
    std::string normalized = trimmed.substr(begin);
    if (slurl_starts_with_ci(normalized, "app/")) {
        std::string after = normalized.substr(4);
        std::string remainder;
        if (slurl_starts_with_ci(after, "teleport/")) {
            remainder = after.substr(9);
        } else if (slurl_starts_with_ci(after, "worldmap/")) {
            remainder = after.substr(9);
        } else {
            return false; /* agent, chat, ... are not locations */
        }
        std::string clean = slurl_trim_slashes(remainder);
        if (clean.empty()) return false;
        return slurl_parse_region_segments(slurl_split(clean, '/'), "",
                                           out);
    }
    /* trimEnd('/') on the leading-trimmed form. */
    size_t end = normalized.size();
    while (end > 0 && normalized[end - 1] == '/') end--;
    std::string clean = normalized.substr(0, end);
    if (clean.empty()) return false;
    std::vector<std::string> segments = slurl_split(clean, '/');
    if (segments.size() >= 3 &&
        slurl_equals_ci(segments[1], "secondlife") &&
        slurl_host_authority(segments[0]) &&
        segments[0].find('.') != std::string::npos) {
        std::vector<std::string> rest(segments.begin() + 2,
                                       segments.end());
        return slurl_parse_region_segments(rest, segments[0], out);
    }
    return slurl_parse_region_segments(segments, "", out);
}

bool slurl_parse_hop_scheme(const std::string& body,
                            LpSlurlDestination* out) {
    size_t slash = body.find('/');
    if (slash == std::string::npos || slash == 0 ||
        slash + 1 >= body.size()) {
        return false;
    }
    std::string host = slurl_trim(body.substr(0, slash));
    if (!slurl_host_authority(host)) return false;
    std::string remainder = slurl_trim_slashes(body.substr(slash + 1));
    if (remainder.empty()) return false;
    if (slurl_starts_with_ci(remainder, "app/")) {
        std::string after = remainder.substr(4);
        std::string location;
        if (slurl_starts_with_ci(after, "teleport/")) {
            location = after.substr(9);
        } else if (slurl_starts_with_ci(after, "worldmap/")) {
            location = after.substr(9);
        } else {
            return false;
        }
        location = slurl_trim_slashes(location);
        if (location.empty()) return false;
        return slurl_parse_region_segments(slurl_split(location, '/'),
                                           host, out);
    }
    return slurl_parse_region_segments(slurl_split(remainder, '/'), host,
                                       out);
}

bool slurl_parse_web_map_scheme(const std::string& body,
                                LpSlurlDestination* out) {
    size_t slash = body.find('/');
    if (slash == std::string::npos || slash == 0 ||
        slash + 1 >= body.size()) {
        return false;
    }
    std::string host = slurl_lower(body.substr(0, slash));
    size_t colon = host.find(':');
    if (colon != std::string::npos) host = host.substr(0, colon);
    if (host != "maps.secondlife.com" && host != "slurl.com" &&
        host != "www.slurl.com") {
        return false;
    }
    std::string path = slurl_trim_slashes(body.substr(slash + 1));
    if (!slurl_starts_with_ci(path, "secondlife/")) return false;
    std::string remainder = slurl_trim_slashes(path.substr(11));
    if (remainder.empty()) return false;
    return slurl_parse_region_segments(slurl_split(remainder, '/'), "",
                                       out);
}

bool slurl_parse_start_uri(const std::string& body,
                           LpSlurlDestination* out) {
    std::string trimmed = slurl_trim(slurl_strip_query_fragment(body));
    if (trimmed.empty()) return false;
    std::vector<std::string> parts = slurl_split(trimmed, '&');
    if (parts.size() != 1 && parts.size() != 4) return false;
    return slurl_parse_region_segments(parts, "", out);
}

bool slurl_parse_url_inner(const std::string& raw_url,
                           LpSlurlDestination* out) {
    std::string url = slurl_trim(raw_url);
    if (url.empty()) return false;
    std::string stripped = slurl_strip_query_fragment(url);
    if (slurl_starts_with_ci(stripped, "secondlife://")) {
        return slurl_parse_viewer_scheme(stripped.substr(13), out);
    }
    if (slurl_starts_with_ci(stripped, "sl://")) {
        return slurl_parse_viewer_scheme(stripped.substr(5), out);
    }
    if (slurl_starts_with_ci(stripped, "hop://")) {
        return slurl_parse_hop_scheme(stripped.substr(6), out);
    }
    if (slurl_starts_with_ci(stripped, "https://")) {
        return slurl_parse_web_map_scheme(stripped.substr(8), out);
    }
    if (slurl_starts_with_ci(stripped, "http://")) {
        return slurl_parse_web_map_scheme(stripped.substr(7), out);
    }
    return false;
}

bool slurl_parse_inner(const std::string& raw_input,
                       LpSlurlDestination* out) {
    std::string input = slurl_trim(raw_input);
    if (input.empty()) return false;
    if (slurl_parse_url_inner(input, out)) return true;
    if (slurl_starts_with_ci(input, "uri:")) {
        return slurl_parse_start_uri(input.substr(4), out);
    }
    /* Any other ':' rejects outright — never misread a URL as a
     * region (javascript:, mailto:, https://example.com, ...). */
    if (input.find(':') != std::string::npos) return false;
    std::string clean =
        slurl_trim_slashes(slurl_trim(slurl_strip_query_fragment(input)));
    if (clean.empty()) return false;
    return slurl_parse_region_segments(slurl_split(clean, '/'), "", out);
}

bool slurl_destination_valid(const LpSlurlDestination* dest) {
    return dest != nullptr && dest->region[0] != '\0' &&
           dest->x >= LP_SLURL_MIN_XY && dest->x <= LP_SLURL_MAX_XY &&
           dest->y >= LP_SLURL_MIN_XY && dest->y <= LP_SLURL_MAX_XY &&
           dest->z >= LP_SLURL_MIN_Z && dest->z <= LP_SLURL_MAX_Z;
}

} // namespace

int lp_slurl_parse(const char* input, LpSlurlDestination* out) {
    if (input == nullptr || out == nullptr) return -1;
    LpSlurlDestination tmp{};
    if (!slurl_parse_inner(input, &tmp)) return 0;
    *out = tmp;
    return 1;
}

int lp_slurl_parse_url(const char* url, LpSlurlDestination* out) {
    if (url == nullptr || out == nullptr) return -1;
    LpSlurlDestination tmp{};
    if (!slurl_parse_url_inner(url, &tmp)) return 0;
    *out = tmp;
    return 1;
}

int lp_slurl_known_grid_key(const char* grid_host, char* key_out,
                            size_t key_out_len) {
    if (key_out != nullptr && key_out_len > 0) key_out[0] = '\0';
    if (grid_host == nullptr) return 0;
    std::string host = slurl_lower(grid_host);
    size_t colon = host.find(':');
    if (colon != std::string::npos) host = host.substr(0, colon);
    host = slurl_trim(host);
    if (host.empty()) return 0;
    const char* key = nullptr;
    if (host == "osgrid.org" || slurl_ends_with(host, ".osgrid.org")) {
        key = LP_GRID_OSGRID;
    } else if (host == "kitely.com" ||
               slurl_ends_with(host, ".kitely.com")) {
        key = LP_GRID_KITELY;
    } else if (host.find("aditi.lindenlab.com") != std::string::npos) {
        key = LP_GRID_ADITI;
    } else if (host.find("agni.lindenlab.com") != std::string::npos ||
               slurl_ends_with(host, ".secondlife.com")) {
        key = LP_GRID_AGNI;
    }
    if (key == nullptr) return 0;
    if (key_out == nullptr || key_out_len <= std::strlen(key)) return 0;
    std::strncpy(key_out, key, key_out_len - 1);
    key_out[key_out_len - 1] = '\0';
    return 1;
}

LpStatus lp_slurl_to_start_uri(const LpSlurlDestination* dest, char* out,
                               size_t out_len) {
    if (!slurl_destination_valid(dest) || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    int needed = std::snprintf(out, out_len, "uri:%s&%d&%d&%d",
                               dest->region, static_cast<int>(dest->x),
                               static_cast<int>(dest->y),
                               static_cast<int>(dest->z));
    if (needed < 0 || static_cast<size_t>(needed) >= out_len) {
        return LP_INVALID_ARGUMENT;
    }
    return LP_OK;
}

LpStatus lp_slurl_to_display_label(const LpSlurlDestination* dest,
                                   char* out, size_t out_len) {
    if (!slurl_destination_valid(dest) || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    int needed = std::snprintf(out, out_len, "%s (%d, %d, %d)",
                               dest->region, static_cast<int>(dest->x),
                               static_cast<int>(dest->y),
                               static_cast<int>(dest->z));
    if (needed < 0 || static_cast<size_t>(needed) >= out_len) {
        return LP_INVALID_ARGUMENT;
    }
    return LP_OK;
}

LpStatus lp_slurl_to_coordinate_path(const LpSlurlDestination* dest,
                                     char* out, size_t out_len) {
    if (!slurl_destination_valid(dest) || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    int needed = std::snprintf(out, out_len, "%s/%d/%d/%d", dest->region,
                               static_cast<int>(dest->x),
                               static_cast<int>(dest->y),
                               static_cast<int>(dest->z));
    if (needed < 0 || static_cast<size_t>(needed) >= out_len) {
        return LP_INVALID_ARGUMENT;
    }
    return LP_OK;
}

int lp_slurl_teleport(const LpSlurlDestination* dest) {
    (void)dest;
    return 1; /* base_not_linked: no session, no lookup, no request */
}

/* ---- Streaming cache infrastructure (mirror cycle 75) ------------ */
/* PURE functions (CachingHttp.kt, DiskByteCache.kt,
 * StreamingCacheController.kt, CacheSettingsSection.kt, Prefs.kt):
 * transcribed function-for-function from the trunk blobs; the
 * session verbs below fail honestly as LP_NOT_LINKED. */

namespace {

/* The trunk's Float weights, widened to double exactly as
 * Kotlin's weight.toDouble() does — the bucket-limit
 * arithmetic must be bit-identical to the Kotlin. */
const float kCacheBucketWeights[LP_CACHE_BUCKET_COUNT] = {
    0.10f, /* SOUNDS */
    0.25f, /* STREAMING */
    0.35f, /* TEXTURES */
    0.20f, /* MESHES_ASSETS */
    0.10f, /* DOWNLOADS */
};

const char* kCacheBucketDirNames[LP_CACHE_BUCKET_COUNT] = {
    "sounds", "streaming", "textures", "meshes_assets", "downloads",
};

const char* kCacheAssetKeyPrefixes[7] = {
    "sound_", "tex_", "mesh_", "mat_", "sculpt_", "gesture_", "notecard_",
};

bool cache_bucket_valid(LpCacheBucket bucket) {
    return bucket >= LP_CACHE_BUCKET_SOUNDS &&
           bucket <= LP_CACHE_BUCKET_DOWNLOADS;
}

bool cache_asset_kind_valid(LpCacheAssetKind kind) {
    return kind >= LP_CACHE_ASSET_SOUND &&
           kind <= LP_CACHE_ASSET_NOTECARD;
}

/* Case-insensitive substring search (the trunk lowercases
 * the URL before matching; the C helper keeps the original
 * string intact). */
bool cache_contains_ci(const char* haystack, const char* needle) {
    if (haystack == nullptr || needle == nullptr) return false;
    const size_t nlen = std::strlen(needle);
    if (nlen == 0) return true;
    for (const char* p = haystack; *p != '\0'; ++p) {
        size_t i = 0;
        for (; i < nlen; ++i) {
            const char hc = p[i];
            if (hc == '\0') return false;
            if (std::tolower(static_cast<unsigned char>(hc)) !=
                std::tolower(static_cast<unsigned char>(needle[i]))) {
                break;
            }
        }
        if (i == nlen) return true;
    }
    return false;
}

bool cache_starts_with_ci(const char* s, const char* prefix) {
    if (s == nullptr || prefix == nullptr) return false;
    while (*prefix != '\0') {
        if (*s == '\0') return false;
        if (std::tolower(static_cast<unsigned char>(*s)) !=
            std::tolower(static_cast<unsigned char>(*prefix))) {
            return false;
        }
        ++s;
        ++prefix;
    }
    return true;
}

} // namespace

int lp_cache_bucket_dir_name(LpCacheBucket bucket,
                             char* out, size_t out_len) {
    if (out != nullptr && out_len > 0) out[0] = '\0';
    if (!cache_bucket_valid(bucket) || out == nullptr ||
        out_len == 0) {
        return 0;
    }
    const char* name = kCacheBucketDirNames[static_cast<int>(bucket)];
    if (std::strlen(name) + 1 > out_len) return 0;
    std::strcpy(out, name);
    return 1;
}

int lp_cache_bucket_weight(LpCacheBucket bucket, float* out) {
    if (!cache_bucket_valid(bucket) || out == nullptr) return 0;
    *out = kCacheBucketWeights[static_cast<int>(bucket)];
    return 1;
}

LpStatus lp_cache_bucket_limit(int64_t total_limit_bytes,
                               LpCacheBucket bucket,
                               const int32_t* enabled,
                               int64_t* out) {
    if (!cache_bucket_valid(bucket) || total_limit_bytes < 0 ||
        out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    const int idx = static_cast<int>(bucket);
    if (enabled != nullptr && enabled[idx] == 0) {
        *out = 0;
        return LP_OK;
    }
    if (total_limit_bytes == 0) {
        *out = 0;
        return LP_OK;
    }
    double active_weight = 0.0;
    for (int i = 0; i < LP_CACHE_BUCKET_COUNT; ++i) {
        if (enabled == nullptr || enabled[i] != 0) {
            active_weight += static_cast<double>(kCacheBucketWeights[i]);
        }
    }
    if (active_weight <= 0.0) {
        *out = 0;
        return LP_OK;
    }
    const double raw = static_cast<double>(total_limit_bytes) *
                       static_cast<double>(kCacheBucketWeights[idx]) /
                       active_weight;
    /* Kotlin roundToLong: floor(x + 0.5) for non-negative x. */
    int64_t limit = static_cast<int64_t>(std::floor(raw + 0.5));
    if (limit < 0) limit = 0;
    if (limit > total_limit_bytes) limit = total_limit_bytes;
    *out = limit;
    return LP_OK;
}

LpStatus lp_cache_format_bytes(int64_t bytes,
                               char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    if (bytes < 0) bytes = 0;
    int needed = -1;
    if (bytes >= LP_CACHE_BYTES_PER_GIB) {
        needed = std::snprintf(
            out, out_len, "%.2f GB",
            static_cast<double>(bytes) /
                static_cast<double>(LP_CACHE_BYTES_PER_GIB));
    } else if (bytes >= LP_CACHE_BYTES_PER_MIB) {
        needed = std::snprintf(
            out, out_len, "%.1f MB",
            static_cast<double>(bytes) /
                static_cast<double>(LP_CACHE_BYTES_PER_MIB));
    } else if (bytes >= 1024) {
        needed = std::snprintf(out, out_len, "%.0f KB",
                               static_cast<double>(bytes) / 1024.0);
    } else {
        needed = std::snprintf(out, out_len, "%lld B",
                               static_cast<long long>(bytes));
    }
    if (needed < 0 || static_cast<size_t>(needed) >= out_len) {
        return LP_INVALID_ARGUMENT;
    }
    return LP_OK;
}

LpStatus lp_cache_format_mb_budget(int32_t mb,
                                   char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    int needed = -1;
    if (mb >= 1024 && mb % 1024 == 0) {
        needed = std::snprintf(out, out_len, "%d GB", mb / 1024);
    } else if (mb >= 1024) {
        needed = std::snprintf(out, out_len, "%.1f GB",
                               static_cast<double>(mb) / 1024.0);
    } else {
        needed = std::snprintf(out, out_len, "%d MB",
                               static_cast<int>(mb));
    }
    if (needed < 0 || static_cast<size_t>(needed) >= out_len) {
        return LP_INVALID_ARGUMENT;
    }
    return LP_OK;
}

int lp_cache_http_cacheable(const char* url,
                            const char* cache_control) {
    if (url == nullptr) return -1;
    if (cache_control != nullptr &&
        cache_contains_ci(cache_control, "no-store")) {
        return 0;
    }
    if (!cache_starts_with_ci(url, "http://") &&
        !cache_starts_with_ci(url, "https://")) {
        return 0;
    }
    if (cache_contains_ci(url, "eventqueue")) return 0;
    if (cache_contains_ci(url, "extenvironment")) return 0;
    if (cache_contains_ci(url, "parcel_id=") &&
        cache_contains_ci(url, "environment")) {
        return 0;
    }
    if (cache_contains_ci(url, "get_grid_info")) return 0;
    if (cache_contains_ci(url, "voice") &&
        (cache_contains_ci(url, "provision") ||
         cache_contains_ci(url, "signal") ||
         cache_contains_ci(url, "moderation"))) {
        return 0;
    }
    return 1;
}

LpStatus lp_cache_http_key(const char* url,
                           char* out, size_t out_len) {
    if (url == nullptr || out == nullptr || out_len == 0) {
        return LP_INVALID_ARGUMENT;
    }
    const size_t prefix_len = std::strlen(LP_CACHE_HTTP_KEY_PREFIX);
    const size_t url_len = std::strlen(url);
    if (prefix_len + url_len + 1 > out_len) {
        return LP_INVALID_ARGUMENT;
    }
    std::strcpy(out, LP_CACHE_HTTP_KEY_PREFIX);
    std::strcat(out, url);
    return LP_OK;
}

LpStatus lp_cache_asset_key(LpCacheAssetKind kind,
                            const char* asset_id,
                            char* out, size_t out_len) {
    if (!cache_asset_kind_valid(kind) || asset_id == nullptr ||
        out == nullptr || out_len == 0) {
        return LP_INVALID_ARGUMENT;
    }
    const char* prefix =
        kCacheAssetKeyPrefixes[static_cast<int>(kind)];
    const size_t prefix_len = std::strlen(prefix);
    const size_t id_len = std::strlen(asset_id);
    if (prefix_len + id_len + 1 > out_len) {
        return LP_INVALID_ARGUMENT;
    }
    std::strcpy(out, prefix);
    std::strcat(out, asset_id);
    return LP_OK;
}

int lp_cache_file_name_valid(const char* name) {
    if (name == nullptr) return 0;
    if (std::strlen(name) != LP_CACHE_HASHED_NAME_LEN) return 0;
    for (int i = 0; i < 64; ++i) {
        const char c = name[i];
        const bool hex = (c >= '0' && c <= '9') ||
                         (c >= 'a' && c <= 'f');
        if (!hex) return 0;
    }
    return std::strcmp(name + 64, ".dat") == 0 ? 1 : 0;
}

LpStatus lp_cache_hashed_file_name(const char* key,
                                   char* out, size_t out_len) {
    (void)key;
    (void)out;
    (void)out_len;
    /* No SHA-256 in the stub (same standing as the cycle-73
     * diagnostics fingerprint): the real .so computes it. */
    return LP_NOT_LINKED;
}

LpStatus lp_cache_trim_plan(const int64_t* sizes, int32_t count,
                            int64_t limit_bytes, int32_t* evict,
                            int32_t* evict_count) {
    if (sizes == nullptr || evict == nullptr ||
        evict_count == nullptr || count < 0 || limit_bytes < 0) {
        return LP_INVALID_ARGUMENT;
    }
    for (int32_t i = 0; i < count; ++i) {
        if (sizes[i] < 0) return LP_INVALID_ARGUMENT;
        evict[i] = 0;
    }
    int64_t total = 0;
    for (int32_t i = 0; i < count; ++i) total += sizes[i];
    int32_t evicted = 0;
    /* Eldest first: sizes[0] is the least recently used. */
    for (int32_t i = 0; i < count && total > limit_bytes; ++i) {
        evict[i] = 1;
        total -= sizes[i];
        ++evicted;
    }
    *evict_count = evicted;
    return LP_OK;
}

int lp_cache_slider_position(int32_t mb, float* out) {
    if (out == nullptr) return 0;
    const double min = static_cast<double>(LP_CACHE_MIN_TOTAL_MB);
    const double max = static_cast<double>(LP_CACHE_MAX_TOTAL_MB);
    double norm = (static_cast<double>(mb) - min) / (max - min);
    if (norm < 0.0) norm = 0.0;
    if (norm > 1.0) norm = 1.0;
    const double pos = std::pow(norm, 1.0 / 2.2);
    *out = static_cast<float>(pos);
    return 1;
}

int lp_cache_slider_mb(float position, int32_t* out) {
    if (out == nullptr) return 0;
    double pos = static_cast<double>(position);
    if (pos < 0.0) pos = 0.0;
    if (pos > 1.0) pos = 1.0;
    const double min = static_cast<double>(LP_CACHE_MIN_TOTAL_MB);
    const double max = static_cast<double>(LP_CACHE_MAX_TOTAL_MB);
    const double raw = min + std::pow(pos, 2.2) * (max - min);
    const double step = raw < 4096.0 ? 64.0 : 512.0;
    /* Kotlin roundToInt: floor(x + 0.5) for non-negative x. */
    int32_t mb = static_cast<int32_t>(
        std::floor(raw / step + 0.5) * step);
    if (mb < LP_CACHE_MIN_TOTAL_MB) mb = LP_CACHE_MIN_TOTAL_MB;
    if (mb > LP_CACHE_MAX_TOTAL_MB) mb = LP_CACHE_MAX_TOTAL_MB;
    *out = mb;
    return 1;
}

int32_t lp_cache_clamp_total_mb(int32_t mb) {
    if (mb < LP_CACHE_MIN_TOTAL_MB) return LP_CACHE_MIN_TOTAL_MB;
    if (mb > LP_CACHE_MAX_TOTAL_MB) return LP_CACHE_MAX_TOTAL_MB;
    return mb;
}

int lp_cache_streaming_cache_active(int32_t enabled,
                                    int64_t limit_bytes) {
    return (enabled != 0 && limit_bytes > 0) ? 1 : 0;
}

LpStatus lp_cache_download_split(int64_t downloads_limit_bytes,
                                 int64_t* http_bytes,
                                 int64_t* coil_bytes) {
    if (downloads_limit_bytes < 0 || http_bytes == nullptr ||
        coil_bytes == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    *http_bytes = downloads_limit_bytes / 3;
    *coil_bytes = downloads_limit_bytes / 3;
    return LP_OK;
}

int lp_cache_download_cache_active(int32_t enabled,
                                   int64_t downloads_limit_bytes) {
    if (enabled == 0) return 0;
    return (downloads_limit_bytes / 3 >=
            LP_CACHE_DOWNLOAD_MIN_BYTES) ? 1 : 0;
}

LpStatus lp_cache_overview(LpCacheOverview* out) {
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_cache_set_total_limit_mb(int32_t mb) {
    (void)mb;
    return LP_NOT_LINKED;
}

LpStatus lp_cache_set_bucket_enabled(LpCacheBucket bucket,
                                     int32_t enabled) {
    (void)bucket;
    (void)enabled;
    return LP_NOT_LINKED;
}

LpStatus lp_cache_clear_bucket(LpCacheBucket bucket) {
    (void)bucket;
    return LP_NOT_LINKED;
}

LpStatus lp_cache_clear_all(void) {
    return LP_NOT_LINKED;
}

LpStatus lp_cache_configure_location(const char* root_path,
                                     int32_t clear_old) {
    (void)root_path;
    (void)clear_old;
    return LP_NOT_LINKED;
}

LpStatus lp_cache_controller_reconfigure(
    const char* root_path, int64_t streaming_limit_bytes,
    int64_t downloads_limit_bytes, int32_t streaming_enabled,
    int32_t downloads_enabled) {
    (void)root_path;
    (void)streaming_limit_bytes;
    (void)downloads_limit_bytes;
    (void)streaming_enabled;
    (void)downloads_enabled;
    return LP_NOT_LINKED;
}

LpStatus lp_cache_streaming_bytes_used(int64_t* out) {
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_cache_downloads_bytes_used(int64_t* out) {
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_cache_clear_streaming(void) {
    return LP_NOT_LINKED;
}

LpStatus lp_cache_clear_downloads(void) {
    return LP_NOT_LINKED;
}

/* ---- Self-update (mirror cycle 76) — stub ----------------------- */

/* Run-from-version core: 1 + *out on a run, 0 when the last
 * dotted component is not a number, -1 when out is NULL.
 * version NULL is a 0 (no run), mirroring Kotlin's null. */
static int update_run_core(const char* version, int32_t* out) {
    if (out == nullptr) return -1;
    if (version == nullptr) return 0;
    const char* p = version;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') ++p;
    const char* end = p + std::strlen(p);
    while (end > p && (end[-1] == ' ' || end[-1] == '\t' ||
                       end[-1] == '\n' || end[-1] == '\r')) {
        --end;
    }
    if (end == p) return 0;
    if (*p == 'v' || *p == 'V') ++p;
    if (p == end) return 0;
    const char* last_dot = nullptr;
    for (const char* q = p; q < end; ++q) {
        if (*q == '.') last_dot = q;
    }
    const char* num = (last_dot != nullptr) ? last_dot + 1 : p;
    if (num == end) return 0;
    const char* d = num;
    if (*d == '+' || *d == '-') ++d;
    if (d == end) return 0;
    for (const char* q = d; q < end; ++q) {
        if (*q < '0' || *q > '9') return 0;
    }
    std::string text(num, static_cast<size_t>(end - num));
    errno = 0;
    char* stop = nullptr;
    long value = std::strtol(text.c_str(), &stop, 10);
    if (errno == ERANGE || stop == nullptr || *stop != '\0' ||
        value > INT32_MAX || value < INT32_MIN) {
        return 0;
    }
    *out = static_cast<int32_t>(value);
    return 1;
}

/* Digest core: 1 + lowercase hex in out, 0 when the field
 * carries no "sha256:" digest, -1 on NULL args. The hex is
 * lower-cased, NOT validated — exactly the trunk rule. */
static int update_digest_core(const char* digest, char* out,
                              size_t out_len) {
    if (digest == nullptr || out == nullptr || out_len == 0) {
        return -1;
    }
    static const char kPrefix[] = "sha256:";
    if (std::strncmp(digest, kPrefix, 7) != 0) return 0;
    const char* rest = digest + 7;
    int blank = 1;
    for (const char* q = rest; *q != '\0'; ++q) {
        if (*q != ' ' && *q != '\t' && *q != '\n' && *q != '\r') {
            blank = 0;
            break;
        }
    }
    if (blank) return 0;
    size_t i = 0;
    while (rest[i] != '\0' && i + 1 < out_len) {
        out[i] = static_cast<char>(
            std::tolower(static_cast<unsigned char>(rest[i])));
        ++i;
    }
    out[i] = '\0';
    return 1;
}

/* Suffix core: 1 on a case-insensitive suffix match, 0 when
 * it does not match, -1 on NULL/empty args. */
static int update_suffix_core(const char* name, const char* suffix) {
    if (name == nullptr || suffix == nullptr || *suffix == '\0') {
        return -1;
    }
    const size_t nlen = std::strlen(name);
    const size_t slen = std::strlen(suffix);
    if (nlen < slen) return 0;
    const char* tail = name + (nlen - slen);
    for (size_t i = 0; i < slen; ++i) {
        if (std::tolower(static_cast<unsigned char>(tail[i])) !=
            std::tolower(static_cast<unsigned char>(suffix[i]))) {
            return 0;
        }
    }
    return 1;
}

int lp_update_run_from_version(const char* version, int32_t* out) {
    return update_run_core(version, out);
}

int lp_update_installed_run(const char* version_name,
                            int32_t version_code, int32_t* out) {
    if (out == nullptr) return -1;
    if (version_name != nullptr) {
        /* Count dots on the trimmed, v-stripped name. */
        const char* p = version_name;
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') {
            ++p;
        }
        const char* end = p + std::strlen(p);
        while (end > p && (end[-1] == ' ' || end[-1] == '\t' ||
                           end[-1] == '\n' || end[-1] == '\r')) {
            --end;
        }
        if (*p == 'v' || *p == 'V') ++p;
        int dots = 0;
        for (const char* q = p; q < end; ++q) {
            if (*q == '.') ++dots;
        }
        if (dots >= 3) {
            int32_t run = 0;
            if (update_run_core(version_name, &run) == 1) {
                *out = run;
                return 1;
            }
        }
    }
    *out = (version_code >= 1000) ? (version_code - 1000) : 0;
    return 1;
}

int lp_update_digest_from_field(const char* digest, char* out,
                                size_t out_len) {
    return update_digest_core(digest, out, out_len);
}

int lp_update_asset_name_has_suffix(const char* name,
                                    const char* suffix) {
    return update_suffix_core(name, suffix);
}

int lp_update_select_asset(const LpReleaseAsset* assets,
                           int32_t count, const char* suffix,
                           int32_t* out_index) {
    if (out_index == nullptr) return -1;
    if (suffix == nullptr || *suffix == '\0') return -1;
    if (count < 0) return -1;
    if (count > 0 && assets == nullptr) return -1;
    for (int32_t i = 0; i < count; ++i) {
        if (update_suffix_core(assets[i].name, suffix) == 1) {
            *out_index = i;
            return 1;
        }
    }
    return 0;
}

int lp_update_is_available(const LpReleaseInfo* release,
                           int32_t installed_run,
                           const char* skipped_tag, int32_t* out) {
    if (release == nullptr || out == nullptr) return -1;
    *out = 0;
    if (!release->has_run) return 1;
    if (release->run <= installed_run) return 1;
    if (!release->has_asset) return 1;
    if (skipped_tag != nullptr && *skipped_tag != '\0') {
        int blank = 1;
        for (const char* q = skipped_tag; *q != '\0'; ++q) {
            if (*q != ' ' && *q != '\t' && *q != '\n' &&
                *q != '\r') {
                blank = 0;
                break;
            }
        }
        if (!blank && std::strcmp(release->tag, skipped_tag) == 0) {
            return 1;
        }
    }
    *out = 1;
    return 1;
}

/* ---- Minimal JSON reader (parseReleaseJson only) -----------------
 * Reads exactly the fields the release payload needs: top-level
 * tag_name / name / assets[], and per-asset name /
 * browser_download_url / size / digest. Anything else is
 * skipped with full nesting + string awareness. Depth is
 * capped (adversarial nesting reads as malformed, never a
 * crash); \u escapes decode to UTF-8 with surrogate-pair
 * handling. This is a stub reader for the contract — the
 * real .so parses with a proper JSON library. */

static const char* update_json_skip_ws(const char* p) {
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') ++p;
    return p;
}

static int update_json_hex4(const char* p, uint32_t* out) {
    uint32_t v = 0;
    for (int i = 0; i < 4; ++i) {
        const char c = p[i];
        v <<= 4;
        if (c >= '0' && c <= '9') v |= static_cast<uint32_t>(c - '0');
        else if (c >= 'a' && c <= 'f') v |= static_cast<uint32_t>(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') v |= static_cast<uint32_t>(c - 'A' + 10);
        else return 0;
    }
    *out = v;
    return 1;
}

static void update_utf8_push(char* out, size_t out_len, size_t* pos,
                             uint32_t cp) {
    char buf[4];
    int n = 0;
    if (cp < 0x80) {
        buf[n++] = static_cast<char>(cp);
    } else if (cp < 0x800) {
        buf[n++] = static_cast<char>(0xC0 | (cp >> 6));
        buf[n++] = static_cast<char>(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        buf[n++] = static_cast<char>(0xE0 | (cp >> 12));
        buf[n++] = static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        buf[n++] = static_cast<char>(0x80 | (cp & 0x3F));
    } else {
        buf[n++] = static_cast<char>(0xF0 | (cp >> 18));
        buf[n++] = static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
        buf[n++] = static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        buf[n++] = static_cast<char>(0x80 | (cp & 0x3F));
    }
    for (int i = 0; i < n; ++i) {
        if (*pos + 1 < out_len) out[(*pos)++] = buf[i];
    }
}

/* Parse a JSON string at p (p points at '"'); write the
 * unescaped value into out (NUL-terminated, truncated to
 * fit); return the pointer just past the closing quote,
 * or NULL on malformed input. */
static const char* update_json_parse_string(const char* p, char* out,
                                           size_t out_len) {
    if (out == nullptr || out_len == 0) return nullptr;
    out[0] = '\0';
    size_t pos = 0;
    if (*p != '"') return nullptr;
    ++p;
    while (true) {
        const unsigned char c = static_cast<unsigned char>(*p);
        if (c == '\0') return nullptr;
        if (c == '"') {
            out[pos] = '\0';
            return p + 1;
        }
        if (c < 0x20) return nullptr;
        if (c == '\\') {
            ++p;
            const char e = *p;
            if (e == '\0') return nullptr;
            switch (e) {
                case '"': update_utf8_push(out, out_len, &pos, '"'); ++p; break;
                case '\\': update_utf8_push(out, out_len, &pos, '\\'); ++p; break;
                case '/': update_utf8_push(out, out_len, &pos, '/'); ++p; break;
                case 'b': update_utf8_push(out, out_len, &pos, '\b'); ++p; break;
                case 'f': update_utf8_push(out, out_len, &pos, '\f'); ++p; break;
                case 'n': update_utf8_push(out, out_len, &pos, '\n'); ++p; break;
                case 'r': update_utf8_push(out, out_len, &pos, '\r'); ++p; break;
                case 't': update_utf8_push(out, out_len, &pos, '\t'); ++p; break;
                case 'u': {
                    uint32_t cp = 0;
                    if (!update_json_hex4(p + 1, &cp)) return nullptr;
                    p += 5;
                    if (cp >= 0xD800 && cp <= 0xDBFF &&
                        p[0] == '\\' && p[1] == 'u') {
                        uint32_t lo = 0;
                        if (update_json_hex4(p + 2, &lo) &&
                            lo >= 0xDC00 && lo <= 0xDFFF) {
                            cp = 0x10000 + ((cp - 0xD800) << 10) +
                                 (lo - 0xDC00);
                            p += 6;
                        } else {
                            cp = 0xFFFD;
                        }
                    } else if (cp >= 0xD800 && cp <= 0xDFFF) {
                        cp = 0xFFFD;
                    }
                    update_utf8_push(out, out_len, &pos, cp);
                    break;
                }
                default: return nullptr;
            }
            continue;
        }
        update_utf8_push(out, out_len, &pos, c);
        ++p;
    }
}

/* Skip one JSON value at p (strings, numbers, literals,
 * objects, arrays); return the pointer just past it, or
 * NULL on malformed input. Depth-capped. */
static const char* update_json_skip_value(const char* p, int depth) {
    if (depth > 32) return nullptr;
    p = update_json_skip_ws(p);
    if (*p == '"') {
        char scratch[64];
        return update_json_parse_string(p, scratch, sizeof(scratch));
    }
    if (*p == '{') {
        ++p;
        p = update_json_skip_ws(p);
        if (*p == '}') return p + 1;
        while (true) {
            p = update_json_skip_ws(p);
            if (*p != '"') return nullptr;
            char scratch[64];
            p = update_json_parse_string(p, scratch, sizeof(scratch));
            if (p == nullptr) return nullptr;
            p = update_json_skip_ws(p);
            if (*p != ':') return nullptr;
            p = update_json_skip_value(p + 1, depth + 1);
            if (p == nullptr) return nullptr;
            p = update_json_skip_ws(p);
            if (*p == ',') { ++p; continue; }
            if (*p == '}') return p + 1;
            return nullptr;
        }
    }
    if (*p == '[') {
        ++p;
        p = update_json_skip_ws(p);
        if (*p == ']') return p + 1;
        while (true) {
            p = update_json_skip_value(p, depth + 1);
            if (p == nullptr) return nullptr;
            p = update_json_skip_ws(p);
            if (*p == ',') { ++p; continue; }
            if (*p == ']') return p + 1;
            return nullptr;
        }
    }
    if ((*p >= '0' && *p <= '9') || *p == '-') {
        if (*p == '-') ++p;
        while ((*p >= '0' && *p <= '9') || *p == '.' ||
               *p == 'e' || *p == 'E' || *p == '+' || *p == '-') {
            ++p;
        }
        return p;
    }
    if (std::strncmp(p, "true", 4) == 0) return p + 4;
    if (std::strncmp(p, "false", 5) == 0) return p + 5;
    if (std::strncmp(p, "null", 4) == 0) return p + 4;
    return nullptr;
}

/* Parse one asset object at p (p points at '{'); fill the
 * candidate fields; return the pointer just past '}' or
 * NULL on malformed input. */
static const char* update_json_parse_asset(
    const char* p, char* aname, size_t aname_len, char* aurl,
    size_t aurl_len, int64_t* asize, char* asha, size_t asha_len,
    int* ahassha) {
    aname[0] = '\0';
    aurl[0] = '\0';
    *asize = -1;
    asha[0] = '\0';
    *ahassha = 0;
    if (*p != '{') return nullptr;
    ++p;
    p = update_json_skip_ws(p);
    if (*p == '}') return p + 1;
    while (true) {
        p = update_json_skip_ws(p);
        if (*p != '"') return nullptr;
        char key[64];
        p = update_json_parse_string(p, key, sizeof(key));
        if (p == nullptr) return nullptr;
        p = update_json_skip_ws(p);
        if (*p != ':') return nullptr;
        p = update_json_skip_ws(p + 1);
        if (std::strcmp(key, "name") == 0) {
            if (*p == '"') {
                p = update_json_parse_string(p, aname, aname_len);
                if (p == nullptr) return nullptr;
            } else {
                p = update_json_skip_value(p, 0);
                if (p == nullptr) return nullptr;
            }
        } else if (std::strcmp(key, "browser_download_url") == 0) {
            if (*p == '"') {
                p = update_json_parse_string(p, aurl, aurl_len);
                if (p == nullptr) return nullptr;
            } else {
                p = update_json_skip_value(p, 0);
                if (p == nullptr) return nullptr;
            }
        } else if (std::strcmp(key, "size") == 0) {
            if ((*p >= '0' && *p <= '9') || *p == '-') {
                const char* start = p;
                if (*p == '-') ++p;
                while (*p >= '0' && *p <= '9') ++p;
                std::string num(start, static_cast<size_t>(p - start));
                errno = 0;
                char* stop = nullptr;
                long long v = std::strtoll(num.c_str(), &stop, 10);
                if (errno != ERANGE && stop != nullptr && *stop == '\0') {
                    *asize = static_cast<int64_t>(v);
                }
            } else if (*p == '"') {
                char numbuf[32];
                p = update_json_parse_string(p, numbuf, sizeof(numbuf));
                if (p == nullptr) return nullptr;
                errno = 0;
                char* stop = nullptr;
                long long v = std::strtoll(numbuf, &stop, 10);
                if (errno != ERANGE && stop != nullptr && *stop == '\0') {
                    *asize = static_cast<int64_t>(v);
                }
            } else {
                p = update_json_skip_value(p, 0);
                if (p == nullptr) return nullptr;
            }
        } else if (std::strcmp(key, "digest") == 0) {
            if (*p == '"') {
                char dbuf[128];
                p = update_json_parse_string(p, dbuf, sizeof(dbuf));
                if (p == nullptr) return nullptr;
                if (update_digest_core(dbuf, asha, asha_len) == 1) {
                    *ahassha = 1;
                }
            } else {
                p = update_json_skip_value(p, 0);
                if (p == nullptr) return nullptr;
            }
        } else {
            p = update_json_skip_value(p, 0);
            if (p == nullptr) return nullptr;
        }
        p = update_json_skip_ws(p);
        if (*p == ',') { ++p; continue; }
        if (*p == '}') return p + 1;
        return nullptr;
    }
}

int lp_update_parse_release_json(const char* json,
                                 const char* asset_suffix,
                                 LpReleaseInfo* out) {
    if (json == nullptr || asset_suffix == nullptr ||
        *asset_suffix == '\0' || out == nullptr) {
        return -1;
    }
    const char* p = update_json_skip_ws(json);
    if (*p != '{') return 0;
    ++p;
    char tag[128] = "";
    int have_tag = 0;
    char name[256] = "";
    int has_name = 0;
    LpReleaseAsset sel;
    std::memset(&sel, 0, sizeof(sel));
    sel.size_bytes = -1;
    int has_asset = 0;
    p = update_json_skip_ws(p);
    if (*p == '}') return 0; /* "{}": no tag_name. */
    while (true) {
        p = update_json_skip_ws(p);
        if (*p != '"') return 0;
        char key[64];
        p = update_json_parse_string(p, key, sizeof(key));
        if (p == nullptr) return 0;
        p = update_json_skip_ws(p);
        if (*p != ':') return 0;
        p = update_json_skip_ws(p + 1);
        if (std::strcmp(key, "tag_name") == 0) {
            if (*p != '"') return 0;
            p = update_json_parse_string(p, tag, sizeof(tag));
            if (p == nullptr) return 0;
            have_tag = 1;
        } else if (std::strcmp(key, "name") == 0) {
            if (*p == '"') {
                p = update_json_parse_string(p, name, sizeof(name));
                if (p == nullptr) return 0;
                has_name = 1;
            } else if (std::strncmp(p, "null", 4) == 0) {
                has_name = 0;
                p += 4;
            } else {
                p = update_json_skip_value(p, 0);
                if (p == nullptr) return 0;
                has_name = 0;
            }
        } else if (std::strcmp(key, "assets") == 0) {
            if (*p != '[') {
                p = update_json_skip_value(p, 0);
                if (p == nullptr) return 0;
            } else {
                ++p;
                p = update_json_skip_ws(p);
                if (*p == ']') {
                    ++p;
                } else {
                    while (true) {
                        p = update_json_skip_ws(p);
                        if (*p == '{') {
                            char aname[128];
                            char aurl[512];
                            int64_t asize = -1;
                            char asha[65];
                            int ahassha = 0;
                            p = update_json_parse_asset(
                                p, aname, sizeof(aname), aurl,
                                sizeof(aurl), &asize, asha,
                                sizeof(asha), &ahassha);
                            if (p == nullptr) return 0;
                            if (!has_asset && aname[0] != '\0' &&
                                aurl[0] != '\0' &&
                                update_suffix_core(aname,
                                                   asset_suffix) == 1) {
                                std::strncpy(sel.name, aname,
                                             sizeof(sel.name) - 1);
                                sel.name[sizeof(sel.name) - 1] = '\0';
                                std::strncpy(sel.download_url, aurl,
                                             sizeof(sel.download_url) - 1);
                                sel.download_url[sizeof(sel.download_url) - 1] = '\0';
                                sel.size_bytes = asize;
                                std::strncpy(sel.sha256, asha,
                                             sizeof(sel.sha256) - 1);
                                sel.sha256[sizeof(sel.sha256) - 1] = '\0';
                                sel.has_sha256 = ahassha;
                                has_asset = 1;
                            }
                        } else {
                            p = update_json_skip_value(p, 0);
                            if (p == nullptr) return 0;
                        }
                        p = update_json_skip_ws(p);
                        if (*p == ',') { ++p; continue; }
                        if (*p == ']') { ++p; break; }
                        return 0;
                    }
                }
            }
        } else {
            p = update_json_skip_value(p, 0);
            if (p == nullptr) return 0;
        }
        p = update_json_skip_ws(p);
        if (*p == ',') { ++p; continue; }
        if (*p == '}') { ++p; break; }
        return 0;
    }
    p = update_json_skip_ws(p);
    if (*p != '\0') return 0;
    if (!have_tag) return 0;
    int blank = 1;
    for (const char* q = tag; *q != '\0'; ++q) {
        if (*q != ' ' && *q != '\t' && *q != '\n' && *q != '\r') {
            blank = 0;
            break;
        }
    }
    if (blank) return 0;
    std::strncpy(out->tag, tag, sizeof(out->tag) - 1);
    out->tag[sizeof(out->tag) - 1] = '\0';
    std::strncpy(out->name, name, sizeof(out->name) - 1);
    out->name[sizeof(out->name) - 1] = '\0';
    out->has_name = has_name;
    int32_t run = 0;
    out->has_run = (update_run_core(tag, &run) == 1) ? 1 : 0;
    out->run = run;
    out->asset = sel;
    out->has_asset = has_asset;
    return 1;
}

int lp_update_auto_check_due(int64_t last_check_ms, int64_t now_ms,
                             int32_t* out) {
    if (out == nullptr) return -1;
    *out = (now_ms - last_check_ms >=
            LP_UPDATE_AUTO_CHECK_INTERVAL_MS) ? 1 : 0;
    return 1;
}

int lp_update_download_fraction(int64_t downloaded, int64_t total,
                                float* out) {
    if (out == nullptr) return -1;
    if (total <= 0) {
        *out = 0.0f;
        return 1;
    }
    float f = static_cast<float>(downloaded) /
              static_cast<float>(total);
    if (f < 0.0f) f = 0.0f;
    if (f > 1.0f) f = 1.0f;
    *out = f;
    return 1;
}

int lp_update_download_percent(int64_t downloaded, int64_t total,
                               int32_t* out) {
    if (out == nullptr) return -1;
    float f = 0.0f;
    lp_update_download_fraction(downloaded, total, &f);
    *out = static_cast<int32_t>(f * 100.0f);
    return 1;
}

int lp_update_verify_size(int64_t actual_bytes,
                          int64_t expected_size_bytes, int32_t* out) {
    if (out == nullptr) return -1;
    *out = (expected_size_bytes <= 0 ||
            actual_bytes == expected_size_bytes) ? 1 : 0;
    return 1;
}

int lp_update_state_name(LpUpdateUiState state, char* out,
                         size_t out_len) {
    static const char* kNames[] = {
        "Idle", "Checking", "UpToDate",
        "Available", "Downloading", "Failed",
    };
    if (out != nullptr && out_len > 0) out[0] = '\0';
    if (out == nullptr || out_len == 0) return 0;
    const int idx = static_cast<int>(state);
    if (idx < 0 || idx > 5) return 0;
    const char* name = kNames[idx];
    if (std::strlen(name) + 1 > out_len) return 0;
    std::strcpy(out, name);
    return 1;
}

int lp_update_get_last_check_ms(int64_t* out) {
    if (out == nullptr) return 0;
    *out = 0; /* Trunk default: never checked. */
    return 1;
}

int lp_update_get_skipped_tag(char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 0;
    out[0] = '\0'; /* Trunk default: no skip recorded. */
    return 1;
}

int lp_update_latest_url(char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 0;
    if (std::strlen(LP_UPDATE_LATEST_URL) + 1 > out_len) return 0;
    std::strcpy(out, LP_UPDATE_LATEST_URL);
    return 1;
}

LpStatus lp_update_set_last_check_ms(int64_t ms) {
    (void)ms;
    return LP_NOT_LINKED;
}

LpStatus lp_update_set_skipped_tag(const char* tag) {
    (void)tag;
    return LP_NOT_LINKED;
}

LpStatus lp_update_check_auto(int64_t now_ms) {
    (void)now_ms;
    return LP_NOT_LINKED;
}

LpStatus lp_update_check_manual(void) {
    return LP_NOT_LINKED;
}

LpStatus lp_update_download_verify(const char* path,
                                   int64_t expected_size_bytes,
                                   const char* expected_sha256_hex) {
    (void)path;
    (void)expected_size_bytes;
    (void)expected_sha256_hex;
    return LP_NOT_LINKED;
}

LpStatus lp_update_install_handoff(const char* path) {
    (void)path;
    return LP_NOT_LINKED;
}

/* ---- Linden L$ payment (mirror cycle 77) ----------------------- */
/* PURE helpers (ObjectPayPrice / PaymentValidator /
 * LindenPaymentModalDefaults): the stub computes them for
 * real, transcribed function-for-function from the trunk
 * blobs at Android a5a82c21. The session verbs fail
 * honestly as LP_NOT_LINKED — except lp_payment_submit,
 * which refuses an unconfirmed draft with LP_ILLEGAL_STATE
 * even before any link, so the confirm gate itself is
 * testable against the stub. */

static const int32_t kPaymentDefaultButtons[LP_PAYMENT_DEFAULT_BUTTON_COUNT] = {1, 5, 10, 20};

int lp_payment_default_presets(int32_t* out, int32_t out_capacity,
                               int32_t* out_count) {
    if (out == nullptr || out_capacity < LP_PAYMENT_DEFAULT_BUTTON_COUNT ||
        out_count == nullptr) {
        return -1;
    }
    for (int32_t i = 0; i < LP_PAYMENT_DEFAULT_BUTTON_COUNT; ++i) {
        out[i] = kPaymentDefaultButtons[i];
    }
    *out_count = LP_PAYMENT_DEFAULT_BUTTON_COUNT;
    return 1;
}

int lp_payment_visible_presets(const LpObjectPayPrice* price,
                               int32_t* out, int32_t out_capacity,
                               int32_t* out_count) {
    if (out == nullptr || out_capacity < LP_PAY_MAX_BUTTONS ||
        out_count == nullptr) {
        return -1;
    }
    int32_t count = 0;
    if (price != nullptr) {
        const int32_t n = price->button_count < LP_PAY_MAX_BUTTONS
                              ? price->button_count
                              : LP_PAY_MAX_BUTTONS;
        for (int32_t i = 0; i < n; ++i) {
            const int32_t raw = price->raw_buttons[i];
            if (raw == LP_PAY_HIDE) {
                continue;
            }
            if (raw == LP_PAY_DEFAULT) {
                /* PAY_DEFAULT resolves to DEFAULT_BUTTONS at
                 * the same index; getOrNull: an out-of-range
                 * index yields nothing (cannot happen with
                 * MAX_PAY_BUTTONS == 4, but keep the guard). */
                if (i < LP_PAYMENT_DEFAULT_BUTTON_COUNT) {
                    out[count++] = kPaymentDefaultButtons[i];
                }
                continue;
            }
            if (raw > 0) {
                out[count++] = raw;
            }
            /* Non-positive slots other than the two sentinels
             * are omitted, exactly as the trunk's else -> null. */
        }
    }
    *out_count = count;
    return 1;
}

int lp_payment_custom_allowed(int32_t is_resident,
                              const LpObjectPayPrice* price) {
    if (is_resident) return 1;
    /* Object: allowCustomAmount = defaultPayPrice != PAY_HIDE;
     * no reply yet -> hidden while loading. */
    if (price == nullptr) return 0;
    return price->default_pay_price != LP_PAY_HIDE ? 1 : 0;
}

int lp_payment_suggested_custom(int32_t is_resident,
                                const LpObjectPayPrice* price,
                                int32_t* out) {
    if (out == nullptr) return -1;
    if (is_resident || price == nullptr) return 0;
    /* suggestedCustomAmount = defaultPayPrice.takeIf { it > 0 } */
    if (price->default_pay_price > 0) {
        *out = price->default_pay_price;
        return 1;
    }
    return 0;
}

int lp_payment_is_payable(const LpObjectPayPrice* price) {
    if (price == nullptr) return -1;
    if (price->default_pay_price != LP_PAY_HIDE) return 1;
    int32_t visible[LP_PAY_MAX_BUTTONS];
    int32_t count = 0;
    if (lp_payment_visible_presets(price, visible, LP_PAY_MAX_BUTTONS,
                                   &count) != 1) {
        return -1;
    }
    return count > 0 ? 1 : 0;
}

int lp_payment_sanitize_digits(const char* raw,
                               char* out, size_t out_len) {
    if (raw == nullptr || out == nullptr || out_len == 0) return -1;
    size_t written = 0;
    for (const char* p = raw; *p != '\0'; ++p) {
        if (written >= static_cast<size_t>(LP_PAYMENT_MAX_DIGITS)) break;
        if (*p >= '0' && *p <= '9') {
            if (written + 1 >= out_len) break;
            out[written++] = *p;
        }
    }
    out[written] = '\0';
    return 1;
}

int lp_payment_parse_positive_amount(const char* raw,
                                     int32_t* out) {
    if (out == nullptr) return -1;
    if (raw == nullptr) return 0;
    /* Trim ASCII whitespace, then require all digits. */
    while (*raw == ' ' || *raw == '\t' || *raw == '\n' ||
           *raw == '\r' || *raw == '\v' || *raw == '\f') {
        ++raw;
    }
    size_t len = std::strlen(raw);
    while (len > 0 && (raw[len - 1] == ' ' || raw[len - 1] == '\t' ||
                       raw[len - 1] == '\n' || raw[len - 1] == '\r' ||
                       raw[len - 1] == '\v' || raw[len - 1] == '\f')) {
        --len;
    }
    if (len == 0) return 0;
    int64_t value = 0;
    for (size_t i = 0; i < len; ++i) {
        const char c = raw[i];
        if (c < '0' || c > '9') return 0;
        value = value * 10 + (c - '0');
        if (value > INT32_MAX) return 0; /* Kotlin toIntOrNull */
    }
    if (value < 1) return 0;
    *out = static_cast<int32_t>(value);
    return 1;
}

int lp_payment_draft_amount(int32_t selected_preset,
                            const char* custom_input,
                            int32_t* out) {
    if (out == nullptr) return -1;
    /* usingCustom = preset == null || trimmedCustom non-empty */
    const char* custom = custom_input != nullptr ? custom_input : "";
    while (*custom == ' ' || *custom == '\t' || *custom == '\n' ||
           *custom == '\r' || *custom == '\v' || *custom == '\f') {
        ++custom;
    }
    const int32_t using_custom =
        (selected_preset < 0 || *custom != '\0') ? 1 : 0;
    if (!using_custom) {
        *out = selected_preset;
        return 1;
    }
    return lp_payment_parse_positive_amount(custom, out);
}

int lp_payment_validate(const int32_t* amount,
                        int32_t raw_input_empty,
                        const int32_t* balance,
                        int32_t is_resident,
                        const char* target_uuid,
                        const char* self_uuid,
                        const LpObjectPayPrice* pay_price,
                        int32_t using_custom_input,
                        LpPaymentValidation* out_validation,
                        int32_t* out_available,
                        int32_t* out_requested) {
    if (out_validation == nullptr) return -1;
    if (out_available != nullptr) *out_available = 0;
    if (out_requested != nullptr) *out_requested = 0;
    /* (1) resident self-transfer */
    if (is_resident && self_uuid != nullptr && target_uuid != nullptr &&
        std::strcmp(target_uuid, self_uuid) == 0) {
        *out_validation = LP_PAYMENT_SELF_TRANSFER;
        return 1;
    }
    /* (2) object payability, only with a known pay price */
    if (!is_resident && pay_price != nullptr) {
        if (lp_payment_is_payable(pay_price) == 0) {
            *out_validation = LP_PAYMENT_OBJECT_NOT_PAYABLE;
            return 1;
        }
        if (using_custom_input &&
            lp_payment_custom_allowed(0, pay_price) == 0) {
            *out_validation = LP_PAYMENT_CUSTOM_HIDDEN;
            return 1;
        }
    }
    /* (3) no amount */
    if (amount == nullptr) {
        *out_validation = raw_input_empty ? LP_PAYMENT_EMPTY_AMOUNT
                                          : LP_PAYMENT_INVALID_AMOUNT;
        return 1;
    }
    /* (4) non-positive */
    if (*amount < 1) {
        *out_validation = LP_PAYMENT_INVALID_AMOUNT;
        return 1;
    }
    /* (5) balance unknown */
    if (balance == nullptr) {
        *out_validation = LP_PAYMENT_BALANCE_UNAVAILABLE;
        return 1;
    }
    /* (6) over balance */
    if (*amount > *balance) {
        *out_validation = LP_PAYMENT_INSUFFICIENT_BALANCE;
        if (out_available != nullptr) *out_available = *balance;
        if (out_requested != nullptr) *out_requested = *amount;
        return 1;
    }
    *out_validation = LP_PAYMENT_VALID;
    return 1;
}

/* Byte length of the UTF-8 code point starting at `p`
 * (1 for an invalid lead byte — never stalls the walk). */
static size_t payment_utf8_len(const unsigned char* p) {
    if ((*p & 0x80) == 0x00) return 1;
    if ((*p & 0xE0) == 0xC0) return 2;
    if ((*p & 0xF0) == 0xE0) return 3;
    if ((*p & 0xF8) == 0xF0) return 4;
    return 1;
}

int lp_payment_sanitize_description(const char* description,
                                    char* out, size_t out_len) {
    if (description == nullptr || out == nullptr || out_len == 0) {
        return -1;
    }
    /* Trim ASCII whitespace on both ends. */
    const char* start = description;
    while (*start == ' ' || *start == '\t' || *start == '\n' ||
           *start == '\r' || *start == '\v' || *start == '\f') {
        ++start;
    }
    size_t len = std::strlen(start);
    while (len > 0 && (start[len - 1] == ' ' || start[len - 1] == '\t' ||
                       start[len - 1] == '\n' || start[len - 1] == '\r' ||
                       start[len - 1] == '\v' || start[len - 1] == '\f')) {
        --len;
    }
    /* Copy whole code points while the 254-byte budget holds. */
    size_t used = 0;
    size_t i = 0;
    while (i < len) {
        const size_t cp = payment_utf8_len(
            reinterpret_cast<const unsigned char*>(start + i));
        if (used + cp > static_cast<size_t>(LP_PAYMENT_MAX_DESCRIPTION_BYTES)) {
            break;
        }
        if (used + cp + 1 > out_len) break; /* keep room for NUL */
        for (size_t k = 0; k < cp && i + k < len; ++k) {
            out[used + k] = start[i + k];
        }
        used += cp;
        i += cp;
    }
    out[used] = '\0';
    return 1;
}

int lp_payment_can_advance(LpPaymentStep step,
                           LpPaymentValidation validation) {
    return (step == LP_PAYMENT_STEP_ENTRY &&
            validation == LP_PAYMENT_VALID) ? 1 : 0;
}

int lp_payment_can_transmit(LpPaymentStep step,
                            LpPaymentValidation validation) {
    return (step == LP_PAYMENT_STEP_CONFIRM &&
            validation == LP_PAYMENT_VALID) ? 1 : 0;
}

int lp_payment_validation_message(LpPaymentValidation validation,
                                  int32_t available,
                                  int32_t requested,
                                  char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return -1;
    const char* msg = nullptr;
    char insufficient[160];
    switch (validation) {
        case LP_PAYMENT_VALID:
        case LP_PAYMENT_EMPTY_AMOUNT:
            out[0] = '\0';
            return 0;
        case LP_PAYMENT_INVALID_AMOUNT:
            msg = "Enter a whole-number amount of at least L$ 1.";
            break;
        case LP_PAYMENT_BALANCE_UNAVAILABLE:
            msg = "Waiting for your L$ balance from the grid. "
                  "Tap Refresh to retry.";
            break;
        case LP_PAYMENT_INSUFFICIENT_BALANCE:
            std::snprintf(insufficient, sizeof(insufficient),
                          "Insufficient balance: L$ %d exceeds your "
                          "available L$ %d.",
                          requested, available);
            msg = insufficient;
            break;
        case LP_PAYMENT_SELF_TRANSFER:
            msg = "You cannot send L$ to yourself.";
            break;
        case LP_PAYMENT_CUSTOM_HIDDEN:
            msg = "This vendor only accepts its preset L$ buttons.";
            break;
        case LP_PAYMENT_OBJECT_NOT_PAYABLE:
            msg = "This object has disabled all L$ payment options.";
            break;
        default:
            out[0] = '\0';
            return 0;
    }
    std::strncpy(out, msg, out_len - 1);
    out[out_len - 1] = '\0';
    return 1;
}

LpStatus lp_payment_request_price(const char* object_uuid,
                                  const char* owner_uuid,
                                  int32_t timeout_ms,
                                  LpObjectPayPrice* out) {
    (void)object_uuid;
    (void)owner_uuid;
    (void)timeout_ms;
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_payment_submit(const char* target_uuid,
                           const char* target_name,
                           int32_t amount,
                           int32_t is_resident,
                           const char* owner_name,
                           const char* description,
                           int32_t using_custom_input,
                           int32_t confirmed,
                           LpPaymentSubmitResult* out_result) {
    (void)target_name;
    (void)amount;
    (void)is_resident;
    (void)owner_name;
    (void)description;
    (void)using_custom_input;
    (void)out_result;
    if (target_uuid == nullptr) return LP_INVALID_ARGUMENT;
    /* THE CONFIRM GATE, enforced in the ABI itself: an
     * unconfirmed draft is refused here, before any link,
     * so no caller can send MoneyTransferRequest on a
     * single tap. */
    if (!confirmed) return LP_ILLEGAL_STATE;
    return LP_NOT_LINKED;
}

LpStatus lp_payment_refresh_balance(void) {
    return LP_NOT_LINKED;
}

LpStatus lp_payment_balance(int32_t* out) {
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_payment_notices_count(int32_t* out) {
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_payment_notice_at(int32_t index,
                              LpPaymentNotice* out) {
    (void)index;
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_payment_notice_open(void) {
    return LP_NOT_LINKED;
}

/* ---- World HUD accessibility + input focus (mirror cycle 78) ----
 * Pure helpers transcribed function-for-function from the trunk
 * blobs at Android merge 8c719052f (WorldInput.kt, HudRenderer.kt);
 * session verbs fail honestly as LP_NOT_LINKED until the base
 * exports the ABI. Key codes in the defaults are the Qt::Key
 * values from the header (LP_WORLD_KEY_*); gamepad codes are
 * the trunk's KEYCODE_BUTTON_* numbering (LP_WORLD_PAD_*). */

namespace {

struct WorldActionInfo {
    const char* name;
    const char* label;
    LpWorldActionCategory category;
    int32_t is_hold;
};

const WorldActionInfo kWorldActions[LP_WORLD_ACTION_COUNT] = {
    {"MOVE_FORWARD", "Move Forward", LP_WORLD_CAT_MOVEMENT, 1},
    {"MOVE_BACKWARD", "Move Backward", LP_WORLD_CAT_MOVEMENT, 1},
    {"TURN_LEFT", "Turn Left", LP_WORLD_CAT_MOVEMENT, 1},
    {"TURN_RIGHT", "Turn Right", LP_WORLD_CAT_MOVEMENT, 1},
    {"STRAFE_LEFT", "Strafe Left", LP_WORLD_CAT_MOVEMENT, 1},
    {"STRAFE_RIGHT", "Strafe Right", LP_WORLD_CAT_MOVEMENT, 1},
    {"JUMP_FLY_UP", "Jump / Fly Up", LP_WORLD_CAT_MOVEMENT, 1},
    {"CROUCH_FLY_DOWN", "Crouch / Fly Down", LP_WORLD_CAT_MOVEMENT, 1},
    {"TOGGLE_FLY", "Toggle Fly", LP_WORLD_CAT_MOVEMENT, 0},
    {"TOGGLE_RUN", "Toggle Always Run", LP_WORLD_CAT_MOVEMENT, 0},
    {"TOGGLE_MOUSELOOK", "Toggle Mouselook", LP_WORLD_CAT_CAMERA, 0},
    {"RESET_CAMERA", "Reset Camera", LP_WORLD_CAT_CAMERA, 0},
    {"ZOOM_IN", "Zoom In", LP_WORLD_CAT_CAMERA, 1},
    {"ZOOM_OUT", "Zoom Out", LP_WORLD_CAT_CAMERA, 1},
    {"ORBIT_UP", "Orbit Camera Up", LP_WORLD_CAT_CAMERA, 1},
    {"ORBIT_DOWN", "Orbit Camera Down", LP_WORLD_CAT_CAMERA, 1},
    {"ORBIT_LEFT", "Orbit Camera Left", LP_WORLD_CAT_CAMERA, 1},
    {"ORBIT_RIGHT", "Orbit Camera Right", LP_WORLD_CAT_CAMERA, 1},
    {"INTERACT_RETICLE", "Touch / Interact Target", LP_WORLD_CAT_INTERACTION, 0},
    {"SIT_OR_STAND", "Sit / Stand", LP_WORLD_CAT_INTERACTION, 0},
    {"TOGGLE_VOICE_MUTE", "Toggle Voice Mic", LP_WORLD_CAT_INTERACTION, 0},
    {"FOCUS_CHAT", "Focus Local Chat", LP_WORLD_CAT_INTERFACE, 0},
    {"TOGGLE_ZEN_HUD", "Hide / Show HUD", LP_WORLD_CAT_INTERFACE, 0},
    {"OPEN_QUICK_MENU", "Open Quick Menu", LP_WORLD_CAT_INTERFACE, 0},
};

int32_t world_action_valid(LpWorldAction a) {
    return a >= 0 && a < LP_WORLD_ACTION_COUNT;
}

int32_t world_chord_eq(const LpWorldKeyChord& a,
                       const LpWorldKeyChord& b) {
    return a.key_code == b.key_code && a.shift == b.shift &&
           a.ctrl == b.ctrl && a.alt == b.alt;
}

LpWorldKeyChord world_chord(int32_t code, int32_t shift = 0,
                            int32_t ctrl = 0, int32_t alt = 0) {
    LpWorldKeyChord c;
    c.key_code = code;
    c.shift = shift;
    c.ctrl = ctrl;
    c.alt = alt;
    return c;
}

float world_clamp_f(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

/* Kotlin Float.toString shape: "0.15", "1.0", "2.1". */
void world_fmt_float(float v, char* out, size_t len) {
    char tmp[32];
    std::snprintf(tmp, sizeof(tmp), "%g", static_cast<double>(v));
    if (std::strchr(tmp, '.') == nullptr &&
        std::strchr(tmp, 'e') == nullptr &&
        std::strchr(tmp, 'E') == nullptr) {
        std::strncat(tmp, ".0", sizeof(tmp) - std::strlen(tmp) - 1);
    }
    std::snprintf(out, len, "%s", tmp);
}

int32_t world_parse_bool(const char* v, int32_t fallback) {
    if (std::strcmp(v, "true") == 0) return 1;
    if (std::strcmp(v, "false") == 0) return 0;
    return fallback;
}

int32_t world_action_by_name(const char* name) {
    for (int32_t i = 0; i < LP_WORLD_ACTION_COUNT; ++i) {
        if (std::strcmp(name, kWorldActions[i].name) == 0) return i;
    }
    return -1;
}

/* Trimmed copy: leading/trailing ASCII whitespace removed. */
void world_trim_copy(const char* s, char* out, size_t len) {
    if (s == nullptr || len == 0) {
        if (len > 0) out[0] = '\0';
        return;
    }
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') ++s;
    size_t n = std::strlen(s);
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' ||
                     s[n - 1] == '\n' || s[n - 1] == '\r')) {
        --n;
    }
    if (n >= len) n = len - 1;
    std::memcpy(out, s, n);
    out[n] = '\0';
}

int32_t world_iequals(const char* a, const char* b) {
    if (a == nullptr || b == nullptr) return a == b;
    while (*a != '\0' && *b != '\0') {
        if (std::tolower(static_cast<unsigned char>(*a)) !=
            std::tolower(static_cast<unsigned char>(*b))) {
            return 0;
        }
        ++a;
        ++b;
    }
    return *a == *b;
}

} // namespace

LpStatus lp_world_action_label(LpWorldAction action,
                               char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    if (!world_action_valid(action)) return LP_INVALID_ARGUMENT;
    std::snprintf(out, out_len, "%s", kWorldActions[action].label);
    return LP_OK;
}

LpStatus lp_world_action_category(LpWorldAction action,
                                  LpWorldActionCategory* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    if (!world_action_valid(action)) return LP_INVALID_ARGUMENT;
    *out = kWorldActions[action].category;
    return LP_OK;
}

LpStatus lp_world_action_is_hold(LpWorldAction action,
                                 int32_t* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    if (!world_action_valid(action)) return LP_INVALID_ARGUMENT;
    *out = kWorldActions[action].is_hold;
    return LP_OK;
}

LpStatus lp_world_key_label(int32_t key_code,
                            char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    const char* label = nullptr;
    switch (key_code) {
        case LP_WORLD_KEY_UP: label = "Up"; break;
        case LP_WORLD_KEY_DOWN: label = "Down"; break;
        case LP_WORLD_KEY_LEFT: label = "Left"; break;
        case LP_WORLD_KEY_RIGHT: label = "Right"; break;
        case LP_WORLD_KEY_PAGEUP: label = "PgUp"; break;
        case LP_WORLD_KEY_PAGEDOWN: label = "PgDn"; break;
        case LP_WORLD_KEY_HOME: label = "Home"; break;
        case LP_WORLD_KEY_ESCAPE: label = "Esc"; break;
        case LP_WORLD_KEY_SPACE: label = "Space"; break;
        case LP_WORLD_KEY_RETURN: label = "Enter"; break;
        case LP_WORLD_KEY_TAB: label = "Tab"; break;
        case LP_WORLD_KEY_EQUAL: label = "="; break;
        case LP_WORLD_KEY_MINUS: label = "-"; break;
        case LP_WORLD_PAD_A: label = "Pad A"; break;
        case LP_WORLD_PAD_B: label = "Pad B"; break;
        case LP_WORLD_PAD_X: label = "Pad X"; break;
        case LP_WORLD_PAD_Y: label = "Pad Y"; break;
        case LP_WORLD_PAD_L1: label = "L1 / LB"; break;
        case LP_WORLD_PAD_R1: label = "R1 / RB"; break;
        case LP_WORLD_PAD_L2: label = "L2 / LT"; break;
        case LP_WORLD_PAD_R2: label = "R2 / RT"; break;
        case LP_WORLD_PAD_THUMBL: label = "L3"; break;
        case LP_WORLD_PAD_THUMBR: label = "R3"; break;
        case LP_WORLD_PAD_START: label = "Start"; break;
        case LP_WORLD_PAD_SELECT: label = "Select"; break;
        default: break;
    }
    if (label != nullptr) {
        std::snprintf(out, out_len, "%s", label);
        return LP_OK;
    }
    if (key_code >= 0x20 && key_code < 0x7f) {
        std::snprintf(out, out_len, "%c", static_cast<char>(key_code));
        return LP_OK;
    }
    std::snprintf(out, out_len, "KEY_%d", static_cast<int>(key_code));
    return LP_OK;
}

LpStatus lp_world_chord_label(const LpWorldKeyChord* chord,
                              char* out, size_t out_len) {
    if (chord == nullptr || out == nullptr || out_len == 0) {
        return LP_INVALID_ARGUMENT;
    }
    char key[64];
    lp_world_key_label(chord->key_code, key, sizeof(key));
    std::string s;
    if (chord->ctrl) s += "Ctrl+";
    if (chord->alt) s += "Alt+";
    if (chord->shift) s += "Shift+";
    s += key;
    std::snprintf(out, out_len, "%s", s.c_str());
    return LP_OK;
}

LpStatus lp_world_chord_serialize(const LpWorldKeyChord* chord,
                                  char* out, size_t out_len) {
    if (chord == nullptr || out == nullptr || out_len == 0) {
        return LP_INVALID_ARGUMENT;
    }
    std::snprintf(out, out_len, "%d:%d:%d:%d",
                  static_cast<int>(chord->key_code),
                  chord->shift ? 1 : 0, chord->ctrl ? 1 : 0,
                  chord->alt ? 1 : 0);
    return LP_OK;
}

LpStatus lp_world_chord_parse(const char* raw,
                              LpWorldKeyChord* out) {
    if (raw == nullptr || out == nullptr) return LP_INVALID_ARGUMENT;
    int code = 0, s = 0, c = 0, a = 0, n = 0;
    if (std::sscanf(raw, "%d:%d:%d:%d%n", &code, &s, &c, &a, &n) != 4) {
        return LP_INVALID_ARGUMENT;
    }
    if (raw[n] != '\0') return LP_INVALID_ARGUMENT;
    if ((s != 0 && s != 1) || (c != 0 && c != 1) ||
        (a != 0 && a != 1)) {
        return LP_INVALID_ARGUMENT;
    }
    *out = world_chord(code, s, c, a);
    return LP_OK;
}

int32_t lp_world_chord_matches(const LpWorldKeyChord* chord,
                               int32_t key_code, int32_t shift,
                               int32_t ctrl, int32_t alt) {
    if (chord == nullptr) return 0;
    return chord->key_code == key_code &&
           (chord->shift ? 1 : 0) == (shift ? 1 : 0) &&
           (chord->ctrl ? 1 : 0) == (ctrl ? 1 : 0) &&
           (chord->alt ? 1 : 0) == (alt ? 1 : 0);
}

LpStatus lp_world_input_config_defaults(LpWorldInputConfig* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    std::memset(out, 0, sizeof(*out));
    struct Def {
        LpWorldAction action;
        LpWorldKeyChord k[2];
        int32_t n;
        int32_t pad;
    };
    /* Transcribed from InputConfig.DEFAULT_SL_KEYS /
     * DEFAULT_GAMEPAD_BUTTONS (Qt key codes; see header). */
    static const Def kDefs[] = {
        {LP_WORLD_MOVE_FORWARD, {world_chord(LP_WORLD_KEY_W), world_chord(LP_WORLD_KEY_UP)}, 2, LP_WORLD_PAD_DPAD_UP},
        {LP_WORLD_MOVE_BACKWARD, {world_chord(LP_WORLD_KEY_S), world_chord(LP_WORLD_KEY_DOWN)}, 2, LP_WORLD_PAD_DPAD_DOWN},
        {LP_WORLD_TURN_LEFT, {world_chord(LP_WORLD_KEY_A), world_chord(LP_WORLD_KEY_LEFT)}, 2, LP_WORLD_PAD_DPAD_LEFT},
        {LP_WORLD_TURN_RIGHT, {world_chord(LP_WORLD_KEY_D), world_chord(LP_WORLD_KEY_RIGHT)}, 2, LP_WORLD_PAD_DPAD_RIGHT},
        {LP_WORLD_STRAFE_LEFT, {world_chord(LP_WORLD_KEY_A, 1), world_chord(LP_WORLD_KEY_LEFT, 1)}, 2, 0},
        {LP_WORLD_STRAFE_RIGHT, {world_chord(LP_WORLD_KEY_D, 1), world_chord(LP_WORLD_KEY_RIGHT, 1)}, 2, 0},
        {LP_WORLD_JUMP_FLY_UP, {world_chord(LP_WORLD_KEY_E), world_chord(LP_WORLD_KEY_PAGEUP)}, 2, LP_WORLD_PAD_A},
        {LP_WORLD_CROUCH_FLY_DOWN, {world_chord(LP_WORLD_KEY_C), world_chord(LP_WORLD_KEY_PAGEDOWN)}, 2, LP_WORLD_PAD_B},
        {LP_WORLD_TOGGLE_FLY, {world_chord(LP_WORLD_KEY_F), world_chord(LP_WORLD_KEY_HOME)}, 2, LP_WORLD_PAD_Y},
        {LP_WORLD_TOGGLE_RUN, {world_chord(LP_WORLD_KEY_R, 0, 1)}, 1, LP_WORLD_PAD_THUMBL},
        {LP_WORLD_TOGGLE_MOUSELOOK, {world_chord(LP_WORLD_KEY_M)}, 1, LP_WORLD_PAD_R1},
        {LP_WORLD_RESET_CAMERA, {world_chord(LP_WORLD_KEY_ESCAPE)}, 1, LP_WORLD_PAD_THUMBR},
        {LP_WORLD_ZOOM_IN, {world_chord(LP_WORLD_KEY_EQUAL, 0, 1)}, 1, LP_WORLD_PAD_R2},
        {LP_WORLD_ZOOM_OUT, {world_chord(LP_WORLD_KEY_MINUS, 0, 1)}, 1, LP_WORLD_PAD_L2},
        {LP_WORLD_ORBIT_UP, {world_chord(LP_WORLD_KEY_UP, 0, 0, 1)}, 1, 0},
        {LP_WORLD_ORBIT_DOWN, {world_chord(LP_WORLD_KEY_DOWN, 0, 0, 1)}, 1, 0},
        {LP_WORLD_ORBIT_LEFT, {world_chord(LP_WORLD_KEY_LEFT, 0, 0, 1)}, 1, 0},
        {LP_WORLD_ORBIT_RIGHT, {world_chord(LP_WORLD_KEY_RIGHT, 0, 0, 1)}, 1, 0},
        {LP_WORLD_INTERACT_RETICLE, {world_chord(LP_WORLD_KEY_SPACE)}, 1, LP_WORLD_PAD_X},
        {LP_WORLD_SIT_OR_STAND, {world_chord(LP_WORLD_KEY_S, 1, 1)}, 1, 0},
        {LP_WORLD_TOGGLE_VOICE_MUTE, {world_chord(LP_WORLD_KEY_V, 0, 0, 1)}, 1, LP_WORLD_PAD_L1},
        {LP_WORLD_FOCUS_CHAT, {world_chord(LP_WORLD_KEY_RETURN)}, 1, 0},
        {LP_WORLD_TOGGLE_ZEN_HUD, {world_chord(LP_WORLD_KEY_H, 0, 1, 1)}, 1, LP_WORLD_PAD_SELECT},
        {LP_WORLD_OPEN_QUICK_MENU, {world_chord(LP_WORLD_KEY_F, 0, 1)}, 1, LP_WORLD_PAD_START},
    };
    /* Gamepad defaults corrected in mirror cycle 123 (Dec 3,
     * 2026): 738b1860 replaced the old 11-entry
     * DEFAULT_GAMEPAD_BUTTONS map with the 16-entry
     * SL_STANDARD preset bindings — D-pad move (19/20/21/22)
     * and LT/RT zoom (104/105) are bound now, and
     * SIT_OR_STAND lost its DPAD_DOWN binding (unbound in
     * SL_STANDARD; L1 only in SL_CAMERA_ORBIT). */
    for (size_t i = 0; i < sizeof(kDefs) / sizeof(kDefs[0]); ++i) {
        const Def& d = kDefs[i];
        for (int32_t j = 0; j < d.n; ++j) {
            out->key_chords[d.action][j] = d.k[j];
        }
        out->key_counts[d.action] = d.n;
        out->gamepad[d.action] = d.pad;
    }
    out->stick_deadzone = 0.15f;
    out->look_sensitivity = 1.0f;
    out->turn_speed_rad_per_sec = 2.1f;
    out->invert_look_y = 0;
    out->invert_look_x = 0;
    out->keyboard_enabled = 1;
    out->gamepad_enabled = 1;
    out->left_stick_mode = LP_LEFT_STICK_SL_STRAFE;
    return LP_OK;
}

LpStatus lp_world_input_config_serialize(
    const LpWorldInputConfig* config,
    char* out, size_t out_len) {
    if (config == nullptr || out == nullptr || out_len == 0) {
        return LP_INVALID_ARGUMENT;
    }
    std::string s = "v=2\n";
    char num[32];
    world_fmt_float(config->stick_deadzone, num, sizeof(num));
    s += "deadzone="; s += num; s += "\n";
    world_fmt_float(config->look_sensitivity, num, sizeof(num));
    s += "sensitivity="; s += num; s += "\n";
    world_fmt_float(config->turn_speed_rad_per_sec, num, sizeof(num));
    s += "turnSpeed="; s += num; s += "\n";
    s += "invertY="; s += config->invert_look_y ? "true" : "false"; s += "\n";
    s += "invertX="; s += config->invert_look_x ? "true" : "false"; s += "\n";
    s += "kb="; s += config->keyboard_enabled ? "true" : "false"; s += "\n";
    s += "pad="; s += config->gamepad_enabled ? "true" : "false"; s += "\n";
    /* v=2 line, added by the trunk in 738b1860 (mirror cycle
     * 123): the left-stick mode is part of the persisted
     * config now, written after pad= and before the k./g.
     * pairs, in the trunk's own line order. */
    s += "leftStickMode=";
    s += config->left_stick_mode == LP_LEFT_STICK_SL_TURN
             ? "SL_TURN"
             : "SL_STRAFE";
    s += "\n";
    for (int32_t a = 0; a < LP_WORLD_ACTION_COUNT; ++a) {
        s += "k.";
        s += kWorldActions[a].name;
        s += "=";
        for (int32_t j = 0; j < config->key_counts[a] && j < 2; ++j) {
            if (j > 0) s += ",";
            char chord[64];
            lp_world_chord_serialize(&config->key_chords[a][j], chord,
                                     sizeof(chord));
            s += chord;
        }
        s += "\n";
        s += "g.";
        s += kWorldActions[a].name;
        s += "=";
        std::snprintf(num, sizeof(num), "%d",
                      static_cast<int>(config->gamepad[a]));
        s += num;
        s += "\n";
    }
    if (s.size() + 1 > out_len) return LP_INVALID_ARGUMENT;
    std::snprintf(out, out_len, "%s", s.c_str());
    return LP_OK;
}

LpStatus lp_world_input_config_parse(const char* raw,
                                     LpWorldInputConfig* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    lp_world_input_config_defaults(out);
    if (raw == nullptr || raw[0] == '\0') return LP_OK;
    /* Line-based parse; mirrors InputConfig.parse. */
    const char* p = raw;
    while (*p != '\0') {
        const char* eol = std::strchr(p, '\n');
        size_t linelen = eol != nullptr
                             ? static_cast<size_t>(eol - p)
                             : std::strlen(p);
        char line[512];
        if (linelen >= sizeof(line)) linelen = sizeof(line) - 1;
        std::memcpy(line, p, linelen);
        line[linelen] = '\0';
        p = eol != nullptr ? eol + 1 : p + linelen;
        /* Trim trailing CR / spaces. */
        size_t ll = std::strlen(line);
        while (ll > 0 && (line[ll - 1] == '\r' || line[ll - 1] == ' ' ||
                         line[ll - 1] == '\t')) {
            line[--ll] = '\0';
        }
        char* eq = std::strchr(line, '=');
        if (eq == nullptr || eq == line) continue;
        *eq = '\0';
        const char* k = line;
        const char* v = eq + 1;
        while (*v == ' ') ++v;
        if (std::strcmp(k, "deadzone") == 0) {
            char* end = nullptr;
            float f = std::strtof(v, &end);
            if (end != v) {
                out->stick_deadzone = world_clamp_f(
                    f, LP_WORLD_DEADZONE_MIN, LP_WORLD_DEADZONE_MAX);
            }
        } else if (std::strcmp(k, "sensitivity") == 0) {
            char* end = nullptr;
            float f = std::strtof(v, &end);
            if (end != v) {
                out->look_sensitivity = world_clamp_f(
                    f, LP_WORLD_SENS_MIN, LP_WORLD_SENS_MAX);
            }
        } else if (std::strcmp(k, "turnSpeed") == 0) {
            char* end = nullptr;
            float f = std::strtof(v, &end);
            if (end != v) {
                out->turn_speed_rad_per_sec = world_clamp_f(
                    f, LP_WORLD_TURNSPEED_MIN, LP_WORLD_TURNSPEED_MAX);
            }
        } else if (std::strcmp(k, "invertY") == 0) {
            out->invert_look_y = world_parse_bool(v, out->invert_look_y);
        } else if (std::strcmp(k, "invertX") == 0) {
            out->invert_look_x = world_parse_bool(v, out->invert_look_x);
        } else if (std::strcmp(k, "kb") == 0) {
            out->keyboard_enabled =
                world_parse_bool(v, out->keyboard_enabled);
        } else if (std::strcmp(k, "pad") == 0) {
            out->gamepad_enabled =
                world_parse_bool(v, out->gamepad_enabled);
        } else if (std::strcmp(k, "leftStickMode") == 0) {
            /* v=2 line (mirror cycle 123): an unknown value
             * keeps the current mode, mirroring the trunk's
             * runCatching { LeftStickMode.valueOf(v) }
             * .getOrDefault(leftStick). A v=1 file has no
             * such line and keeps the default SL_STRAFE. */
            if (std::strcmp(v, "SL_STRAFE") == 0) {
                out->left_stick_mode = LP_LEFT_STICK_SL_STRAFE;
            } else if (std::strcmp(v, "SL_TURN") == 0) {
                out->left_stick_mode = LP_LEFT_STICK_SL_TURN;
            }
        } else if (std::strncmp(k, "k.", 2) == 0) {
            int32_t a = world_action_by_name(k + 2);
            if (a < 0) continue;
            if (v[0] == '\0') {
                out->key_counts[a] = 0;
                continue;
            }
            int32_t n = 0;
            const char* q = v;
            while (*q != '\0' && n < 2) {
                const char* comma = std::strchr(q, ',');
                char tok[64];
                size_t tl = comma != nullptr
                                ? static_cast<size_t>(comma - q)
                                : std::strlen(q);
                if (tl >= sizeof(tok)) tl = sizeof(tok) - 1;
                std::memcpy(tok, q, tl);
                tok[tl] = '\0';
                LpWorldKeyChord c;
                if (lp_world_chord_parse(tok, &c) == LP_OK) {
                    out->key_chords[a][n++] = c;
                }
                q = comma != nullptr ? comma + 1 : q + tl;
                if (comma == nullptr) break;
            }
            out->key_counts[a] = n;
        } else if (std::strncmp(k, "g.", 2) == 0) {
            int32_t a = world_action_by_name(k + 2);
            if (a < 0) continue;
            char* end = nullptr;
            long val = std::strtol(v, &end, 10);
            if (end != v) out->gamepad[a] = static_cast<int32_t>(val);
        }
    }
    return LP_OK;
}

LpStatus lp_world_input_find_key_conflict(
    const LpWorldInputConfig* config, LpWorldAction action,
    const LpWorldKeyChord* chord, int32_t* out) {
    if (config == nullptr || chord == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    *out = -1;
    for (int32_t a = 0; a < LP_WORLD_ACTION_COUNT; ++a) {
        if (a == static_cast<int32_t>(action)) continue;
        for (int32_t j = 0; j < config->key_counts[a] && j < 2; ++j) {
            if (world_chord_eq(config->key_chords[a][j], *chord)) {
                *out = a;
                return LP_OK;
            }
        }
    }
    return LP_OK;
}

LpStatus lp_world_input_find_gamepad_conflict(
    const LpWorldInputConfig* config, LpWorldAction action,
    int32_t button_code, int32_t* out) {
    if (config == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    *out = -1;
    if (button_code == 0) return LP_OK;
    for (int32_t a = 0; a < LP_WORLD_ACTION_COUNT; ++a) {
        if (a == static_cast<int32_t>(action)) continue;
        if (config->gamepad[a] == button_code) {
            *out = a;
            return LP_OK;
        }
    }
    return LP_OK;
}

LpStatus lp_world_input_with_key_binding(
    const LpWorldInputConfig* config, LpWorldAction action,
    const LpWorldKeyChord* chord, int32_t slot,
    int32_t replace_conflict, LpWorldInputConfig* out) {
    if (config == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    if (!world_action_valid(action) || slot < 0 || slot > 1) {
        return LP_INVALID_ARGUMENT;
    }
    /* Trap T13: plain Tab (no Ctrl, no Alt — with or
     * without Shift) is the focus-traversal key and can
     * never be bound to a world action. */
    if (chord != nullptr && chord->key_code == LP_WORLD_KEY_TAB &&
        !chord->ctrl && !chord->alt) {
        return LP_ILLEGAL_STATE;
    }
    *out = *config;
    if (chord != nullptr && replace_conflict) {
        for (int32_t a = 0; a < LP_WORLD_ACTION_COUNT; ++a) {
            if (a == static_cast<int32_t>(action)) continue;
            int32_t w = 0;
            for (int32_t j = 0; j < out->key_counts[a] && j < 2; ++j) {
                if (!world_chord_eq(out->key_chords[a][j], *chord)) {
                    out->key_chords[a][w++] = out->key_chords[a][j];
                }
            }
            out->key_counts[a] = w;
        }
    }
    LpWorldKeyChord tmp[2];
    int32_t n = out->key_counts[action];
    for (int32_t j = 0; j < n && j < 2; ++j) tmp[j] = out->key_chords[action][j];
    if (chord == nullptr) {
        if (slot < n) {
            for (int32_t j = slot; j + 1 < n; ++j) tmp[j] = tmp[j + 1];
            --n;
        }
    } else {
        while (n <= slot) tmp[n++] = *chord;
        tmp[slot] = *chord;
        /* Deduplicate, order preserved. */
        if (n == 2 && world_chord_eq(tmp[0], tmp[1])) n = 1;
    }
    for (int32_t j = 0; j < n; ++j) out->key_chords[action][j] = tmp[j];
    out->key_counts[action] = n;
    return LP_OK;
}

LpStatus lp_world_input_with_gamepad_binding(
    const LpWorldInputConfig* config, LpWorldAction action,
    int32_t button_code, int32_t replace_conflict,
    LpWorldInputConfig* out) {
    if (config == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    if (!world_action_valid(action)) return LP_INVALID_ARGUMENT;
    *out = *config;
    if (button_code != 0 && replace_conflict) {
        for (int32_t a = 0; a < LP_WORLD_ACTION_COUNT; ++a) {
            if (a == static_cast<int32_t>(action)) continue;
            if (out->gamepad[a] == button_code) out->gamepad[a] = 0;
        }
    }
    out->gamepad[action] = button_code;
    return LP_OK;
}

LpStatus lp_world_input_resolve_keyboard(
    const LpWorldInputConfig* config, int32_t key_code,
    int32_t shift, int32_t ctrl, int32_t alt,
    int32_t* out) {
    if (config == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    *out = -1;
    for (int32_t a = 0; a < LP_WORLD_ACTION_COUNT; ++a) {
        for (int32_t j = 0; j < config->key_counts[a] && j < 2; ++j) {
            if (lp_world_chord_matches(&config->key_chords[a][j],
                                       key_code, shift, ctrl, alt)) {
                *out = a;
                return LP_OK;
            }
        }
    }
    return LP_OK;
}

LpStatus lp_world_input_resolve_gamepad(
    const LpWorldInputConfig* config, int32_t button_code,
    int32_t* out) {
    if (config == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    *out = -1;
    if (button_code == 0) return LP_OK;
    for (int32_t a = 0; a < LP_WORLD_ACTION_COUNT; ++a) {
        if (config->gamepad[a] == button_code) {
            *out = a;
            return LP_OK;
        }
    }
    return LP_OK;
}

float lp_world_input_shape_axis(float raw, float deadzone) {
    float a = std::fabs(raw);
    if (a <= deadzone) return 0.0f;
    float denom = 1.0f - deadzone;
    if (denom < 0.01f) denom = 0.01f;
    float norm = (a - deadzone) / denom;
    if (norm < 0.0f) norm = 0.0f;
    if (norm > 1.0f) norm = 1.0f;
    return (raw < 0.0f ? -1.0f : 1.0f) * norm * norm;
}

int32_t lp_world_axes_has_motion(const LpWorldAxesState* axes) {
    if (axes == nullptr) return 0;
    return std::fabs(axes->move_forward) > LP_WORLD_AXES_EPSILON ||
           std::fabs(axes->move_strafe) > LP_WORLD_AXES_EPSILON ||
           std::fabs(axes->move_up) > LP_WORLD_AXES_EPSILON ||
           std::fabs(axes->turn_yaw) > LP_WORLD_AXES_EPSILON ||
           std::fabs(axes->look_yaw) > LP_WORLD_AXES_EPSILON ||
           std::fabs(axes->look_pitch) > LP_WORLD_AXES_EPSILON ||
           std::fabs(axes->zoom_delta) > LP_WORLD_AXES_EPSILON;
}

LpStatus lp_world_input_get_gates(LpWorldInputGates* out) {
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_world_input_set_world_active(int32_t active) {
    (void)active;
    return LP_NOT_LINKED;
}

LpStatus lp_world_input_set_text_input_focused(int32_t focused) {
    (void)focused;
    return LP_NOT_LINKED;
}

LpStatus lp_world_input_set_viewport_focused(int32_t focused) {
    (void)focused;
    return LP_NOT_LINKED;
}

LpStatus lp_world_input_set_overlay_open(int32_t open) {
    (void)open;
    return LP_NOT_LINKED;
}

LpStatus lp_world_input_clear_held(void) {
    return LP_NOT_LINKED;
}

LpStatus lp_world_input_get_axes(LpWorldAxesState* out) {
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_world_input_dispatch_key(int32_t key_code,
                                     int32_t down, int32_t shift,
                                     int32_t ctrl, int32_t alt,
                                     int32_t is_gamepad,
                                     int32_t* consumed) {
    (void)key_code;
    (void)down;
    (void)shift;
    (void)ctrl;
    (void)alt;
    (void)is_gamepad;
    (void)consumed;
    return LP_NOT_LINKED;
}

LpStatus lp_world_input_get_config(LpWorldInputConfig* out) {
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_world_input_set_config(const LpWorldInputConfig* config) {
    (void)config;
    return LP_NOT_LINKED;
}

LpStatus lp_world_input_capture_start(void) {
    return LP_NOT_LINKED;
}

LpStatus lp_world_input_capture_take(LpWorldCapturedInput* out) {
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_world_input_capture_cancel(void) {
    return LP_NOT_LINKED;
}

LpStatus lp_world_input_capture_set_dialog_button_focused(
    int32_t focused) {
    (void)focused;
    return LP_NOT_LINKED;
}

LpStatus lp_world_hud_virtual_id(int64_t local_id,
                                 int64_t* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    if (local_id < 0 || local_id > LP_WORLD_NODE_ID_LOCAL_MASK) {
        return LP_INVALID_ARGUMENT;
    }
    *out = LP_WORLD_HUD_NODE_ID_BASE | local_id;
    return LP_OK;
}

LpStatus lp_world_scene_virtual_id(int64_t local_id,
                                   int64_t* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    if (local_id < 0 || local_id > LP_WORLD_NODE_ID_LOCAL_MASK) {
        return LP_INVALID_ARGUMENT;
    }
    *out = LP_WORLD_SCENE_NODE_ID_BASE | local_id;
    return LP_OK;
}

int32_t lp_world_virtual_id_kind(int64_t virtual_id) {
    int64_t tag = virtual_id & ~LP_WORLD_NODE_ID_LOCAL_MASK;
    if (tag == LP_WORLD_HUD_NODE_ID_BASE) return 0;
    if (tag == LP_WORLD_SCENE_NODE_ID_BASE) return 1;
    return -1;
}

int64_t lp_world_virtual_id_local(int64_t virtual_id) {
    if (lp_world_virtual_id_kind(virtual_id) < 0) return -1;
    return virtual_id & LP_WORLD_NODE_ID_LOCAL_MASK;
}

LpStatus lp_world_hud_node_label(const char* known_name,
                                 const char* hover_text,
                                 const char* root_label,
                                 int32_t placement_count,
                                 int32_t link_number,
                                 char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    char known[512];
    char hover[512];
    char root[256];
    world_trim_copy(known_name, known, sizeof(known));
    world_trim_copy(hover_text, hover, sizeof(hover));
    world_trim_copy(root_label, root, sizeof(root));
    if (root[0] == '\0') std::snprintf(root, sizeof(root), "HUD");
    const int32_t has_known = known[0] != '\0';
    const int32_t has_hover = hover[0] != '\0';
    std::string label;
    if (has_known && has_hover && !world_iequals(known, hover)) {
        label = known;
        label += ": ";
        label += hover;
    } else if (has_hover) {
        label = hover;
    } else if (has_known) {
        label = known;
    } else {
        label = root;
        label += " Button";
    }
    char num[32];
    if (placement_count > 1) {
        std::snprintf(num, sizeof(num), "%d", static_cast<int>(link_number));
        label += " (";
        label += root;
        label += ", Link ";
        label += num;
        label += ")";
    } else if (!has_known && !has_hover) {
        label += " (Link 1)";
    } else {
        label += " (HUD)";
    }
    std::snprintf(out, out_len, "%s", label.c_str());
    return LP_OK;
}

LpStatus lp_world_scene_node_label(const char* name,
                                   const char* hover_text,
                                   int32_t is_avatar,
                                   int32_t is_scripted,
                                   float distance_m,
                                   int64_t local_id,
                                   char* out, size_t out_len,
                                   char* role_out,
                                   size_t role_out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    if (role_out == nullptr || role_out_len == 0) {
        return LP_INVALID_ARGUMENT;
    }
    char nm[512];
    char hover[512];
    world_trim_copy(name, nm, sizeof(nm));
    world_trim_copy(hover_text, hover, sizeof(hover));
    const int32_t has_name = nm[0] != '\0';
    const int32_t has_hover = hover[0] != '\0';
    const char* role = "Object";
    if (is_avatar) {
        role = "Resident";
    } else if (has_name || is_scripted || has_hover) {
        role = "Interactive object";
    }
    std::snprintf(role_out, role_out_len, "%s", role);
    char dist[32];
    std::snprintf(dist, sizeof(dist), "%.1f meters",
                  static_cast<double>(distance_m));
    std::string label;
    char num[32];
    std::snprintf(num, sizeof(num), "%lld",
                  static_cast<long long>(local_id));
    if (is_avatar) {
        if (has_name) {
            label = nm;
            label += ", Resident, ";
            label += dist;
        } else {
            label = "Resident #";
            label += num;
        }
        std::snprintf(out, out_len, "%s", label.c_str());
        return LP_OK;
    }
    if (has_name) {
        label = nm;
        if (has_hover) {
            label += ": ";
            label += hover;
        }
        label += ", ";
        label += role;
        label += ", ";
        label += dist;
    } else if (has_hover) {
        label = hover;
        label += ", ";
        label += role;
        label += ", ";
        label += dist;
    } else {
        label = "Object #";
        label += num;
        label += ", Object, ";
        label += dist;
    }
    std::snprintf(out, out_len, "%s", label.c_str());
    return LP_OK;
}

LpStatus lp_world_hud_expand_bounds(int32_t left, int32_t top,
                                    int32_t right, int32_t bottom,
                                    int32_t min_target_px,
                                    int32_t view_width,
                                    int32_t view_height,
                                    int32_t* out_left,
                                    int32_t* out_top,
                                    int32_t* out_right,
                                    int32_t* out_bottom) {
    if (out_left == nullptr || out_top == nullptr ||
        out_right == nullptr || out_bottom == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    if (view_width <= 0 || view_height <= 0) {
        return LP_INVALID_ARGUMENT;
    }
    int32_t min_target = min_target_px;
    if (min_target > view_width) min_target = view_width;
    if (min_target > view_height) min_target = view_height;
    if (min_target < 1) min_target = 1;
    int32_t l = left, t = top, r = right, b = bottom;
    if (r - l < min_target) {
        int32_t half = min_target / 2;
        float cx = (static_cast<float>(l) + static_cast<float>(r)) * 0.5f;
        if (cx < 0.0f) cx = 0.0f;
        if (cx > static_cast<float>(view_width)) cx = static_cast<float>(view_width);
        int32_t nl = static_cast<int32_t>(std::round(cx)) - half;
        int32_t max_left = view_width - min_target;
        if (max_left < 0) max_left = 0;
        if (nl < 0) nl = 0;
        if (nl > max_left) nl = max_left;
        l = nl;
        r = l + min_target;
        if (r > view_width) r = view_width;
    }
    if (b - t < min_target) {
        int32_t half = min_target / 2;
        float cy = (static_cast<float>(t) + static_cast<float>(b)) * 0.5f;
        if (cy < 0.0f) cy = 0.0f;
        if (cy > static_cast<float>(view_height)) cy = static_cast<float>(view_height);
        int32_t nt = static_cast<int32_t>(std::round(cy)) - half;
        int32_t max_top = view_height - min_target;
        if (max_top < 0) max_top = 0;
        if (nt < 0) nt = 0;
        if (nt > max_top) nt = max_top;
        t = nt;
        b = t + min_target;
        if (b > view_height) b = view_height;
    }
    *out_left = l;
    *out_top = t;
    *out_right = r;
    *out_bottom = b;
    return LP_OK;
}

int32_t lp_world_touch_is_tap(int32_t travel_px,
                              int32_t duration_ms,
                              int32_t exploration_active) {
    if (travel_px > LP_WORLD_TAP_SLOP_PX) return 0;
    if (exploration_active) return 1;
    return duration_ms < LP_WORLD_TAP_MAX_MS ? 1 : 0;
}

float lp_world_hud_clamp_scale(float scale) {
    if (scale < LP_WORLD_HUD_SCALE_MIN) return LP_WORLD_HUD_SCALE_MIN;
    if (scale > LP_WORLD_HUD_SCALE_MAX) return LP_WORLD_HUD_SCALE_MAX;
    return scale;
}

float lp_world_hud_clamp_offset(float offset) {
    if (offset < -LP_WORLD_HUD_OFFSET_MAX) return -LP_WORLD_HUD_OFFSET_MAX;
    if (offset > LP_WORLD_HUD_OFFSET_MAX) return LP_WORLD_HUD_OFFSET_MAX;
    return offset;
}

namespace {
int world_hud_node_cmp(const void* pa, const void* pb) {
    const LpWorldHudNode* a = static_cast<const LpWorldHudNode*>(pa);
    const LpWorldHudNode* b = static_cast<const LpWorldHudNode*>(pb);
    int32_t ra = a->top / 24;
    int32_t rb = b->top / 24;
    if (ra != rb) return ra < rb ? -1 : 1;
    if (a->left != b->left) return a->left < b->left ? -1 : 1;
    if (a->hit_priority != b->hit_priority) {
        return a->hit_priority > b->hit_priority ? -1 : 1;
    }
    return 0;
}
} // namespace

LpStatus lp_world_hud_hit_priority(int32_t link_index,
                                   float front_view_z,
                                   float* priority_out) {
    if (priority_out == nullptr) return LP_INVALID_ARGUMENT;
    if (link_index < 0) return LP_INVALID_ARGUMENT;
    *priority_out = (link_index > 0
                          ? LP_WORLD_HUD_NON_ROOT_PRIORITY_BONUS
                          : 0.0f) +
                     front_view_z;
    return LP_OK;
}

LpStatus lp_world_hud_nodes_sort(LpWorldHudNode* nodes,
                                 int32_t count) {
    if (count < 0) return LP_INVALID_ARGUMENT;
    if (count > 0 && nodes == nullptr) return LP_INVALID_ARGUMENT;
    if (count > 1) {
        std::qsort(nodes, static_cast<size_t>(count),
                   sizeof(LpWorldHudNode), world_hud_node_cmp);
    }
    return LP_OK;
}

LpStatus lp_world_hud_set_viewport(int32_t width,
                                   int32_t height) {
    (void)width;
    (void)height;
    return LP_NOT_LINKED;
}

LpStatus lp_world_hud_virtual_nodes_count(int32_t* out) {
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_world_hud_virtual_node_at(int32_t index,
                                      LpWorldHudNode* out) {
    (void)index;
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_world_hud_activate_virtual_prim(
    int64_t local_id, float center_x, float center_y,
    int32_t view_width, int32_t view_height,
    int32_t* activated) {
    (void)local_id;
    (void)center_x;
    (void)center_y;
    (void)view_width;
    (void)view_height;
    (void)activated;
    return LP_NOT_LINKED;
}

LpStatus lp_world_hud_on_tap(float x, float y,
                             int32_t view_width,
                             int32_t view_height,
                             int32_t* handled) {
    (void)x;
    (void)y;
    (void)view_width;
    (void)view_height;
    (void)handled;
    return LP_NOT_LINKED;
}

LpStatus lp_world_hud_invalidate_nodes(void) {
    return LP_NOT_LINKED;
}

LpStatus lp_world_scene_nodes_count(int32_t* out) {
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_world_scene_node_at(int32_t index,
                                LpWorldSceneNode* out) {
    (void)index;
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_world_scene_activate_virtual_prim(
    int64_t local_id, float center_x, float center_y,
    int32_t view_width, int32_t view_height,
    int32_t* activated) {
    (void)local_id;
    (void)center_x;
    (void)center_y;
    (void)view_width;
    (void)view_height;
    (void)activated;
    return LP_NOT_LINKED;
}

/* ---- PR #5 group chat / notices / offers (mirror cycle 82) -----
 * Pure helpers are computed FOR REAL (bucket parse/encode,
 * asset-type labels, notice payload split, .ics event build);
 * session verbs return LP_NOT_LINKED until the base exports
 * the ABI. Sources: the PR #5 diff (scratch-c82/pr5.diff) and
 * GroupAndOffersTest.kt goldens — nothing is invented.
 *
 * STUB LIMIT (documented, not hidden): the .ics zone handling
 * uses fixed PST (-8h) / PDT (-7h) offsets. The trunk resolves
 * SLT through java.time's America/Los_Angeles zone, so bare
 * "SLT" is PST in winter and PDT in summer; the stub treats
 * bare SLT/PST as -8h and an explicit PDT token as -7h. The
 * December golden (2026-12-05 20:00 SLT -> 20261206T040000Z)
 * is exact; a summer SLT vector is a real-.so check.
 */

static bool pr5_parse_uuid(const char* s, uint8_t out[16]) {
    int i, v;
    if (s == nullptr || out == nullptr) return false;
    /* "xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx" (36 chars). */
    if (std::strlen(s) != 36) return false;
    if (s[8] != '-' || s[13] != '-' || s[18] != '-' || s[23] != '-') return false;
    for (i = 0; i < 36; i++) {
        char c;
        if (i == 8 || i == 13 || i == 18 || i == 23) continue;
        c = s[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
              (c >= 'A' && c <= 'F')))
            return false;
    }
    for (i = 0; i < 16; i++) {
        int hi, lo;
        const char* p = s + (i < 4 ? i * 2 : i < 6 ? i * 2 + 1 : i < 8 ? i * 2 + 2 : i < 10 ? i * 2 + 3 : i * 2 + 4);
        auto hex = [](char c) -> int {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            return c - 'A' + 10;
        };
        hi = hex(p[0]);
        lo = hex(p[1]);
        v = (hi << 4) | lo;
        out[i] = (uint8_t)v;
    }
    return true;
}

static bool pr5_uuid_is_zero(const uint8_t b[16]) {
    int i;
    for (i = 0; i < 16; i++) if (b[i] != 0) return false;
    return true;
}

static void pr5_format_uuid(const uint8_t b[16], char out[37]) {
    std::snprintf(out, 37,
                  "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-"
                  "%02x%02x%02x%02x%02x%02x",
                  b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7],
                  b[8], b[9], b[10], b[11], b[12], b[13], b[14], b[15]);
}

/* Copy src into dst (NUL-terminated, truncated to dst_len-1);
 * returns false when dst is NULL or dst_len is 0. */
static bool pr5_copy(char* dst, size_t dst_len, const char* src) {
    size_t n;
    if (dst == nullptr || dst_len == 0) return false;
    if (src == nullptr) src = "";
    n = std::strlen(src);
    if (n >= dst_len) n = dst_len - 1;
    std::memcpy(dst, src, n);
    dst[n] = '\0';
    return true;
}

/* Trim ASCII whitespace from both ends into dst. */
static void pr5_trim_copy(char* dst, size_t dst_len, const char* src) {
    const char* end;
    size_t n;
    if (dst == nullptr || dst_len == 0) return;
    if (src == nullptr) src = "";
    while (*src == ' ' || *src == '\t' || *src == '\n' || *src == '\r') src++;
    end = src + std::strlen(src);
    while (end > src && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\n' || end[-1] == '\r')) end--;
    n = (size_t)(end - src);
    if (n >= dst_len) n = dst_len - 1;
    std::memcpy(dst, src, n);
    dst[n] = '\0';
}

static bool pr5_is_blank(const char* s) {
    if (s == nullptr) return true;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    return *s == '\0';
}

/* Days from civil (Howard Hinnant's algorithm); inverse below. */
static int64_t pr5_days_from_civil(int y, unsigned m, unsigned d) {
    int64_t era;
    unsigned yoe, doy, doe;
    y -= (m <= 2) ? 1 : 0;
    era = (y >= 0 ? y : y - 399) / 400;
    yoe = (unsigned)(y - era * 400);
    doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (int64_t)doe - 719468;
}

static void pr5_civil_from_days(int64_t z, int* y, unsigned* m, unsigned* d) {
    int64_t era;
    unsigned doe, yoe, doy, mp;
    z += 719468;
    era = (z >= 0 ? z : z - 146096) / 146097;
    doe = (unsigned)(z - era * 146097);
    yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    *y = (int)(yoe) + (int)(era * 400);
    doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    mp = (5 * doy + 2) / 153;
    *d = doy - (153 * mp + 2) / 5 + 1;
    *m = mp + (mp < 10 ? 3 : -9);
    *y += (*m <= 2) ? 1 : 0;
}

static void pr5_format_utc_basic(int64_t unix_seconds, char out[32]) {
    int64_t days = unix_seconds / 86400;
    int64_t rem = unix_seconds % 86400;
    int y;
    unsigned mo, d;
    int hh, mm, ss;
    if (rem < 0) { rem += 86400; days--; }
    pr5_civil_from_days(days, &y, &mo, &d);
    hh = (int)(rem / 3600);
    mm = (int)((rem % 3600) / 60);
    ss = (int)(rem % 60);
    std::snprintf(out, 32, "%04d%02u%02uT%02d%02d%02dZ", y, mo, d, hh, mm, ss);
}

int lp_offer_asset_type_label(int32_t asset_type, char* out,
                              size_t out_len) {
    const char* label;
    if (out == nullptr || out_len == 0) return 1;
    switch (asset_type) {
        case 0: label = "Texture"; break;
        case 1: label = "Sound"; break;
        case 2: label = "Calling Card"; break;
        case 3: label = "Landmark"; break;
        case 5: label = "Clothing"; break;
        case 6: label = "Object"; break;
        case 7: label = "Notecard"; break;
        case 8: label = "Folder"; break;
        case 10: label = "Script"; break;
        case 13: label = "Body Part"; break;
        case 20: label = "Animation"; break;
        case 21: label = "Gesture"; break;
        case 49: label = "Mesh"; break;
        case 56: label = "Settings"; break;
        case 57: label = "Material"; break;
        default: label = "Item"; break;
    }
    return pr5_copy(out, out_len, label) ? 0 : 1;
}

int lp_offer_parse_inventory_bucket(const uint8_t* bucket, size_t len,
                                    LpParsedInventoryOfferBucket* out) {
    uint8_t id_bytes[16];
    if (bucket == nullptr || out == nullptr) return 1;
    out->asset_type = -1;
    out->object_id[0] = '\0';
    out->has_object_id = 0;
    if (len == 0) return 0;
    out->asset_type = (int32_t)(int8_t)bucket[0];
    if (len >= 17) {
        std::memcpy(id_bytes, bucket + 1, 16);
        if (!pr5_uuid_is_zero(id_bytes)) {
            pr5_format_uuid(id_bytes, out->object_id);
            out->has_object_id = 1;
        }
    }
    return 0;
}

int lp_offer_encode_inventory_bucket(int32_t asset_type,
                                     const char* object_id_or_null,
                                     uint8_t* out, size_t out_len,
                                     size_t* written) {
    uint8_t id_bytes[16];
    int i;
    if (out == nullptr || out_len < 17 || written == nullptr) return 1;
    for (i = 0; i < 16; i++) id_bytes[i] = 0;
    if (object_id_or_null != nullptr && object_id_or_null[0] != '\0') {
        if (!pr5_parse_uuid(object_id_or_null, id_bytes)) return 1;
    }
    out[0] = (uint8_t)(asset_type & 0xFF);
    std::memcpy(out + 1, id_bytes, 16);
    *written = 17;
    return 0;
}

int lp_offer_parse_invitation_bucket(const uint8_t* bucket, size_t len,
                                     LpParsedGroupInvitationBucket* out) {
    uint8_t id_bytes[16];
    int32_t fee;
    if (bucket == nullptr || out == nullptr) return 1;
    out->membership_fee = 0;
    out->role_id[0] = '\0';
    out->has_role_id = 0;
    out->use_offline_cap = 0;
    if (len < 4) return 0;
    fee = (int32_t)(((uint32_t)bucket[0] << 24) | ((uint32_t)bucket[1] << 16) |
                    ((uint32_t)bucket[2] << 8) | (uint32_t)bucket[3]);
    if (fee < 0) fee = 0;
    out->membership_fee = fee;
    if (len == 5) {
        out->use_offline_cap = bucket[4] != 0 ? 1 : 0;
        return 0;
    }
    if (len >= 20) {
        std::memcpy(id_bytes, bucket + 4, 16);
        if (!pr5_uuid_is_zero(id_bytes)) {
            pr5_format_uuid(id_bytes, out->role_id);
            out->has_role_id = 1;
        }
        if (len >= 21) out->use_offline_cap = bucket[20] != 0 ? 1 : 0;
    }
    return 0;
}

int lp_offer_encode_invitation_bucket(int32_t membership_fee,
                                      const char* role_id_or_null,
                                      int32_t use_offline_cap,
                                      uint8_t* out, size_t out_len,
                                      size_t* written) {
    uint8_t id_bytes[16];
    uint32_t fee;
    size_t need = 4;
    int i;
    if (out == nullptr || written == nullptr) return 1;
    if (membership_fee < 0) membership_fee = 0;
    fee = (uint32_t)membership_fee;
    for (i = 0; i < 16; i++) id_bytes[i] = 0;
    if (role_id_or_null != nullptr && role_id_or_null[0] != '\0') {
        if (!pr5_parse_uuid(role_id_or_null, id_bytes)) return 1;
        need = 21;
    } else if (use_offline_cap) {
        need = 5;
    }
    if (out_len < need) return 1;
    out[0] = (uint8_t)((fee >> 24) & 0xFF);
    out[1] = (uint8_t)((fee >> 16) & 0xFF);
    out[2] = (uint8_t)((fee >> 8) & 0xFF);
    out[3] = (uint8_t)(fee & 0xFF);
    if (role_id_or_null != nullptr && role_id_or_null[0] != '\0') {
        std::memcpy(out + 4, id_bytes, 16);
        out[20] = use_offline_cap ? 1 : 0;
    } else if (use_offline_cap) {
        out[4] = 1;
    }
    *written = need;
    return 0;
}

int lp_notice_parse_payload(const char* from_agent_id,
                            const char* raw_message,
                            const uint8_t* bucket, size_t len,
                            LpParsedGroupNotice* out) {
    char trimmed[2048];
    const char* pipe;
    const char* nl;
    uint8_t id_bytes[16];
    if (raw_message == nullptr || out == nullptr) return 1;
    out->group_id[0] = '\0';
    out->subject[0] = '\0';
    out->body[0] = '\0';
    out->has_attachment = 0;
    out->attachment_asset_type = -1;
    out->attachment_name[0] = '\0';
    pr5_trim_copy(trimmed, sizeof(trimmed), raw_message);
    pipe = std::strchr(trimmed, '|');
    if (pipe != nullptr) {
        char before[256];
        size_t n = (size_t)(pipe - trimmed);
        if (n >= sizeof(before)) n = sizeof(before) - 1;
        std::memcpy(before, trimmed, n);
        before[n] = '\0';
        pr5_trim_copy(out->subject, sizeof(out->subject), before);
        pr5_trim_copy(out->body, sizeof(out->body), pipe + 1);
    } else {
        nl = std::strchr(trimmed, '\n');
        if (nl != nullptr && (nl - trimmed) >= 1 && (nl - trimmed) <= 80) {
            char before[256];
            size_t n = (size_t)(nl - trimmed);
            if (n >= sizeof(before)) n = sizeof(before) - 1;
            std::memcpy(before, trimmed, n);
            before[n] = '\0';
            pr5_trim_copy(out->subject, sizeof(out->subject), before);
            pr5_trim_copy(out->body, sizeof(out->body), nl + 1);
        } else {
            char first80[96];
            size_t n = std::strlen(trimmed);
            if (n > 80) n = 80;
            std::memcpy(first80, trimmed, n);
            first80[n] = '\0';
            pr5_trim_copy(out->subject, sizeof(out->subject), first80);
            pr5_copy(out->body, sizeof(out->body), trimmed);
        }
    }
    if (bucket != nullptr && len >= 18) {
        int has_inv = bucket[0] != 0 ? 1 : 0;
        std::memcpy(id_bytes, bucket + 2, 16);
        if (!pr5_uuid_is_zero(id_bytes)) {
            pr5_format_uuid(id_bytes, out->group_id);
        } else if (from_agent_id != nullptr) {
            pr5_copy(out->group_id, sizeof(out->group_id), from_agent_id);
        }
        out->has_attachment = has_inv;
        if (has_inv) {
            size_t end, i;
            out->attachment_asset_type = (int32_t)bucket[1];
            if (len > 18) {
                end = len;
                for (i = 18; i < len; i++) {
                    if (bucket[i] == 0) { end = i; break; }
                }
                if (end > 18) {
                    char name[128];
                    size_t n = end - 18;
                    if (n >= sizeof(name)) n = sizeof(name) - 1;
                    std::memcpy(name, bucket + 18, n);
                    name[n] = '\0';
                    pr5_trim_copy(out->attachment_name,
                                  sizeof(out->attachment_name), name);
                }
            }
        }
    } else if (from_agent_id != nullptr) {
        pr5_copy(out->group_id, sizeof(out->group_id), from_agent_id);
    }
    return 0;
}

int lp_notice_encode_bucket(const char* group_id,
                            int32_t has_attachment, int32_t asset_type,
                            const char* item_name_or_null,
                            uint8_t* out, size_t out_len,
                            size_t* written) {
    uint8_t id_bytes[16];
    size_t name_len = 0;
    size_t need;
    if (group_id == nullptr || out == nullptr || written == nullptr) return 1;
    if (!pr5_parse_uuid(group_id, id_bytes)) return 1;
    if (has_attachment && item_name_or_null != nullptr) name_len = std::strlen(item_name_or_null);
    need = 18 + (has_attachment && name_len > 0 ? name_len + 1 : 0);
    if (out_len < need) return 1;
    out[0] = has_attachment ? 1 : 0;
    out[1] = (uint8_t)(asset_type & 0xFF);
    std::memcpy(out + 2, id_bytes, 16);
    if (has_attachment && name_len > 0) {
        std::memcpy(out + 18, item_name_or_null, name_len);
        out[18 + name_len] = 0;
    }
    *written = need;
    return 0;
}

/* Case-insensitive "invited you to join" scan; returns the offset
 * just past the phrase, or -1. */
static long pr5_invite_phrase(const std::string& text) {
    static const std::regex re("invited you to join",
                               std::regex_constants::icase);
    std::smatch m;
    if (!std::regex_search(text, m, re)) return -1;
    return (long)m.position() + (long)m.length();
}

int lp_invitation_extract_group_name(const char* text, char* out,
                                     size_t out_len) {
    std::string s;
    long pos;
    size_t i;
    if (text == nullptr || out == nullptr || out_len == 0) return 1;
    out[0] = '\0';
    s = text;
    pos = pr5_invite_phrase(s);
    if (pos < 0) return 1;
    i = (size_t)pos;
    /* Skip spaces; optional article "a"/"the". */
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) i++;
    if ((i + 1 < s.size() && (s[i] == 'a' || s[i] == 'A') && s[i + 1] == ' ') ||
        (i + 3 < s.size() && (s[i] == 't' || s[i] == 'T') &&
         (s[i + 1] == 'h' || s[i + 1] == 'H') && (s[i + 2] == 'e' || s[i + 2] == 'E') &&
         s[i + 3] == ' ')) {
        i += (s[i] == 'a' || s[i] == 'A') ? 2 : 4;
        while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) i++;
    }
    /* Pattern 1: "group:" then a newline, then the name line. */
    if (i + 5 < s.size() &&
        (s[i] == 'g' || s[i] == 'G') && (s[i + 1] == 'r' || s[i + 1] == 'R') &&
        (s[i + 2] == 'o' || s[i + 2] == 'O') && (s[i + 3] == 'u' || s[i + 3] == 'U') &&
        (s[i + 4] == 'p' || s[i + 4] == 'P')) {
        size_t j = i + 5;
        while (j < s.size() && (s[j] == ' ' || s[j] == '\t')) j++;
        if (j < s.size() && s[j] == ':') {
            size_t line_start, line_end;
            j++;
            while (j < s.size() && (s[j] == ' ' || s[j] == '\t' || s[j] == '\r' || s[j] == '\n')) j++;
            line_start = j;
            line_end = j;
            while (line_end < s.size() && s[line_end] != '\r' && s[line_end] != '\n') line_end++;
            if (line_end > line_start) {
                std::string name = s.substr(line_start, line_end - line_start);
                char tmp[256];
                pr5_trim_copy(tmp, sizeof(tmp), name.c_str());
                if (tmp[0] != '\0') return pr5_copy(out, out_len, tmp) ? 0 : 1;
            }
            return 1;
        }
        /* No colon: fall through to the quoted form ("group \"name\""). */
        i = j;
    }
    /* Pattern 2: optional "group", then a quote, then the name. */
    if (i + 5 < s.size() &&
        (s[i] == 'g' || s[i] == 'G') && (s[i + 1] == 'r' || s[i + 1] == 'R') &&
        (s[i + 2] == 'o' || s[i + 2] == 'O') && (s[i + 3] == 'u' || s[i + 3] == 'U') &&
        (s[i + 4] == 'p' || s[i + 4] == 'P') &&
        (i + 5 >= s.size() || s[i + 5] == ' ' || s[i + 5] == '\t')) {
        i += 5;
        while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) i++;
    }
    if (i < s.size() && (s[i] == '"' || s[i] == '\'' ||
                         (i + 2 < s.size() && (unsigned char)s[i] == 0xE2 &&
                          (unsigned char)s[i + 1] == 0x80 && (unsigned char)s[i + 2] == 0x9C))) {
        size_t qlen = (s[i] == '"' || s[i] == '\'') ? 1 : 3;
        size_t name_start = i + qlen;
        size_t j = name_start;
        while (j < s.size()) {
            if (s[j] == '"' || s[j] == '\'' ||
                (j + 2 < s.size() && (unsigned char)s[j] == 0xE2 &&
                 (unsigned char)s[j + 1] == 0x80 && (unsigned char)s[j + 2] == 0x9D) ||
                s[j] == '\r' || s[j] == '\n')
                break;
            j++;
        }
        if (j > name_start) {
            std::string name = s.substr(name_start, j - name_start);
            char tmp[256];
            pr5_trim_copy(tmp, sizeof(tmp), name.c_str());
            if (tmp[0] != '\0') return pr5_copy(out, out_len, tmp) ? 0 : 1;
        }
    }
    return 1;
}

int lp_uuid_bytes(const char* uuid_str, uint8_t* out, size_t out_len) {
    uint8_t id_bytes[16];
    if (uuid_str == nullptr || out == nullptr || out_len < 16) return 1;
    if (!pr5_parse_uuid(uuid_str, id_bytes)) return 1;
    std::memcpy(out, id_bytes, 16);
    return 0;
}

/* Case-insensitive whole-word search (std::regex \b...\b). */
static bool pr5_has_word_ci(const std::string& text, const char* word) {
    std::string pattern = std::string("\\b") + word + "\\b";
    std::regex re(pattern, std::regex_constants::icase);
    return std::regex_search(text, re);
}

static int pr5_to24_hour(int hour, const std::string& ampm) {
    if (ampm.empty()) return hour < 0 ? 0 : (hour > 23 ? 23 : hour);
    int h = hour % 12;
    std::string low = ampm;
    for (size_t i = 0; i < low.size(); i++) low[i] = (char)std::tolower((unsigned char)low[i]);
    return low == "pm" ? h + 12 : h;
}

/* Zone offset in minutes for a notice text: PDT token -> -420,
 * SLT/PST token -> -480, UTC/GMT token -> 0, else the default. */
static int pr5_notice_zone_offset(const std::string& text, int default_offset) {
    if (pr5_has_word_ci(text, "PDT")) return -420;
    if (pr5_has_word_ci(text, "SLT") || pr5_has_word_ci(text, "PST")) return -480;
    if (pr5_has_word_ci(text, "UTC") || pr5_has_word_ci(text, "GMT")) return 0;
    return default_offset;
}

/* Parse the notice start instant (Ics.parseNoticeStartInstant):
 * ISO date, US date, bare AM/PM time, else next upcoming hour.
 * Returns false only when no pattern matched (caller falls back). */
static bool pr5_parse_notice_start(const std::string& text, int64_t now,
                                   int default_offset, int64_t* start_out) {
    std::smatch m;
    int zone_off = pr5_notice_zone_offset(text, default_offset);
    /* ISO: 20YY-M-D [H:MM] */
    {
        static const std::regex re("\\b(20[0-9]{2})-([0-9]{1,2})-([0-9]{1,2})"
                                   "(?:[T\\s]+([0-9]{1,2}):([0-9]{2}))?\\b");
        if (std::regex_search(text, m, re)) {
            int y = std::atoi(m[1].str().c_str());
            int mo = std::atoi(m[2].str().c_str());
            int d = std::atoi(m[3].str().c_str());
            int hh = m[4].matched ? std::atoi(m[4].str().c_str()) : 12;
            int mm = m[5].matched ? std::atoi(m[5].str().c_str()) : 0;
            if (mo >= 1 && mo <= 12 && d >= 1 && d <= 31 && hh >= 0 && hh <= 23 &&
                mm >= 0 && mm <= 59) {
                int64_t days = pr5_days_from_civil(y, (unsigned)mo, (unsigned)d);
                int cy;
                unsigned cmo, cd;
                pr5_civil_from_days(days, &cy, &cmo, &cd);
                if (cy == y && (int)cmo == mo && (int)cd == d) {
                    *start_out = days * 86400 + hh * 3600 + mm * 60 -
                                 (int64_t)zone_off * 60;
                    return true;
                }
            }
        }
    }
    /* US: M/D/20YY [H[:MM] am|pm] */
    {
        static const std::regex re("\\b([0-9]{1,2})/([0-9]{1,2})/(20[0-9]{2})"
                                   "(?:\\s+(?:at\\s+)?([0-9]{1,2})(?::([0-9]{2}))?"
                                   "\\s*(am|pm|AM|PM)?)?\\b");
        if (std::regex_search(text, m, re)) {
            int mo = std::atoi(m[1].str().c_str());
            int d = std::atoi(m[2].str().c_str());
            int y = std::atoi(m[3].str().c_str());
            int raw = m[4].matched ? std::atoi(m[4].str().c_str()) : -1;
            int mm = m[5].matched ? std::atoi(m[5].str().c_str()) : 0;
            int hh = raw >= 0 ? pr5_to24_hour(raw, m[6].matched ? m[6].str() : "") : 12;
            if (mo >= 1 && mo <= 12 && d >= 1 && d <= 31 && hh >= 0 && hh <= 23 &&
                mm >= 0 && mm <= 59) {
                int64_t days = pr5_days_from_civil(y, (unsigned)mo, (unsigned)d);
                int cy;
                unsigned cmo, cd;
                pr5_civil_from_days(days, &cy, &cmo, &cd);
                if (cy == y && (int)cmo == mo && (int)cd == d) {
                    *start_out = days * 86400 + hh * 3600 + mm * 60 -
                                 (int64_t)zone_off * 60;
                    return true;
                }
            }
        }
    }
    /* Bare time: H[:MM] am|pm [TZ] — today in that zone, else tomorrow. */
    {
        static const std::regex re("\\b([0-9]{1,2})(?::([0-9]{2}))?\\s*"
                                   "(am|pm|AM|PM)\\s*(SLT|PST|PDT|UTC|GMT)?\\b");
        if (std::regex_search(text, m, re)) {
            int raw = std::atoi(m[1].str().c_str());
            int mm = m[2].matched ? std::atoi(m[2].str().c_str()) : 0;
            std::string ampm = m[3].str();
            std::string tz = m[4].matched ? m[4].str() : "";
            int off = zone_off;
            int hh;
            int64_t days;
            int64_t cand;
            std::string tzlow = tz;
            for (size_t i = 0; i < tzlow.size(); i++) tzlow[i] = (char)std::tolower((unsigned char)tzlow[i]);
            if (tzlow == "pdt") off = -420;
            else if (tzlow == "slt" || tzlow == "pst") off = -480;
            else if (tzlow == "utc" || tzlow == "gmt") off = 0;
            if (raw >= 1 && raw <= 12 && mm >= 0 && mm <= 59) {
                hh = pr5_to24_hour(raw, ampm);
                /* Local date "today" in that zone. */
                int64_t shifted = now + (int64_t)off * 60;
                int64_t zdays = shifted / 86400;
                if (shifted < 0 && shifted % 86400 != 0) zdays--;
                days = zdays;
                cand = days * 86400 + hh * 3600 + mm * 60 - (int64_t)off * 60;
                if (cand <= now) cand += 86400;
                *start_out = cand;
                return true;
            }
        }
    }
    return false;
}

int lp_ics_looks_like_event(const char* subject, const char* body) {
    std::string combined;
    static const std::regex hint("\\b(event|party|dj|live|meeting|class|show|concert|set|slt|am|pm|20[0-9]{2}-[0-9]{1,2}-[0-9]{1,2})\\b",
                                 std::regex_constants::icase);
    static const std::regex slurl("secondlife://[^\\s<>\"]+",
                                  std::regex_constants::icase);
    if (subject != nullptr) combined += subject;
    combined += "\n";
    if (body != nullptr) combined += body;
    if (std::regex_search(combined, hint)) return 1;
    if (std::regex_search(combined, slurl)) return 1;
    return 0;
}

int lp_ics_file_name(const char* summary, char* out, size_t out_len) {
    std::string base;
    size_t i, start, end;
    if (summary == nullptr || out == nullptr || out_len == 0) return 1;
    for (i = 0; summary[i] != '\0'; i++) {
        char c = summary[i];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9'))
            base += c;
        else
            base += '-';
    }
    start = 0;
    while (start < base.size() && base[start] == '-') start++;
    end = base.size();
    while (end > start && base[end - 1] == '-') end--;
    base = base.substr(start, end - start);
    if (base.size() > 40) base = base.substr(0, 40);
    if (base.empty()) base = "notice";
    base += ".ics";
    if (base.size() + 1 > out_len) return 1;
    std::memcpy(out, base.c_str(), base.size() + 1);
    return 0;
}

int lp_ics_from_group_notice(const LpGroupNotice* notice,
                             int64_t now_unix_sec,
                             int32_t default_utc_offset_minutes,
                             int64_t duration_minutes,
                             LpIcsEvent* out) {
    std::string combined, location, summary, description;
    int64_t start, dur;
    std::smatch m;
    if (notice == nullptr || out == nullptr) return 1;
    combined = std::string(notice->subject) + "\n" + notice->body;
    if (!pr5_parse_notice_start(combined, now_unix_sec,
                                (int)default_utc_offset_minutes, &start)) {
        /* Next upcoming hour from now. */
        start = (now_unix_sec / 3600 + 1) * 3600;
    }
    dur = duration_minutes <= 0 ? LP_GROUP_NOTICE_ICS_DURATION_MINUTES
                                : duration_minutes;
    if (dur < LP_GROUP_NOTICE_ICS_MIN_DURATION_MINUTES)
        dur = LP_GROUP_NOTICE_ICS_MIN_DURATION_MINUTES;
    {
        static const std::regex slurl("secondlife://[^\\s<>\"]+",
                                      std::regex_constants::icase);
        if (std::regex_search(combined, m, slurl)) location = m[0].str();
    }
    if (!pr5_is_blank(notice->subject)) {
        summary = notice->subject;
    } else if (!pr5_is_blank(notice->group_name) &&
               std::strcmp(notice->group_name, "\xE2\x80\x94") != 0) {
        summary = notice->group_name;
    } else {
        summary = "Second Life group notice";
    }
    if (!pr5_is_blank(notice->group_name) &&
        std::strcmp(notice->group_name, "\xE2\x80\x94") != 0) {
        description += "Group: ";
        description += notice->group_name;
        description += "\n";
    }
    if (!pr5_is_blank(notice->sender_name)) {
        description += "From: ";
        description += notice->sender_name;
        description += "\n";
    }
    if (!pr5_is_blank(notice->body)) {
        std::string body_trim;
        char tmp[2048];
        pr5_trim_copy(tmp, sizeof(tmp), notice->body);
        body_trim = tmp;
        if (!description.empty()) description += "\n";
        description += body_trim;
    }
    pr5_copy(out->uid, sizeof(out->uid), "");
    {
        std::string uid = std::string(notice->id) + "@linkpoint";
        pr5_copy(out->uid, sizeof(out->uid), uid.c_str());
    }
    pr5_copy(out->summary, sizeof(out->summary), summary.c_str());
    pr5_format_utc_basic(start, out->dtstart_utc);
    pr5_format_utc_basic(start + dur * 60, out->dtend_utc);
    pr5_copy(out->description, sizeof(out->description), description.c_str());
    pr5_copy(out->location, sizeof(out->location), location.c_str());
    pr5_format_utc_basic(now_unix_sec, out->dtstamp_utc);
    return 0;
}

/* Escape one .ics text value (Ics.escape): \ -> \\, ; -> \;, , -> \,, newline -> \n. */
static std::string pr5_ics_escape(const char* s) {
    std::string out;
    size_t i;
    if (s == nullptr) return out;
    for (i = 0; s[i] != '\0'; i++) {
        char c = s[i];
        if (c == '\\') out += "\\\\";
        else if (c == ';') out += "\\;";
        else if (c == ',') out += "\\,";
        else if (c == '\r') {
            if (s[i + 1] == '\n') i++;
            out += "\\n";
        } else if (c == '\n') out += "\\n";
        else out += c;
    }
    return out;
}

/* Fold one content line to 75 octets (Ics.fold); continuation
 * lines start with a space. Never splits a UTF-8 sequence. */
static std::string pr5_ics_fold(const std::string& line) {
    std::string out, cur;
    size_t size = 0, i = 0;
    while (i < line.size()) {
        unsigned char c = (unsigned char)line[i];
        size_t ulen = 1;
        if ((c & 0xE0) == 0xC0) ulen = 2;
        else if ((c & 0xF0) == 0xE0) ulen = 3;
        else if ((c & 0xF8) == 0xF0) ulen = 4;
        if (i + ulen > line.size()) ulen = line.size() - i;
        if (size + ulen > 75) {
            out += cur;
            out += "\r\n";
            cur = " ";
            size = 1;
        }
        cur.append(line, i, ulen);
        size += ulen;
        i += ulen;
    }
    out += cur;
    return out;
}

int lp_ics_event_text(const LpIcsEvent* event, char* out,
                      size_t out_len) {
    std::vector<std::string> lines;
    std::string text, summary;
    size_t i;
    if (event == nullptr || out == nullptr || out_len == 0) return 1;
    if (event->uid[0] == '\0') return 1;
    lines.push_back("BEGIN:VCALENDAR");
    lines.push_back("VERSION:2.0");
    lines.push_back("PRODID:-//Linkpoint Viewer//Group notices//EN");
    lines.push_back("CALSCALE:GREGORIAN");
    lines.push_back("BEGIN:VEVENT");
    lines.push_back(std::string("UID:") + event->uid);
    lines.push_back(std::string("DTSTAMP:") + event->dtstamp_utc);
    lines.push_back(std::string("DTSTART:") + event->dtstart_utc);
    lines.push_back(std::string("DTEND:") + event->dtend_utc);
    summary = event->summary;
    if (summary.empty()) summary = "Second Life notice";
    lines.push_back(std::string("SUMMARY:") + pr5_ics_escape(summary.c_str()));
    if (event->description[0] != '\0')
        lines.push_back(std::string("DESCRIPTION:") + pr5_ics_escape(event->description));
    if (event->location[0] != '\0')
        lines.push_back(std::string("LOCATION:") + pr5_ics_escape(event->location));
    lines.push_back("BEGIN:VALARM");
    lines.push_back("ACTION:DISPLAY");
    lines.push_back("DESCRIPTION:Reminder");
    lines.push_back("TRIGGER:-PT15M");
    lines.push_back("END:VALARM");
    lines.push_back("END:VEVENT");
    lines.push_back("END:VCALENDAR");
    for (i = 0; i < lines.size(); i++) {
        text += pr5_ics_fold(lines[i]);
        text += "\r\n";
    }
    if (text.size() + 1 > out_len) return 1;
    std::memcpy(out, text.c_str(), text.size() + 1);
    return 0;
}

/* ---- PR #5 session verbs: LP_NOT_LINKED until the base exports
 * the ABI (same standing as every other session verb). */

LpStatus lp_group_start_session(const char* group_id) {
    (void)group_id;
    return LP_NOT_LINKED;
}

LpStatus lp_group_send_chat(const char* group_id, const char* text) {
    (void)group_id;
    (void)text;
    return LP_NOT_LINKED;
}

LpStatus lp_group_leave_session(const char* group_id) {
    (void)group_id;
    return LP_NOT_LINKED;
}

LpStatus lp_group_active_sessions_count(int32_t* out) {
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_group_active_session_at(int32_t index, char* out,
                                    size_t out_len) {
    (void)index;
    (void)out;
    (void)out_len;
    return LP_NOT_LINKED;
}

LpStatus lp_group_chat_count(const char* group_id, int32_t* out) {
    (void)group_id;
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_group_chat_entry_at(const char* group_id, int32_t index,
                                LpGroupChatEntry* out) {
    (void)group_id;
    (void)index;
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_group_request_names(const char** group_ids, size_t count) {
    (void)group_ids;
    (void)count;
    return LP_NOT_LINKED;
}

LpStatus lp_group_resolve_name(const char* group_id, char* out,
                               size_t out_len) {
    (void)group_id;
    (void)out;
    (void)out_len;
    return LP_NOT_LINKED;
}

LpStatus lp_notice_count(int32_t* out) {
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_notice_at(int32_t index, LpGroupNotice* out) {
    (void)index;
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_notice_accept_attachment(const char* notice_id) {
    (void)notice_id;
    return LP_NOT_LINKED;
}

LpStatus lp_notice_decline_attachment(const char* notice_id) {
    (void)notice_id;
    return LP_NOT_LINKED;
}

LpStatus lp_notice_request_list(const char* group_id) {
    (void)group_id;
    return LP_NOT_LINKED;
}

LpStatus lp_notice_request_detail(const char* notice_id) {
    (void)notice_id;
    return LP_NOT_LINKED;
}

LpStatus lp_notice_send(const char* group_id, const char* subject,
                        const char* body,
                        const char* attachment_item_id_or_null) {
    (void)group_id;
    (void)subject;
    (void)body;
    (void)attachment_item_id_or_null;
    return LP_NOT_LINKED;
}

LpStatus lp_notice_summary_count(const char* group_id, int32_t* out) {
    (void)group_id;
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_notice_summary_at(const char* group_id, int32_t index,
                              LpGroupNoticeSummary* out) {
    (void)group_id;
    (void)index;
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_group_set_accept_notices(const char* group_id,
                                     int32_t accept_notices,
                                     int32_t list_in_profile) {
    (void)group_id;
    (void)accept_notices;
    (void)list_in_profile;
    return LP_NOT_LINKED;
}

LpStatus lp_group_default_folder_for_asset_type(int32_t asset_type,
                                               char* out,
                                               size_t out_len) {
    (void)asset_type;
    (void)out;
    (void)out_len;
    return LP_NOT_LINKED;
}

LpStatus lp_group_is_protected_system_folder(const char* id,
                                             int32_t* out) {
    (void)id;
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_offer_count(int32_t* out) {
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_offer_at(int32_t index, LpPendingOffer* out) {
    (void)index;
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_offer_accept(const char* offer_id) {
    (void)offer_id;
    return LP_NOT_LINKED;
}

LpStatus lp_offer_decline(const char* offer_id) {
    (void)offer_id;
    return LP_NOT_LINKED;
}

/* ---- PR #15 AISv3 inventory mutations + item actions -------- */
/* PURE helpers are computed FOR REAL by this stub (transcribed
 * from the PR #15 diff — see include/linkpoint_base.h).
 * Session verbs return LP_NOT_LINKED until the base exports
 * the ABI. */

static std::string pr15_trim_end_slash(const std::string& s) {
    size_t end = s.size();
    while (end > 0 && s[end - 1] == '/') end--;
    return s.substr(0, end);
}

static bool pr15_copy_out(const std::string& value, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return false;
    if (value.size() + 1 > out_len) return false;
    std::memcpy(out, value.data(), value.size());
    out[value.size()] = '\0';
    return true;
}

static std::string pr15_lower_ascii(const std::string& s) {
    std::string r = s;
    for (char& c : r) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return r;
}

static std::string pr15_trim_ws(const std::string& s) {
    size_t b = 0, e = s.size();
    while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) b++;
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r' || s[e - 1] == '\n')) e--;
    return s.substr(b, e - b);
}

static bool pr15_contains_ci(const std::string& haystack, const std::string& needle) {
    if (needle.empty()) return true;
    return pr15_lower_ascii(haystack).find(pr15_lower_ascii(needle)) != std::string::npos;
}

static int pr15_find_folder(const LpInventoryFolder* folders, size_t count, const char* id) {
    if (folders == nullptr || id == nullptr) return -1;
    for (size_t i = 0; i < count; i++) {
        if (std::strcmp(folders[i].id, id) == 0) return static_cast<int>(i);
    }
    return -1;
}

int lp_http_method_kind(const char* method, LpHttpMethod* out) {
    if (out == nullptr) return 1;
    *out = LP_HTTP_METHOD_UNSUPPORTED;
    if (method == nullptr || method[0] == '\0') return 1;
    std::string m = pr15_lower_ascii(method);
    if (m == "get") *out = LP_HTTP_METHOD_GET;
    else if (m == "post") *out = LP_HTTP_METHOD_POST;
    else if (m == "put") *out = LP_HTTP_METHOD_PUT;
    else if (m == "delete") *out = LP_HTTP_METHOD_DELETE;
    else if (m == "patch") *out = LP_HTTP_METHOD_PATCH;
    else if (m == "move") *out = LP_HTTP_METHOD_MOVE;
    else if (m == "copy") *out = LP_HTTP_METHOD_COPY;
    else return 1;
    return 0;
}

int lp_http_method_needs_raw_socket(LpHttpMethod method) {
    /* JVM UrlConnectionHttp only: HttpURLConnection rejects
     * PATCH/MOVE/COPY with ProtocolException. The Linux
     * libcurl actual sends all seven verbs natively. */
    return (method == LP_HTTP_METHOD_PATCH || method == LP_HTTP_METHOD_MOVE ||
            method == LP_HTTP_METHOD_COPY) ? 1 : 0;
}

static int pr15_build_url(const char* base_url, const char* kind, const char* id,
                          const char* suffix, char* out, size_t out_len) {
    if (base_url == nullptr || kind == nullptr || id == nullptr || id[0] == '\0' ||
        out == nullptr || out_len == 0) return 1;
    std::string url = pr15_trim_end_slash(base_url) + "/" + kind + "/" + id;
    if (suffix != nullptr) url += suffix;
    return pr15_copy_out(url, out, out_len) ? 0 : 1;
}

int lp_ais_category_url(const char* base_url, const char* folder_id,
                        char* out, size_t out_len) {
    return pr15_build_url(base_url, "category", folder_id, nullptr, out, out_len);
}

int lp_ais_item_url(const char* base_url, const char* item_id,
                    char* out, size_t out_len) {
    return pr15_build_url(base_url, "item", item_id, nullptr, out, out_len);
}

int lp_ais_category_children_url(const char* base_url, const char* folder_id,
                                 char* out, size_t out_len) {
    return pr15_build_url(base_url, "category", folder_id, "/children", out, out_len);
}

int lp_ais_destination_url(const char* base_url, const char* target_folder_id,
                           char* out, size_t out_len) {
    return pr15_build_url(base_url, "category", target_folder_id, nullptr, out, out_len);
}

/* Read the string value after one "\"key\"" occurrence in a JSON
 * body starting the scan at `from`. Returns the value and sets
 * `next` past the closing quote; empty string when the key is
 * absent or its value is not a JSON string. */
static std::string pr15_json_value_after(const std::string& body, const std::string& key,
                                         size_t from, size_t* next) {
    std::string pat = "\"" + key + "\"";
    size_t k = body.find(pat, from);
    if (k == std::string::npos) return "";
    size_t p = k + pat.size();
    while (p < body.size() && (body[p] == ' ' || body[p] == '\t' || body[p] == '\r' || body[p] == '\n')) p++;
    if (p >= body.size() || body[p] != ':') return "";
    p++;
    while (p < body.size() && (body[p] == ' ' || body[p] == '\t' || body[p] == '\r' || body[p] == '\n')) p++;
    if (p >= body.size() || body[p] != '"') return "";
    p++;
    std::string val;
    while (p < body.size()) {
        if (body[p] == '\\' && p + 1 < body.size()) { val += body[p + 1]; p += 2; continue; }
        if (body[p] == '"') { if (next != nullptr) *next = p + 1; return val; }
        val += body[p];
        p++;
    }
    return "";
}

/* Read the <uuid>/<string> value after one "<key>KEY</key>" in an
 * LLSD-XML body. Empty string when absent. */
static std::string pr15_llsd_value_after(const std::string& xml, const std::string& key) {
    std::string pat = "<key>" + key + "</key>";
    size_t k = xml.find(pat);
    if (k == std::string::npos) return "";
    size_t p = k + pat.size();
    size_t tag = std::string::npos;
    std::string close;
    size_t u = xml.find("<uuid>", p);
    size_t s = xml.find("<string>", p);
    if (u != std::string::npos && (s == std::string::npos || u < s)) { tag = u + 6; close = "</uuid>"; }
    else if (s != std::string::npos) { tag = s + 8; close = "</string>"; }
    else return "";
    size_t e = xml.find(close, tag);
    if (e == std::string::npos) return "";
    return xml.substr(tag, e - tag);
}

int lp_ais_extract_id(const char* body, char* out, size_t out_len) {
    if (body == nullptr || out == nullptr || out_len == 0) return 1;
    std::string b = body;
    size_t start = b.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return 1;
    b = b.substr(start);
    if (!b.empty() && b[0] == '<') {
        /* LLSD-XML: keys category_id, item_id, folder_id, id. */
        static const char* kKeys[] = {"category_id", "item_id", "folder_id", "id"};
        for (const char* key : kKeys) {
            std::string v = pr15_llsd_value_after(b, key);
            if (!v.empty()) return pr15_copy_out(v, out, out_len) ? 0 : 1;
        }
        return 1;
    }
    /* JSON: trunk priority item_id, category_id, id (empty
     * strings skipped); asset_id is the map-form last resort.
     * Documented approximation: the scan is whole-body, so a
     * body with BOTH a top-level category_id and an _embedded
     * item_id diverges from the trunk (no trunk golden). */
    static const char* kKeys[] = {"item_id", "category_id", "id", "asset_id"};
    for (const char* key : kKeys) {
        size_t from = 0;
        while (true) {
            size_t next = 0;
            std::string v = pr15_json_value_after(b, key, from, &next);
            if (!v.empty()) return pr15_copy_out(v, out, out_len) ? 0 : 1;
            if (next == 0) break;
            from = next;
        }
    }
    return 1;
}

int lp_inventory_is_protected_default(int32_t type_default) {
    return type_default != -1 ? 1 : 0;
}

int lp_inventory_is_protected_folder(const char* root_id,
                                     const LpInventoryFolder* folders, size_t count,
                                     const char* folder_id) {
    if (root_id == nullptr || folder_id == nullptr) return 0;
    if (std::strcmp(folder_id, root_id) == 0) return 1;
    int idx = pr15_find_folder(folders, count, folder_id);
    if (idx < 0) return 0;
    return folders[idx].type_default != -1 ? 1 : 0;
}

int lp_inventory_trash_folder_id(const LpInventoryFolder* folders, size_t count,
                                 char out[37]) {
    if (folders == nullptr || out == nullptr) return 1;
    for (size_t i = 0; i < count; i++) {
        if (folders[i].type_default == LP_INVENTORY_FT_TRASH) {
            return pr15_copy_out(folders[i].id, out, 37) ? 0 : 1;
        }
    }
    return 1;
}

int lp_inventory_is_in_subtree(const LpInventoryFolder* folders, size_t count,
                               const char* folder_or_ancestor_id,
                               const char* ancestor_id) {
    if (folders == nullptr || folder_or_ancestor_id == nullptr || ancestor_id == nullptr) return 0;
    std::vector<std::string> visited;
    std::string cur = folder_or_ancestor_id;
    while (!cur.empty()) {
        if (std::find(visited.begin(), visited.end(), cur) != visited.end()) return 0;
        visited.push_back(cur);
        if (cur == ancestor_id) return 1;
        int idx = pr15_find_folder(folders, count, cur.c_str());
        if (idx < 0 || !folders[idx].has_parent) return 0;
        cur = folders[idx].parent_id;
    }
    return 0;
}

int lp_inventory_is_item_in_trash(const LpInventoryFolder* folders, size_t count,
                                  const LpInventoryItem* item) {
    if (folders == nullptr || item == nullptr) return 0;
    char trash[37];
    if (lp_inventory_trash_folder_id(folders, count, trash) != 0) return 0;
    return lp_inventory_is_in_subtree(folders, count, item->parent_id, trash);
}

int lp_inventory_is_folder_in_trash(const LpInventoryFolder* folders, size_t count,
                                    const char* folder_id) {
    if (folders == nullptr || folder_id == nullptr) return 0;
    char trash[37];
    if (lp_inventory_trash_folder_id(folders, count, trash) != 0) return 0;
    if (std::strcmp(folder_id, trash) == 0) return 0;
    return lp_inventory_is_in_subtree(folders, count, folder_id, trash);
}

int lp_inventory_subtree_folder_ids(const LpInventoryFolder* folders, size_t count,
                                    const char* folder_id,
                                    char (*out_ids)[37], size_t out_capacity,
                                    size_t* out_count) {
    if (folders == nullptr || folder_id == nullptr || out_count == nullptr) return 1;
    std::vector<std::string> seen;
    std::vector<std::string> queue;
    queue.push_back(folder_id);
    while (!queue.empty()) {
        std::string cur = queue.front();
        queue.erase(queue.begin());
        if (std::find(seen.begin(), seen.end(), cur) != seen.end()) continue;
        seen.push_back(cur);
        for (size_t i = 0; i < count; i++) {
            if (folders[i].has_parent && std::strcmp(folders[i].parent_id, cur.c_str()) == 0 &&
                std::find(seen.begin(), seen.end(), std::string(folders[i].id)) == seen.end()) {
                queue.push_back(folders[i].id);
            }
        }
    }
    *out_count = seen.size();
    if (out_ids == nullptr) return 0;
    size_t n = seen.size() < out_capacity ? seen.size() : out_capacity;
    for (size_t i = 0; i < n; i++) {
        if (!pr15_copy_out(seen[i], out_ids[i], 37)) return 1;
    }
    return 0;
}

int lp_inventory_folder_breadcrumb(const LpInventoryFolder* folders, size_t count,
                                   const char* root_id, const char* folder_id,
                                   char* out, size_t out_len) {
    if (folders == nullptr || root_id == nullptr || folder_id == nullptr ||
        out == nullptr || out_len == 0) return 1;
    std::vector<std::string> segments;
    std::vector<std::string> visited;
    std::string cur = folder_id;
    while (!cur.empty()) {
        if (std::find(visited.begin(), visited.end(), cur) != visited.end()) break;
        visited.push_back(cur);
        int idx = pr15_find_folder(folders, count, cur.c_str());
        if (idx < 0) break;
        std::string name = folders[idx].name;
        if (pr15_trim_ws(name).empty()) name = "Folder";
        segments.push_back(name);
        if (cur == root_id) break;
        if (!folders[idx].has_parent) break;
        cur = folders[idx].parent_id;
    }
    if (segments.empty()) return pr15_copy_out("\xE2\x80\x94", out, out_len) ? 0 : 1;
    std::string joined;
    for (size_t i = segments.size(); i-- > 0;) {
        if (!joined.empty()) joined += " / ";
        joined += segments[i];
    }
    return pr15_copy_out(joined, out, out_len) ? 0 : 1;
}

int lp_inventory_navigation_path_to(const LpInventoryFolder* folders, size_t count,
                                    const char* root_id, const char* folder_id,
                                    char (*out_ids)[37], size_t out_capacity,
                                    size_t* out_count) {
    if (folders == nullptr || root_id == nullptr || folder_id == nullptr || out_count == nullptr) return 1;
    std::vector<std::string> chain;
    if (std::strcmp(folder_id, root_id) != 0) {
        std::vector<std::string> visited;
        std::string cur = folder_id;
        while (!cur.empty() && cur != root_id) {
            if (std::find(visited.begin(), visited.end(), cur) != visited.end()) break;
            visited.push_back(cur);
            int idx = pr15_find_folder(folders, count, cur.c_str());
            if (idx < 0) break;
            chain.push_back(folders[idx].id);
            if (!folders[idx].has_parent) break;
            cur = folders[idx].parent_id;
        }
        std::reverse(chain.begin(), chain.end());
    }
    *out_count = chain.size();
    if (out_ids == nullptr) return 0;
    size_t n = chain.size() < out_capacity ? chain.size() : out_capacity;
    for (size_t i = 0; i < n; i++) {
        if (!pr15_copy_out(chain[i], out_ids[i], 37)) return 1;
    }
    return 0;
}

static int pr15_sort_by_name(const LpInventoryFolder* folders,
                             std::vector<int>& idx) {
    std::sort(idx.begin(), idx.end(), [&](int a, int b) {
        return pr15_lower_ascii(folders[a].name) < pr15_lower_ascii(folders[b].name);
    });
    return 0;
}

int lp_inventory_children(const LpInventoryFolder* folders, size_t count,
                          const char* folder_id,
                          char (*out_ids)[37], size_t out_capacity,
                          size_t* out_count) {
    if (folders == nullptr || folder_id == nullptr || out_count == nullptr) return 1;
    std::vector<int> idx;
    for (size_t i = 0; i < count; i++) {
        if (folders[i].has_parent && std::strcmp(folders[i].parent_id, folder_id) == 0) {
            idx.push_back(static_cast<int>(i));
        }
    }
    pr15_sort_by_name(folders, idx);
    *out_count = idx.size();
    if (out_ids == nullptr) return 0;
    size_t n = idx.size() < out_capacity ? idx.size() : out_capacity;
    for (size_t i = 0; i < n; i++) {
        if (!pr15_copy_out(folders[idx[i]].id, out_ids[i], 37)) return 1;
    }
    return 0;
}

int lp_inventory_search_folders(const LpInventoryFolder* folders, size_t count,
                                const char* root_id, const char* query,
                                char (*out_ids)[37], size_t out_capacity,
                                size_t* out_count) {
    if (folders == nullptr || root_id == nullptr || query == nullptr || out_count == nullptr) return 1;
    std::string q = pr15_trim_ws(query);
    *out_count = 0;
    if (q.empty()) return 0;
    std::vector<int> idx;
    for (size_t i = 0; i < count; i++) {
        if (std::strcmp(folders[i].id, root_id) == 0) continue;
        if (pr15_contains_ci(folders[i].name, q)) idx.push_back(static_cast<int>(i));
    }
    pr15_sort_by_name(folders, idx);
    *out_count = idx.size();
    if (out_ids == nullptr) return 0;
    size_t n = idx.size() < out_capacity ? idx.size() : out_capacity;
    for (size_t i = 0; i < n; i++) {
        if (!pr15_copy_out(folders[idx[i]].id, out_ids[i], 37)) return 1;
    }
    return 0;
}

int lp_inventory_search_items(const LpInventoryItem* items, size_t count,
                              const char* query,
                              char (*out_ids)[37], size_t out_capacity,
                              size_t* out_count) {
    if (items == nullptr || query == nullptr || out_count == nullptr) return 1;
    std::string q = pr15_trim_ws(query);
    *out_count = 0;
    if (q.empty()) return 0;
    std::vector<int> idx;
    std::vector<std::string> seen;
    for (size_t i = 0; i < count; i++) {
        if (std::find(seen.begin(), seen.end(), std::string(items[i].id)) != seen.end()) continue;
        if (pr15_contains_ci(items[i].name, q) || pr15_contains_ci(items[i].description, q)) {
            seen.push_back(items[i].id);
            idx.push_back(static_cast<int>(i));
        }
    }
    std::sort(idx.begin(), idx.end(), [&](int a, int b) {
        return pr15_lower_ascii(items[a].name) < pr15_lower_ascii(items[b].name);
    });
    *out_count = idx.size();
    if (out_ids == nullptr) return 0;
    size_t n = idx.size() < out_capacity ? idx.size() : out_capacity;
    for (size_t i = 0; i < n; i++) {
        if (!pr15_copy_out(items[idx[i]].id, out_ids[i], 37)) return 1;
    }
    return 0;
}

int lp_inventory_items_in_folder(const LpInventoryItem* items, size_t count,
                                 const char* folder_id,
                                 char (*out_ids)[37], size_t out_capacity,
                                 size_t* out_count) {
    if (items == nullptr || folder_id == nullptr || out_count == nullptr) return 1;
    std::vector<int> idx;
    for (size_t i = 0; i < count; i++) {
        if (std::strcmp(items[i].parent_id, folder_id) == 0) idx.push_back(static_cast<int>(i));
    }
    *out_count = idx.size();
    if (out_ids == nullptr) return 0;
    size_t n = idx.size() < out_capacity ? idx.size() : out_capacity;
    for (size_t i = 0; i < n; i++) {
        if (!pr15_copy_out(items[idx[i]].id, out_ids[i], 37)) return 1;
    }
    return 0;
}

int lp_inventory_eligible_move_targets(const LpInventoryFolder* folders, size_t count,
                                       const char* root_id,
                                       const char* moving_folder_id,
                                       char (*out_ids)[37], size_t out_capacity,
                                       size_t* out_count) {
    if (folders == nullptr || root_id == nullptr || out_count == nullptr) return 1;
    char trash[37];
    bool has_trash = lp_inventory_trash_folder_id(folders, count, trash) == 0;
    std::vector<int> idx;
    for (size_t i = 0; i < count; i++) {
        if (has_trash && lp_inventory_is_in_subtree(folders, count, folders[i].id, trash)) continue;
        if (moving_folder_id != nullptr && moving_folder_id[0] != '\0' &&
            lp_inventory_is_in_subtree(folders, count, folders[i].id, moving_folder_id)) continue;
        idx.push_back(static_cast<int>(i));
    }
    std::sort(idx.begin(), idx.end(), [&](int a, int b) {
        bool a_root = std::strcmp(folders[a].id, root_id) == 0;
        bool b_root = std::strcmp(folders[b].id, root_id) == 0;
        if (a_root != b_root) return a_root;
        char ba[512], bb[512];
        lp_inventory_folder_breadcrumb(folders, count, root_id, folders[a].id, ba, sizeof(ba));
        lp_inventory_folder_breadcrumb(folders, count, root_id, folders[b].id, bb, sizeof(bb));
        return pr15_lower_ascii(ba) < pr15_lower_ascii(bb);
    });
    *out_count = idx.size();
    if (out_ids == nullptr) return 0;
    size_t n = idx.size() < out_capacity ? idx.size() : out_capacity;
    for (size_t i = 0; i < n; i++) {
        if (!pr15_copy_out(folders[idx[i]].id, out_ids[i], 37)) return 1;
    }
    return 0;
}

int lp_inventory_primary_tap_decision(int32_t asset_type,
                                      LpInventoryPrimaryTap* out) {
    if (out == nullptr) return 1;
    if (asset_type == LP_INVENTORY_ASSET_LANDMARK) {
        *out = LP_INVENTORY_TAP_LANDMARK_TELEPORT_CONFIRM;
    } else if (asset_type == LP_INVENTORY_ASSET_NOTECARD) {
        *out = LP_INVENTORY_TAP_NOTECARD_READER;
    } else {
        *out = LP_INVENTORY_TAP_ACTION_SHEET;
    }
    return 0;
}

int lp_inventory_asset_type_label(int32_t asset_type, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    std::string label;
    switch (asset_type) {
        case 0: label = "Texture"; break;
        case 1: label = "Sound"; break;
        case 2: label = "Calling card"; break;
        case LP_INVENTORY_ASSET_LANDMARK: label = "Landmark"; break;
        case LP_INVENTORY_ASSET_CLOTHING: label = "Clothing"; break;
        case LP_INVENTORY_ASSET_OBJECT: label = "Object"; break;
        case LP_INVENTORY_ASSET_NOTECARD: label = "Notecard"; break;
        case 10: label = "Script"; break;
        case LP_INVENTORY_ASSET_BODY_PART: label = "Body part"; break;
        case 20: label = "Animation"; break;
        case LP_INVENTORY_ASSET_GESTURE: label = "Gesture"; break;
        case 49: label = "Mesh"; break;
        case 56: label = "Settings"; break;
        default: {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "Item (%d)", static_cast<int>(asset_type));
            label = buf;
            break;
        }
    }
    return pr15_copy_out(label, out, out_len) ? 0 : 1;
}

static void pr15_fill_caps(LpInventoryActionCapabilities* out,
                           int prot, int trash_root, int subfolder, int rename,
                           int move, int to_trash, int perm, int empty_trash) {
    out->is_protected_system_folder = prot;
    out->is_trash_root_folder = trash_root;
    out->can_create_subfolder = subfolder;
    out->can_rename = rename;
    out->can_move = move;
    out->can_move_to_trash = to_trash;
    out->can_delete_permanently_with_confirm = perm;
    out->can_empty_trash_with_confirm = empty_trash;
}

int lp_inventory_capabilities_for_folder(const LpInventoryFolder* folders, size_t count,
                                         const char* root_id,
                                         const LpInventoryFolder* folder,
                                         LpInventoryActionCapabilities* out) {
    if (folders == nullptr || root_id == nullptr || folder == nullptr || out == nullptr) return 1;
    char trash[37];
    bool has_trash = lp_inventory_trash_folder_id(folders, count, trash) == 0;
    int prot = lp_inventory_is_protected_folder(root_id, folders, count, folder->id);
    int is_trash_root = (folder->type_default == LP_INVENTORY_FT_TRASH) ||
                        (has_trash && std::strcmp(folder->id, trash) == 0);
    int in_trash = lp_inventory_is_folder_in_trash(folders, count, folder->id);
    pr15_fill_caps(out,
        prot,
        is_trash_root ? 1 : 0,
        is_trash_root ? 0 : 1,
        prot ? 0 : 1,
        prot ? 0 : 1,
        (!prot && has_trash && !in_trash && !is_trash_root) ? 1 : 0,
        (!prot && (in_trash || !has_trash)) ? 1 : 0,
        is_trash_root ? 1 : 0);
    return 0;
}

int lp_inventory_capabilities_for_item(const LpInventoryFolder* folders, size_t count,
                                       const char* root_id,
                                       const LpInventoryItem* item,
                                       LpInventoryActionCapabilities* out) {
    if (folders == nullptr || root_id == nullptr || item == nullptr || out == nullptr) return 1;
    (void)root_id;
    char trash[37];
    bool has_trash = lp_inventory_trash_folder_id(folders, count, trash) == 0;
    int in_trash = lp_inventory_is_item_in_trash(folders, count, item);
    int parent_in_trash = (has_trash &&
        lp_inventory_is_in_subtree(folders, count, item->parent_id, trash)) ? 1 : 0;
    pr15_fill_caps(out,
        0, /* items are never protected system folders */
        0,
        (!has_trash || !parent_in_trash) ? 1 : 0,
        1, /* items can always be renamed */
        1, /* items can always be moved */
        (has_trash && !in_trash) ? 1 : 0,
        (in_trash || !has_trash) ? 1 : 0,
        0);
    return 0;
}

int lp_inventory_visible_is_global_search(const char* query, int* out) {
    if (query == nullptr || out == nullptr) return 1;
    *out = pr15_trim_ws(query).empty() ? 0 : 1;
    return 0;
}

int lp_inventory_clean_name(const char* raw, int is_create,
                            char* out, size_t out_len) {
    if (raw == nullptr || out == nullptr || out_len == 0) return 1;
    std::string clean = pr15_trim_ws(raw);
    if (clean.empty()) {
        if (!is_create) return 1;
        clean = "New Folder";
    }
    if (clean.size() > LP_INVENTORY_NAME_MAX) clean = clean.substr(0, LP_INVENTORY_NAME_MAX);
    return pr15_copy_out(clean, out, out_len) ? 0 : 1;
}

/* ---- PR #15: notecard parsing (byte-exact) ------------------- */

static void pr15_decode_clean_utf8(const uint8_t* bytes, size_t offset, size_t length,
                                   std::string& out) {
    if (length == 0) { out.clear(); return; }
    size_t actual = length;
    while (actual > 0 && bytes[offset + actual - 1] == 0) actual--;
    out.assign(reinterpret_cast<const char*>(bytes + offset), actual);
    /* CRLF -> LF, exactly like the trunk's replace("\r\n", "\n"). */
    std::string fixed;
    for (size_t i = 0; i < out.size(); i++) {
        if (out[i] == '\r' && i + 1 < out.size() && out[i + 1] == '\n') continue;
        fixed += out[i];
    }
    out = fixed;
}

static size_t pr15_skip_bom(const uint8_t* bytes, size_t len) {
    if (len >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF) return 3;
    return 0;
}

static bool pr15_starts_with_at(const uint8_t* bytes, size_t offset, const char* prefix,
                                size_t limit) {
    size_t plen = std::strlen(prefix);
    if (offset + plen > limit) return false;
    return std::memcmp(bytes + offset, prefix, plen) == 0;
}

int lp_notecard_extract_body_text(const uint8_t* bytes, size_t len,
                                  char* out, size_t out_len) {
    if (bytes == nullptr || len == 0 || out == nullptr || out_len == 0) {
        if (bytes != nullptr && len == 0 && out != nullptr && out_len > 0) {
            out[0] = '\0';
            return 0;
        }
        return 1;
    }
    static const char* kHeader = "Linden text version ";
    static const char* kMarker = "Text length ";
    size_t start = pr15_skip_bom(bytes, len);
    size_t hs = start;
    while (hs < len && (bytes[hs] == ' ' || bytes[hs] == '\t')) hs++;
    std::string body;
    if (!pr15_starts_with_at(bytes, hs, kHeader, len)) {
        pr15_decode_clean_utf8(bytes, start, len - start, body);
        return pr15_copy_out(body, out, out_len) ? 0 : 1;
    }
    size_t cursor = start;
    int brace_depth = 0;
    while (cursor < len) {
        size_t line_end = len;
        for (size_t i = cursor; i < len; i++) {
            if (bytes[i] == '\n') { line_end = i; break; }
        }
        size_t content_end = line_end;
        if (line_end < len && line_end > cursor && bytes[line_end - 1] == '\r') content_end = line_end - 1;
        size_t trimmed = cursor;
        while (trimmed < content_end && (bytes[trimmed] == ' ' || bytes[trimmed] == '\t')) trimmed++;
        if (brace_depth <= 1 && pr15_starts_with_at(bytes, trimmed, kMarker, content_end)) {
            size_t num_start = trimmed + std::strlen(kMarker);
            std::string num(reinterpret_cast<const char*>(bytes + num_start), content_end - num_start);
            num = pr15_trim_ws(num);
            char* endp = nullptr;
            long byte_len = std::strtol(num.c_str(), &endp, 10);
            if (endp != nullptr && *endp == '\0' && line_end < len) {
                size_t body_start = line_end + 1;
                size_t safe = 0;
                if (byte_len > 0 && body_start < len) {
                    safe = static_cast<size_t>(byte_len);
                    if (safe > len - body_start) safe = len - body_start;
                }
                pr15_decode_clean_utf8(bytes, body_start, safe, body);
                return pr15_copy_out(body, out, out_len) ? 0 : 1;
            }
        }
        for (size_t i = trimmed; i < content_end; i++) {
            if (bytes[i] == '{') brace_depth++;
            else if (bytes[i] == '}' && brace_depth > 0) brace_depth--;
        }
        if (line_end >= len) break;
        cursor = line_end + 1;
    }
    pr15_decode_clean_utf8(bytes, start, len - start, body);
    return pr15_copy_out(body, out, out_len) ? 0 : 1;
}

int lp_notecard_encode_linden(const char* body_text, size_t body_len,
                              char* out, size_t out_len) {
    if (body_text == nullptr || out == nullptr || out_len == 0) return 1;
    std::string header = "Linden text version 2\n{\nLLEmbeddedItems version 1\n{\ncount 0\n}\nText length " +
                         std::to_string(body_len) + "\n";
    std::string payload = header +
                          std::string(body_text, body_len) + "\n}\n";
    return pr15_copy_out(payload, out, out_len) ? 0 : 1;
}

/* ---- PR #15: session verbs (LP_NOT_LINKED until export) ------ */

LpStatus lp_inventory_create_folder(const char* parent_id, const char* name,
                                    char out_new_id[37]) {
    (void)parent_id; (void)name; (void)out_new_id;
    return LP_NOT_LINKED;
}

LpStatus lp_inventory_rename_folder(const char* folder_id, const char* new_name) {
    (void)folder_id; (void)new_name;
    return LP_NOT_LINKED;
}

LpStatus lp_inventory_move_folder(const char* folder_id, const char* new_parent_id) {
    (void)folder_id; (void)new_parent_id;
    return LP_NOT_LINKED;
}

LpStatus lp_inventory_trash_folder(const char* folder_id) {
    (void)folder_id;
    return LP_NOT_LINKED;
}

LpStatus lp_inventory_remove_folder(const char* folder_id) {
    (void)folder_id;
    return LP_NOT_LINKED;
}

LpStatus lp_inventory_rename_item(const char* item_id, const char* new_name) {
    (void)item_id; (void)new_name;
    return LP_NOT_LINKED;
}

LpStatus lp_inventory_move_item(const char* item_id, const char* target_folder_id,
                                const char* new_name) {
    (void)item_id; (void)target_folder_id; (void)new_name;
    return LP_NOT_LINKED;
}

LpStatus lp_inventory_trash_item(const char* item_id) {
    (void)item_id;
    return LP_NOT_LINKED;
}

LpStatus lp_inventory_remove_item(const char* item_id) {
    (void)item_id;
    return LP_NOT_LINKED;
}

LpStatus lp_inventory_purge_folder(const char* folder_id) {
    (void)folder_id;
    return LP_NOT_LINKED;
}

LpStatus lp_inventory_fetch_notecard_text(const char* item_id, const char* asset_id,
                                          char* out, size_t out_len) {
    (void)item_id; (void)asset_id; (void)out; (void)out_len;
    return LP_NOT_LINKED;
}
/* ---- Killer Frost water prims (mirror cycle 85, Android 0fb524a8 / d24b2cb3) ---- */
/* The pure helpers are computed here for real, no base state — the same
 * standing as lp_light_fade_visibility and the mesh-LOD resolver: the
 * marker test, the surface-face test, the clarity/fog-density formulas,
 * the untortured-box and yaw-only tests, the description parser, the
 * face-0 reads, the DEFAULT_WATER filler, and the description-over-EEP
 * resolution are pinned contract math that pass against the stub by
 * design. lp_water_prim_plan_for and the tracker verbs fail honestly
 * (plan_for returns LP_NOT_LINKED, create returns NULL, note/is_marked/
 * marked_count return -1): the mesh, the SimObject, and the live EEP
 * Water all live in the base. A caller that mistakes the stub's pure
 * numbers for a live water prim is still wrong about every prim: no
 * plan ever reaches the renderer through this surface. */

namespace {

bool wp_is_space(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}

/* Strict float parse: Kotlin's toFloatOrNull, minus the forms C's
 * strtof would wrongly accept (hex floats like "0x10", "nan",
 * "inf"). Accepts [+-]?digits[.digits?][eE[+-]?digits] or
 * [+-]?.digits[eE...]; rejects everything else, including an
 * empty string and a trailing-junk string. NaN/inf can never
 * match the grammar, so no finite check is needed afterwards. */
bool wp_parse_float(const char* s, size_t len, float* out) {
    if (s == nullptr || len == 0 || out == nullptr) return false;
    size_t i = 0;
    if (s[i] == '+' || s[i] == '-') {
        i++;
        if (i >= len) return false;
    }
    bool digits = false;
    while (i < len && s[i] >= '0' && s[i] <= '9') { i++; digits = true; }
    if (i < len && s[i] == '.') {
        i++;
        while (i < len && s[i] >= '0' && s[i] <= '9') { i++; digits = true; }
    }
    if (!digits) return false;
    if (i < len && (s[i] == 'e' || s[i] == 'E')) {
        i++;
        if (i < len && (s[i] == '+' || s[i] == '-')) i++;
        bool exp_digits = false;
        while (i < len && s[i] >= '0' && s[i] <= '9') { i++; exp_digits = true; }
        if (!exp_digits) return false;
    }
    if (i != len) return false;
    char buf[64];
    if (len >= sizeof(buf)) return false;
    std::memcpy(buf, s, len);
    buf[len] = '\0';
    char* end = nullptr;
    float v = std::strtof(buf, &end);
    if (end == nullptr || *end != '\0' || !std::isfinite(v)) return false;
    *out = v;
    return true;
}

bool wp_parse_vec(const char* s, size_t len, float* out, int n) {
    /* Exactly n comma-separated strict floats, no spaces (the
     * trunk's parseVec2/parseVec3 split on "," and fail the
     * whole vector when any part fails). */
    int part = 0;
    size_t start = 0;
    for (size_t i = 0; i <= len; i++) {
        if (i == len || s[i] == ',') {
            if (part >= n) return false;
            if (!wp_parse_float(s + start, i - start, &out[part])) return false;
            part++;
            start = i + 1;
        }
    }
    return part == n;
}

float wp_clamp(float v, float lo, float hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

bool wp_parse_uuid(const char* s, size_t len, char out[37]) {
    /* 8-4-4-4-12 hex; a zero UUID is rejected (the trunk's
     * parseUuid returns null for it, like a bad value). */
    if (s == nullptr || len != 36 || out == nullptr) return false;
    static const int dashes[4] = {8, 13, 18, 23};
    bool all_zero = true;
    for (size_t i = 0; i < 36; i++) {
        bool is_dash = false;
        for (int d : dashes) if ((int)i == d) is_dash = true;
        if (is_dash) {
            if (s[i] != '-') return false;
        } else {
            char c = s[i];
            bool hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
                       (c >= 'A' && c <= 'F');
            if (!hex) return false;
            if (c != '0') all_zero = false;
        }
    }
    if (all_zero) return false;
    std::memcpy(out, s, 36);
    out[36] = '\0';
    return true;
}

void wp_settings_default(LpWaterPrimSettings* s) {
    std::memset(s, 0, sizeof(*s));
    s->is_displacer = 0;
    s->displacer_cut = LP_WATER_PRIM_CUT_BOTH;
    s->refraction_mode = LP_WATER_PRIM_REFRACTION_NONE;
}

} // namespace

int lp_water_prim_is_marker(const char* hover_text) {
    if (hover_text == nullptr) return 0;
    /* Kotlin trim: strip chars <= ' ' from both ends. */
    const char* b = hover_text;
    while (*b != '\0' && (unsigned char)*b <= ' ') b++;
    const char* e = hover_text + std::strlen(hover_text);
    while (e > b && (unsigned char)e[-1] <= ' ') e--;
    /* Exactly one U+2800: the 3 UTF-8 bytes E2 80 80. */
    return (e - b == 3 && (unsigned char)b[0] == 0xE2 &&
            (unsigned char)b[1] == 0x80 && (unsigned char)b[2] == 0x80) ? 1 : 0;
}

int lp_water_prim_is_surface_face(float scaled_normal_z) {
    return scaled_normal_z > LP_WATER_PRIM_SURFACE_Z_THRESHOLD ? 1 : 0;
}

float lp_water_prim_clarity_from_face_alpha(float alpha) {
    float a = wp_clamp(alpha, 0.0f, 1.0f);
    float c = (25.0f - 25.0f * a) / 2.0f;
    return c < LP_WATER_PRIM_MIN_CLARITY ? LP_WATER_PRIM_MIN_CLARITY : c;
}

float lp_water_prim_fog_density_from_clarity(float clarity) {
    float c = clarity < LP_WATER_PRIM_MIN_CLARITY ? LP_WATER_PRIM_MIN_CLARITY : clarity;
    return (float)(-1.0 / ((double)c * std::log(0.98)));
}

int lp_water_prim_is_untortured_box(const LpPrimParams* params) {
    if (params == nullptr) return 0;
    return params->path_curve == 0x10 && params->profile_curve == 1 &&
           params->path_begin == 0.0f && params->path_end == 1.0f &&
           params->path_scale_x == 1.0f && params->path_scale_y == 1.0f &&
           params->shear_x == 0.0f && params->shear_y == 0.0f &&
           params->twist == 0.0f && params->twist_begin == 0.0f &&
           params->radius_offset == 0.0f &&
           params->taper_x == 0.0f && params->taper_y == 0.0f &&
           params->revolutions == 1.0f && params->skew == 0.0f &&
           params->profile_begin == 0.0f && params->profile_end == 1.0f &&
           params->profile_hollow == 0.0f ? 1 : 0;
}

int lp_water_prim_is_yaw_only(const float quat[4]) {
    if (quat == nullptr) return 0;
    return std::fabs(quat[0]) < LP_WATER_PRIM_YAW_EPS &&
           std::fabs(quat[1]) < LP_WATER_PRIM_YAW_EPS ? 1 : 0;
}

LpStatus lp_water_prim_parse_description(const char* description,
                                        LpWaterPrimSettings* out) {
    if (description == nullptr || out == nullptr) return LP_INVALID_ARGUMENT;
    wp_settings_default(out);
    /* Tokens: split on ASCII whitespace (the trunk splits on
     * Regex("\\s+")); empty tokens never occur after the split. */
    const char* p = description;
    while (*p != '\0') {
        while (*p != '\0' && wp_is_space(*p)) p++;
        if (*p == '\0') break;
        const char* tok = p;
        while (*p != '\0' && !wp_is_space(*p)) p++;
        size_t len = (size_t)(p - tok);
        if (len == 0) continue;
        if (len == 1 && tok[0] == 'd') {
            out->is_displacer = 1;
            continue;
        }
        char key = tok[0];
        const char* value = tok + 1;
        size_t vlen = len - 1;
        if (vlen == 0) continue;
        float f = 0.0f;
        float v2[2];
        float v3[3];
        char uuid[37];
        switch (key) {
            case 'x':
                if (vlen == 1 && value[0] == 'r') out->displacer_cut = LP_WATER_PRIM_CUT_REGION;
                else if (vlen == 1 && value[0] == 'p') out->displacer_cut = LP_WATER_PRIM_CUT_PRIMS;
                else if (vlen == 2 && value[0] == 'r' && value[1] == 'p') out->displacer_cut = LP_WATER_PRIM_CUT_BOTH;
                else if (vlen == 1 && value[0] == '0') out->displacer_cut = LP_WATER_PRIM_CUT_NONE;
                break; /* Anything else: bad value, ignored. */
            case 'k':
                if (wp_parse_float(value, vlen, &f)) {
                    out->wake_strength = wp_clamp(f, 0.0f, 10.0f);
                    out->has_wake_strength = 1;
                }
                break;
            case 'u':
                if (wp_parse_float(value, vlen, &f)) {
                    out->underwater_fog_modifier = wp_clamp(f, 0.0f, 20.0f);
                    out->has_underwater_fog_modifier = 1;
                }
                break;
            case 'n':
                if (wp_parse_vec(value, vlen, v3, 3)) {
                    for (int i = 0; i < 3; i++) out->wavelet_normal_scale[i] = wp_clamp(v3[i], 0.0f, 10.0f);
                    out->has_wavelet_normal_scale = 1;
                }
                break;
            case 'w':
                if (wp_parse_vec(value, vlen, v2, 2)) {
                    for (int i = 0; i < 2; i++) out->large_wave_direction[i] = wp_clamp(v2[i], -20.0f, 20.0f);
                    out->has_large_wave_direction = 1;
                }
                break;
            case 'v':
                if (wp_parse_vec(value, vlen, v2, 2)) {
                    for (int i = 0; i < 2; i++) out->small_wave_direction[i] = wp_clamp(v2[i], -20.0f, 20.0f);
                    out->has_small_wave_direction = 1;
                }
                break;
            case 'r':
                if (wp_parse_vec(value, vlen, v2, 2)) {
                    for (int i = 0; i < 2; i++) out->fresnel[i] = wp_clamp(v2[i], 0.0f, 1.0f);
                    out->has_fresnel = 1;
                }
                break;
            case 'a':
                if (wp_parse_float(value, vlen, &f)) {
                    out->refraction_above = wp_clamp(f, 0.0f, 3.0f);
                    out->has_refraction_above = 1;
                }
                break;
            case 'b':
                if (wp_parse_float(value, vlen, &f)) {
                    out->refraction_below = wp_clamp(f, 0.0f, 3.0f);
                    out->has_refraction_below = 1;
                }
                break;
            case 'l':
                if (wp_parse_float(value, vlen, &f)) {
                    out->blur_multiplier = wp_clamp(f, -0.5f, 0.5f);
                    out->has_blur_multiplier = 1;
                }
                break;
            case 'm':
                if (wp_parse_uuid(value, vlen, uuid)) {
                    std::memcpy(out->normal_map_id, uuid, 37);
                    out->has_normal_map_id = 1;
                }
                break;
            case 'R':
                if (vlen == 1 && value[0] == 'i') out->refraction_mode = LP_WATER_PRIM_REFRACTION_IOR;
                else if (vlen == 1 && value[0] == 's') out->refraction_mode = LP_WATER_PRIM_REFRACTION_SIMPLE;
                break;
            case 'D':
                if (wp_parse_float(value, vlen, &f)) {
                    out->refraction_depth = wp_clamp(f, 0.1f, 50.0f);
                    out->has_refraction_depth = 1;
                }
                break;
            case 'P':
                if (wp_parse_float(value, vlen, &f)) {
                    out->dispersion = wp_clamp(f, 0.0f, 1.0f);
                    out->has_dispersion = 1;
                }
                break;
            case 'W':
                if (wp_parse_float(value, vlen, &f)) {
                    out->wind_speed = wp_clamp(f, 0.1f, 50.0f);
                    out->has_wind_speed = 1;
                }
                break;
            case 'O':
                if (wp_parse_float(value, vlen, &f)) {
                    float m = std::fmod(f, 360.0f);
                    out->wind_rotation = std::fmod(m + 360.0f, 360.0f);
                    out->has_wind_rotation = 1;
                }
                break;
            case 'T':
                if (wp_parse_float(value, vlen, &f)) {
                    out->turbulence = wp_clamp(f, 0.0f, 1.0f);
                    out->has_turbulence = 1;
                }
                break;
            case 'S':
                if (wp_parse_float(value, vlen, &f)) {
                    out->time_scale = wp_clamp(f, 0.0f, 4.0f);
                    out->has_time_scale = 1;
                }
                break;
            case 'C':
                if (wp_parse_float(value, vlen, &f)) {
                    out->caustics = wp_clamp(f, 0.0f, 10.0f);
                    out->has_caustics = 1;
                }
                break;
            case 'V':
                if (vlen == 1 && (value[0] == '0' || value[0] == '1')) {
                    out->volumetric_lighting = value[0] == '1' ? 1 : 0;
                    out->has_volumetric_lighting = 1;
                }
                break;
            case 'Y':
                if (vlen == 1 && (value[0] == '0' || value[0] == '1')) {
                    out->dynamic_waves = value[0] == '1' ? 1 : 0;
                    out->has_dynamic_waves = 1;
                }
                break;
            case 'U':
                if (vlen == 1 && (value[0] == '0' || value[0] == '1')) {
                    out->underwater_effect = value[0] == '1' ? 1 : 0;
                    out->has_underwater_effect = 1;
                }
                break;
            default:
                /* Unknown keys (including the removed c/f/t/q) are ignored. */
                break;
        }
    }
    return LP_OK;
}

LpStatus lp_water_prim_default_settings(LpWaterPrimSettings* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    wp_settings_default(out);
    return LP_OK;
}

LpStatus lp_water_prim_default_prim_params(LpPrimParams* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    std::memset(out, 0, sizeof(*out));
    out->path_curve = 0x10;
    out->profile_curve = 1;
    out->path_end = 1.0f;
    out->path_scale_x = 1.0f;
    out->path_scale_y = 1.0f;
    out->revolutions = 1.0f;
    out->profile_end = 1.0f;
    return LP_OK;
}

LpStatus lp_water_prim_default_eep_water(LpWaterPrimEepWater* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    std::memset(out, 0, sizeof(*out));
    out->fog_mod = 0.25;
    out->fresnel_scale = 0.3999;
    out->fresnel_offset = 0.5;
    out->scale_above = 0.0299;
    out->scale_below = 0.2;
    out->blur_multiplier = 0.04;
    out->normal_scale[0] = 1.75f;
    out->normal_scale[1] = 1.75f;
    out->normal_scale[2] = 1.75f;
    out->wave1_direction[0] = 1.04999f;
    out->wave1_direction[1] = -0.42f;
    out->wave2_direction[0] = 1.10999f;
    out->wave2_direction[1] = -1.16f;
    std::memcpy(out->normal_map_id, LP_WATER_PRIM_DEFAULT_NORMAL_MAP_ID, 37);
    return LP_OK;
}

LpStatus lp_water_prim_face_zero_rgb(const float face0_rgba[4],
                                     int has_entry, float rgb[3]) {
    if (rgb == nullptr) return LP_INVALID_ARGUMENT;
    if (has_entry && face0_rgba == nullptr) return LP_INVALID_ARGUMENT;
    if (has_entry) {
        rgb[0] = face0_rgba[0];
        rgb[1] = face0_rgba[1];
        rgb[2] = face0_rgba[2];
    } else {
        rgb[0] = 1.0f;
        rgb[1] = 1.0f;
        rgb[2] = 1.0f;
    }
    return LP_OK;
}

float lp_water_prim_clarity_from_entry(const float face0_rgba[4],
                                       int has_entry) {
    if (!has_entry || face0_rgba == nullptr)
        return lp_water_prim_clarity_from_face_alpha(1.0f);
    return lp_water_prim_clarity_from_face_alpha(face0_rgba[3]);
}

LpStatus lp_water_prim_resolve_params(const LpWaterPrimSettings* settings,
                                      const LpWaterPrimEepWater* eep,
                                      const float face0_rgba[4],
                                      int has_face0,
                                      LpWaterPrimParams* out) {
    if (settings == nullptr || eep == nullptr || out == nullptr)
        return LP_INVALID_ARGUMENT;
    if (has_face0 && face0_rgba == nullptr) return LP_INVALID_ARGUMENT;
    std::memset(out, 0, sizeof(*out));
    lp_water_prim_face_zero_rgb(face0_rgba, has_face0, out->colour);
    out->clarity = lp_water_prim_clarity_from_entry(face0_rgba, has_face0);
    out->fog_density = lp_water_prim_fog_density_from_clarity(out->clarity);
    out->fog_modifier = settings->has_underwater_fog_modifier
        ? settings->underwater_fog_modifier : (float)eep->fog_mod;
    if (settings->has_wavelet_normal_scale) {
        out->wavelet_normal_scale[0] = settings->wavelet_normal_scale[0];
        out->wavelet_normal_scale[1] = settings->wavelet_normal_scale[1];
        out->wavelet_normal_scale[2] = settings->wavelet_normal_scale[2];
    } else {
        out->wavelet_normal_scale[0] = eep->normal_scale[0];
        out->wavelet_normal_scale[1] = eep->normal_scale[1];
        out->wavelet_normal_scale[2] = eep->normal_scale[2];
    }
    if (settings->has_large_wave_direction) {
        out->large_wave_direction[0] = settings->large_wave_direction[0];
        out->large_wave_direction[1] = settings->large_wave_direction[1];
    } else {
        out->large_wave_direction[0] = eep->wave1_direction[0];
        out->large_wave_direction[1] = eep->wave1_direction[1];
    }
    if (settings->has_small_wave_direction) {
        out->small_wave_direction[0] = settings->small_wave_direction[0];
        out->small_wave_direction[1] = settings->small_wave_direction[1];
    } else {
        out->small_wave_direction[0] = eep->wave2_direction[0];
        out->small_wave_direction[1] = eep->wave2_direction[1];
    }
    out->fresnel_scale = settings->has_fresnel
        ? settings->fresnel[0] : (float)eep->fresnel_scale;
    out->fresnel_offset = settings->has_fresnel
        ? settings->fresnel[1] : (float)eep->fresnel_offset;
    out->refraction_above = settings->has_refraction_above
        ? settings->refraction_above : (float)eep->scale_above;
    out->refraction_below = settings->has_refraction_below
        ? settings->refraction_below : (float)eep->scale_below;
    out->blur_multiplier = settings->has_blur_multiplier
        ? settings->blur_multiplier : (float)eep->blur_multiplier;
    if (settings->has_normal_map_id)
        std::memcpy(out->normal_map_id, settings->normal_map_id, 37);
    else
        std::memcpy(out->normal_map_id, eep->normal_map_id, 37);
    out->refraction_mode = settings->refraction_mode;
    if (settings->has_refraction_depth) {
        out->has_refraction_depth = 1;
        out->refraction_depth = settings->refraction_depth;
    }
    if (settings->has_dispersion) {
        out->has_dispersion = 1;
        out->dispersion = settings->dispersion;
    }
    if (settings->has_wind_speed) {
        out->has_wind_speed = 1;
        out->wind_speed = settings->wind_speed;
    }
    if (settings->has_wind_rotation) {
        out->has_wind_rotation = 1;
        out->wind_rotation = settings->wind_rotation;
    }
    if (settings->has_turbulence) {
        out->has_turbulence = 1;
        out->turbulence = settings->turbulence;
    }
    if (settings->has_time_scale) {
        out->has_time_scale = 1;
        out->time_scale = settings->time_scale;
    }
    if (settings->has_caustics) {
        out->has_caustics = 1;
        out->caustics = settings->caustics;
    }
    if (settings->has_volumetric_lighting) {
        out->has_volumetric_lighting = 1;
        out->volumetric_lighting = settings->volumetric_lighting;
    }
    if (settings->has_dynamic_waves) {
        out->has_dynamic_waves = 1;
        out->dynamic_waves = settings->dynamic_waves;
    }
    if (settings->has_underwater_effect) {
        out->has_underwater_effect = 1;
        out->underwater_effect = settings->underwater_effect;
    }
    return LP_OK;
}

/* ---- Water prims: session verb + tracker (LP_NOT_LINKED until export) ---- */

LpStatus lp_water_prim_plan_for(const char* object_id,
                                const LpWaterPrimMesh* mesh,
                                const LpPrimParams* params,
                                const LpWaterPrimSettings* settings,
                                const LpWaterPrimEepWater* eep,
                                const float face0_rgba[4],
                                int has_face0,
                                int has_sculpt,
                                int has_flexible,
                                const float scale[3],
                                const float world_position[3],
                                const float world_rotation[4],
                                LpWaterPrimPlan* out) {
    (void)object_id; (void)mesh; (void)params; (void)settings; (void)eep;
    (void)face0_rgba; (void)has_face0; (void)has_sculpt; (void)has_flexible;
    (void)scale; (void)world_position; (void)world_rotation; (void)out;
    return LP_NOT_LINKED;
}

LpWaterPrimTracker* lp_water_prim_tracker_create(void) {
    return nullptr; /* base_not_linked: no tracker */
}

void lp_water_prim_tracker_destroy(LpWaterPrimTracker* tracker) {
    (void)tracker; /* no-op on NULL */
}

int lp_water_prim_tracker_note(LpWaterPrimTracker* tracker,
                               const char* object_id,
                               int is_marker, int is_in_world) {
    (void)tracker; (void)object_id; (void)is_marker; (void)is_in_world;
    return -1;
}

LpStatus lp_water_prim_tracker_mark_fetched(LpWaterPrimTracker* tracker,
                                           const char* object_id) {
    (void)tracker; (void)object_id;
    return LP_NOT_LINKED;
}

int lp_water_prim_tracker_is_marked(const LpWaterPrimTracker* tracker,
                                    const char* object_id) {
    (void)tracker; (void)object_id;
    return -1;
}

LpStatus lp_water_prim_tracker_prune(LpWaterPrimTracker* tracker,
                                     const char** known_ids,
                                     int known_count) {
    (void)tracker; (void)known_ids; (void)known_count;
    return LP_NOT_LINKED;
}

LpStatus lp_water_prim_tracker_clear(LpWaterPrimTracker* tracker) {
    (void)tracker;
    return LP_NOT_LINKED;
}

int lp_water_prim_tracker_marked_count(const LpWaterPrimTracker* tracker) {
    (void)tracker;
    return -1;
}

/* ---- Killer Frost water prims, DRAW half (mirror cycle 87,
 * Android 7e523fd1) ----
 * The pure helpers are computed here for real, no base state:
 * the sculpt gate, the footprint-vertex projection, the
 * footprint bounds, the index guard, the prim-local
 * wave-direction rotation, and the analytic wave tables are
 * pinned contract math transcribed from WaterPrimRender.kt
 * (surfaceFootprint), WaterPrimRenderer.kt (sync /
 * footprintBounds / updateUniforms) and Math.kt (Quat.rotate)
 * at 7e523fd1. surfaceFootprint and the draw-set verbs fail
 * honestly (LP_NOT_LINKED / NULL / -1): the PrimMesh, the
 * SimObject, the live EnvSample and the Filament engine all
 * live in the base / the shell's 3D view. A caller that
 * mistakes the stub's pure numbers for drawn water is still
 * wrong about every prim: no footprint ever reaches the
 * renderer through this surface. */

/* Trunk Quat.rotate (Math.kt at 7e523fd1): v + 2w(u x v) +
 * u x (2(u x v)), u = (x,y,z). Quats here are unit, (x,y,z,w);
 * a positive angle is counter-clockwise about +Z. */
static void wp_quat_rotate(const float q[4], const float v[3], float out[3]) {
    float ux = q[0], uy = q[1], uz = q[2], w = q[3];
    /* t = 2 (u x v) */
    float tx = 2.0f * (uy * v[2] - uz * v[1]);
    float ty = 2.0f * (uz * v[0] - ux * v[2]);
    float tz = 2.0f * (ux * v[1] - uy * v[0]);
    /* v + t*w + u x t */
    out[0] = v[0] + tx * w + (uy * tz - uz * ty);
    out[1] = v[1] + ty * w + (uz * tx - ux * tz);
    out[2] = v[2] + tz * w + (ux * ty - uy * tx);
}

LpStatus lp_water_prim_wave_tables(LpWaterPrimWaveTables* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    static const float kFrequency[4] = {17.951958f, 12.566371f, 8.975979f, 15.707963f};
    static const float kPhase[4] = {1.73f, 0.64f, 1.27f, 0.9f};
    static const float kAmplitude[4] = {0.5f, 0.5f, 0.3f, 0.4f};
    static const float kDirection01[4] = {1.0f, 0.3f, 0.4f, 0.75f};
    static const float kDirection23[4] = {-0.5f, 0.7f, 0.63f, -0.3f};
    for (int i = 0; i < 4; i++) {
        out->frequency[i] = kFrequency[i];
        out->phase[i] = kPhase[i];
        out->amplitude[i] = kAmplitude[i];
        out->direction01[i] = kDirection01[i];
        out->direction23[i] = kDirection23[i];
    }
    out->normal_scale = 0.06f;
    return LP_OK;
}

int lp_water_prim_sculpt_is_not_water(int has_sculpt) {
    return has_sculpt ? 1 : 0;
}

LpStatus lp_water_prim_footprint_vertex(const float local[3],
                                        const float scale[3],
                                        const float world_position[3],
                                        const float world_rotation[4],
                                        float out[3]) {
    if (local == nullptr || scale == nullptr || world_position == nullptr ||
        world_rotation == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* scaled(local, scale), component-wise, then rotate, then translate;
     * z is forced to 0 — water.mat lifts every vertex to uWaterHeight. */
    float scaled[3] = {local[0] * scale[0], local[1] * scale[1], local[2] * scale[2]};
    float rotated[3];
    wp_quat_rotate(world_rotation, scaled, rotated);
    out[0] = world_position[0] + rotated[0];
    out[1] = world_position[1] + rotated[1];
    out[2] = 0.0f;
    return LP_OK;
}

LpStatus lp_water_prim_footprint_bounds(const float positions[],
                                        int index_count,
                                        float water_level,
                                        float bounds[6]) {
    if (positions == nullptr || bounds == nullptr || index_count <= 0) {
        return LP_INVALID_ARGUMENT;
    }
    float min_x = positions[0], max_x = positions[0];
    float min_y = positions[1], max_y = positions[1];
    for (int i = 1; i < index_count; i++) {
        float x = positions[i * 3], y = positions[i * 3 + 1];
        if (x < min_x) min_x = x;
        if (x > max_x) max_x = x;
        if (y < min_y) min_y = y;
        if (y > max_y) max_y = y;
    }
    bounds[0] = (min_x + max_x) / 2.0f;
    bounds[1] = (min_y + max_y) / 2.0f;
    bounds[2] = water_level;
    bounds[3] = (max_x - min_x) / 2.0f;
    bounds[4] = (max_y - min_y) / 2.0f;
    bounds[5] = 1.0f;
    return LP_OK;
}

int lp_water_prim_draw_index_guard(int index_count) {
    return (index_count > 0 && index_count <= LP_WATER_PRIM_DRAW_INDEX_MAX) ? 1 : 0;
}

LpStatus lp_water_prim_rotate_wave_direction(const float wave_dir[2],
                                            const float world_rotation[4],
                                            float out[2]) {
    if (wave_dir == nullptr || world_rotation == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* Rotate (x, y, 0) by the prim's world rotation; the shader
     * scrolls on world XY, so only x/y come back. */
    float v[3] = {wave_dir[0], wave_dir[1], 0.0f};
    float rotated[3];
    wp_quat_rotate(world_rotation, v, rotated);
    out[0] = rotated[0];
    out[1] = rotated[1];
    return LP_OK;
}

LpStatus lp_water_prim_surface_footprint(const LpWaterPrimPlan* plan,
                                        const LpWaterPrimMesh* mesh,
                                        const float world_position[3],
                                        const float world_rotation[4],
                                        const float scale[3],
                                        float* out_positions,
                                        int capacity_floats,
                                        int* out_index_count) {
    (void)plan; (void)mesh; (void)world_position; (void)world_rotation;
    (void)scale; (void)out_positions; (void)capacity_floats; (void)out_index_count;
    return LP_NOT_LINKED;
}

LpWaterPrimDrawSet* lp_water_prim_draw_create(void) {
    return nullptr; /* base_not_linked: no draw set */
}

void lp_water_prim_draw_destroy(LpWaterPrimDrawSet* set) {
    (void)set; /* no-op on NULL */
}

LpStatus lp_water_prim_draw_sync(LpWaterPrimDrawSet* set,
                                const LpWaterPrimDrawEntry* entries,
                                int entry_count,
                                const LpWaterPrimDrawFrame* frame) {
    (void)set; (void)entries; (void)entry_count; (void)frame;
    return LP_NOT_LINKED;
}

int lp_water_prim_draw_count(const LpWaterPrimDrawSet* set) {
    (void)set;
    return -1;
}

int lp_water_prim_draw_is_hidden(const LpWaterPrimDrawSet* set,
                                 long local_id) {
    (void)set; (void)local_id;
    return -1;
}


/* ---- Killer Frost water prims: FINITE-BOX SIDE WALLS
 * (mirror cycle 88, Android remote main b8e4fb27) ----
 * lp_water_prim_wall_geometry_from_bounds is transcribed
 * function-for-function from WaterPrimRender.wallGeometry
 * at b8e4fb27; lp_water_prim_wall_fog_ks from
 * Materials.applyPrimWaterFog's fogKS term
 * (llsettingsvo.cpp:1123). lp_water_prim_wall_geometry
 * is a session verb and fails honestly until the export
 * lands. */
LpStatus lp_water_prim_wall_geometry_from_bounds(
    int is_finite_box,
    const float local_bounds[6],
    float water_level,
    const float world_position[3],
    const float world_rotation[4],
    const float scale[3],
    LpWaterPrimWallGeometry* out) {
    if (local_bounds == nullptr || world_position == nullptr ||
        world_rotation == nullptr || scale == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    out->index_count = 0;
    std::memset(out->positions, 0, sizeof(out->positions));
    std::memset(out->normals, 0, sizeof(out->normals));
    std::memset(out->uvs, 0, sizeof(out->uvs));
    if (!is_finite_box) return LP_OK;
    /* bottom edge: worldPosition.z + local minZ * scale.z
     * (the LOCAL minZ, unrotated — yaw-only rotation
     * leaves z alone). A box whose bottom is at or above
     * its water level (a mirrored box) has no walls. */
    const float top_z = water_level;
    const float bottom_z = world_position[2] + local_bounds[2] * scale[2];
    if (bottom_z >= top_z) return LP_OK;
    /* Footprint corners in world space (yaw-only rotation
     * leaves z alone, so the corners are computed at
     * local z = 0 and take their z from bottomZ/topZ):
     * (minX,minY), (maxX,minY), (maxX,maxY), (minX,maxY). */
    float footprint[4][2];
    for (int i = 0; i < 4; i++) {
        const float lx = (i == 0 || i == 3) ? local_bounds[0] : local_bounds[3];
        const float ly = (i == 0 || i == 1) ? local_bounds[1] : local_bounds[4];
        float v[3] = {lx * scale[0], ly * scale[1], 0.0f};
        float rotated[3];
        wp_quat_rotate(world_rotation, v, rotated);
        footprint[i][0] = world_position[0] + rotated[0];
        footprint[i][1] = world_position[1] + rotated[1];
    }
    float cx = 0.0f, cy = 0.0f;
    for (int i = 0; i < 4; i++) { cx += footprint[i][0]; cy += footprint[i][1]; }
    cx /= 4.0f; cy /= 4.0f;
    /* Walls as (from, to) footprint pairs for the bottom
     * edge, ordered so the quad is CCW seen from outside:
     * y=min, y=max, x=max, x=min. Each wall's four
     * vertices are (from,bottom), (to,bottom), (to,top),
     * (from,top); triangles (bl, br, tr) + (bl, tr, tl). */
    static const int kWalls[4][2] = {{0, 1}, {2, 3}, {1, 2}, {3, 0}};
    static const float kVertUv[4][2] = {{0.0f, 0.0f}, {1.0f, 0.0f},
                                        {1.0f, 1.0f}, {0.0f, 1.0f}};
    static const int kTris[6] = {0, 1, 2, 0, 2, 3};
    int count = 0;
    for (int w = 0; w < 4; w++) {
        const float c0x = footprint[kWalls[w][0]][0];
        const float c0y = footprint[kWalls[w][0]][1];
        const float c1x = footprint[kWalls[w][1]][0];
        const float c1y = footprint[kWalls[w][1]][1];
        /* Skip a degenerate wall (zero width): it has no
         * visible area and its outward normal would be
         * undefined. */
        const float wdx = c1x - c0x, wdy = c1y - c0y;
        if (wdx * wdx + wdy * wdy < 1e-12f) continue;
        const float mid_x = (c0x + c1x) / 2.0f;
        const float mid_y = (c0y + c1y) / 2.0f;
        float nx = mid_x - cx, ny = mid_y - cy;
        const float len = std::sqrt(nx * nx + ny * ny);
        if (len < 1e-6f) continue;
        nx /= len; ny /= len;
        const float vx[4] = {c0x, c1x, c1x, c0x};
        const float vy[4] = {c0y, c1y, c1y, c0y};
        const float vz[4] = {bottom_z, bottom_z, top_z, top_z};
        for (int t = 0; t < 6; t++) {
            const int vi = kTris[t];
            out->positions[count * 3 + 0] = vx[vi];
            out->positions[count * 3 + 1] = vy[vi];
            out->positions[count * 3 + 2] = vz[vi];
            out->normals[count * 3 + 0] = nx;
            out->normals[count * 3 + 1] = ny;
            out->normals[count * 3 + 2] = 0.0f;
            out->uvs[count * 2 + 0] = kVertUv[vi][0];
            out->uvs[count * 2 + 1] = kVertUv[vi][1];
            count++;
        }
    }
    out->index_count = count;
    return LP_OK;
}

LpStatus lp_water_prim_wall_geometry(
    const LpWaterPrimPlan* plan,
    const LpWaterPrimMesh* mesh,
    const float world_position[3],
    const float world_rotation[4],
    const float scale[3],
    LpWaterPrimWallGeometry* out) {
    (void)plan; (void)mesh; (void)world_position; (void)world_rotation;
    (void)scale; (void)out;
    return LP_NOT_LINKED;
}

float lp_water_prim_wall_fog_ks(float light_dir_z) {
    return 1.0f / std::fmax(light_dir_z, 0.3f);
}


/* ---- PR #18 payment post-merge regressions (mirror cycle 86) ----
 * Pure helpers transcribed function-for-function from the
 * trunk at Android merge 15ea10ce (WorldActionSheet.kt
 * :419, ViewerSession.kt :1368-1431 / :1501-1506 /
 * :1876-1884 / :2852-2860, LindenPaymentTest.kt
 * groupOwnedObjectResolvesGroupOwnerNameForPaymentConfirmation);
 * the two session verbs fail honestly as LP_NOT_LINKED
 * until the base exports the ABI. */

static int pr18_is_nil_uuid(const char* s) {
    return s != nullptr &&
           std::strcmp(s, "00000000-0000-0000-0000-000000000000") == 0;
}

static int pr18_is_blank_or_dash(const char* s) {
    if (s == nullptr || s[0] == '\0') return 1;
    /* The trunk placeholder "—" (U+2014, E2 80 94). */
    if (std::strcmp(s, "\xE2\x80\x94") == 0) return 1;
    for (const char* p = s; *p != '\0'; ++p) {
        if (*p != ' ' && *p != '\t' && *p != '\r' && *p != '\n' &&
            *p != '\v' && *p != '\f')
            return 0;
    }
    return 1;
}

int lp_payment_pay_target_owner_id(const char* owner_uuid_or_null,
                                   const char* object_owner_uuid_or_null,
                                   char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return -1;
    /* C-side guard (Kotlin never passes ""): an empty
     * string counts as absent, like NULL. */
    const char* owner = (owner_uuid_or_null != nullptr &&
                         owner_uuid_or_null[0] != '\0')
                            ? owner_uuid_or_null
                            : nullptr;
    const char* object_owner =
        (object_owner_uuid_or_null != nullptr &&
         object_owner_uuid_or_null[0] != '\0')
            ? object_owner_uuid_or_null
            : nullptr;
    const char* effective = nullptr;
    if (owner != nullptr && !pr18_is_nil_uuid(owner)) {
        effective = owner;
    } else if (object_owner != nullptr) {
        /* The trunk writes obj.ownerId verbatim here —
         * even when it is itself the nil UUID. */
        effective = object_owner;
    }
    if (effective == nullptr) {
        out[0] = '\0';
        return 0;
    }
    if (std::strlen(effective) + 1 > out_len) return -1;
    std::strcpy(out, effective);
    return 1;
}

int lp_payment_group_owner_label(const char* resolved_group_name_or_null,
                                 char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return -1;
    const char* label = "Group-owned";
    char combined[256];
    if (!pr18_is_blank_or_dash(resolved_group_name_or_null)) {
        /* "<name> (Group)": name + 8 chars + NUL. */
        size_t need = std::strlen(resolved_group_name_or_null) + 8 + 1;
        if (need > sizeof(combined)) return -1;
        std::snprintf(combined, sizeof(combined), "%s (Group)",
                      resolved_group_name_or_null);
        label = combined;
    }
    if (std::strlen(label) + 1 > out_len) return -1;
    std::strcpy(out, label);
    return 1;
}

int lp_payment_owner_group_decision(int32_t owner_is_nil,
                                    int32_t group_is_nil,
                                    LpPaymentOwnerKind* out) {
    if (out == nullptr) return -1;
    if (!owner_is_nil) {
        *out = LP_PAYMENT_OWNER_AGENT;
    } else if (!group_is_nil) {
        *out = LP_PAYMENT_OWNER_GROUP;
    } else {
        *out = LP_PAYMENT_OWNER_UNKNOWN;
    }
    return 1;
}

LpStatus lp_payment_known_object_owner_name(const char* object_uuid,
                                            const char* fallback_owner_uuid_or_null,
                                            char* out, size_t out_len) {
    (void)fallback_owner_uuid_or_null;
    if (object_uuid == nullptr || out == nullptr || out_len == 0)
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_payment_object_is_group_owned(const char* object_uuid,
                                          int32_t* out) {
    if (object_uuid == nullptr || out == nullptr)
        return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}


/* ---- Killer Frost water prims: DISPLACER CUTS
 * (mirror cycle 89, Android remote main dedb0723) ----
 * lp_displacer_cut_from_bounds / lp_displacer_cuts_for_level /
 * lp_displacer_apply_slots / lp_displacer_wake_slope are
 * transcribed function-for-function from
 * WaterPrimRender.displacerCut / cutsForLevel /
 * worldBounds and Materials.applyDisplacers /
 * water.mat displacerCut at dedb0723; lp_displacer_cut_resolve
 * is a session verb and fails honestly until the export
 * lands. */
LpStatus lp_displacer_cut_from_bounds(
    const float local_bounds[6],
    const float scale[3],
    const float world_position[3],
    const float world_rotation[4],
    LpWaterPrimDisplacerCut cut,
    float wake_strength,
    LpDisplacerCut* out) {
    if (local_bounds == nullptr || scale == nullptr ||
        world_position == nullptr || world_rotation == nullptr ||
        out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* worldBounds: the 8 corners of the local bounds,
     * scaled, rotated, translated — then the AABB. */
    float min_x = 0.0f, min_y = 0.0f, min_z = 0.0f;
    float max_x = 0.0f, max_y = 0.0f, max_z = 0.0f;
    for (int corner = 0; corner < 8; corner++) {
        float local[3] = {
            (corner & 1) ? local_bounds[3] : local_bounds[0],
            (corner & 2) ? local_bounds[4] : local_bounds[1],
            (corner & 4) ? local_bounds[5] : local_bounds[2],
        };
        float scaled[3] = {local[0] * scale[0], local[1] * scale[1],
                           local[2] * scale[2]};
        float rotated[3];
        wp_quat_rotate(world_rotation, scaled, rotated);
        float wx = world_position[0] + rotated[0];
        float wy = world_position[1] + rotated[1];
        float wz = world_position[2] + rotated[2];
        if (corner == 0) {
            min_x = max_x = wx; min_y = max_y = wy; min_z = max_z = wz;
        } else {
            if (wx < min_x) min_x = wx;
            if (wx > max_x) max_x = wx;
            if (wy < min_y) min_y = wy;
            if (wy > max_y) max_y = wy;
            if (wz < min_z) min_z = wz;
            if (wz > max_z) max_z = wz;
        }
    }
    out->rect[0] = min_x; out->rect[1] = min_y;
    out->rect[2] = max_x; out->rect[3] = max_y;
    out->z_min = min_z; out->z_max = max_z;
    out->cut = cut;
    out->wake_strength = wake_strength;
    return LP_OK;
}

LpStatus lp_displacer_cut_resolve(
    const LpWaterPrimSettings* settings,
    const LpWaterPrimMesh* mesh,
    const float world_position[3],
    const float world_rotation[4],
    const float scale[3],
    LpDisplacerCut* out) {
    (void)settings; (void)mesh; (void)world_position;
    (void)world_rotation; (void)scale; (void)out;
    return LP_NOT_LINKED; /* no session: no PrimMesh bounds */
}

static int displacer_cut_matches(LpWaterPrimDisplacerCut cut,
                                 LpWaterPrimDisplacerCut want) {
    if (want == LP_WATER_PRIM_CUT_REGION)
        return cut == LP_WATER_PRIM_CUT_REGION ||
               cut == LP_WATER_PRIM_CUT_BOTH;
    if (want == LP_WATER_PRIM_CUT_PRIMS)
        return cut == LP_WATER_PRIM_CUT_PRIMS ||
               cut == LP_WATER_PRIM_CUT_BOTH;
    return 0; /* BOTH and NONE are not valid `want` values */
}

static float displacer_cut_area(const LpDisplacerCut* c) {
    return (c->rect[2] - c->rect[0]) * (c->rect[3] - c->rect[1]);
}

LpStatus lp_displacer_cuts_for_level(
    const LpDisplacerCut* cuts,
    int cut_count,
    float water_level,
    LpWaterPrimDisplacerCut want,
    int max,
    LpDisplacerCut* out,
    int out_capacity,
    int* out_count) {
    if (out_count == nullptr) return LP_INVALID_ARGUMENT;
    *out_count = 0;
    if (cut_count < 0 || max < 0) return LP_INVALID_ARGUMENT;
    if (cut_count > 0 && cuts == nullptr) return LP_INVALID_ARGUMENT;
    if (out_capacity > 0 && out == nullptr) return LP_INVALID_ARGUMENT;
    /* Collect the straddling cuts of the wanted kind,
     * in input order; the stable sort below keeps input
     * order on ties (Kotlin sortedByDescending is
     * stable). Straddle is STRICT: zMin < L < zMax. */
    std::vector<int> idx;
    for (int i = 0; i < cut_count; i++) {
        if (!displacer_cut_matches(cuts[i].cut, want)) continue;
        if (!(cuts[i].z_min < water_level &&
              cuts[i].z_max > water_level)) continue;
        idx.push_back(i);
    }
    /* Largest area first (stable). */
    std::stable_sort(idx.begin(), idx.end(),
        [&cuts](int a, int b) {
            return displacer_cut_area(&cuts[a]) >
                   displacer_cut_area(&cuts[b]);
        });
    int take = (int)idx.size();
    if (take > max) take = max;
    if (take > out_capacity) take = out_capacity;
    for (int i = 0; i < take; i++) out[i] = cuts[idx[i]];
    *out_count = take;
    return LP_OK;
}

LpStatus lp_displacer_apply_slots(
    const LpDisplacerCut* cuts,
    int cut_count,
    float out_rects[LP_WATER_PRIM_MAX_DISPLACERS][4],
    float out_wakes[LP_WATER_PRIM_MAX_DISPLACERS],
    int* out_count) {
    if (out_count == nullptr) return LP_INVALID_ARGUMENT;
    *out_count = 0;
    if (cut_count < 0) return LP_INVALID_ARGUMENT;
    if (cut_count > 0 && cuts == nullptr) return LP_INVALID_ARGUMENT;
    if (out_rects == nullptr || out_wakes == nullptr)
        return LP_INVALID_ARGUMENT;
    int n = cut_count < LP_WATER_PRIM_MAX_DISPLACERS
                ? cut_count : LP_WATER_PRIM_MAX_DISPLACERS;
    for (int i = 0; i < LP_WATER_PRIM_MAX_DISPLACERS; i++) {
        if (i < n) {
            out_rects[i][0] = cuts[i].rect[0];
            out_rects[i][1] = cuts[i].rect[1];
            out_rects[i][2] = cuts[i].rect[2];
            out_rects[i][3] = cuts[i].rect[3];
            out_wakes[i] = cuts[i].wake_strength;
        } else {
            out_rects[i][0] = 0.0f; out_rects[i][1] = 0.0f;
            out_rects[i][2] = 0.0f; out_rects[i][3] = 0.0f;
            out_wakes[i] = 0.0f;
        }
    }
    *out_count = n;
    return LP_OK;
}

float lp_displacer_wake_slope(float wake_strength,
                             float distance_to_edge,
                             float time_seconds) {
    /* water.mat displacerCut: inside the footprint the
     * fragment is discarded (no slope); outside, within
     * the 1 m band, the slope is (wake/10) * 0.15 *
     * (1 - sd) * sin(sd*6 - time*3). */
    if (!(wake_strength > 0.0f)) return 0.0f;
    if (!(distance_to_edge > 0.0f) ||
        !(distance_to_edge < LP_WATER_PRIM_WAKE_BAND_METERS))
        return 0.0f;
    float falloff = 1.0f - distance_to_edge;
    return (wake_strength / LP_WATER_PRIM_WAKE_MAX_STRENGTH) *
           LP_WATER_PRIM_WAKE_MAX_SLOPE * falloff *
           std::sin(distance_to_edge * 6.0f - time_seconds * 3.0f);
}


/* ------------------------------------------------------------------ */
/* PR #12 accessible form controls + live-region semantics            */
/* (mirror cycle 90, Dec 3, 2026: Android merge 6f17fea9).           */
/* Pure helpers transcribed from AccessibleControls.kt /               */
/* AccessibleControlsTest.kt at 6f17fea9 and computed FOR REAL.        */
/* Session verbs (announce, text-input focus, coalescer) fail        */
/* honestly as LP_NOT_LINKED — the base exports no C ABI yet.        */
/* ------------------------------------------------------------------ */

/* Kotlin Float.roundToInt(): half UP toward +inf — (int)floor(v+0.5).
 * NOT C roundf (half away from zero): -28.5 -> -28 here, -29 there.
 * The trunk test vectors (15.2 -> 15, -28.1 -> -28) pass under both;
 * the halves are where the rules differ, so the Kotlin rule is pinned. */
static int a11y_kotlin_round_to_int(float v) {
    return static_cast<int>(std::floor(v + 0.5f));
}

/* vsnprintf into `out`, NUL-terminated; 0 on a complete write,
 * LP_INVALID_ARGUMENT when the buffer is NULL/empty or too small. */
static int a11y_write_formatted(char* out, size_t out_len,
                                const char* fmt, ...) {
    if (out == nullptr || out_len == 0 || fmt == nullptr)
        return LP_INVALID_ARGUMENT;
    std::va_list args;
    va_start(args, fmt);
    int n = std::vsnprintf(out, out_len, fmt, args);
    va_end(args);
    if (n < 0 || static_cast<size_t>(n) >= out_len) {
        out[0] = '\0';
        return LP_INVALID_ARGUMENT;
    }
    return LP_OK;
}

/* ASCII case-insensitive equality (formatChatSenderHeader's
 * `sender.equals(prefix, ignoreCase = true)`). */
static int a11y_equals_ignore_case(const char* a, const char* b) {
    if (a == nullptr || b == nullptr) return 0;
    while (*a != '\0' && *b != '\0') {
        if (std::tolower(static_cast<unsigned char>(*a)) !=
            std::tolower(static_cast<unsigned char>(*b)))
            return 0;
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

/* The chat-body text for one entry (formatChatBodyText): LOCAL +
 * chat_type 0 -> "(whispers) ", LOCAL + 2 -> "(shouts) ", else
 * the text unchanged. Writes into `out`, LP_OK / LP_INVALID_ARGUMENT. */
static int a11y_write_body_text(int kind, int chat_type,
                                const char* text,
                                char* out, size_t out_len) {
    if (text == nullptr) return LP_INVALID_ARGUMENT;
    if (kind == LP_A11Y_CHAT_LOCAL && chat_type == 0)
        return a11y_write_formatted(out, out_len, "(whispers) %s", text);
    if (kind == LP_A11Y_CHAT_LOCAL && chat_type == 2)
        return a11y_write_formatted(out, out_len, "(shouts) %s", text);
    return a11y_write_formatted(out, out_len, "%s", text);
}

int lp_a11y_format_slider_value(float value, int unit,
                                char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    switch (unit) {
        case LP_SLIDER_UNIT_PERCENT:
            return a11y_write_formatted(
                out, out_len, "%d%%",
                a11y_kotlin_round_to_int(value * 100.0f));
        case LP_SLIDER_UNIT_DEGREES:
            return a11y_write_formatted(
                out, out_len, "%d\xC2\xB0",
                a11y_kotlin_round_to_int(value));
        case LP_SLIDER_UNIT_MEGABYTES:
            return a11y_write_formatted(
                out, out_len, "%d MB",
                a11y_kotlin_round_to_int(value));
        case LP_SLIDER_UNIT_MILLIMETERS:
            /* String.format(Locale.US, "%.1f mm", ...) — C "%.1f"
             * in the C locale is the same decimal form; the exact
             * binary float rounds identically for the trunk vectors. */
            return a11y_write_formatted(out, out_len, "%.1f mm",
                                        static_cast<double>(value));
        case LP_SLIDER_UNIT_METERS:
            return a11y_write_formatted(out, out_len, "%.1f m",
                                        static_cast<double>(value));
        case LP_SLIDER_UNIT_MULTIPLIER:
            return a11y_write_formatted(out, out_len, "%.2fx",
                                        static_cast<double>(value));
        case LP_SLIDER_UNIT_INTEGER:
            return a11y_write_formatted(
                out, out_len, "%d",
                a11y_kotlin_round_to_int(value));
        default:
            out[0] = '\0';
            return LP_INVALID_ARGUMENT;
    }
}

int lp_a11y_milestone_state(int milestone_index,
                            const int* thresholds,
                            int threshold_count,
                            int percent, int is_failed) {
    if (threshold_count < 0) return -1;
    if (threshold_count == 0 || thresholds == nullptr) {
        /* Trunk: empty thresholds, or an out-of-range index,
         * returns Failed when failed, else Pending. A NULL
         * pointer with a positive count is the only invalid
         * call here. */
        if (thresholds == nullptr && threshold_count > 0) return -1;
        return is_failed ? LP_A11Y_MILESTONE_FAILED
                         : LP_A11Y_MILESTONE_PENDING;
    }
    if (milestone_index < 0 || milestone_index >= threshold_count)
        return is_failed ? LP_A11Y_MILESTONE_FAILED
                         : LP_A11Y_MILESTONE_PENDING;
    int clamped = percent < 0 ? 0 : (percent > 100 ? 100 : percent);
    if (!is_failed && clamped >= 100)
        return LP_A11Y_MILESTONE_COMPLETED;
    int highest_reached = -1;
    for (int i = 0; i < threshold_count; i++) {
        if (clamped >= thresholds[i]) highest_reached = i;
    }
    int active = highest_reached >= 0 ? highest_reached : 0;
    if (milestone_index < active) return LP_A11Y_MILESTONE_COMPLETED;
    if (milestone_index == active) {
        if (is_failed) return LP_A11Y_MILESTONE_FAILED;
        int next = (milestone_index + 1 < threshold_count)
                       ? thresholds[milestone_index + 1] : -1;
        if (next >= 0 && clamped >= next)
            return LP_A11Y_MILESTONE_COMPLETED;
        if (clamped >= thresholds[milestone_index] ||
            milestone_index == 0)
            return LP_A11Y_MILESTONE_IN_PROGRESS;
        return LP_A11Y_MILESTONE_PENDING;
    }
    return LP_A11Y_MILESTONE_PENDING;
}

const char* lp_a11y_milestone_state_name(int state) {
    switch (state) {
        case LP_A11Y_MILESTONE_COMPLETED: return "Completed";
        case LP_A11Y_MILESTONE_IN_PROGRESS: return "In progress";
        case LP_A11Y_MILESTONE_PENDING: return "Pending";
        case LP_A11Y_MILESTONE_FAILED: return "Failed";
        default: return nullptr;
    }
}

float lp_a11y_progress_fraction(int percent) {
    int clamped = percent < 0 ? 0 : (percent > 100 ? 100 : percent);
    return static_cast<float>(clamped) / 100.0f;
}

int lp_a11y_milestone_colors(int reached, int is_failed,
                             uint32_t surface,
                             uint32_t surface_variant,
                             uint32_t on_surface,
                             uint32_t on_surface_variant,
                             uint32_t primary, uint32_t error,
                             uint32_t outline_variant,
                             LpA11yMilestoneColors* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* resolveTeleportMilestoneColors, composed from the
     * header's existing theme verbs (PR #7 cycle). */
    uint32_t item_bg = reached
        ? (0x80u << 24) | (surface_variant & 0x00FFFFFFu)
        : 0x00000000u;
    uint32_t effective_bg = surface | 0xFF000000u;
    if (reached) {
        if (lp_theme_blend(surface, surface_variant, 0.5f,
                           &effective_bg) != LP_OK)
            return LP_NOT_LINKED;
    }
    uint32_t raw_accent = is_failed ? error : primary;
    uint32_t raw_border = reached ? raw_accent : outline_variant;
    uint32_t raw_icon = reached ? raw_accent : on_surface_variant;
    uint32_t raw_text = reached ? on_surface : on_surface_variant;
    uint32_t safe_border = 0;
    uint32_t safe_icon = 0;
    uint32_t safe_text = 0;
    if (lp_theme_ensure_min_contrast_against_both(
            raw_border, surface, effective_bg,
            LP_THEME_WCAG_AA_CHROME, &safe_border) != LP_OK)
        return LP_NOT_LINKED;
    if (lp_theme_ensure_min_contrast(
            raw_icon, effective_bg,
            LP_THEME_WCAG_AA_CHROME, &safe_icon) != LP_OK)
        return LP_NOT_LINKED;
    if (lp_theme_ensure_min_contrast(
            raw_text, effective_bg,
            LP_THEME_WCAG_AA_TEXT, &safe_text) != LP_OK)
        return LP_NOT_LINKED;
    out->effective_background = effective_bg;
    out->item_background = item_bg;
    out->border_color = safe_border;
    out->icon_tint = safe_icon;
    out->text_tint = safe_text;
    return LP_OK;
}

int lp_a11y_chat_authorship_prefix(int outgoing,
                                   char* out, size_t out_len) {
    return a11y_write_formatted(out, out_len, "%s",
                                outgoing ? "You" : "Incoming");
}

int lp_a11y_format_chat_sender_header(int outgoing,
                                      const char* from_name,
                                      char* out, size_t out_len) {
    if (from_name == nullptr) return LP_INVALID_ARGUMENT;
    char prefix[16];
    if (lp_a11y_chat_authorship_prefix(outgoing, prefix,
                                       sizeof(prefix)) != LP_OK)
        return LP_INVALID_ARGUMENT;
    if (from_name[0] == '\0' ||
        a11y_equals_ignore_case(from_name, prefix))
        return a11y_write_formatted(out, out_len, "%s", prefix);
    return a11y_write_formatted(out, out_len, "%s \xC2\xB7 %s",
                                prefix, from_name);
}

int lp_a11y_format_chat_body_text(int kind, int chat_type,
                                  const char* text,
                                  char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    return a11y_write_body_text(kind, chat_type, text, out, out_len);
}

int lp_a11y_format_chat_row_announcement(
    int outgoing, int kind, const char* from_name,
    int chat_type, const char* text,
    const char* formatted_time,
    char* out, size_t out_len) {
    if (from_name == nullptr || text == nullptr ||
        formatted_time == nullptr || out == nullptr || out_len == 0)
        return LP_INVALID_ARGUMENT;
    char header[384];
    char body[576];
    if (lp_a11y_format_chat_sender_header(outgoing, from_name,
                                          header, sizeof(header)) != LP_OK)
        return LP_INVALID_ARGUMENT;
    if (a11y_write_body_text(kind, chat_type, text,
                             body, sizeof(body)) != LP_OK)
        return LP_INVALID_ARGUMENT;
    return a11y_write_formatted(out, out_len, "%s, %s: %s",
                                header, formatted_time, body);
}

int lp_a11y_format_coalesced_chat_announcement(
    const LpChatEntry* entries, int count,
    char* out, size_t out_len) {
    if (out == nullptr || out_len == 0 || count < 0) {
        if (out != nullptr && out_len > 0) out[0] = '\0';
        return LP_INVALID_ARGUMENT;
    }
    if (count == 0) {
        out[0] = '\0';
        return LP_OK;
    }
    if (entries == nullptr) {
        out[0] = '\0';
        return LP_INVALID_ARGUMENT;
    }
    const LpChatEntry* latest = &entries[count - 1];
    char body[576];
    if (a11y_write_body_text(latest->kind, latest->chat_type,
                             latest->text, body, sizeof(body)) != LP_OK)
        return LP_INVALID_ARGUMENT;
    const char* sender = latest->from_name[0] != '\0'
                             ? latest->from_name : "Unknown";
    if (count == 1) {
        switch (latest->kind) {
            case LP_A11Y_CHAT_IM:
                return a11y_write_formatted(
                    out, out_len, "Incoming message from %s: %s",
                    sender, body);
            case LP_A11Y_CHAT_SYSTEM:
                return a11y_write_formatted(
                    out, out_len, "System notice: %s", body);
            default: /* LOCAL / OBJECT_IM */
                return a11y_write_formatted(
                    out, out_len, "Incoming from %s: %s",
                    sender, body);
        }
    }
    return a11y_write_formatted(
        out, out_len, "%d new messages. Latest from %s: %s",
        count, sender, body);
}

LpChatAnnouncementCoalescer* lp_a11y_coalescer_create(
    long long throttle_ms) {
    (void)throttle_ms;
    return nullptr; /* base_not_linked: no coalescer */
}

void lp_a11y_coalescer_destroy(
    LpChatAnnouncementCoalescer* coalescer) {
    (void)coalescer; /* stub: nothing to destroy */
}

int lp_a11y_coalescer_ingest(
    LpChatAnnouncementCoalescer* coalescer,
    const LpChatEntry* entries, int count,
    const char (*muted_ids)[37], int muted_count) {
    (void)coalescer;
    (void)entries;
    (void)count;
    (void)muted_ids;
    (void)muted_count;
    return LP_NOT_LINKED;
}

long long lp_a11y_coalescer_remaining_delay_ms(
    LpChatAnnouncementCoalescer* coalescer, long long now_ms) {
    (void)coalescer;
    (void)now_ms;
    return -1; /* base_not_linked */
}

int lp_a11y_coalescer_flush(
    LpChatAnnouncementCoalescer* coalescer,
    long long now_ms, int force,
    char* out, size_t out_len) {
    (void)coalescer;
    (void)now_ms;
    (void)force;
    if (out != nullptr && out_len > 0) out[0] = '\0';
    return LP_NOT_LINKED;
}

int lp_a11y_coalescer_has_pending(
    LpChatAnnouncementCoalescer* coalescer) {
    (void)coalescer;
    return 0; /* base_not_linked: nothing pending */
}

int lp_a11y_announce(int live_region, const char* text) {
    (void)live_region;
    (void)text;
    return LP_NOT_LINKED;
}

int lp_a11y_text_input_focus_set(int focused) {
    (void)focused;
    return LP_NOT_LINKED;
}

int lp_a11y_text_input_focus_cleanup(void) {
    return LP_NOT_LINKED;
}


/* ------------------------------------------------------------------ */
/* Killer Frost water prims: REFLECTIONS CUBEMAP BIND                  */
/* (mirror cycle 91, Dec 3, 2026: Android commit 0985e441).            */
/* lp_env_map_bind_resolve is transcribed function-for-function        */
/* from :core resolveEnvironmentMapBind (EnvironmentMapBind.kt)        */
/* and computed FOR REAL — identity is pointer equality, the           */
/* C ABI form of the trunk's generic `===`. lp_water_prim_bind_       */
/* environment_map is a session verb and fails honestly as             */
/* LP_NOT_LINKED — the base exports no C ABI yet, and the stub         */
/* holds no live prim-water instances or Filament material             */
/* instances to bind anything into.                                    */
/* ------------------------------------------------------------------ */

LpStatus lp_env_map_bind_resolve(LpTextureHandle texture,
                                 LpTextureHandle applied,
                                 LpEnvironmentMapBind* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* Same identity (including null-to-null): no change —
     * the instance already shows the right thing, and the
     * flag is never re-set. */
    if (texture == applied) {
        out->changed = 0;
        out->texture = nullptr;
        out->use_environment_map = 0;
        return LP_OK;
    }
    if (texture != nullptr) {
        /* A real texture after anything else: bind it,
         * flag 1. */
        out->changed = 1;
        out->texture = texture;
        out->use_environment_map = 1;
        return LP_OK;
    }
    /* Null after a real texture: restore the white
     * placeholder, flag 0 — the analytic path resumes. */
    out->changed = 1;
    out->texture = nullptr;
    out->use_environment_map = 0;
    return LP_OK;
}

LpStatus lp_water_prim_bind_environment_map(LpTextureHandle texture) {
    (void)texture;
    return LP_NOT_LINKED; /* no session: no live prim-water instances */
}

/* ---- Reflections cubemap SOURCE (mirror cycle 93) --------------------- */
/* The ten pure helpers are transcribed function-for-function from
 * :core DynamicCubemap.kt at 84017d51 and computed FOR REAL — the
 * face mapping (OpenGL cubemap convention), the R11F_G11F_B10F
 * packing, the mip-chain box average, and the size accounting.
 * The seven session verbs fail honestly as LP_NOT_LINKED — the
 * base exports no C ABI yet, and the stub holds no Filament
 * engine/scene/texture, no skybox, and no live water material
 * instances to bind anything into. lp_env_reflections_update
 * already stands in the amblit section above and is NOT
 * re-implemented here.
 * ------------------------------------------------------------------ */

int lp_cubemap_levels_for(int size) {
    if (size < 1 || (size & (size - 1)) != 0) return -1;
    int levels = 0;
    for (int s = size; s >= 1; s >>= 1) levels++;
    return levels;
}

int lp_cubemap_level_size(int size, int level) {
    const int levels = lp_cubemap_levels_for(size);
    if (levels < 0 || level < 0 || level >= levels) return -1;
    return size >> level;
}

int lp_cubemap_face_bytes(int size, int level) {
    const int s = lp_cubemap_level_size(size, level);
    if (s < 0) return -1;
    return s * s * 4;
}

int lp_cubemap_total_bytes(int size) {
    const int levels = lp_cubemap_levels_for(size);
    if (levels < 0) return -1;
    int total = 0;
    for (int level = 0; level < levels; level++)
        total += LP_REFLECTIONS_CUBEMAP_FACE_COUNT *
                 lp_cubemap_face_bytes(size, level);
    return total;
}

int lp_cubemap_face_offset(int size, int level, int face) {
    if (face < 0 || face >= LP_REFLECTIONS_CUBEMAP_FACE_COUNT)
        return -1;
    const int fb = lp_cubemap_face_bytes(size, level);
    if (fb < 0) return -1;
    return face * fb;
}

LpStatus lp_cubemap_face_direction(int face, double u, double v,
                                   double dir[3]) {
    if (dir == nullptr) return LP_INVALID_ARGUMENT;
    if (face < 0 || face >= LP_REFLECTIONS_CUBEMAP_FACE_COUNT)
        return LP_INVALID_ARGUMENT;
    /* sc = 2u-1, tc = 2v-1; OpenGL cubemap convention, exactly
     * as DynamicCubemap.faceDirection writes it. */
    const double sc = 2.0 * u - 1.0;
    const double tc = 2.0 * v - 1.0;
    double d[3];
    switch (face) {
        case LP_CUBEMAP_FACE_POS_X: d[0] = 1.0; d[1] = -tc; d[2] = -sc; break;
        case LP_CUBEMAP_FACE_NEG_X: d[0] = -1.0; d[1] = -tc; d[2] = sc; break;
        case LP_CUBEMAP_FACE_POS_Y: d[0] = sc; d[1] = 1.0; d[2] = tc; break;
        case LP_CUBEMAP_FACE_NEG_Y: d[0] = sc; d[1] = -1.0; d[2] = -tc; break;
        case LP_CUBEMAP_FACE_POS_Z: d[0] = sc; d[1] = -tc; d[2] = 1.0; break;
        default: d[0] = -sc; d[1] = -tc; d[2] = -1.0; break; /* NEG_Z */
    }
    const double len = std::sqrt(d[0] * d[0] + d[1] * d[1] +
                                 d[2] * d[2]);
    dir[0] = d[0] / len;
    dir[1] = d[1] / len;
    dir[2] = d[2] / len;
    return LP_OK;
}

namespace {

/* DynamicCubemap.maxField(mantissaBits): the largest finite
 * field — exponent 30, mantissa all 1s. */
uint32_t cubemap_max_field(int mantissa_bits) {
    return (static_cast<uint32_t>(30) << mantissa_bits) |
           ((static_cast<uint32_t>(1) << mantissa_bits) - 1);
}

} /* namespace */

uint32_t lp_cubemap_pack_channel(float value, int mantissa_bits) {
    if (mantissa_bits != 5 && mantissa_bits != 6) return 0;
    /* Zero, negative and NaN pack to zero: !(value > 0f)
     * is true for all three, exactly like the trunk. */
    if (!(value > 0.0f)) return 0;
    if (std::isinf(value)) return cubemap_max_field(mantissa_bits);
    uint32_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    int exp = static_cast<int>((bits >> 23) & 0xFF) - 127;
    const uint32_t mantissa = bits & 0x7FFFFF;
    const int shift = 23 - mantissa_bits;
    /* Round half-up, with carry into the exponent. */
    uint32_t m = (mantissa +
                  (static_cast<uint32_t>(1) << (shift - 1))) >>
                 shift;
    if (m == (static_cast<uint32_t>(1) << mantissa_bits)) {
        m = 0;
        exp++;
    }
    const int exp_field = exp + 15;
    if (exp_field <= 0) return 0;
    if (exp_field >= 31) return cubemap_max_field(mantissa_bits);
    return (static_cast<uint32_t>(exp_field) << mantissa_bits) | m;
}

uint32_t lp_cubemap_pack_pixel(float r, float g, float b) {
    const uint32_t rf = lp_cubemap_pack_channel(r, 6);
    const uint32_t gf = lp_cubemap_pack_channel(g, 6);
    const uint32_t bf = lp_cubemap_pack_channel(b, 5);
    return rf | (gf << 11) | (bf << 22);
}

void lp_cubemap_unpack_pixel(uint32_t packed, float rgb[3]) {
    if (rgb == nullptr) return;
    for (int c = 0; c < 3; c++) {
        const int mantissa_bits = (c == 2) ? 5 : 6;
        const int shift = (c == 0) ? 0 : (c == 1) ? 11 : 22;
        const uint32_t mask =
            (static_cast<uint32_t>(1) << (mantissa_bits + 5)) - 1;
        /* The field is (exponent << mantissa_bits) | mantissa;
         * exponent occupies the top 5 bits of the 11/11/10-bit
         * channel word. */
        const uint32_t field = (packed >> shift) & mask;
        const uint32_t exp_field = field >> mantissa_bits;
        if (exp_field == 0) {
            rgb[c] = 0.0f;
            continue;
        }
        const uint32_t m = field &
            ((static_cast<uint32_t>(1) << mantissa_bits) - 1);
        const double mantissa =
            1.0 + static_cast<double>(m) /
                  static_cast<double>(
                      static_cast<uint32_t>(1) << mantissa_bits);
        rgb[c] = static_cast<float>(
            mantissa * std::pow(2.0, static_cast<int>(exp_field) - 15));
    }
}

void lp_cubemap_box_average(const float a[3], const float b[3],
                            const float c[3], const float d[3],
                            float out[3]) {
    if (a == nullptr || b == nullptr || c == nullptr ||
        d == nullptr || out == nullptr)
        return;
    for (int i = 0; i < 3; i++)
        out[i] = (a[i] + b[i] + c[i] + d[i]) * 0.25f;
}

LpStatus lp_env_reflections_texture(LpTextureHandle* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    (void)out;
    return LP_NOT_LINKED; /* no session: no ReflectionsManager */
}

LpStatus lp_env_reflections_installed(int* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    (void)out;
    return LP_NOT_LINKED; /* no session: no cubemap skybox */
}

LpStatus lp_env_reflections_rebuilds(int* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    (void)out;
    return LP_NOT_LINKED; /* no session: no rebuild counter */
}

LpStatus lp_env_reflections_destroy_retired(void) {
    return LP_NOT_LINKED; /* no session: no retired texture */
}

LpStatus lp_env_reflections_uninstall(void) {
    return LP_NOT_LINKED; /* no session: no cubemap to tear down */
}

LpStatus lp_env_reflections_destroy(void) {
    return LP_NOT_LINKED; /* no session: no manager to destroy */
}

LpStatus lp_region_water_bind_environment_map(LpTextureHandle texture) {
    (void)texture;
    return LP_NOT_LINKED; /* no session: no region water instance */
}

/* ---- Killer Frost water prims, UNDERWATER VARIANT (mirror cycle 92) ----
 * lp_water_prim_eye_inside_volume is transcribed
 * function-for-function from :core WaterPrimRender.
 * isEyeInsideVolume + rayHitsTriangle + worldVertex at
 * 84017d51 and computed FOR REAL — the fixed tilted ray
 * (1, 0.317, 0.113), normalised; Möller–Trumbore with
 * |det| < 1e-8 a miss and t > 1e-4; the eye at or above
 * the level never inside. lp_water_prim_underwater_
 * effect is WaterPrimRenderer.isUnderwaterEffect.
 * lp_water_prim_eye_inside_mesh and lp_water_prim_swap_
 * underwater are session verbs and fail honestly as
 * LP_NOT_LINKED — the base exports no C ABI yet, and
 * the stub holds no live PrimMesh, draw set, or
 * Filament material instances to swap anything into.
 * ------------------------------------------------------------------ */

/* Möller–Trumbore: does the ray from origin along dir hit
 * the triangle a/b/c ahead of the origin? */
static bool wp_ray_hits_triangle(const float origin[3], const float dir[3],
                                 const float a[3], const float b[3],
                                 const float c[3]) {
    float e1[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
    float e2[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
    /* p = dir x e2 */
    float p[3] = {dir[1] * e2[2] - dir[2] * e2[1],
                  dir[2] * e2[0] - dir[0] * e2[2],
                  dir[0] * e2[1] - dir[1] * e2[0]};
    const float det = e1[0] * p[0] + e1[1] * p[1] + e1[2] * p[2];
    if (std::fabs(det) < LP_WATER_PRIM_RAY_DET_EPS) return false;
    const float inv_det = 1.0f / det;
    float tvec[3] = {origin[0] - a[0], origin[1] - a[1], origin[2] - a[2]};
    const float u = (tvec[0] * p[0] + tvec[1] * p[1] + tvec[2] * p[2]) * inv_det;
    if (u < 0.0f || u > 1.0f) return false;
    /* q = tvec x e1 */
    float q[3] = {tvec[1] * e1[2] - tvec[2] * e1[1],
                  tvec[2] * e1[0] - tvec[0] * e1[2],
                  tvec[0] * e1[1] - tvec[1] * e1[0]};
    const float v = (dir[0] * q[0] + dir[1] * q[1] + dir[2] * q[2]) * inv_det;
    if (v < 0.0f || u + v > 1.0f) return false;
    return (e2[0] * q[0] + e2[1] * q[1] + e2[2] * q[2]) * inv_det >
           LP_WATER_PRIM_RAY_T_MIN;
}

int lp_water_prim_eye_inside_volume(const float* local_triangles,
                                    int triangle_count,
                                    const float eye[3],
                                    float water_level,
                                    const float world_position[3],
                                    const float world_rotation[4],
                                    const float scale[3]) {
    if (local_triangles == nullptr || eye == nullptr ||
        world_position == nullptr || world_rotation == nullptr ||
        scale == nullptr || triangle_count <= 0) {
        return 0;
    }
    /* The eye at or above the level is never inside,
     * whatever the mesh says — the water only fills up
     * to the level. */
    if (eye[2] >= water_level) return 0;
    /* The fixed tilted ray, normalised (the trunk's
     * Vec3(1, 0.317, 0.113).normalized()). */
    float dir[3] = {LP_WATER_PRIM_EYE_RAY_X, LP_WATER_PRIM_EYE_RAY_Y,
                    LP_WATER_PRIM_EYE_RAY_Z};
    const float len = std::sqrt(dir[0] * dir[0] + dir[1] * dir[1] +
                                dir[2] * dir[2]);
    dir[0] /= len; dir[1] /= len; dir[2] /= len;
    int crossings = 0;
    for (int t = 0; t < triangle_count; t++) {
        const float* tri = local_triangles + t * 9;
        float world[3][3];
        for (int v = 0; v < 3; v++) {
            /* worldVertex: local -> scaled -> rotated ->
             * translated. */
            float scaled[3] = {tri[v * 3 + 0] * scale[0],
                               tri[v * 3 + 1] * scale[1],
                               tri[v * 3 + 2] * scale[2]};
            float rotated[3];
            wp_quat_rotate(world_rotation, scaled, rotated);
            world[v][0] = world_position[0] + rotated[0];
            world[v][1] = world_position[1] + rotated[1];
            world[v][2] = world_position[2] + rotated[2];
        }
        if (wp_ray_hits_triangle(eye, dir, world[0], world[1], world[2])) {
            crossings++;
        }
    }
    return (crossings % 2) == 1 ? 1 : 0;
}

int lp_water_prim_underwater_effect(int eye_inside,
                                    int has_underwater_effect,
                                    int underwater_effect) {
    /* Absent `U` leaves the effect on; only an explicit
     * U0 turns it off. */
    if (!eye_inside) return 0;
    if (has_underwater_effect && !underwater_effect) return 0;
    return 1;
}

LpStatus lp_water_prim_eye_inside_mesh(const LpWaterPrimMesh* mesh,
                                       const float eye[3],
                                       float water_level,
                                       const float world_position[3],
                                       const float world_rotation[4],
                                       const float scale[3],
                                       int* out) {
    if (mesh == nullptr || eye == nullptr || world_position == nullptr ||
        world_rotation == nullptr || scale == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    (void)water_level;
    return LP_NOT_LINKED; /* no session: no live PrimMesh */
}

LpStatus lp_water_prim_swap_underwater(LpWaterPrimDrawSet* set,
                                       long local_id,
                                       int underwater) {
    if (set == nullptr) return LP_INVALID_ARGUMENT;
    (void)local_id; (void)underwater;
    return LP_NOT_LINKED; /* no session: no live draw set */
}

/* ------------------------------------------------------------------
 * Killer Frost water prims: S/W/O RENDERER KEYS (mirror cycle 94).
 * The four pure helpers are transcribed function-for-function
 * from :core WaterPrimWind at 1e424b26 and computed FOR REAL —
 * resolve() is the yaw-then-wind-then-speed chain
 * (lp_water_prim_rotate_wave_direction for the yaw leg, then
 * the 2D wind rotation, then the W scale), scaledTime is the
 * S-scaled elapsed time. The per-sync application lives
 * inside lp_water_prim_draw_sync (already declared, still
 * LP_NOT_LINKED) — the stub holds no live draw set, so
 * there is no session verb to fail honestly here.
 * ------------------------------------------------------------------ */

float lp_water_prim_wind_clamp_speed(float speed) {
    if (speed < LP_WATER_PRIM_WIND_SPEED_MIN) return LP_WATER_PRIM_WIND_SPEED_MIN;
    if (speed > LP_WATER_PRIM_WIND_SPEED_MAX) return LP_WATER_PRIM_WIND_SPEED_MAX;
    return speed;
}

float lp_water_prim_wind_clamp_time_scale(float time_scale) {
    if (time_scale < LP_WATER_PRIM_TIME_SCALE_MIN) return LP_WATER_PRIM_TIME_SCALE_MIN;
    if (time_scale > LP_WATER_PRIM_TIME_SCALE_MAX) return LP_WATER_PRIM_TIME_SCALE_MAX;
    return time_scale;
}

LpStatus lp_water_prim_wind_resolve(const float large_local[2],
                                    const float small_local[2],
                                    const float rotation[4],
                                    int has_wind_speed,
                                    float wind_speed,
                                    int has_wind_rotation,
                                    float wind_rotation,
                                    int has_time_scale,
                                    float time_scale,
                                    LpWaterPrimWindResolved* out) {
    if (large_local == nullptr || small_local == nullptr ||
        rotation == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* W: absent = 1, coerced to [0.1, 50]. O: absent = 0
     * degrees, NOT clamped — cos/sin are periodic. S:
     * absent = 1, coerced to [0, 4]. */
    const float speed = lp_water_prim_wind_clamp_speed(
        has_wind_speed ? wind_speed : LP_WATER_PRIM_WIND_SPEED_DEFAULT);
    const float angle = (has_wind_rotation
                             ? wind_rotation
                             : LP_WATER_PRIM_WIND_ROTATION_DEFAULT) *
                        3.141592653589793f / 180.0f;
    const float cos_a = std::cos(angle);
    const float sin_a = std::sin(angle);
    /* One direction through the chain: prim-local -> world
     * (the prim's yaw, via the cycle-87 helper — the full
     * Quat.rotate, truncated to x/y) -> wind rotation ->
     * scaled by the wind speed. */
    const float* locals[2] = {large_local, small_local};
    float* dirs[2] = {out->large_direction, out->small_direction};
    for (int i = 0; i < 2; i++) {
        float world[2];
        LpStatus rc = lp_water_prim_rotate_wave_direction(locals[i], rotation, world);
        if (rc != LP_OK) return rc;
        const float x = world[0] * cos_a - world[1] * sin_a;
        const float y = world[0] * sin_a + world[1] * cos_a;
        dirs[i][0] = x * speed;
        dirs[i][1] = y * speed;
    }
    out->time_scale = lp_water_prim_wind_clamp_time_scale(
        has_time_scale ? time_scale : LP_WATER_PRIM_TIME_SCALE_DEFAULT);
    return LP_OK;
}

float lp_water_prim_wind_scaled_time(float time_seconds,
                                     int has_time_scale,
                                     float time_scale) {
    return time_seconds * lp_water_prim_wind_clamp_time_scale(
        has_time_scale ? time_scale : LP_WATER_PRIM_TIME_SCALE_DEFAULT);
}

/* ------------------------------------------------------------------
 * W/O CONSUMER (mirror cycle 95, Dec 3, 2026): the lit-program
 * uWaveDir uniforms + normal-map scroll — the CPU-side reference
 * model of water.mat :153-183 + WaterPrimRenderer.updateUniforms
 * :422-443 at 1e424b26. Pure helpers, computed for real: the scroll
 * coordinates, the layer combination, and the per-sync uniform
 * feed. The feed itself is applied inside lp_water_prim_draw_sync
 * (already declared, still LP_NOT_LINKED) — the stub holds no live
 * draw set, so there is no session verb to fail honestly here.
 * ------------------------------------------------------------------ */

LpStatus lp_water_prim_normal_scroll(float world_x,
                                    float world_y,
                                    float u_time,
                                    const float wave_dir1[2],
                                    const float wave_dir2[2],
                                    LpWaterPrimNormalScroll* out) {
    if (wave_dir1 == nullptr || wave_dir2 == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* t = uTime * 0.5 (water.mat :164) — the shader's half, applied
     * to the S-scaled uTime. */
    const float t = u_time * LP_WATER_PRIM_SCROLL_TIME_HALF;
    out->big_wave[0] = world_x * LP_WATER_PRIM_SCROLL_BIG_SCALE_X +
                       wave_dir1[0] * t * LP_WATER_PRIM_SCROLL_BIG_COEFF;
    out->big_wave[1] = world_y * LP_WATER_PRIM_SCROLL_BIG_SCALE_Y +
                       wave_dir1[1] * t * LP_WATER_PRIM_SCROLL_BIG_COEFF;
    out->little_a[0] = world_x * LP_WATER_PRIM_SCROLL_LITTLE_A_SCALE_X +
                       wave_dir2[0] * t * LP_WATER_PRIM_SCROLL_LITTLE_A_COEFF;
    out->little_a[1] = world_y * LP_WATER_PRIM_SCROLL_LITTLE_A_SCALE_Y +
                       wave_dir2[1] * t * LP_WATER_PRIM_SCROLL_LITTLE_A_COEFF;
    out->little_b[0] = world_x * LP_WATER_PRIM_SCROLL_LITTLE_B_SCALE_X +
                       wave_dir1[0] * t * LP_WATER_PRIM_SCROLL_LITTLE_B_COEFF;
    out->little_b[1] = world_y * LP_WATER_PRIM_SCROLL_LITTLE_B_SCALE_Y +
                       wave_dir1[1] * t * LP_WATER_PRIM_SCROLL_LITTLE_B_COEFF;
    return LP_OK;
}

LpStatus lp_water_prim_combine_waves(const float wave1[3],
                                    const float wave2[3],
                                    const float wave3[3],
                                    const float normal_scale_map[3],
                                    float normal_out[3],
                                    float normal_ibl_out[3]) {
    if (wave1 == nullptr || wave2 == nullptr || wave3 == nullptr ||
        normal_scale_map == nullptr || normal_out == nullptr ||
        normal_ibl_out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* wavef = (wave1 + wave2 * 0.4 + wave3 * 0.6) * 0.5
     * (water.mat :176); the main normal is the unscaled field. */
    float wavef[3];
    for (int i = 0; i < 3; i++) {
        wavef[i] = (wave1[i] + wave2[i] * LP_WATER_PRIM_WAVE_MIX_SMALL +
                    wave3[i] * LP_WATER_PRIM_WAVE_MIX_TINY) *
                   LP_WATER_PRIM_WAVE_MIX_HALF;
    }
    /* waveIbl = wavef * uNormalScaleMap, z *= 2.0 (:180-182) —
     * the scale touches only the reflection normal. */
    float wave_ibl[3];
    for (int i = 0; i < 3; i++) {
        wave_ibl[i] = wavef[i] * normal_scale_map[i];
    }
    wave_ibl[2] *= LP_WATER_PRIM_NORMAL_SCALE_MAP_IBL_Z;
    /* normalize both; a degenerate all-zero field yields (0,0,0)
     * rather than NaN — a documented harness guard, not trunk
     * behaviour (the trunk's GLSL normalize of zero is
     * undefined; the sampled field is never exactly zero). */
    const float len2 = wavef[0] * wavef[0] + wavef[1] * wavef[1] +
                       wavef[2] * wavef[2];
    const float len_ibl2 = wave_ibl[0] * wave_ibl[0] +
                           wave_ibl[1] * wave_ibl[1] +
                           wave_ibl[2] * wave_ibl[2];
    if (len2 <= 1e-12f) {
        normal_out[0] = normal_out[1] = normal_out[2] = 0.0f;
    } else {
        const float inv = 1.0f / std::sqrt(len2);
        normal_out[0] = wavef[0] * inv;
        normal_out[1] = wavef[1] * inv;
        normal_out[2] = wavef[2] * inv;
    }
    if (len_ibl2 <= 1e-12f) {
        normal_ibl_out[0] = normal_ibl_out[1] = normal_ibl_out[2] = 0.0f;
    } else {
        const float inv = 1.0f / std::sqrt(len_ibl2);
        normal_ibl_out[0] = wave_ibl[0] * inv;
        normal_ibl_out[1] = wave_ibl[1] * inv;
        normal_ibl_out[2] = wave_ibl[2] * inv;
    }
    return LP_OK;
}

LpStatus lp_water_prim_build_uniform_feed(
    const LpWaterPrimWindResolved* resolved,
    float time_seconds,
    int has_normal_map,
    const float normal_scale_map[3],
    float water_height,
    float pixel_angle,
    LpWaterPrimUniformFeed* out) {
    if (resolved == nullptr || normal_scale_map == nullptr ||
        out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* uTime = time_seconds * resolved->time_scale — the resolver
     * already clamped S to [0, 4], so no second clamp here. */
    out->u_time = time_seconds * resolved->time_scale;
    out->u_wave_dir1[0] = resolved->large_direction[0];
    out->u_wave_dir1[1] = resolved->large_direction[1];
    out->u_wave_dir2[0] = resolved->small_direction[0];
    out->u_wave_dir2[1] = resolved->small_direction[1];
    out->u_use_normal_map = has_normal_map ? 1.0f : 0.0f;
    /* The trunk sets uWaterBlend 0f every sync — one map in both
     * slots, no cross-fade. */
    out->u_water_blend = LP_WATER_PRIM_WATER_BLEND_DEFAULT;
    out->u_normal_scale_map[0] = normal_scale_map[0];
    out->u_normal_scale_map[1] = normal_scale_map[1];
    out->u_normal_scale_map[2] = normal_scale_map[2];
    out->u_water_height = water_height;
    out->u_pixel_angle = pixel_angle;
    return LP_OK;
}

/* ------------------------------------------------------------------
 * T TURBULENCE (mirror cycle 96, Dec 3, 2026): the description's
 * turbulence as uTurbulence — the (1 + T) small-wave boost in
 * water.mat :197 (normal-mapped path) and :246 (analytic
 * slope) at 20ed5243. Pure helpers, computed for real: the
 * clamp (the parser's coerceIn), the per-sync resolve
 * (absent -> 0), the T-aware layer combination, and the
 * analytic slope scale. The per-sync application itself
 * lives inside lp_water_prim_draw_sync (already declared,
 * still LP_NOT_LINKED) — the stub holds no live draw set,
 * so there is no session verb to fail honestly here.
 * ------------------------------------------------------------------ */

float lp_water_prim_turbulence_clamp(float turbulence) {
    /* WaterPrim.kt :105: it.coerceIn(0f, 1f). */
    if (turbulence < LP_WATER_PRIM_TURBULENCE_MIN) {
        return LP_WATER_PRIM_TURBULENCE_MIN;
    }
    if (turbulence > LP_WATER_PRIM_TURBULENCE_MAX) {
        return LP_WATER_PRIM_TURBULENCE_MAX;
    }
    return turbulence;
}

LpStatus lp_water_prim_turbulence_resolve(int has_turbulence,
                                          float turbulence,
                                          LpWaterPrimTurbulence* out) {
    if (out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* WaterPrimRenderer.kt :435: p.turbulence ?: 0f — absent
     * is today's surface exactly. */
    out->value = has_turbulence
                     ? lp_water_prim_turbulence_clamp(turbulence)
                     : LP_WATER_PRIM_TURBULENCE_DEFAULT;
    out->factor = 1.0f + out->value;
    return LP_OK;
}

LpStatus lp_water_prim_turbulence_combine_waves(
    const float wave1[3],
    const float wave2[3],
    const float wave3[3],
    float turbulence,
    const float normal_scale_map[3],
    float normal_out[3],
    float normal_ibl_out[3]) {
    if (wave1 == nullptr || wave2 == nullptr || wave3 == nullptr ||
        normal_scale_map == nullptr || normal_out == nullptr ||
        normal_ibl_out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* wavef = (wave1 + wave2 * 0.4 * (1 + T) + wave3 * 0.6 *
     * (1 + T)) * 0.5 (water.mat :197) — the small waves count
     * relatively stronger; the big wave is never boosted. */
    const float factor =
        1.0f + lp_water_prim_turbulence_clamp(turbulence);
    float wavef[3];
    for (int i = 0; i < 3; i++) {
        wavef[i] = (wave1[i] + wave2[i] * LP_WATER_PRIM_WAVE_MIX_SMALL * factor +
                    wave3[i] * LP_WATER_PRIM_WAVE_MIX_TINY * factor) *
                   LP_WATER_PRIM_WAVE_MIX_HALF;
    }
    /* waveIbl = wavef * uNormalScaleMap, z *= 2.0 (:180-182,
     * same as the cycle-95 combine) — the scale touches only
     * the reflection normal. */
    float wave_ibl[3];
    for (int i = 0; i < 3; i++) {
        wave_ibl[i] = wavef[i] * normal_scale_map[i];
    }
    wave_ibl[2] *= LP_WATER_PRIM_NORMAL_SCALE_MAP_IBL_Z;
    /* normalize both; a degenerate all-zero field yields (0,0,0)
     * rather than NaN — the same documented harness guard as
     * the cycle-95 combine. */
    const float len2 = wavef[0] * wavef[0] + wavef[1] * wavef[1] +
                       wavef[2] * wavef[2];
    const float len_ibl2 = wave_ibl[0] * wave_ibl[0] +
                           wave_ibl[1] * wave_ibl[1] +
                           wave_ibl[2] * wave_ibl[2];
    if (len2 <= 1e-12f) {
        normal_out[0] = normal_out[1] = normal_out[2] = 0.0f;
    } else {
        const float inv = 1.0f / std::sqrt(len2);
        normal_out[0] = wavef[0] * inv;
        normal_out[1] = wavef[1] * inv;
        normal_out[2] = wavef[2] * inv;
    }
    if (len_ibl2 <= 1e-12f) {
        normal_ibl_out[0] = normal_ibl_out[1] = normal_ibl_out[2] = 0.0f;
    } else {
        const float inv = 1.0f / std::sqrt(len_ibl2);
        normal_ibl_out[0] = wave_ibl[0] * inv;
        normal_ibl_out[1] = wave_ibl[1] * inv;
        normal_ibl_out[2] = wave_ibl[2] * inv;
    }
    return LP_OK;
}

LpStatus lp_water_prim_turbulence_analytic_slope(
    float slope_x,
    float slope_y,
    float turbulence,
    float slope_out[2]) {
    if (slope_out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* slope *= 1.0 + uTurbulence (water.mat :246) — after the
     * wave loop, before the normal is built. */
    const float factor =
        1.0f + lp_water_prim_turbulence_clamp(turbulence);
    slope_out[0] = slope_x * factor;
    slope_out[1] = slope_y * factor;
    return LP_OK;
}

/* ------------------------------------------------------------------
 * Analytic four-wave fallback — mirror cycle 97 (Dec 3, 2026):
 * the water.mat :220-254 uUseNormalMap == 0 branch, the
 * web renderer's WATER_WAVES model (WaterPrimRenderer.kt
 * :313-318 wave tables, set once at create; per-sync
 * uTime / uPixelAngle / uFresnelScale / uFresnelOffset).
 * Pure helpers, computed for real. The per-sync
 * application lives inside lp_water_prim_draw_sync
 * (already declared, still LP_NOT_LINKED) — the stub
 * holds no live draw set, so there is no session verb
 * to fail honestly here. The wake is deliberately NOT
 * an input anywhere below: it is accumulated before
 * the branch and added to the already-built normal
 * after it (water.mat :255-260), never scaled by T —
 * see the WAKE EXCLUSION in the header.
 * ------------------------------------------------------------------ */

LpStatus lp_water_prim_analytic_slope(
    const float world_xy[2],
    float distance_to_camera,
    float pixel_angle,
    float view_dir_z,
    float time,
    float turbulence,
    float slope_out[2]) {
    if (world_xy == nullptr || slope_out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* footprint = distanceToCamera * uPixelAngle /
     * max(viewDir.z, 0.1) (water.mat :234) — the 0.1
     * floor is the grazing guard. */
    const float view_z =
        view_dir_z < LP_WATER_PRIM_ANALYTIC_FOOTPRINT_MIN_VIEW_Z
            ? LP_WATER_PRIM_ANALYTIC_FOOTPRINT_MIN_VIEW_Z
            : view_dir_z;
    const float footprint =
        distance_to_camera * pixel_angle / view_z;
    /* Direction pairs, unpacked from the packed
     * uDirection01 / uDirection23 tables (:225-230):
     * dir0 (1, 0.3), dir1 (0.4, 0.75), dir2 (-0.5, 0.7),
     * dir3 (0.63, -0.3). Pinned as set — NOT unit
     * vectors, do not normalise. */
    const float dir_x[4] = {
        LP_WATER_PRIM_ANALYTIC_DIRECTION01[0],
        LP_WATER_PRIM_ANALYTIC_DIRECTION01[2],
        LP_WATER_PRIM_ANALYTIC_DIRECTION23[0],
        LP_WATER_PRIM_ANALYTIC_DIRECTION23[2]};
    const float dir_y[4] = {
        LP_WATER_PRIM_ANALYTIC_DIRECTION01[1],
        LP_WATER_PRIM_ANALYTIC_DIRECTION01[3],
        LP_WATER_PRIM_ANALYTIC_DIRECTION23[1],
        LP_WATER_PRIM_ANALYTIC_DIRECTION23[3]};
    float slope_x = 0.0f;
    float slope_y = 0.0f;
    for (int i = 0; i < 4; i++) {
        /* weight = clamp(1.0 - footprint * frequency[i]
         * / 3.14159, 0.0, 1.0) (:237-238) — the .mat's PI
         * literal, pinned as written. */
        float weight = 1.0f - footprint *
            LP_WATER_PRIM_ANALYTIC_FREQUENCY[i] /
            LP_WATER_PRIM_ANALYTIC_PI;
        if (weight < 0.0f) weight = 0.0f;
        if (weight > 1.0f) weight = 1.0f;
        /* arg = dot(direction[i], vWorld.xy) *
         * frequency[i] + uTime * phase[i] (:239);
         * slope += direction[i] * amplitude[i] *
         * frequency[i] * cos(arg) * weight (:240-241). */
        const float arg =
            (dir_x[i] * world_xy[0] + dir_y[i] * world_xy[1]) *
                LP_WATER_PRIM_ANALYTIC_FREQUENCY[i] +
            time * LP_WATER_PRIM_ANALYTIC_PHASE[i];
        const float term =
            LP_WATER_PRIM_ANALYTIC_AMPLITUDE[i] *
            LP_WATER_PRIM_ANALYTIC_FREQUENCY[i] *
            std::cos(arg) * weight;
        slope_x += dir_x[i] * term;
        slope_y += dir_y[i] * term;
    }
    /* slope *= 1.0 + uTurbulence (:245) — after the wave
     * loop, before the normal is built; the SAME factor
     * cycle 96 pinned for both paths. */
    const float factor =
        1.0f + lp_water_prim_turbulence_clamp(turbulence);
    slope_out[0] = slope_x * factor;
    slope_out[1] = slope_y * factor;
    return LP_OK;
}

LpStatus lp_water_prim_analytic_fresnel(
    const float normal[3],
    const float view_dir[3],
    float fresnel_offset,
    float fresnel_scale,
    float* reflectance_out) {
    if (normal == nullptr || view_dir == nullptr ||
        reflectance_out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* cosV = max(dot(normal, viewDir), 0.0) (:248) —
     * the .mat clamps below only; the dot of two unit
     * vectors needs no upper clamp, and none is added. */
    float cos_v = normal[0] * view_dir[0] +
                  normal[1] * view_dir[1] +
                  normal[2] * view_dir[2];
    if (cos_v < 0.0f) cos_v = 0.0f;
    /* f1 = clamp(uFresnelOffset - uFresnelScale * cosV,
     * 0.0, 1.0) (:249-250); reflectance = clamp(f1 * f1
     * * 4.0, 0.0, 1.0) (:251). The normal here is the
     * PRE-WAKE analytic normal — the fresnel is computed
     * before the wake is applied (:255-260). */
    float f1 = fresnel_offset - fresnel_scale * cos_v;
    if (f1 < 0.0f) f1 = 0.0f;
    if (f1 > 1.0f) f1 = 1.0f;
    float reflectance = f1 * f1 * 4.0f;
    if (reflectance > 1.0f) reflectance = 1.0f;
    *reflectance_out = reflectance;
    return LP_OK;
}

LpStatus lp_water_prim_analytic_normal(
    const float slope[2],
    float normal_scale,
    float normal_out[3],
    float normal_ibl_out[3]) {
    if (slope == nullptr || normal_out == nullptr ||
        normal_ibl_out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* normal = normalize(vec3(-slope * uNormalScale,
     * 1.0)) (:246-247); normalIbl = normal (:248) — the
     * two are the SAME value in the analytic path. The
     * length is always >= 1 (z is 1.0), so there is no
     * degenerate zero-length case. */
    const float nx = -slope[0] * normal_scale;
    const float ny = -slope[1] * normal_scale;
    const float inv =
        1.0f / std::sqrt(nx * nx + ny * ny + 1.0f);
    normal_out[0] = nx * inv;
    normal_out[1] = ny * inv;
    normal_out[2] = inv;
    normal_ibl_out[0] = normal_out[0];
    normal_ibl_out[1] = normal_out[1];
    normal_ibl_out[2] = normal_out[2];
    return LP_OK;
}
/* ---- Killer Frost water prims: MESH/SCULPT PRIM SUPPLY
 * (mirror cycle 104, Android remote main 3b0b7c70) ----
 * The pure verbs are computed here for real, no base state:
 * triangulated() transcribed function-for-function from
 * PrimMesh.triangulated() in PrimVolume.kt at 3b0b7c70 (one
 * MeshFace per triangle, fresh sequential ids, out-of-range
 * triples dropped, degenerate kept, empty indices mean
 * identity, trailing 1-2 indices dropped); the supply-kind
 * / supply-decision / finite-box-for-supply helpers are the
 * syncWaterPrims branch + the parametric-only finite-box
 * gate at the same commit. lp_water_prim_supply_mesh is a
 * session verb and fails honestly until the export lands. */

static int ms_face_index_count(const LpMeshFace* face) {
    return (face->index_count > 0) ? face->index_count : face->vertex_count;
}

static int ms_face_index_at(const LpMeshFace* face, int i) {
    if (face->index_count > 0) return face->indices[i];
    return i;
}

int lp_prim_mesh_face_triangle_count(const LpMeshFace* face) {
    if (face == nullptr || face->vertex_count < 0 ||
        face->index_count < 0) {
        return -1;
    }
    if (face->index_count > 0 && face->indices == nullptr) return -1;
    if (face->index_count == 0 &&
        (face->positions == nullptr || face->normals == nullptr ||
         face->uvs == nullptr) && face->vertex_count > 0) {
        return -1;
    }
    const int len = ms_face_index_count(face);
    int count = 0;
    for (int i = 0; i + 2 < len; i += 3) {
        const int a = ms_face_index_at(face, i);
        const int b = ms_face_index_at(face, i + 1);
        const int c = ms_face_index_at(face, i + 2);
        if (a >= 0 && a < face->vertex_count &&
            b >= 0 && b < face->vertex_count &&
            c >= 0 && c < face->vertex_count) {
            count++;
        }
    }
    return count;
}

static void ms_copy_triangle(const LpMeshFace* face, int a, int b, int c,
                             int id, LpPrimTriangle* out) {
    const int v[3] = {a, b, c};
    out->triangle_id = id;
    for (int k = 0; k < 3; k++) {
        out->positions[k * 3] = face->positions[v[k] * 3];
        out->positions[k * 3 + 1] = face->positions[v[k] * 3 + 1];
        out->positions[k * 3 + 2] = face->positions[v[k] * 3 + 2];
        out->normals[k * 3] = face->normals[v[k] * 3];
        out->normals[k * 3 + 1] = face->normals[v[k] * 3 + 1];
        out->normals[k * 3 + 2] = face->normals[v[k] * 3 + 2];
        out->uvs[k * 2] = face->uvs[v[k] * 2];
        out->uvs[k * 2 + 1] = face->uvs[v[k] * 2 + 1];
    }
}

LpStatus lp_prim_mesh_triangulate_face(const LpMeshFace* face,
                                       int first_id,
                                       LpPrimTriangle* out,
                                       int out_capacity,
                                       int* out_count) {
    if (face == nullptr || out == nullptr || out_count == nullptr ||
        first_id < 0) {
        return LP_INVALID_ARGUMENT;
    }
    const int count = lp_prim_mesh_face_triangle_count(face);
    if (count < 0) return LP_INVALID_ARGUMENT;
    if (out_capacity < count) {
        *out_count = count;
        return LP_INVALID_ARGUMENT;
    }
    const int len = ms_face_index_count(face);
    int written = 0;
    for (int i = 0; i + 2 < len; i += 3) {
        const int a = ms_face_index_at(face, i);
        const int b = ms_face_index_at(face, i + 1);
        const int c = ms_face_index_at(face, i + 2);
        if (a >= 0 && a < face->vertex_count &&
            b >= 0 && b < face->vertex_count &&
            c >= 0 && c < face->vertex_count) {
            ms_copy_triangle(face, a, b, c, first_id + written,
                             &out[written]);
            written++;
        }
    }
    *out_count = written;
    return LP_OK;
}

LpStatus lp_prim_mesh_triangulate(const LpMeshFace* faces,
                                  int face_count,
                                  LpPrimTriangle* out,
                                  int out_capacity,
                                  int* out_count) {
    if (faces == nullptr || out == nullptr || out_count == nullptr ||
        face_count < 0) {
        return LP_INVALID_ARGUMENT;
    }
    int total = 0;
    for (int f = 0; f < face_count; f++) {
        const int c = lp_prim_mesh_face_triangle_count(&faces[f]);
        if (c < 0) return LP_INVALID_ARGUMENT;
        total += c;
    }
    if (out_capacity < total) {
        *out_count = total;
        return LP_INVALID_ARGUMENT;
    }
    int written = 0;
    for (int f = 0; f < face_count; f++) {
        int n = 0;
        const LpStatus rc = lp_prim_mesh_triangulate_face(
            &faces[f], written, &out[written], total - written, &n);
        if (rc != LP_OK) return rc;
        written += n;
    }
    *out_count = written;
    return LP_OK;
}

LpStatus lp_prim_mesh_bounds(const LpPrimTriangle* triangles,
                             int triangle_count,
                             float bounds[6]) {
    if (triangles == nullptr || bounds == nullptr ||
        triangle_count <= 0) {
        return LP_INVALID_ARGUMENT;
    }
    bounds[0] = bounds[3] = triangles[0].positions[0];
    bounds[1] = bounds[4] = triangles[0].positions[1];
    bounds[2] = bounds[5] = triangles[0].positions[2];
    for (int t = 0; t < triangle_count; t++) {
        for (int v = 0; v < 3; v++) {
            const float x = triangles[t].positions[v * 3];
            const float y = triangles[t].positions[v * 3 + 1];
            const float z = triangles[t].positions[v * 3 + 2];
            if (x < bounds[0]) bounds[0] = x;
            if (x > bounds[3]) bounds[3] = x;
            if (y < bounds[1]) bounds[1] = y;
            if (y > bounds[4]) bounds[4] = y;
            if (z < bounds[2]) bounds[2] = z;
            if (z > bounds[5]) bounds[5] = z;
        }
    }
    return LP_OK;
}

LpMeshSupplyKind lp_prim_mesh_supply_kind(int has_sculpt,
                                         int sculpt_type) {
    if (!has_sculpt) return LP_MESH_SUPPLY_PARAMETRIC;
    if (sculpt_type == LP_SCULPT_TYPE_MESH) return LP_MESH_SUPPLY_MESH;
    return LP_MESH_SUPPLY_SCULPT;
}

LpMeshSupplyKind lp_water_prim_supply_decision(int has_sculpt,
                                              int sculpt_type,
                                              int asset_ready) {
    if (!has_sculpt) return LP_MESH_SUPPLY_PARAMETRIC;
    if (!asset_ready) return LP_MESH_SUPPLY_PENDING;
    if (sculpt_type == LP_SCULPT_TYPE_MESH) return LP_MESH_SUPPLY_MESH;
    return LP_MESH_SUPPLY_SCULPT;
}

int lp_water_prim_is_finite_box_for_supply(int has_sculpt,
                                           const LpPrimParams* params,
                                           const float quat[4]) {
    if (has_sculpt) return 0;
    if (params == nullptr || quat == nullptr) return 0;
    return lp_water_prim_is_untortured_box(params) &&
           lp_water_prim_is_yaw_only(quat);
}

LpStatus lp_water_prim_supply_mesh(const char* asset_id,
                                   int sculpt_type,
                                   float distance,
                                   const LpWaterPrimMesh** out) {
    (void)asset_id; (void)sculpt_type; (void)distance; (void)out;
    return LP_NOT_LINKED; /* no session: no fetchers, no PrimMesh */
}

/* ------------------------------------------------------------------
 * Y DYNAMIC WAVES (mirror cycle 105, Dec 3, 2026): the
 * description's dynamic-waves toggle as uDynamicWaves —
 * the wave-time gate in water.mat :189 (normal-mapped
 * scroll time) and :261 (analytic phase) at e32ae6d3.
 * Pure helpers, computed for real: the per-sync resolve
 * (absent -> 1, present 0 -> 0, present 1 -> 1), the two
 * gate formulas, and the region-water constant 1. The
 * per-sync application itself lives inside
 * lp_water_prim_draw_sync (already declared, still
 * LP_NOT_LINKED) — the stub holds no live draw set, so
 * there is no session verb to fail honestly here.
 * ------------------------------------------------------------------ */

float lp_water_prim_dynamic_waves_resolve(int has_dynamic_waves,
                                          int dynamic_waves) {
    /* WaterPrimRenderer.kt :444: if (p.dynamicWaves ==
     * false) 0f else 1f — only an explicit false freezes;
     * absent is today's animated surface. */
    if (has_dynamic_waves && !dynamic_waves) {
        return LP_WATER_PRIM_DYNAMIC_WAVES_FROZEN;
    }
    return LP_WATER_PRIM_DYNAMIC_WAVES_ANIMATED;
}

float lp_water_prim_dynamic_waves_wave_time(float u_time,
                                            float gate) {
    /* water.mat :189: float t = materialParams.uTime *
     * 0.5 * materialParams.uDynamicWaves. */
    return u_time * 0.5f * gate;
}

float lp_water_prim_dynamic_waves_analytic_phase(float u_time,
                                                 float phase,
                                                 float gate) {
    /* water.mat :261: the phase term added to
     * dot(direction[i], vWorld.xy) * frequency[i] —
     * materialParams.uTime * materialParams.uDynamicWaves
     * * phase[i]. */
    return u_time * gate * phase;
}

float lp_water_prim_region_water_dynamic_waves(void) {
    /* EnvironmentRenderer.kt :186: the region water
     * sets uDynamicWaves 1f at creation — it has no
     * description, so it is always animated, and the
     * explicit set does not rely on the .mat default. */
    return LP_WATER_PRIM_DYNAMIC_WAVES_ANIMATED;
}

/* ------------------------------------------------------------------
 * C CAUSTICS (mirror cycle 109, Dec 3, 2026): the
 * description's caustics strength as uCaustics — the
 * surface-caustic shimmer on the refracted colour in
 * water.mat :327-328 at 73c9bdb6. Pure helpers, computed
 * for real: the [0, 10] clamp, the per-sync resolve
 * (absent -> 0, present -> the parsed value), the
 * tilt-squared caustic term from the final (post-wake)
 * normal, and the refracted-only modulation. The
 * per-sync application itself lives inside
 * lp_water_prim_draw_sync (already declared, still
 * LP_NOT_LINKED) — the stub holds no live draw set, so
 * there is no session verb to fail honestly here. The
 * region water never sets uCaustics and stays at the
 * .mat default 0; there is no region-water helper to
 * write — the default IS the contract.
 * ------------------------------------------------------------------ */

float lp_water_prim_caustics_clamp(float caustics) {
    /* WaterPrim.kt :107: coerceIn(0f, 10f) — the parser
     * already coerced the value; this is the same rule,
     * not a second opinion. */
    return wp_clamp(caustics, LP_WATER_PRIM_CAUSTICS_MIN,
                    LP_WATER_PRIM_CAUSTICS_MAX);
}

LpStatus lp_water_prim_caustics_resolve(int has_caustics,
                                        float caustics,
                                        LpWaterPrimCaustics* out) {
    if (out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* WaterPrimRenderer.kt :453: p.caustics ?: 0f —
     * absent is today's colour exactly. */
    if (!has_caustics) {
        out->value = LP_WATER_PRIM_CAUSTICS_DEFAULT;
        out->scale = 0.0f;
        return LP_OK;
    }
    out->value = lp_water_prim_caustics_clamp(caustics);
    out->scale = out->value * 0.1f;
    return LP_OK;
}

float lp_water_prim_caustics_term(float normal_z) {
    /* water.mat :327: float caustic = pow(clamp((1.0 -
     * normal.z) * 4.0, 0.0, 1.0), 2.0); — the clamp
     * happens BEFORE the square, so the term is in
     * [0, 1]: flat water (normal.z = 1) gives 0, a facet
     * tilted to normal.z <= 0.75 gives 1. */
    float tilt = (1.0f - normal_z) * 4.0f;
    if (tilt < 0.0f) tilt = 0.0f;
    if (tilt > 1.0f) tilt = 1.0f;
    return tilt * tilt;
}

LpStatus lp_water_prim_caustics_modulate(
    const float refracted[3],
    float normal_z,
    float caustics,
    float refracted_out[3]) {
    if (refracted == nullptr || refracted_out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* water.mat :328: refracted *= 1.0 +
     * materialParams.uCaustics * 0.1 * caustic; — only
     * the refracted colour is modulated. At C = 0 the
     * factor is exactly 1.0, so the output equals the
     * input; at C = 10 and full tilt the refracted
     * colour doubles. */
    const float factor =
        1.0f + lp_water_prim_caustics_clamp(caustics) * 0.1f *
                   lp_water_prim_caustics_term(normal_z);
    for (int i = 0; i < 3; i++) {
        refracted_out[i] = refracted[i] * factor;
    }
    return LP_OK;
}

/* ------------------------------------------------------------------
 * V VOLUMETRIC LIGHTING (mirror cycle 111, Dec 3, 2026): the
 * description's volumetric flag as uVolumetric + uLightDir —
 * the sun-direction brightening of the underwater fog in
 * underwater.mat :106-109 at 09a2beda. Pure helpers, computed
 * for real: the per-sync resolve (absent -> 0, present 1 ->
 * 1, present 0 -> 0), the sun-alignment term
 * max(dot(view, normalize(lightDir)), 0)^2, and the
 * fog-only modulation with the .mat gate honoured (at V =
 * 0 the term is never computed and the fog is returned
 * unchanged). The per-sync application itself lives inside
 * lp_water_prim_draw_sync (already declared, still
 * LP_NOT_LINKED) — the stub holds no live draw set, so
 * there is no session verb to fail honestly here. The
 * region water never sets uVolumetric or uLightDir and
 * stays at the .mat defaults; there is no region-water
 * helper to write — the defaults ARE the contract.
 * ------------------------------------------------------------------ */

LpStatus lp_water_prim_volumetric_resolve(int has_volumetric_lighting,
                                          int volumetric_lighting,
                                          LpWaterPrimVolumetric* out) {
    if (out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* WaterPrimRenderer.kt :512: if (p.volumetricLighting
     * == true) 1f else 0f — absent is today's fog
     * exactly. */
    if (!has_volumetric_lighting) {
        out->value = LP_WATER_PRIM_VOLUMETRIC_DEFAULT;
        return LP_OK;
    }
    out->value = volumetric_lighting != 0 ? 1.0f : 0.0f;
    return LP_OK;
}

float lp_water_prim_volumetric_term(const float view[3],
                                    const float light_dir[3]) {
    if (view == nullptr || light_dir == nullptr) {
        return 0.0f;
    }
    /* underwater.mat :107: volumetric = pow(max(dot(view,
     * normalize(materialParams.uLightDir)), 0.0), 2.0);
     * `view` is unit by construction in the shader
     * (viewDir is normalized at :65, view = -viewDir at
     * :77); the stub normalizes both inputs defensively
     * so a caller passing raw vectors gets the same
     * term. A zero-length light direction yields 0 —
     * the renderer only ever passes a real E-1
     * direction, and the .mat gate means the term is
     * never computed without one. */
    float vl = std::sqrt(view[0] * view[0] + view[1] * view[1] +
                         view[2] * view[2]);
    float ll = std::sqrt(light_dir[0] * light_dir[0] +
                         light_dir[1] * light_dir[1] +
                         light_dir[2] * light_dir[2]);
    if (vl == 0.0f || ll == 0.0f) {
        return 0.0f;
    }
    float dot = (view[0] * light_dir[0] + view[1] * light_dir[1] +
                 view[2] * light_dir[2]) /
                (vl * ll);
    if (dot < 0.0f) dot = 0.0f;
    if (dot > 1.0f) dot = 1.0f;
    return dot * dot;
}

LpStatus lp_water_prim_volumetric_modulate(
    const float fog[3],
    const float view[3],
    const float light_dir[3],
    int has_volumetric_lighting,
    int volumetric_lighting,
    float fog_out[3]) {
    if (fog == nullptr || fog_out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* underwater.mat :109: color = color * fogD +
     * fogLinear * fogL * (1.0 + materialParams.uVolumetric
     * * volumetric); — only the fog term is modulated.
     * The gate (:106) is honoured: at V = 0 the term is
     * NOT computed (view / light_dir are not read, so
     * they may be NULL) and the fog is returned
     * unchanged; at V = 1 the term is computed from the
     * supplied vectors. */
    LpWaterPrimVolumetric resolved;
    LpStatus st = lp_water_prim_volumetric_resolve(
        has_volumetric_lighting, volumetric_lighting, &resolved);
    if (st != LP_OK) {
        return st;
    }
    float factor = 1.0f;
    if (resolved.value > LP_WATER_PRIM_VOLUMETRIC_GATE) {
        if (view == nullptr || light_dir == nullptr) {
            return LP_INVALID_ARGUMENT;
        }
        factor = 1.0f + resolved.value *
                            lp_water_prim_volumetric_term(view,
                                                          light_dir);
    }
    for (int i = 0; i < 3; i++) {
        fog_out[i] = fog[i] * factor;
    }
    return LP_OK;
}

LpStatus lp_water_prim_refraction_resolve(
    float refraction_above, float refraction_below,
    LpWaterPrimRefractionMode mode,
    int has_depth, float depth,
    int has_dispersion, float dispersion,
    int eye_below_water,
    LpWaterPrimRefractionPlan* out) {
    if (out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* WaterPrimRefraction.resolve (d7fb4747): absent R is
     * SIMPLE — the simple offset is what a first
     * render-target pass can draw. NONE is the parsed
     * "left out", never a mode the pass draws. */
    LpWaterPrimRefractionMode resolved_mode =
        mode == LP_WATER_PRIM_REFRACTION_NONE
            ? LP_WATER_PRIM_REFRACTION_SIMPLE
            : mode;
    /* P coerced to [0,1] here as well as in the parser;
     * channel scales are (1 + P, 1, 1 − P). */
    float p = wp_clamp(has_dispersion ? dispersion : 0.0f,
                       LP_WATER_PRIM_REFRACTION_DISPERSION_MIN,
                       LP_WATER_PRIM_REFRACTION_DISPERSION_MAX);
    /* Active scale by EYE side: `a` above, `b` below —
     * coerced to [0,3] here as well as in the parser. */
    float scale = wp_clamp(
        eye_below_water ? refraction_below : refraction_above,
        LP_WATER_PRIM_REFRACTION_SCALE_MIN,
        LP_WATER_PRIM_REFRACTION_SCALE_MAX);
    out->mode = resolved_mode;
    out->offset_scale = scale;
    out->depth_meters = wp_clamp(
        has_depth ? depth
                  : LP_WATER_PRIM_REFRACTION_DEFAULT_DEPTH_METERS,
        LP_WATER_PRIM_REFRACTION_DEPTH_MIN,
        LP_WATER_PRIM_REFRACTION_DEPTH_MAX);
    out->dispersion = p;
    /* eta is eye-side-aware in IOR mode (UPDATE cycle
     * 118, 11b5e5d2): 1/1.33 air-to-water above the
     * surface, 1.33 water-to-air below it — the shader's
     * refract() takes the plan's eta straight, so the
     * resolver, not the shader, owns the side. SIMPLE
     * carries no Snell computation (has_eta 0, eta
     * 0.0f). */
    out->has_eta =
        resolved_mode == LP_WATER_PRIM_REFRACTION_IOR ? 1 : 0;
    out->eta = out->has_eta
        ? (eye_below_water ? LP_WATER_PRIM_REFRACTION_IOR_VALUE
                           : 1.0f / LP_WATER_PRIM_REFRACTION_IOR_VALUE)
        : 0.0f;
    out->channel_scales[0] = 1.0f + p;
    out->channel_scales[1] = 1.0f;
    out->channel_scales[2] = 1.0f - p;
    return LP_OK;
}

/* ==========================================================================
 * RENDER SETTINGS — mirror cycle 116 (Dec 3, 2026). Pure helpers are
 * computed FOR REAL from the trunk rules pinned in
 * include/linkpoint_base.h; session verbs fail honestly
 * (LP_NOT_LINKED) with the usual echoes. The WRO Choreographer
 * 30 FPS gate is NOT implemented here — it is test-only dead code
 * on the trunk; the live gate is lp_vsync_should_render_frame.
 * ========================================================================== */

/* ---- render-settings clamps ---- */

static float render_clamp_f(float v, float lo, float hi) {
    /* coerceIn on NaN falls to the lower bound; match that. */
    if (std::isnan(v)) return lo;
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static int32_t render_clamp_i(int32_t v, int32_t lo, int32_t hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

int lp_render_clamp_draw_distance(float meters, float* out) {
    if (out == nullptr) return 1;
    *out = render_clamp_f(meters, LP_RENDER_DRAW_DISTANCE_MIN,
                           LP_RENDER_DRAW_DISTANCE_MAX);
    return 0;
}

int lp_render_clamp_max_objects(int count, int* out) {
    if (out == nullptr) return 1;
    *out = render_clamp_i(count, LP_RENDER_MAX_OBJECTS_MIN,
                          LP_RENDER_MAX_OBJECTS_MAX);
    return 0;
}

int lp_render_clamp_lod_factor(float factor, float* out) {
    if (out == nullptr) return 1;
    *out = render_clamp_f(factor, LP_RENDER_LOD_FACTOR_MIN,
                          LP_RENDER_LOD_FACTOR_MAX);
    return 0;
}

/* ---- GraphicsPreset table (WorldRenderOptimization.kt) ---- */

struct RenderPresetRow {
    const char* key;
    const char* label;
    float draw;
    int32_t objs;
    float lod;
    int dyn_res;
    float min_scale;
    int32_t shadow_detail;
    float shadow_scale;
    int glow;
    int sky_ibl;
    int gpu_skin;
    int32_t vram;
    int32_t arc;
};

static const RenderPresetRow kRenderPresets[LP_GRAPHICS_PRESET_COUNT] = {
    {"low", "Low", 64.0f, 500, 0.75f, 1, 0.60f, 0, 0.5f, 0, 0, 1, 128, 50000},
    {"low_mid", "Low-Mid", 96.0f, 750, 1.0f, 1, 0.65f, 0, 0.75f, 0, 1, 1, 192, 80000},
    {"mid", "Mid", 128.0f, 1000, 1.25f, 1, 0.70f, 1, 0.75f, 1, 1, 1, 256, 120000},
    {"mid_high", "Mid-High", 160.0f, 1300, 1.5f, 1, 0.75f, 1, 1.0f, 1, 1, 1, 320, 160000},
    {"high", "High", 224.0f, 1600, 2.0f, 0, 0.85f, 2, 1.0f, 1, 1, 1, 512, 200000},
    {"high_ultra", "High+", 320.0f, 2000, 2.5f, 0, 0.90f, 2, 1.25f, 1, 1, 1, 768, 260000},
    {"ultra", "Ultra", 512.0f, 2500, 4.0f, 0, 1.00f, 2, 1.5f, 1, 1, 1, 1024, 350000},
};

static void render_preset_fill(int level, LpGraphicsQualitySnapshot* out) {
    const RenderPresetRow& r = kRenderPresets[level];
    out->draw_distance_meters = r.draw;
    out->max_drawn_objects = r.objs;
    out->lod_factor = r.lod;
    out->dynamic_resolution_enabled = r.dyn_res;
    out->shadow_detail = r.shadow_detail;
    out->shadow_resolution_scale = r.shadow_scale;
    out->glow_on = r.glow;
    out->dynamic_sky_ibl = r.sky_ibl;
    out->gpu_skinning_enabled = r.gpu_skin;
    out->vram_budget_mb = r.vram;
    out->max_avatar_complexity = r.arc;
}

static int render_preset_level_clamped(int level) {
    if (level < 0) return 0;
    if (level > LP_GRAPHICS_PRESET_COUNT - 1)
        return LP_GRAPHICS_PRESET_COUNT - 1;
    return level;
}

static int render_key_equal_ci(const char* a, const char* b) {
    if (a == nullptr || b == nullptr) return 0;
    while (*a != '\0' && *b != '\0') {
        if (std::tolower((unsigned char)*a) !=
            std::tolower((unsigned char)*b))
            return 0;
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

int lp_render_preset_by_level(int level, LpGraphicsQualitySnapshot* out) {
    if (out == nullptr) return 1;
    render_preset_fill(render_preset_level_clamped(level), out);
    return 0;
}

int lp_render_preset_key(int level, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    const char* key =
        kRenderPresets[render_preset_level_clamped(level)].key;
    std::snprintf(out, out_len, "%s", key);
    return 0;
}

int lp_render_preset_label(int level, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    const char* label =
        kRenderPresets[render_preset_level_clamped(level)].label;
    std::snprintf(out, out_len, "%s", label);
    return 0;
}

int lp_render_preset_by_key(const char* key, int* level_out) {
    if (level_out == nullptr) return 1;
    if (key != nullptr && render_key_equal_ci(key, "balanced")) {
        *level_out = LP_GRAPHICS_PRESET_MID;
        return 0;
    }
    if (key != nullptr) {
        for (int i = 0; i < LP_GRAPHICS_PRESET_COUNT; i++) {
            if (render_key_equal_ci(key, kRenderPresets[i].key)) {
                *level_out = i;
                return 0;
            }
        }
    }
    *level_out = LP_GRAPHICS_PRESET_MID;
    return 0;
}

int lp_render_snapshot_clamped(const LpGraphicsQualitySnapshot* in,
                               LpGraphicsQualitySnapshot* out) {
    if (in == nullptr || out == nullptr) return 1;
    out->draw_distance_meters = render_clamp_f(
        in->draw_distance_meters, LP_RENDER_DRAW_DISTANCE_MIN,
        LP_RENDER_DRAW_DISTANCE_MAX);
    out->max_drawn_objects = render_clamp_i(
        in->max_drawn_objects, LP_RENDER_MAX_OBJECTS_MIN,
        LP_RENDER_MAX_OBJECTS_MAX);
    out->lod_factor = render_clamp_f(in->lod_factor,
                                     LP_RENDER_LOD_FACTOR_MIN,
                                     LP_RENDER_LOD_FACTOR_MAX);
    out->dynamic_resolution_enabled = in->dynamic_resolution_enabled ? 1 : 0;
    out->shadow_detail = render_clamp_i(in->shadow_detail,
                                        LP_RENDER_SHADOW_DETAIL_MIN,
                                        LP_RENDER_SHADOW_DETAIL_MAX);
    out->shadow_resolution_scale = render_clamp_f(
        in->shadow_resolution_scale, LP_RENDER_SHADOW_SCALE_MIN,
        LP_RENDER_SHADOW_SCALE_MAX);
    out->glow_on = in->glow_on ? 1 : 0;
    out->dynamic_sky_ibl = in->dynamic_sky_ibl ? 1 : 0;
    out->gpu_skinning_enabled = in->gpu_skinning_enabled ? 1 : 0;
    out->vram_budget_mb = render_clamp_i(in->vram_budget_mb,
                                         LP_RENDER_VRAM_MIN_MB,
                                         LP_RENDER_VRAM_MAX_MB);
    out->max_avatar_complexity = render_clamp_i(
        in->max_avatar_complexity, LP_RENDER_MAX_ARC_MIN,
        LP_RENDER_MAX_ARC_MAX);
    return 0;
}

int lp_render_snapshot_approx_equals(const LpGraphicsQualitySnapshot* a,
                                     const LpGraphicsQualitySnapshot* b,
                                     int* out) {
    if (a == nullptr || b == nullptr || out == nullptr) return 1;
    *out = (std::fabs(a->draw_distance_meters -
                      b->draw_distance_meters) < 1.0f &&
            a->max_drawn_objects == b->max_drawn_objects &&
            std::fabs(a->lod_factor - b->lod_factor) < 0.05f &&
            a->dynamic_resolution_enabled ==
                b->dynamic_resolution_enabled &&
            a->shadow_detail == b->shadow_detail &&
            std::fabs(a->shadow_resolution_scale -
                      b->shadow_resolution_scale) < 0.05f &&
            a->glow_on == b->glow_on &&
            a->dynamic_sky_ibl == b->dynamic_sky_ibl &&
            a->gpu_skinning_enabled == b->gpu_skinning_enabled &&
            a->vram_budget_mb == b->vram_budget_mb &&
            a->max_avatar_complexity == b->max_avatar_complexity)
               ? 1
               : 0;
    return 0;
}

static int render_preset_matches(const RenderPresetRow& r,
                                 const LpGraphicsQualitySnapshot& s) {
    return (std::fabs(r.draw - s.draw_distance_meters) < 1.0f &&
            r.objs == s.max_drawn_objects &&
            std::fabs(r.lod - s.lod_factor) < 0.05f &&
            r.dyn_res == (s.dynamic_resolution_enabled ? 1 : 0) &&
            r.shadow_detail == s.shadow_detail &&
            r.glow == (s.glow_on ? 1 : 0) &&
            r.sky_ibl == (s.dynamic_sky_ibl ? 1 : 0) &&
            r.gpu_skin == (s.gpu_skinning_enabled ? 1 : 0))
               ? 1
               : 0;
}

int lp_render_matching_preset(const LpGraphicsQualitySnapshot* snapshot,
                              int* level_out) {
    if (snapshot == nullptr || level_out == nullptr) return 1;
    for (int i = 0; i < LP_GRAPHICS_PRESET_COUNT; i++) {
        if (render_preset_matches(kRenderPresets[i], *snapshot)) {
            *level_out = i;
            return 0;
        }
    }
    *level_out = -1;
    return 0;
}

int lp_render_nearest_preset_level(const LpGraphicsQualitySnapshot* snapshot,
                                   int* level_out) {
    if (snapshot == nullptr || level_out == nullptr) return 1;
    int matched = -1;
    if (lp_render_matching_preset(snapshot, &matched) == 0 &&
        matched >= 0) {
        *level_out = matched;
        return 0;
    }
    int best = LP_GRAPHICS_PRESET_MID;
    float best_score = std::numeric_limits<float>::max();
    for (int i = 0; i < LP_GRAPHICS_PRESET_COUNT; i++) {
        const RenderPresetRow& p = kRenderPresets[i];
        float score =
            std::fabs(p.draw - snapshot->draw_distance_meters) / 64.0f +
            std::fabs((float)p.objs -
                      (float)snapshot->max_drawn_objects) /
                400.0f +
            std::fabs(p.lod - snapshot->lod_factor) * 1.2f +
            std::fabs((float)p.shadow_detail -
                      (float)snapshot->shadow_detail) *
                1.6f +
            (p.sky_ibl == (snapshot->dynamic_sky_ibl ? 1 : 0) ? 0.0f
                                                              : 1.2f) +
            (p.glow == (snapshot->glow_on ? 1 : 0) ? 0.0f : 0.8f) +
            (p.dyn_res == (snapshot->dynamic_resolution_enabled ? 1 : 0)
                 ? 0.0f
                 : 0.6f);
        if (score < best_score) {
            best_score = score;
            best = i;
        }
    }
    *level_out = best;
    return 0;
}

int lp_render_dynamic_resolution_min_scale(float draw_distance_meters,
                                           int max_drawn_objects,
                                           float* out) {
    if (out == nullptr) return 1;
    if (draw_distance_meters <= 104.0f || max_drawn_objects <= 750) {
        *out = 0.60f;
    } else if (draw_distance_meters >= 220.0f &&
               max_drawn_objects >= 1600) {
        *out = 0.80f;
    } else {
        *out = LP_RENDER_DYNAMIC_RES_MIN_SCALE_DEFAULT;
    }
    return 0;
}

int lp_render_resolve_resolution_profile(int dynamic_resolution_enabled,
                                         float draw_distance_meters,
                                         int max_drawn_objects,
                                         int battery_saver_enabled,
                                         LpRenderResolutionProfile* out) {
    if (out == nullptr) return 1;
    if (battery_saver_enabled) {
        out->enabled = 1;
        out->min_scale = LP_RENDER_BATTERY_SAVER_MIN_RES_SCALE;
        out->max_scale = LP_RENDER_BATTERY_SAVER_MAX_RES_SCALE;
        out->high_quality_upscaling = 0;
        return 0;
    }
    float min_scale = LP_RENDER_DYNAMIC_RES_MIN_SCALE_DEFAULT;
    if (lp_render_dynamic_resolution_min_scale(
            draw_distance_meters, max_drawn_objects, &min_scale) != 0)
        return 1;
    out->enabled = dynamic_resolution_enabled ? 1 : 0;
    out->min_scale = min_scale;
    out->max_scale = 1.0f;
    out->high_quality_upscaling = 1;
    return 0;
}

int lp_render_should_cast_shadows(int hud, int is_avatar,
                                  float distance_meters,
                                  float bounding_radius_meters,
                                  float draw_distance_meters,
                                  int has_opaque_face, int* out) {
    if (out == nullptr) return 1;
    if (hud) {
        *out = 0;
        return 0;
    }
    if (is_avatar) {
        *out = distance_meters <= LP_RENDER_SHADOW_MAX_CASTER_DISTANCE
                   ? 1
                   : 0;
        return 0;
    }
    float max_shadow = draw_distance_meters * 0.65f;
    if (max_shadow > LP_RENDER_SHADOW_MAX_CASTER_DISTANCE)
        max_shadow = LP_RENDER_SHADOW_MAX_CASTER_DISTANCE;
    if (distance_meters > max_shadow) {
        *out = 0;
        return 0;
    }
    if (bounding_radius_meters < LP_RENDER_SHADOW_TINY_RADIUS &&
        distance_meters > LP_RENDER_SHADOW_TINY_MAX_DISTANCE) {
        *out = 0;
        return 0;
    }
    *out = has_opaque_face ? 1 : 0;
    return 0;
}

int lp_render_avatar_streaming_priority_tier(int is_avatar,
                                             int is_self_avatar,
                                             int is_body_attachment,
                                             int is_self_attachment,
                                             float dist_sq, int* out) {
    if (out == nullptr) return 1;
    if (is_self_avatar || is_self_attachment) {
        *out = 0;
        return 0;
    }
    if ((is_avatar || is_body_attachment) &&
        dist_sq <= LP_RENDER_PRIORITY_AVATAR_RANGE_M *
                       LP_RENDER_PRIORITY_AVATAR_RANGE_M) {
        *out = 1;
        return 0;
    }
    *out = 2;
    return 0;
}

int lp_render_sync_interval_ns(int has_pending_streams, int64_t* out) {
    if (out == nullptr) return 1;
    *out = has_pending_streams ? LP_RENDER_STREAMING_SYNC_INTERVAL_NS
                               : LP_RENDER_IDLE_SYNC_INTERVAL_NS;
    return 0;
}

int lp_render_face_requires_cpu_skinning(int fullbright, float alpha,
                                         int is_invisible, int is_bom,
                                         int texture_has_alpha,
                                         int texture_fully_transparent,
                                         int* out) {
    if (out == nullptr) return 1;
    *out = (fullbright || alpha < 0.99f || is_invisible ||
            (texture_has_alpha && (!is_bom || !texture_fully_transparent)))
               ? 1
               : 0;
    return 0;
}

int lp_render_can_use_opaque_gpu_skinning(int gpu_skinning_enabled,
                                          int material_ready,
                                          int cpu_skin_required,
                                          int bone_count,
                                          int all_faces_rigged,
                                          int any_face_requires_cpu,
                                          int* out) {
    if (out == nullptr) return 1;
    *out = (gpu_skinning_enabled && material_ready &&
            !cpu_skin_required && bone_count >= 1 && bone_count <= 255 &&
            all_faces_rigged && !any_face_requires_cpu)
               ? 1
               : 0;
    return 0;
}

/* ---- VSync ---- */

int lp_vsync_mode_by_key(const char* key, LpVSyncMode* mode_out) {
    if (mode_out == nullptr) return 1;
    if (key != nullptr && render_key_equal_ci(key, "strict")) {
        *mode_out = LP_VSYNC_STRICT;
        return 0;
    }
    if (key != nullptr && render_key_equal_ci(key, "low_latency")) {
        *mode_out = LP_VSYNC_LOW_LATENCY;
        return 0;
    }
    *mode_out = LP_VSYNC_ADAPTIVE;
    return 0;
}

int lp_vsync_mode_key(LpVSyncMode mode, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    const char* key = "adaptive";
    if (mode == LP_VSYNC_STRICT) key = "strict";
    if (mode == LP_VSYNC_LOW_LATENCY) key = "low_latency";
    std::snprintf(out, out_len, "%s", key);
    return 0;
}

int lp_vsync_sanitize_refresh_hz(float raw_hz, float* out) {
    if (out == nullptr) return 1;
    if (std::isnan(raw_hz) || std::isinf(raw_hz) || raw_hz <= 0.0f) {
        *out = LP_VSYNC_REFRESH_DEFAULT;
        return 0;
    }
    *out = render_clamp_f(raw_hz, LP_VSYNC_REFRESH_MIN,
                          LP_VSYNC_REFRESH_MAX);
    return 0;
}

int lp_vsync_divisor_for_target(float refresh_hz, float target_fps,
                                int* out) {
    if (out == nullptr) return 1;
    if (target_fps <= 0.0f) {
        *out = 1;
        return 0;
    }
    int d = (int)std::lround(refresh_hz / target_fps);
    if (d < 1) d = 1;
    if (d > 8) d = 8;
    *out = d;
    return 0;
}

int lp_device_power_is_constrained(const LpDevicePowerState* power,
                                   int* out) {
    if (power == nullptr || out == nullptr) return 1;
    *out = (power->app_battery_saver || power->os_power_save_mode ||
            power->thermal_throttling ||
            (!power->is_charging &&
             power->battery_percent >= 1 &&
             power->battery_percent <=
                 LP_DEVICE_POWER_LOW_BATTERY_PERCENT))
               ? 1
               : 0;
    return 0;
}

int lp_device_power_is_unplugged_normal(const LpDevicePowerState* power,
                                        int* out) {
    if (power == nullptr || out == nullptr) return 1;
    int constrained = 0;
    if (lp_device_power_is_constrained(power, &constrained) != 0)
        return 1;
    *out = (!power->is_charging && !constrained) ? 1 : 0;
    return 0;
}

static void vsync_decision_fill(LpVSyncDecision* out, LpVSyncMode mode,
                                float refresh_hz, int interval,
                                float target_fps, float hint,
                                float head_room, float scale_rate,
                                int history, int fixed_source,
                                int stepped_down,
                                const char* badge_fmt, float badge_hz,
                                const char* badge_suffix) {
    out->mode = mode;
    out->display_refresh_hz = refresh_hz;
    out->vsync_interval = interval;
    out->target_fps = target_fps;
    out->surface_frame_rate_hint = hint;
    out->head_room_ratio = head_room;
    out->scale_rate = scale_rate;
    out->history_size = history;
    out->fixed_source_compatibility = fixed_source;
    out->stepped_down_for_load = stepped_down;
    if (badge_suffix != nullptr) {
        std::snprintf(out->status_badge, sizeof(out->status_badge),
                      badge_fmt, (int)std::lround(badge_hz), badge_suffix);
    } else {
        std::snprintf(out->status_badge, sizeof(out->status_badge),
                      badge_fmt, (int)std::lround(badge_hz));
    }
}

int lp_vsync_resolve(LpVSyncMode mode, float display_refresh_hz,
                     const LpDevicePowerState* power,
                     int stepped_down_for_load,
                     LpVSyncDecision* out) {
    if (power == nullptr || out == nullptr) return 1;
    float refresh = LP_VSYNC_REFRESH_DEFAULT;
    if (lp_vsync_sanitize_refresh_hz(display_refresh_hz, &refresh) != 0)
        return 1;
    const float eco_fps = (float)LP_RENDER_BATTERY_SAVER_TARGET_FPS;

    /* App Battery Saver caps EVERY mode cleanly to 30 FPS. */
    if (power->app_battery_saver) {
        int divisor = 1;
        if (lp_vsync_divisor_for_target(refresh, eco_fps, &divisor) != 0)
            return 1;
        float fps = refresh / (float)divisor;
        if (fps > eco_fps) fps = eco_fps;
        vsync_decision_fill(out, mode, refresh, divisor, fps, eco_fps,
                            0.12f, 0.15f, 12, 1, 0, "Eco %dHz", fps,
                            nullptr);
        return 0;
    }

    if (mode == LP_VSYNC_STRICT) {
        vsync_decision_fill(out, mode, refresh, 1, refresh, refresh,
                            0.15f, 0.125f, 15, 1, 0, "Strict %dHz",
                            refresh, nullptr);
        return 0;
    }

    if (mode == LP_VSYNC_LOW_LATENCY) {
        vsync_decision_fill(out, mode, refresh, 1, refresh, 0.0f, 0.0f,
                            0.20f, 5, 0, 0, "Low-Lat %dHz", refresh,
                            nullptr);
        return 0;
    }

    /* ADAPTIVE. */
    int constrained = 0;
    if (lp_device_power_is_constrained(power, &constrained) != 0)
        return 1;
    if (constrained) {
        int divisor = 1;
        if (lp_vsync_divisor_for_target(refresh, eco_fps, &divisor) != 0)
            return 1;
        float fps = refresh / (float)divisor;
        if (fps > eco_fps) fps = eco_fps;
        const char* reason = "low-bat";
        if (power->thermal_throttling) reason = "thermal";
        else if (power->os_power_save_mode) reason = "saver";
        vsync_decision_fill(out, mode, refresh, divisor, fps, eco_fps,
                            0.12f, 0.15f, 12, 1, 0, "Adapt %dHz (%s)",
                            fps, reason);
        return 0;
    }

    int unplugged_normal = 0;
    if (lp_device_power_is_unplugged_normal(power, &unplugged_normal) != 0)
        return 1;
    if (unplugged_normal) {
        if (refresh >= LP_VSYNC_HIGH_REFRESH_120_THRESHOLD) {
            int divisor = 2;
            if (stepped_down_for_load) {
                if (lp_vsync_divisor_for_target(refresh, eco_fps,
                                                &divisor) != 0)
                    return 1;
                if (divisor < 3) divisor = 3;
            }
            float fps = refresh / (float)divisor;
            vsync_decision_fill(out, mode, refresh, divisor, fps, fps,
                                stepped_down_for_load ? 0.12f : 0.10f,
                                0.16f, 10, 1, stepped_down_for_load,
                                "Adapt %dHz", fps, nullptr);
            return 0;
        }
        if (refresh >= LP_VSYNC_HIGH_REFRESH_90_THRESHOLD) {
            int step_half =
                stepped_down_for_load ||
                (power->battery_percent >= 1 &&
                 power->battery_percent <=
                     LP_DEVICE_POWER_MODERATE_BATTERY_PERCENT);
            int divisor = step_half ? 2 : 1;
            float fps = refresh / (float)divisor;
            /* 90 Hz healthy: divisor stays 1 (90 FPS target); the 60
             * Hz surface hint is a VRR/LTPO hint, NOT a 60 FPS cap. */
            float hint = step_half ? fps : 60.0f;
            vsync_decision_fill(out, mode, refresh, divisor, fps, hint,
                                step_half ? 0.12f : 0.09f, 0.16f, 10,
                                step_half ? 1 : 0, stepped_down_for_load,
                                "Adapt %dHz", fps, nullptr);
            return 0;
        }
        int divisor = stepped_down_for_load ? 2 : 1;
        float fps = refresh / (float)divisor;
        vsync_decision_fill(out, mode, refresh, divisor, fps, fps,
                            stepped_down_for_load ? 0.12f : 0.08f, 0.16f,
                            9, stepped_down_for_load ? 1 : 0,
                            stepped_down_for_load, "Adapt %dHz", fps,
                            nullptr);
        return 0;
    }

    /* Plugged in & cool: native refresh, half-rate only under load. */
    int divisor = stepped_down_for_load ? 2 : 1;
    float fps = refresh / (float)divisor;
    if (stepped_down_for_load) {
        vsync_decision_fill(out, mode, refresh, divisor, fps, fps, 0.12f,
                            0.18f, 11, 1, 1, "Adapt %dHz (load)", fps,
                            nullptr);
    } else {
        vsync_decision_fill(out, mode, refresh, divisor, fps, fps, 0.06f,
                            0.18f, 7, 0, 0, "Adapt %dHz", fps, nullptr);
    }
    return 0;
}

int lp_vsync_load_init(LpVSyncLoadState* state) {
    if (state == nullptr) return 1;
    state->behind_frames = 0;
    state->healthy_frames = 0;
    state->stepped_down = 0;
    state->step_down_behind_frames = LP_VSYNC_STEP_DOWN_BEHIND_FRAMES;
    state->step_up_healthy_frames = LP_VSYNC_STEP_UP_HEALTHY_FRAMES;
    return 0;
}

int lp_vsync_load_record(LpVSyncLoadState* state, int gpu_fallen_behind,
                         int* transitioned_out) {
    if (state == nullptr || transitioned_out == nullptr) return 1;
    *transitioned_out = 0;
    if (gpu_fallen_behind) {
        state->behind_frames++;
        state->healthy_frames = 0;
        if (!state->stepped_down &&
            state->behind_frames >= state->step_down_behind_frames) {
            state->stepped_down = 1;
            *transitioned_out = 1;
        }
    } else {
        state->behind_frames = 0;
        if (state->stepped_down) {
            state->healthy_frames++;
            if (state->healthy_frames >= state->step_up_healthy_frames) {
                state->stepped_down = 0;
                state->healthy_frames = 0;
                *transitioned_out = 1;
            }
        }
    }
    return 0;
}

int lp_vsync_load_reset(LpVSyncLoadState* state) {
    if (state == nullptr) return 1;
    state->behind_frames = 0;
    state->healthy_frames = 0;
    state->stepped_down = 0;
    return 0;
}

int lp_vsync_should_render_frame(int64_t frame_time_nanos,
                                 int64_t last_rendered_frame_nanos,
                                 const LpVSyncDecision* decision,
                                 int capturing_cubemap, int* out) {
    if (decision == nullptr || out == nullptr) return 1;
    if (capturing_cubemap || last_rendered_frame_nanos == 0 ||
        decision->vsync_interval <= 1) {
        *out = 1;
        return 0;
    }
    int64_t elapsed = frame_time_nanos - last_rendered_frame_nanos;
    if (elapsed < 0) {
        *out = 1;
        return 0;
    }
    float fps = decision->target_fps < 1.0f ? 1.0f : decision->target_fps;
    int64_t target_ns = (int64_t)(1000000000.0 / (double)fps);
    int64_t gate = target_ns - LP_VSYNC_FRAME_PACING_TOLERANCE_NS;
    if (gate < 0) gate = 0;
    *out = elapsed >= gate ? 1 : 0;
    return 0;
}

/* ---- predictive preloading tuning ---- */

int lp_predictive_max_requests_per_pass(int battery_saver_enabled,
                                        int* out) {
    if (out == nullptr) return 1;
    *out = battery_saver_enabled ? LP_PREDICTIVE_BATTERY_MAX_REQUESTS
                                 : LP_PREDICTIVE_MAX_REQUESTS_PER_PASS;
    return 0;
}

int lp_predictive_near_halo_radius_meters(int battery_saver_enabled,
                                          float* out) {
    if (out == nullptr) return 1;
    *out = battery_saver_enabled ? LP_PREDICTIVE_BATTERY_HALO_RADIUS_M
                                 : LP_PREDICTIVE_NEAR_HALO_RADIUS_M;
    return 0;
}

int lp_predictive_effective_interval_ms(int significant_move,
                                        int64_t* out) {
    if (out == nullptr) return 1;
    *out = significant_move ? LP_PREDICTIVE_MIN_INTERVAL_MS / 2
                            : LP_PREDICTIVE_MIN_INTERVAL_MS;
    return 0;
}

int lp_predictive_outer_range_meters(float draw_distance_meters,
                                     float* out) {
    if (out == nullptr) return 1;
    /* Trunk (PredictiveTexturePreloader.kt): outerFar =
     * minOf(clampedDraw * 1.18f, clampedDraw + 36f), with
     * clampedDraw = drawDistance.coerceAtLeast(16f).
     * CORRECTED cycle 120: cycle 116 computed the SUM
     * (draw * 1.18 + 36) — 160 m gave 224.8 m; the trunk
     * gives min(188.8, 196) = 188.8 m. */
    float draw = draw_distance_meters < 16.0f ? 16.0f : draw_distance_meters;
    float a = draw * LP_PREDICTIVE_OUTER_RANGE_MULT;
    float b = draw + LP_PREDICTIVE_OUTER_RANGE_EXTRA_M;
    *out = a < b ? a : b;
    return 0;
}

int lp_predictive_select_target_mip_dimension(float distance_meters,
                                              float radius_meters,
                                              int is_avatar,
                                              int battery_saver_enabled,
                                              int* out) {
    if (out == nullptr) return 1;
    int raw;
    if (is_avatar) {
        raw = distance_meters <= 28.0f ? LP_PREDICTIVE_MIP_AVATAR_DIM
                                       : LP_PREDICTIVE_MIP_DEFAULT_DIM;
    } else if (distance_meters <= 24.0f ||
               (radius_meters /
                    (distance_meters < 1.0f ? 1.0f : distance_meters)) >=
                   0.14f) {
        raw = LP_PREDICTIVE_MIP_DEFAULT_DIM;
    } else {
        raw = LP_PREDICTIVE_MIP_MIN_DIM;
    }
    if (battery_saver_enabled) {
        int cap = is_avatar ? LP_PREDICTIVE_MIP_DEFAULT_DIM
                            : LP_PREDICTIVE_MIP_MIN_DIM;
        if (raw > cap) raw = cap;
    }
    *out = raw;
    return 0;
}

/* ---- saved-preset JSON codec (fixed schema, fail-open decode) ---- */

int lp_render_preset_name_sanitize(const char* raw, char* out,
                                   size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    out[0] = '\0';
    if (raw == nullptr) return 0;
    /* Trim leading whitespace. */
    while (*raw == ' ' || *raw == '\t' || *raw == '\n' || *raw == '\r')
        raw++;
    /* Copy, collapsing whitespace runs to one space, max 32 chars. */
    size_t n = 0;
    int pending_space = 0;
    int last_was_space = 1; /* leading already trimmed */
    for (const char* p = raw; *p != '\0'; p++) {
        int is_space = (*p == ' ' || *p == '\t' || *p == '\n' ||
                        *p == '\r');
        if (is_space) {
            pending_space = 1;
            continue;
        }
        if (pending_space && !last_was_space) {
            if (n >= LP_RENDER_PRESET_MAX_NAME_LENGTH) break;
            out[n++] = ' ';
        }
        pending_space = 0;
        last_was_space = 0;
        if (n >= LP_RENDER_PRESET_MAX_NAME_LENGTH) break;
        out[n++] = *p;
    }
    out[n] = '\0';
    return 0;
}

static void render_preset_snapshot_defaults(
    LpGraphicsQualitySnapshot* s) {
    s->draw_distance_meters = LP_RENDER_DRAW_DISTANCE_DEFAULT;
    s->max_drawn_objects = LP_RENDER_MAX_OBJECTS_DEFAULT;
    s->lod_factor = LP_RENDER_PREFS_LOD_FACTOR_DEFAULT;
    s->dynamic_resolution_enabled = 1;
    s->shadow_detail = 1;
    s->shadow_resolution_scale = 1.0f;
    s->glow_on = 1;
    s->dynamic_sky_ibl = 1;
    s->gpu_skinning_enabled = 1;
    s->vram_budget_mb = LP_RENDER_VRAM_DEFAULT_MB;
    s->max_avatar_complexity = LP_RENDER_MAX_ARC_DEFAULT;
}

static void render_preset_json_escape(const char* in, char* out,
                                      size_t out_len) {
    size_t n = 0;
    for (const char* p = in; *p != '\0' && n + 2 < out_len; p++) {
        if (*p == '"' || *p == '\\') {
            out[n++] = '\\';
            out[n++] = *p;
        } else if (*p == '\n') {
            out[n++] = '\\';
            out[n++] = 'n';
        } else if (*p == '\t') {
            out[n++] = '\\';
            out[n++] = 't';
        } else {
            out[n++] = *p;
        }
    }
    out[n] = '\0';
}

int lp_render_preset_codec_encode(const LpSavedGraphicsPreset* presets,
                                  int count, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return 1;
    if (presets == nullptr && count > 0) return 1;
    if (count < 0) count = 0;
    if (count > LP_RENDER_PRESET_MAX_SAVED)
        count = LP_RENDER_PRESET_MAX_SAVED;
    std::string json = "[";
    for (int i = 0; i < count; i++) {
        LpGraphicsQualitySnapshot s;
        if (lp_render_snapshot_clamped(&presets[i].snapshot, &s) != 0)
            return 1;
        char name[LP_RENDER_PRESET_MAX_NAME_LENGTH + 1];
        if (lp_render_preset_name_sanitize(presets[i].name, name,
                                           sizeof(name)) != 0)
            return 1;
        char esc[LP_RENDER_PRESET_MAX_NAME_LENGTH * 2 + 8];
        render_preset_json_escape(name, esc, sizeof(esc));
        char entry[512];
        std::snprintf(
            entry, sizeof(entry),
            "%s{\"name\":\"%s\",\"draw\":%.9g,\"objs\":%d,\"lod\":%.9g,"
            "\"dynRes\":%s,\"shadows\":%d,\"shadowScale\":%.9g,"
            "\"glow\":%s,\"skyIbl\":%s,\"gpuSkin\":%s,\"vram\":%d,"
            "\"arc\":%d}",
            i == 0 ? "" : ",", esc, (double)s.draw_distance_meters,
            (int)s.max_drawn_objects, (double)s.lod_factor,
            s.dynamic_resolution_enabled ? "true" : "false",
            (int)s.shadow_detail, (double)s.shadow_resolution_scale,
            s.glow_on ? "true" : "false",
            s.dynamic_sky_ibl ? "true" : "false",
            s.gpu_skinning_enabled ? "true" : "false",
            (int)s.vram_budget_mb, (int)s.max_avatar_complexity);
        json += entry;
    }
    json += "]";
    if (json.size() + 1 > out_len) return 1;
    std::snprintf(out, out_len, "%s", json.c_str());
    return 0;
}

/* Minimal JSON reader for the fixed preset schema: finds "key":value
 * inside one object span. Returns 0 and sets *value_out on success. */
static int render_json_find_key(const char* begin, const char* end,
                                const char* key, const char** value_out) {
    size_t key_len = std::strlen(key);
    for (const char* p = begin; p + key_len + 3 <= end; p++) {
        if (p[0] != '"') continue;
        if (std::strncmp(p + 1, key, key_len) != 0) continue;
        if (p[1 + key_len] != '"') continue;
        const char* q = p + 1 + key_len + 1;
        while (q < end && (*q == ' ' || *q == '\t' || *q == '\n' ||
                           *q == '\r'))
            q++;
        if (q >= end || *q != ':') continue;
        q++;
        while (q < end && (*q == ' ' || *q == '\t' || *q == '\n' ||
                           *q == '\r'))
            q++;
        if (q >= end) return 1;
        *value_out = q;
        return 0;
    }
    return 1;
}

static double render_json_number(const char* v, const char* end,
                                 double fallback) {
    char buf[64];
    size_t n = 0;
    const char* p = v;
    while (p < end && n + 1 < sizeof(buf) &&
           ((*p >= '0' && *p <= '9') || *p == '-' || *p == '+' ||
            *p == '.' || *p == 'e' || *p == 'E'))
        buf[n++] = *p++;
    buf[n] = '\0';
    if (n == 0) return fallback;
    char* stop = nullptr;
    double d = std::strtod(buf, &stop);
    if (stop == buf) return fallback;
    return d;
}

static int render_json_bool(const char* v, const char* end, int fallback) {
    if (v + 4 <= end && std::strncmp(v, "true", 4) == 0) return 1;
    if (v + 5 <= end && std::strncmp(v, "false", 5) == 0) return 0;
    return fallback;
}

static int render_json_string(const char* v, const char* end, char* out,
                              size_t out_len) {
    if (v >= end || *v != '"' || out == nullptr || out_len == 0)
        return 1;
    size_t n = 0;
    const char* p = v + 1;
    while (p < end && *p != '"' && n + 1 < out_len) {
        if (*p == '\\' && p + 1 < end) {
            p++;
            if (*p == 'n') out[n++] = '\n';
            else if (*p == 't') out[n++] = '\t';
            else out[n++] = *p;
            p++;
        } else {
            out[n++] = *p++;
        }
    }
    out[n] = '\0';
    return 0;
}

int lp_render_preset_codec_decode(const char* json,
                                  LpSavedGraphicsPreset* out,
                                  int capacity, int* count_out) {
    if (count_out == nullptr) return 1;
    *count_out = 0;
    if (out == nullptr && capacity > 0) return 1;
    if (json == nullptr) return 0; /* fail-open: empty list */
    while (*json == ' ' || *json == '\t' || *json == '\n' ||
           *json == '\r')
        json++;
    if (*json == '\0' || *json != '[') return 0; /* fail-open */
    const char* end = json + std::strlen(json);
    int count = 0;
    const char* p = json + 1;
    while (p < end && count < LP_RENDER_PRESET_MAX_SAVED &&
           count < capacity) {
        while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' ||
                           *p == '\r' || *p == ','))
            p++;
        if (p >= end || *p == ']') break;
        if (*p != '{') {
            /* Not an object: skip to the next ',' or ']' (fail-open). */
            while (p < end && *p != ',' && *p != ']') p++;
            continue;
        }
        /* Find the matching '}' (no nested objects in this schema). */
        const char* obj_end = p;
        int depth = 0;
        while (obj_end < end) {
            if (*obj_end == '{') depth++;
            else if (*obj_end == '}') {
                depth--;
                if (depth == 0) break;
            }
            obj_end++;
        }
        if (obj_end >= end) break; /* unterminated: stop, fail-open */
        const char* v = nullptr;
        char raw_name[128];
        if (render_json_find_key(p, obj_end, "name", &v) != 0 ||
            render_json_string(v, obj_end, raw_name,
                               sizeof(raw_name)) != 0) {
            p = obj_end + 1;
            continue;
        }
        char name[LP_RENDER_PRESET_MAX_NAME_LENGTH + 1];
        if (lp_render_preset_name_sanitize(raw_name, name,
                                           sizeof(name)) != 0 ||
            name[0] == '\0') {
            p = obj_end + 1;
            continue;
        }
        LpGraphicsQualitySnapshot s;
        render_preset_snapshot_defaults(&s);
        if (render_json_find_key(p, obj_end, "draw", &v) == 0)
            s.draw_distance_meters = (float)render_json_number(
                v, obj_end, s.draw_distance_meters);
        if (render_json_find_key(p, obj_end, "objs", &v) == 0)
            s.max_drawn_objects =
                (int32_t)render_json_number(v, obj_end,
                                            s.max_drawn_objects);
        if (render_json_find_key(p, obj_end, "lod", &v) == 0)
            s.lod_factor =
                (float)render_json_number(v, obj_end, s.lod_factor);
        if (render_json_find_key(p, obj_end, "dynRes", &v) == 0)
            s.dynamic_resolution_enabled = render_json_bool(
                v, obj_end, s.dynamic_resolution_enabled);
        if (render_json_find_key(p, obj_end, "shadows", &v) == 0)
            s.shadow_detail =
                (int32_t)render_json_number(v, obj_end, s.shadow_detail);
        if (render_json_find_key(p, obj_end, "shadowScale", &v) == 0)
            s.shadow_resolution_scale = (float)render_json_number(
                v, obj_end, s.shadow_resolution_scale);
        if (render_json_find_key(p, obj_end, "glow", &v) == 0)
            s.glow_on = render_json_bool(v, obj_end, s.glow_on);
        if (render_json_find_key(p, obj_end, "skyIbl", &v) == 0)
            s.dynamic_sky_ibl =
                render_json_bool(v, obj_end, s.dynamic_sky_ibl);
        if (render_json_find_key(p, obj_end, "gpuSkin", &v) == 0)
            s.gpu_skinning_enabled =
                render_json_bool(v, obj_end, s.gpu_skinning_enabled);
        if (render_json_find_key(p, obj_end, "vram", &v) == 0)
            s.vram_budget_mb =
                (int32_t)render_json_number(v, obj_end, s.vram_budget_mb);
        if (render_json_find_key(p, obj_end, "arc", &v) == 0)
            s.max_avatar_complexity = (int32_t)render_json_number(
                v, obj_end, s.max_avatar_complexity);
        LpGraphicsQualitySnapshot clamped;
        if (lp_render_snapshot_clamped(&s, &clamped) != 0) {
            p = obj_end + 1;
            continue;
        }
        std::snprintf(out[count].name, sizeof(out[count].name), "%s",
                      name);
        out[count].snapshot = clamped;
        count++;
        p = obj_end + 1;
    }
    *count_out = count;
    return 0;
}

/* ---- session verbs (stub: echo defaults / fail honestly) ---- */

static void render_default_settings(LpRenderPrefs* out) {
    render_preset_fill(LP_GRAPHICS_PRESET_MID, &out->snapshot);
    out->vsync_mode = LP_VSYNC_ADAPTIVE;
    out->predictive_texture_preloading = 1;
    out->battery_saver_enabled = 0;
    out->haptic_feedback_enabled = 1;
}

LpStatus lp_render_get_prefs(LpRenderPrefs* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    render_default_settings(out);
    return LP_NOT_LINKED;
}

LpStatus lp_render_set_prefs(const LpRenderPrefs* in) {
    if (in == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_render_get_saved_presets(char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    std::snprintf(out, out_len, "[]");
    return LP_NOT_LINKED;
}

LpStatus lp_render_set_saved_presets(const char* json) {
    if (json == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_render_get_vsync_decision(LpVSyncMode mode,
                                      LpVSyncDecision* out) {
    (void)mode;
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* No live display/power source in the stub: never fabricate. */
    return LP_NOT_LINKED;
}

LpStatus lp_render_get_display_power_telemetry(
    LpDisplayPowerTelemetry* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

/* ==========================================================================
 * WATER RENDER-TARGET PASS — mirror cycle 117 (Dec 3, 2026).
 * Pure helpers are computed FOR REAL from the trunk rules pinned in
 * include/linkpoint_base.h (WaterRenderLayers.kt +
 * RefractionPass.kt, 9ec76b87); the pass lifecycle fails honestly
 * (LP_NOT_LINKED / NULL) — the stub has no Filament engine, so no
 * pass ever exists here. The texture is unconsumed on the trunk:
 * no readback / sampler symbol is implemented, and none is faked.
 * ========================================================================== */

int lp_water_render_layer_mask(uint32_t mask) {
    /* WaterRenderLayers.waterOnlyLayerMask: bits 0-1 replaced
     * by WATER_LAYER_VALUES (0x02), higher bits kept. */
    return static_cast<int>(
        (mask & ~static_cast<uint32_t>(LP_WATER_RENDER_LAYER_SELECT)) |
        static_cast<uint32_t>(LP_WATER_RENDER_LAYER_VALUES));
}

int lp_water_render_layer_is_on_water(uint32_t mask) {
    /* WaterRenderLayers.isOnWaterLayer. */
    return (mask & static_cast<uint32_t>(LP_WATER_RENDER_LAYER_MASK)) != 0
               ? 1
               : 0;
}

int lp_water_render_layer_water_visible(uint32_t visible_layers) {
    /* WaterRenderLayers.waterVisible. */
    return (visible_layers &
            static_cast<uint32_t>(LP_WATER_RENDER_LAYER_MASK)) != 0
               ? 1
               : 0;
}

int lp_water_render_entity_on_water_layer(LpWaterLayerEntity kind) {
    /* The three trunk call sites move; OTHER (and any
     * out-of-range kind) stays on layer 0. The underwater
     * variant is not a kind — it rides the prim surface. */
    switch (kind) {
        case LP_WATER_LAYER_ENTITY_REGION_WATER:
        case LP_WATER_LAYER_ENTITY_PRIM_SURFACE:
        case LP_WATER_LAYER_ENTITY_FINITE_BOX_WALL:
            return 1;
        case LP_WATER_LAYER_ENTITY_OTHER:
        default:
            return 0;
    }
}

LpStatus lp_water_refraction_target_size(
    int viewport_width, int viewport_height,
    int* out_w, int* out_h) {
    if (out_w == nullptr || out_h == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* RefractionPass.resize: integer division, then
     * coerceAtLeast(1) per dimension. C++ int division
     * truncates toward zero exactly like Kotlin's. */
    int w = viewport_width / LP_WATER_REFRACTION_TARGET_DIVISOR;
    int h = viewport_height / LP_WATER_REFRACTION_TARGET_DIVISOR;
    if (w < LP_WATER_REFRACTION_TARGET_MIN_SIZE) {
        w = LP_WATER_REFRACTION_TARGET_MIN_SIZE;
    }
    if (h < LP_WATER_REFRACTION_TARGET_MIN_SIZE) {
        h = LP_WATER_REFRACTION_TARGET_MIN_SIZE;
    }
    *out_w = w;
    *out_h = h;
    return LP_OK;
}

LpStatus lp_water_refraction_target_describe(
    int viewport_width, int viewport_height,
    LpWaterRefractionTarget* out) {
    if (out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    int w = 0, h = 0;
    LpStatus st = lp_water_refraction_target_size(
        viewport_width, viewport_height, &w, &h);
    if (st != LP_OK) {
        return st;
    }
    out->viewport_width = viewport_width;
    out->viewport_height = viewport_height;
    out->target_width = w;
    out->target_height = h;
    /* Fixed trunk shape (RefractionPass.resize): 1 level
     * each; colour RGBA8 + SAMPLEABLE; depth DEPTH24. */
    out->color_levels = 1;
    out->depth_levels = 1;
    out->color_is_rgba8 = 1;
    out->color_sampleable = 1;
    out->depth_is_depth24 = 1;
    return LP_OK;
}

LpWaterRefractionPass* lp_water_refraction_pass_create(void) {
    return nullptr; /* base_not_linked: no Filament engine */
}

void lp_water_refraction_pass_destroy(LpWaterRefractionPass* pass) {
    (void)pass; /* no-op on NULL */
}

LpStatus lp_water_refraction_pass_resize(
    LpWaterRefractionPass* pass,
    int viewport_width, int viewport_height) {
    (void)viewport_width;
    (void)viewport_height;
    if (pass == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_water_refraction_pass_render(LpWaterRefractionPass* pass) {
    if (pass == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

LpStatus lp_water_refraction_pass_is_ready(
    const LpWaterRefractionPass* pass, int* out) {
    if (pass == nullptr || out == nullptr) return LP_INVALID_ARGUMENT;
    return LP_NOT_LINKED;
}

/* ------------------------------------------------------------------ */
/* Screen-space refraction CONSUMPTION (mirror cycle 118, Dec 3,      */
/* 2026: Android commit 11b5e5d2). The bind resolver is transcribed   */
/* function-for-function from the trunk's bindRefractionMap identity  */
/* gate (same three cases as lp_env_map_bind_resolve) and computed    */
/* FOR REAL; the fog factor and the sample-active gate are the         */
/* water.mat fragment formulas, computed FOR REAL (expf, no            */
/* clamping — exactly as the shader). The two bind verbs are session  */
/* verbs and fail honestly as LP_NOT_LINKED — the base exports no      */
/* C ABI yet, and the stub holds no live water material instances.     */
/* The per-sync plan resolution reuses lp_water_prim_refraction_       */
/* resolve (updated this cycle: IOR eta is eye-side-aware); the        */
/* region plan is that same helper called with the EEP scales +        */
/* SIMPLE defaults, so no second resolver exists here.                 */
/* ------------------------------------------------------------------ */

LpStatus lp_water_refraction_bind_resolve(LpTextureHandle texture,
                                          LpTextureHandle applied,
                                          LpWaterRefractionBind* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    /* Same identity (including null-to-null): no change —
     * the instance already shows the right thing, and the
     * flag is never re-set. */
    if (texture == applied) {
        out->changed = 0;
        out->texture = nullptr;
        out->use_refraction = 0;
        return LP_OK;
    }
    if (texture != nullptr) {
        /* A real texture after anything else: bind it,
         * flag 1. */
        out->changed = 1;
        out->texture = texture;
        out->use_refraction = 1;
        return LP_OK;
    }
    /* Null after a real texture: restore the white
     * placeholder, flag 0 — the analytic path resumes. */
    out->changed = 1;
    out->texture = nullptr;
    out->use_refraction = 0;
    return LP_OK;
}

float lp_water_refraction_fog_factor(float fog_density,
                                     float depth_meters) {
    /* water.mat fragment: 1 − exp(−fogDensity * 0.6 * D),
     * the same exponential shape and 0.6 fog-path
     * constant as the opacity term, with the resolved
     * depth D in place of the view-path length. No
     * clamping, exactly as the shader. */
    return 1.0f - std::exp(-fog_density *
                            LP_WATER_REFRACTION_FOG_PATH *
                            depth_meters);
}

int lp_water_refraction_sample_active(float use_refraction) {
    /* water.mat fragment gate: the block runs only while
     * uUseRefraction > 0.5. 0.5 itself does NOT sample. */
    return use_refraction > LP_WATER_REFRACTION_USE_GATE ? 1 : 0;
}

LpStatus lp_region_water_bind_refraction_map(LpTextureHandle texture) {
    (void)texture;
    return LP_NOT_LINKED; /* no session: no region water instance */
}

LpStatus lp_water_prim_bind_refraction_map(LpTextureHandle texture) {
    (void)texture;
    return LP_NOT_LINKED; /* no session: no live prim-water instances */
}

/* ------------------------------------------------------------------ */
/* Per-eye refraction pass (mirror cycle 119, Dec 3, 2026: Android    */
/* commit e5839404). The pure helpers are transcribed from the        */
/* trunk's WorldRenderer.surfaceChanged / doFrame stereo branch and   */
/* computed FOR REAL: the eye-viewport split (odd pixel to the        */
/* right eye), the eye target shape (half the eye viewport via the    */
/* existing target-size helper), the stereo aspect (halfW /           */
/* max(height, 1)), and the null-eye predicate (the trunk's           */
/* `texture?.let { bindWaterRefractionMap(it) }`). The pass-texture   */
/* accessor returns NULL — the stub holds no pass (create returns     */
/* NULL) — and the single call-site bind verb fails honestly as       */
/* LP_NOT_LINKED: no Filament engine, no water material instances.    */
/* ------------------------------------------------------------------ */

LpStatus lp_water_refraction_eye_viewport(
    int viewport_width, int viewport_height,
    LpWaterRefractionEye eye, int* out_w, int* out_h) {
    if (out_w == nullptr || out_h == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    /* surfaceChanged: left is width / 2, right is
     * width − width / 2 — the odd pixel goes to the
     * right eye, so the two widths always sum to the
     * full width. C++ int division truncates toward
     * zero exactly like Kotlin's for non-negative
     * widths; heights pass through unchanged. */
    switch (eye) {
        case LP_WATER_REFRACTION_EYE_LEFT:
            *out_w = viewport_width / 2;
            break;
        case LP_WATER_REFRACTION_EYE_RIGHT:
            *out_w = viewport_width - viewport_width / 2;
            break;
        default:
            return LP_INVALID_ARGUMENT;
    }
    *out_h = viewport_height;
    return LP_OK;
}

LpStatus lp_water_refraction_eye_target_describe(
    int viewport_width, int viewport_height,
    LpWaterRefractionEye eye,
    LpWaterRefractionTarget* out) {
    if (out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    int w = 0, h = 0;
    LpStatus st = lp_water_refraction_eye_viewport(
        viewport_width, viewport_height, eye, &w, &h);
    if (st != LP_OK) {
        return st;
    }
    /* The eye target is half its eye viewport — the
     * same half-res rule as the mono pass, at the
     * stereo aspect. Reuse the target-size helper so
     * the halving + 1×1 floor live in exactly one
     * place. */
    return lp_water_refraction_target_describe(w, h, out);
}

float lp_water_refraction_stereo_aspect(
    int half_width, int viewport_height) {
    /* doFrame stereo branch: halfW / max(height, 1) —
     * the camera is projected at this aspect for both
     * eyes (half_width is the LEFT eye's width). */
    int h = viewport_height < 1 ? 1 : viewport_height;
    return static_cast<float>(half_width) / static_cast<float>(h);
}

int lp_water_refraction_eye_bind_needed(
    LpTextureHandle eye_texture) {
    /* The trunk's `?.let`: a null eye texture is no
     * bind call at all — the current bind is left
     * alone, refraction is never switched off. */
    return eye_texture != nullptr ? 1 : 0;
}

LpTextureHandle lp_water_refraction_pass_texture(
    const LpWaterRefractionPass* pass) {
    (void)pass;
    return nullptr; /* base_not_linked: no pass, no target */
}

LpStatus lp_water_refraction_bind_water_refraction_map(
    LpTextureHandle texture) {
    (void)texture;
    return LP_NOT_LINKED; /* no session: no water material instances */
}

/* ==========================================================================
 * ASSET UPLOAD WORKFLOW — mirror cycle 120 (Dec 3, 2026).
 * Trunk: Linkpoint-Android 6bb511b5, asset-upload half only.
 * Pure helpers are computed for real; the twenty session
 * verbs return LP_NOT_LINKED until the export lands in
 * linkpoint-base. See the header section for the contract,
 * the trunk vectors, and the traps. */
namespace {

/* --- asset-upload helpers (file scope, au_ prefix) --- */

uint16_t au_u16le(const unsigned char* b) {
    return static_cast<uint16_t>(b[0] | (b[1] << 8));
}

uint32_t au_u32le(const unsigned char* b) {
    return static_cast<uint32_t>(b[0]) |
           (static_cast<uint32_t>(b[1]) << 8) |
           (static_cast<uint32_t>(b[2]) << 16) |
           (static_cast<uint32_t>(b[3]) << 24);
}

int32_t au_i32le(const unsigned char* b) {
    return static_cast<int32_t>(au_u32le(b));
}

float au_f32le(const unsigned char* b) {
    uint32_t u = au_u32le(b);
    float f = 0.0f;
    std::memcpy(&f, &u, sizeof(f));
    return f;
}

/* Case-insensitive extension match on the file name
 * (Kotlin substringAfterLast('.') semantics: no dot means
 * the whole name is the extension, so a dot-less name
 * never matches a non-empty ext). */
bool au_has_ext(const char* name, const char* ext) {
    if (name == nullptr || ext == nullptr) return false;
    const char* dot = std::strrchr(name, '.');
    if (dot == nullptr) return false;
    const char* e = dot + 1;
    size_t n = std::strlen(e);
    size_t m = std::strlen(ext);
    if (n != m) return false;
    for (size_t i = 0; i < n; i++) {
        if (std::tolower(static_cast<unsigned char>(e[i])) !=
            std::tolower(static_cast<unsigned char>(ext[i])))
            return false;
    }
    return true;
}

/* Uppercase extension (Kotlin:
 * fileName.substringAfterLast('.', <default>).uppercase() —
 * when there is no dot the DEFAULT is returned, not the
 * whole name). */
void au_ext_upper(const char* name, const char* def, char* out, size_t cap) {
    const char* dot = name != nullptr ? std::strrchr(name, '.') : nullptr;
    const char* s = dot != nullptr ? dot + 1 : def;
    size_t i = 0;
    while (s[i] != '\0' && i + 1 < cap) {
        out[i] = static_cast<char>(
            std::toupper(static_cast<unsigned char>(s[i])));
        i++;
    }
    out[i] = '\0';
}

/* Case-sensitive substring search inside the first
 * `window` bytes of the payload. */
bool au_head_contains(const unsigned char* b, size_t len, size_t window,
                      const char* needle) {
    size_t nlen = std::strlen(needle);
    if (nlen == 0) return true;
    size_t w = len < window ? len : window;
    if (w < nlen) return false;
    for (size_t i = 0; i + nlen <= w; i++) {
        if (std::memcmp(b + i, needle, nlen) == 0) return true;
    }
    return false;
}

/* Case-insensitive substring search inside the first
 * `window` bytes of the payload (the trunk's
 * contains(..., ignoreCase = true)). */
bool au_head_contains_ci(const unsigned char* b, size_t len, size_t window,
                         const char* needle) {
    size_t nlen = std::strlen(needle);
    if (nlen == 0) return true;
    size_t w = len < window ? len : window;
    if (w < nlen) return false;
    for (size_t i = 0; i + nlen <= w; i++) {
        bool match = true;
        for (size_t k = 0; k < nlen; k++) {
            if (std::tolower(b[i + k]) !=
                std::tolower(static_cast<unsigned char>(needle[k]))) {
                match = false;
                break;
            }
        }
        if (match) return true;
    }
    return false;
}

/* Whole-text contains (case-sensitive). */
bool au_text_contains(const unsigned char* b, size_t len, const char* needle) {
    return au_head_contains(b, len, len, needle);
}

/* Does the payload, after leading whitespace, start with
 * the given token (the trunk's trimStart().startsWith)? */
bool au_trimmed_starts_with(const unsigned char* b, size_t len,
                            const char* token) {
    size_t tlen = std::strlen(token);
    size_t i = 0;
    while (i < len && std::isspace(b[i])) i++;
    if (len - i < tlen) return false;
    return std::memcmp(b + i, token, tlen) == 0;
}

bool au_is_power_of_two(int v) {
    return v > 0 && (v & (v - 1)) == 0;
}

/* Count whole-word occurrences of ROOT / JOINT in a BVH
 * text (the trunk's joints count). A word is a run of
 * [A-Za-z0-9_]. */
int au_count_bvh_joints(const unsigned char* b, size_t len) {
    int count = 0;
    size_t i = 0;
    while (i < len) {
        unsigned char c = b[i];
        if (std::isalnum(c) || c == '_') {
            size_t start = i;
            while (i < len &&
                   (std::isalnum(b[i]) || b[i] == '_'))
                i++;
            size_t wlen = i - start;
            if ((wlen == 4 && std::memcmp(b + start, "ROOT", 4) == 0) ||
                (wlen == 5 && std::memcmp(b + start, "JOINT", 5) == 0))
                count++;
        } else {
            i++;
        }
    }
    return count;
}

/* Parse the integer after a "Frames:" key, or -1 when the
 * key is absent or has no digits after it. The trunk's
 * regex is IGNORE_CASE, so the key match is
 * case-insensitive. */
int au_parse_frames_after(const unsigned char* b, size_t len,
                          const char* key) {
    size_t klen = std::strlen(key);
    if (len < klen) return -1;
    for (size_t i = 0; i + klen <= len; i++) {
        if (strncasecmp(reinterpret_cast<const char*>(b + i), key, klen) ==
            0) {
            size_t j = i + klen;
            while (j < len && (b[j] == ' ' || b[j] == '\t')) j++;
            int v = 0;
            bool any = false;
            while (j < len && std::isdigit(b[j])) {
                v = v * 10 + (b[j] - '0');
                any = true;
                j++;
            }
            return any ? v : -1;
        }
    }
    return -1;
}

/* Parse the float after a "Frame Time:" key, or -1.0f
 * when absent / unparseable. */
float au_parse_frame_time_after(const unsigned char* b, size_t len,
                                const char* key) {
    size_t klen = std::strlen(key);
    if (len < klen) return -1.0f;
    for (size_t i = 0; i + klen <= len; i++) {
        if (strncasecmp(reinterpret_cast<const char*>(b + i), key, klen) ==
            0) {
            size_t j = i + klen;
            while (j < len && (b[j] == ' ' || b[j] == '\t')) j++;
            char buf[64];
            size_t n = 0;
            while (j < len && n + 1 < sizeof(buf) &&
                   (std::isdigit(b[j]) || b[j] == '.' || b[j] == '-' ||
                    b[j] == '+' || b[j] == 'e' || b[j] == 'E')) {
                buf[n++] = static_cast<char>(b[j++]);
            }
            buf[n] = '\0';
            if (n == 0) return -1.0f;
            char* end = nullptr;
            double v = std::strtod(buf, &end);
            if (end == buf) return -1.0f;
            return static_cast<float>(v);
        }
    }
    return -1.0f;
}

} // namespace

/* --- Upload kind / detection --- */

LpUploadKind lp_upload_kind_detect(const char* file_name,
                                   const unsigned char* bytes, size_t len,
                                   LpUploadKind fallback) {
    if (lp_upload_is_collada_source(file_name, bytes, len))
        return LP_UPLOAD_KIND_MESH;
    if (au_has_ext(file_name, "glb")) return LP_UPLOAD_KIND_MESH;
    if (len >= 4 && std::memcmp(bytes, "glTF", 4) == 0)
        return LP_UPLOAD_KIND_MESH;
    if (au_has_ext(file_name, "gltf")) {
        if (au_head_contains(bytes, len, 4096, "\"meshes\""))
            return LP_UPLOAD_KIND_MESH;
        return LP_UPLOAD_KIND_MATERIAL;
    }
    if (au_has_ext(file_name, "json")) {
        if (au_head_contains(bytes, len, 2048, "pbrMetallicRoughness") ||
            au_head_contains(bytes, len, 2048, "\"materials\""))
            return LP_UPLOAD_KIND_MATERIAL;
    }
    if (au_has_ext(file_name, "png") || au_has_ext(file_name, "jpg") ||
        au_has_ext(file_name, "jpeg") || au_has_ext(file_name, "webp") ||
        au_has_ext(file_name, "tga") || au_has_ext(file_name, "j2k") ||
        au_has_ext(file_name, "jp2") || au_has_ext(file_name, "bmp"))
        return LP_UPLOAD_KIND_IMAGE;
    if (au_has_ext(file_name, "anim") || au_has_ext(file_name, "bvh"))
        return LP_UPLOAD_KIND_ANIMATION;
    if (au_has_ext(file_name, "wav") || au_has_ext(file_name, "ogg"))
        return LP_UPLOAD_KIND_SOUND;
    if (au_has_ext(file_name, "lsl") || au_has_ext(file_name, "txt"))
        return LP_UPLOAD_KIND_TEXT;
    /* Magic-byte fallback: the trunk requires the full
     * 4-byte PNG signature (89 50 4E 47) and the 3-byte
     * JPEG prefix (FF D8 FF), both gated on size >= 4. */
    if (len >= 4 && bytes[0] == 0x89 && bytes[1] == 0x50 &&
        bytes[2] == 0x4E && bytes[3] == 0x47)
        return LP_UPLOAD_KIND_IMAGE; /* PNG */
    if (len >= 4 && bytes[0] == 0xFF && bytes[1] == 0xD8 &&
        bytes[2] == 0xFF)
        return LP_UPLOAD_KIND_IMAGE; /* JPEG */
    if (len >= 4 &&
        (std::memcmp(bytes, "RIFF", 4) == 0 ||
         std::memcmp(bytes, "OggS", 4) == 0))
        return LP_UPLOAD_KIND_SOUND;
    if (len >= 9 && au_trimmed_starts_with(bytes, len < 64 ? len : 64,
                                           "HIERARCHY"))
        return LP_UPLOAD_KIND_ANIMATION;
    return fallback;
}

int lp_upload_is_collada_source(const char* file_name,
                                 const unsigned char* bytes, size_t len) {
    if (au_has_ext(file_name, "dae")) return 1;
    /* The trunk needs at least 16 bytes before it looks,
     * and the "<COLLADA" match is case-insensitive. */
    if (bytes != nullptr && len >= 16 &&
        au_head_contains_ci(bytes, len, 512, "<COLLADA"))
        return 1;
    return 0;
}

int lp_upload_next_owner_mask(int modify, int copy, int transfer) {
    int mask = LP_UPLOAD_PERM_MOVE;
    if (modify) mask |= LP_UPLOAD_PERM_MODIFY;
    if (copy) mask |= LP_UPLOAD_PERM_COPY;
    if (transfer) mask |= LP_UPLOAD_PERM_TRANSFER;
    /* SL enforces at least Copy OR Transfer on next-owner
     * permissions — when both are off, transfer is forced
     * on (modify is NOT forced). */
    if (!copy && !transfer) mask |= LP_UPLOAD_PERM_TRANSFER;
    return mask;
}

int lp_upload_expected_cost(LpUploadKind kind) {
    switch (kind) {
        case LP_UPLOAD_KIND_MESH: return LP_UPLOAD_COST_MESH;
        case LP_UPLOAD_KIND_IMAGE: return LP_UPLOAD_COST_IMAGE;
        case LP_UPLOAD_KIND_ANIMATION: return LP_UPLOAD_COST_ANIMATION;
        case LP_UPLOAD_KIND_SOUND: return LP_UPLOAD_COST_SOUND;
        case LP_UPLOAD_KIND_MATERIAL: return LP_UPLOAD_COST_MATERIAL;
        case LP_UPLOAD_KIND_TEXT: return LP_UPLOAD_COST_TEXT;
    }
    return 0;
}

int lp_upload_default_folder_type(LpUploadKind kind) {
    switch (kind) {
        case LP_UPLOAD_KIND_MESH: return LP_UPLOAD_FOLDER_MESH;
        case LP_UPLOAD_KIND_IMAGE: return LP_UPLOAD_FOLDER_IMAGE;
        case LP_UPLOAD_KIND_ANIMATION: return LP_UPLOAD_FOLDER_ANIMATION;
        case LP_UPLOAD_KIND_SOUND: return LP_UPLOAD_FOLDER_SOUND;
        case LP_UPLOAD_KIND_MATERIAL: return LP_UPLOAD_FOLDER_MATERIAL;
        case LP_UPLOAD_KIND_TEXT: return LP_UPLOAD_FOLDER_TEXT;
    }
    return 0;
}

int lp_upload_script_folder_type(int is_lsl_script) {
    return is_lsl_script ? LP_UPLOAD_FOLDER_SCRIPT : LP_UPLOAD_FOLDER_TEXT;
}

int lp_upload_is_ready(LpUploadKind kind, LpMeshConversionStage stage,
                       int has_inspection, int has_llmesh,
                       int has_raw_bytes, int has_parse_error) {
    if (has_parse_error) return 0;
    switch (kind) {
        case LP_UPLOAD_KIND_MESH:
            /* The trunk casts the inspection to
             * AssetInspection.Mesh first — no Mesh
             * inspection, no upload, whatever the stage.
             * GLTF_READY implies the conversion produced a
             * .glb (the stage is only reached on success);
             * the caller passes has_llmesh for the non-empty
             * LLMesh bytes. */
            if (!has_inspection) return 0;
            if (stage == LP_MESH_STAGE_GLTF_READY) return has_llmesh ? 1 : 0;
            if (stage == LP_MESH_STAGE_DIRECT_GLTF_READY)
                return has_llmesh ? 1 : 0;
            return 0;
        case LP_UPLOAD_KIND_MATERIAL:
            return (has_inspection && has_raw_bytes) ? 1 : 0;
        default:
            return has_raw_bytes ? 1 : 0;
    }
}

LpStatus lp_upload_format_byte_size(int bytes, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    if (bytes >= 1024 * 1024) {
        std::snprintf(out, out_len, "%.2f MB",
                      static_cast<double>(bytes) / (1024.0 * 1024.0));
    } else if (bytes >= 1024) {
        std::snprintf(out, out_len, "%.1f KB",
                      static_cast<double>(bytes) / 1024.0);
    } else {
        std::snprintf(out, out_len, "%d B", bytes);
    }
    return LP_OK;
}

LpStatus lp_upload_image_inspect(const unsigned char* bytes, size_t len,
                                 const char* file_name, int width_px,
                                 int height_px, LpUploadImageInfo* out) {
    if (bytes == nullptr || out == nullptr) return LP_INVALID_ARGUMENT;
    const char* format = nullptr;
    char ext_upper[32];
    au_ext_upper(file_name, "IMAGE", ext_upper, sizeof(ext_upper));
    if (len >= 4 && bytes[0] == 0x89 && bytes[1] == 0x50) {
        format = "PNG";
    } else if (len >= 3 && bytes[0] == 0xFF && bytes[1] == 0xD8) {
        format = "JPEG";
    } else if (len >= 12 && std::memcmp(bytes, "RIFF", 4) == 0 &&
               std::memcmp(bytes + 8, "WEBP", 4) == 0) {
        format = "WebP";
    } else if (len >= 4 && bytes[0] == 0xFF && bytes[1] == 0x4F) {
        format = "JPEG 2000";
    } else if (au_has_ext(file_name, "tga")) {
        format = "TGA";
    } else if (au_has_ext(file_name, "j2k") ||
               au_has_ext(file_name, "jp2")) {
        format = "JPEG 2000";
    } else {
        format = ext_upper;
    }
    /* %.15s: the format field is 16 bytes; an unknown
     * extension longer than 15 chars truncates (the trunk's
     * known formats are all <= 9 chars). */
    std::snprintf(out->format, sizeof(out->format), "%.15s", format);
    out->width_px = width_px;
    out->height_px = height_px;
    out->byte_size = static_cast<int32_t>(len);
    out->is_power_of_two =
        (au_is_power_of_two(width_px) && au_is_power_of_two(height_px))
            ? 1
            : 0;
    return LP_OK;
}

LpStatus lp_upload_sound_inspect(const unsigned char* bytes, size_t len,
                                 const char* file_name, LpUploadSoundInfo* out) {
    if (bytes == nullptr || out == nullptr) return LP_INVALID_ARGUMENT;
    char ext_upper[32];
    au_ext_upper(file_name, "AUDIO", ext_upper, sizeof(ext_upper));
    out->channels = -1;
    out->sample_rate_hz = -1;
    out->bits_per_sample = -1;
    out->duration_sec = -1.0f;
    out->warning = LP_UPLOAD_SOUND_WARNING_NONE;
    out->byte_size = static_cast<int32_t>(len);

    /* OggS is magic-only in the trunk — a .ogg extension
     * with non-OggS bytes is NOT Ogg. */
    bool is_ogg = len >= 4 && std::memcmp(bytes, "OggS", 4) == 0;
    if (is_ogg) {
        std::snprintf(out->format, sizeof(out->format), "Ogg Vorbis (.ogg)");
        return LP_OK;
    }

    /* WAV needs size >= 44 and the RIFF/WAVE fourccs — the
     * extension alone does not make a WAV. */
    bool is_wav = len >= 44 && std::memcmp(bytes, "RIFF", 4) == 0 &&
                  std::memcmp(bytes + 8, "WAVE", 4) == 0;
    if (!is_wav) {
        std::snprintf(out->format, sizeof(out->format), "%s", ext_upper);
        out->warning = LP_UPLOAD_SOUND_WARNING_UNRECOGNIZED;
        return LP_OK;
    }

    /* RIFF/WAVE chunk walk from offset 12. Chunk step is
     * dataStart + chunkSize + (chunkSize & 1) — odd-sized
     * chunks are word-aligned. chunkSize is SIGNED in the
     * trunk: a negative size breaks the walk; a data chunk
     * is clamped to the bytes actually present. */
    int audio_format = -1;
    int channels = -1;
    int sample_rate = -1;
    int byte_rate = 0;
    int bits = -1;
    int64_t data_bytes = 0;
    size_t pos = 12;
    while (pos + 8 <= len) {
        int32_t chunk_size = au_i32le(bytes + pos + 4);
        size_t data_start = pos + 8;
        if (chunk_size < 0 || data_start > len) break;
        if (std::memcmp(bytes + pos, "fmt ", 4) == 0 && chunk_size >= 16 &&
            data_start + 16 <= len) {
            audio_format = au_u16le(bytes + data_start);
            channels = au_u16le(bytes + data_start + 2);
            sample_rate = static_cast<int>(au_u32le(bytes + data_start + 4));
            byte_rate = static_cast<int>(au_u32le(bytes + data_start + 8));
            bits = au_u16le(bytes + data_start + 14);
        } else if (std::memcmp(bytes + pos, "data", 4) == 0) {
            int64_t avail =
                static_cast<int64_t>(len - data_start);
            data_bytes = chunk_size < avail ? chunk_size : avail;
        }
        size_t next = data_start + static_cast<size_t>(chunk_size) +
                      (static_cast<size_t>(chunk_size) & 1);
        if (next <= pos) break; /* malformed size: stop, do not loop */
        pos = next;
    }

    std::snprintf(out->format, sizeof(out->format), "RIFF WAVE (.wav)");
    out->channels = channels;
    out->sample_rate_hz = sample_rate;
    out->bits_per_sample = bits;
    if (byte_rate > 0 && data_bytes > 0) {
        out->duration_sec =
            static_cast<float>(data_bytes) / static_cast<float>(byte_rate);
    }
    /* Warning order (trunk): not-PCM ONLY when a fmt chunk
     * was actually found and its format is not 1 (a missing
     * fmt chunk leaves audioFormat -1 and warns NOTHING),
     * then too long, then wrong rate. */
    if (audio_format != -1 && audio_format != 1) {
        out->warning = LP_UPLOAD_SOUND_WARNING_NOT_PCM;
    } else if (out->duration_sec > 30.05f) {
        out->warning = LP_UPLOAD_SOUND_WARNING_TOO_LONG;
    } else if (sample_rate >= 0 && sample_rate != 44100) {
        out->warning = LP_UPLOAD_SOUND_WARNING_WRONG_RATE;
    }
    return LP_OK;
}

LpStatus lp_upload_animation_inspect(const unsigned char* bytes, size_t len,
                                     const char* file_name,
                                     LpUploadAnimationInfo* out) {
    if (bytes == nullptr || out == nullptr) return LP_INVALID_ARGUMENT;
    out->joint_count = -1;
    out->frame_count = -1;
    out->duration_sec = -1.0f;
    out->priority = -1;
    out->warning = LP_UPLOAD_ANIMATION_WARNING_NONE;
    out->byte_size = static_cast<int32_t>(len);

    /* The trunk's HIERARCHY check reads the first 4096
     * bytes (not 64 — that window belongs to detectKind). */
    bool is_bvh = au_has_ext(file_name, "bvh") ||
                  au_trimmed_starts_with(bytes, len < 4096 ? len : 4096,
                                         "HIERARCHY");
    if (is_bvh) {
        int joints = au_count_bvh_joints(bytes, len);
        int frames = au_parse_frames_after(bytes, len, "Frames:");
        float frame_time =
            au_parse_frame_time_after(bytes, len, "Frame Time:");
        std::snprintf(out->format, sizeof(out->format),
                      "Biovision Hierarchy (.bvh)");
        /* jointCount is null in the trunk when there are no
         * joints (takeIf { it > 0 }). */
        out->joint_count = joints > 0 ? joints : -1;
        out->frame_count = frames;
        if (frames >= 0 && frame_time > 0.0f) {
            out->duration_sec =
                static_cast<float>(frames) * frame_time;
        }
        if (joints == 0) {
            out->warning = LP_UPLOAD_ANIMATION_WARNING_NO_HIERARCHY;
        } else if (out->duration_sec > 60.5f) {
            out->warning = LP_UPLOAD_ANIMATION_WARNING_TOO_LONG;
        }
        return LP_OK;
    }

    if (len >= 12) {
        /* Binary .anim header, little-endian: version u16,
         * subVersion u16, priority i32, duration f32. */
        int version = au_u16le(bytes);
        int sub_version = au_u16le(bytes + 2);
        int priority = au_i32le(bytes + 4);
        float duration = au_f32le(bytes + 8);
        bool plausible = version == 1 && sub_version == 0 &&
                         priority >= -1 && priority <= 6 &&
                         std::isfinite(duration) && duration >= 0.0f &&
                         duration <= 600.0f;
        std::snprintf(out->format, sizeof(out->format), "%s",
                      plausible ? "Second Life Binary (.anim v1.0)"
                                : "Animation Binary");
        /* Duration and priority are null in the trunk when
         * the header is not plausible (takeIf { plausible }). */
        out->priority = plausible ? priority : -1;
        out->duration_sec = plausible ? duration : -1.0f;
        if (!plausible) {
            out->warning = LP_UPLOAD_ANIMATION_WARNING_BAD_HEADER;
        }
        return LP_OK;
    }

    std::snprintf(out->format, sizeof(out->format), "Animation");
    out->warning = LP_UPLOAD_ANIMATION_WARNING_TOO_SMALL;
    return LP_OK;
}

LpStatus lp_upload_text_inspect(const unsigned char* bytes, size_t len,
                                const char* file_name, LpUploadTextInfo* out) {
    if (bytes == nullptr || out == nullptr) return LP_INVALID_ARGUMENT;
    bool is_lsl = au_has_ext(file_name, "lsl") ||
                  (au_text_contains(bytes, len, "default") &&
                   au_text_contains(bytes, len, "state_entry"));
    int lines = 1;
    for (size_t i = 0; i < len; i++) {
        if (bytes[i] == '\n') lines++;
    }
    out->is_lsl_script = is_lsl ? 1 : 0;
    out->line_count = lines;
    out->char_count = static_cast<int32_t>(len);
    out->byte_size = static_cast<int32_t>(len);
    return LP_OK;
}

int lp_upload_material_looks_valid(const unsigned char* bytes, size_t len) {
    if (bytes == nullptr || len == 0) return 0;
    size_t i = 0;
    while (i < len && std::isspace(bytes[i])) i++;
    return (i < len && bytes[i] == '{') ? 1 : 0;
}

/* --- Collada -> glTF 2.0 --- */

LpStatus lp_collada_axis_transform(float x, float y, float z,
                                   LpColladaUpAxis up, float* out_x,
                                   float* out_y, float* out_z) {
    if (out_x == nullptr || out_y == nullptr || out_z == nullptr)
        return LP_INVALID_ARGUMENT;
    switch (up) {
        case LP_COLLADA_UP_Z_UP:
            *out_x = x;
            *out_y = z;
            *out_z = -y;
            break;
        case LP_COLLADA_UP_X_UP:
            *out_x = -y;
            *out_y = x;
            *out_z = z;
            break;
        default: /* Y_UP and UNKNOWN: unchanged */
            *out_x = x;
            *out_y = y;
            *out_z = z;
            break;
    }
    return LP_OK;
}

float lp_collada_shininess_to_roughness(float shininess, int has_shininess) {
    if (!has_shininess) return 0.85f;
    float r = 1.0f - (shininess / 128.0f) * 0.85f;
    if (r < 0.15f) r = 0.15f;
    if (r > 1.0f) r = 1.0f;
    return r;
}

int lp_collada_glb_header_valid(const unsigned char* bytes, size_t len) {
    if (bytes == nullptr || len < 20) return 0;
    if (au_u32le(bytes) != LP_COLLADA_GLB_MAGIC) return 0;
    if (au_u32le(bytes + 4) != LP_COLLADA_GLB_VERSION) return 0;
    if (au_u32le(bytes + 8) != static_cast<uint32_t>(len)) return 0;
    if (len % 4 != 0) return 0;
    if (au_u32le(bytes + 16) != LP_COLLADA_CHUNK_JSON) return 0;
    uint32_t json_len = au_u32le(bytes + 12);
    if (20 + static_cast<size_t>(json_len) > len) return 0;
    return 1;
}

LpStatus lp_collada_fan_triangulate(const int* vcounts, int vcount_len,
                                    int corner_count, int* out_tris,
                                    int out_cap, int* out_count) {
    if (vcounts == nullptr || out_tris == nullptr || out_count == nullptr ||
        vcount_len < 0 || corner_count < 0 || out_cap < 0)
        return LP_INVALID_ARGUMENT;
    int written = 0;
    int cursor = 0;
    for (int i = 0; i < vcount_len; i++) {
        int vc = vcounts[i];
        if (vc < 0) return LP_INVALID_ARGUMENT;
        if (cursor + vc > corner_count) break;
        for (int k = 1; k <= vc - 2; k++) {
            if (written + 3 > out_cap) return LP_INVALID_ARGUMENT;
            out_tris[written++] = cursor;
            out_tris[written++] = cursor + k;
            out_tris[written++] = cursor + k + 1;
        }
        cursor += vc;
    }
    *out_count = written;
    return LP_OK;
}

LpColladaUpAxis lp_collada_up_axis_from_string(const char* s) {
    if (s == nullptr) return LP_COLLADA_UP_Y_UP;
    while (std::isspace(static_cast<unsigned char>(*s))) s++;
    size_t n = std::strlen(s);
    while (n > 0 &&
           std::isspace(static_cast<unsigned char>(s[n - 1])))
        n--;
    if (n == 0) return LP_COLLADA_UP_Y_UP;
    /* The trunk uppercases the trimmed value before
     * comparing (upAxis.trim().uppercase()), so the match
     * is case-insensitive. */
    if (n == 4 && strncasecmp(s, "Y_UP", 4) == 0)
        return LP_COLLADA_UP_Y_UP;
    if (n == 4 && strncasecmp(s, "Z_UP", 4) == 0)
        return LP_COLLADA_UP_Z_UP;
    if (n == 4 && strncasecmp(s, "X_UP", 4) == 0)
        return LP_COLLADA_UP_X_UP;
    return LP_COLLADA_UP_UNKNOWN;
}

/* --- Mesh upload encoder --- */

int lp_mesh_quantize(float v, float min_v, float max_v) {
    if (max_v <= min_v) return 0;
    float clamped = v < min_v ? min_v : (v > max_v ? max_v : v);
    float scaled = (clamped - min_v) / (max_v - min_v) * 65535.0f;
    int q = static_cast<int>(std::round(scaled));
    if (q < 0) q = 0;
    if (q > 65535) q = 65535;
    return q;
}

LpMeshParser lp_mesh_parse_model_route(const unsigned char* bytes, size_t len,
                                      const char* file_name) {
    if (len >= 4 && std::memcmp(bytes, "glTF", 4) == 0)
        return LP_MESH_PARSER_GLB;
    if (au_has_ext(file_name, "glb")) return LP_MESH_PARSER_GLB;
    if (au_has_ext(file_name, "gltf")) return LP_MESH_PARSER_GLTF_JSON;
    /* First non-whitespace byte '{' means glTF JSON. */
    for (size_t i = 0; i < len; i++) {
        if (std::isspace(bytes[i])) continue;
        if (bytes[i] == '{') return LP_MESH_PARSER_GLTF_JSON;
        break;
    }
    return LP_MESH_PARSER_COLLADA;
}

int lp_mesh_gltf_json_is_embedded(const char* uri) {
    if (uri == nullptr) return 0;
    if (std::strncmp(uri, "data:", 5) != 0) return 0;
    return std::strstr(uri, ";base64,") != nullptr ? 1 : 0;
}

int lp_mesh_submesh_vertex_count_ok(int vert_count) {
    return (vert_count >= 1 && vert_count <= LP_MESH_LLMESH_MAX_VERTICES)
               ? 1
               : 0;
}

/* --- Background asset cache / disk policy --- */

LpStatus lp_asset_cache_bucket_dir_name(LpAssetCacheBucket bucket, char* out,
                                        size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    const char* dir = nullptr;
    switch (bucket) {
        case LP_ASSET_CACHE_BUCKET_SOUNDS: dir = "sounds"; break;
        case LP_ASSET_CACHE_BUCKET_STREAMING: dir = "streaming"; break;
        case LP_ASSET_CACHE_BUCKET_TEXTURES: dir = "textures"; break;
        case LP_ASSET_CACHE_BUCKET_MESHES_ASSETS:
            dir = "meshes_assets";
            break;
        case LP_ASSET_CACHE_BUCKET_GLTF_ASSETS: dir = "gltf_assets"; break;
        case LP_ASSET_CACHE_BUCKET_DOWNLOADS: dir = "downloads"; break;
    }
    if (dir == nullptr) return LP_INVALID_ARGUMENT;
    std::snprintf(out, out_len, "%s", dir);
    return LP_OK;
}

LpStatus lp_asset_cache_bucket_weight(LpAssetCacheBucket bucket, float* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    switch (bucket) {
        case LP_ASSET_CACHE_BUCKET_SOUNDS: *out = 0.08f; return LP_OK;
        case LP_ASSET_CACHE_BUCKET_STREAMING: *out = 0.20f; return LP_OK;
        case LP_ASSET_CACHE_BUCKET_TEXTURES: *out = 0.30f; return LP_OK;
        case LP_ASSET_CACHE_BUCKET_MESHES_ASSETS: *out = 0.20f; return LP_OK;
        case LP_ASSET_CACHE_BUCKET_GLTF_ASSETS: *out = 0.15f; return LP_OK;
        case LP_ASSET_CACHE_BUCKET_DOWNLOADS: *out = 0.07f; return LP_OK;
    }
    return LP_INVALID_ARGUMENT;
}

int lp_asset_cache_bucket_purge_priority(LpAssetCacheBucket bucket) {
    switch (bucket) {
        case LP_ASSET_CACHE_BUCKET_DOWNLOADS: return 0;
        case LP_ASSET_CACHE_BUCKET_SOUNDS: return 1;
        case LP_ASSET_CACHE_BUCKET_STREAMING: return 2;
        case LP_ASSET_CACHE_BUCKET_MESHES_ASSETS: return 3;
        case LP_ASSET_CACHE_BUCKET_TEXTURES: return 4;
        case LP_ASSET_CACHE_BUCKET_GLTF_ASSETS: return 5;
    }
    return -1;
}

int lp_asset_cache_bucket_purges_before(LpAssetCacheBucket a,
                                        LpAssetCacheBucket b) {
    int pa = lp_asset_cache_bucket_purge_priority(a);
    int pb = lp_asset_cache_bucket_purge_priority(b);
    if (pa < 0 || pb < 0) return 0;
    return pa < pb ? 1 : 0;
}

int lp_asset_cache_key_is_wellformed(const char* key, const char* prefix) {
    if (key == nullptr || prefix == nullptr) return 0;
    size_t plen = std::strlen(prefix);
    if (std::strncmp(key, prefix, plen) != 0) return 0;
    const char* hex = key + plen;
    if (std::strlen(hex) != 64) return 0;
    for (int i = 0; i < 64; i++) {
        char c = hex[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f')))
            return 0;
    }
    return 1;
}

LpStatus lp_disk_space_policy_clamp(const LpDiskSpacePolicy* in,
                                    LpDiskSpacePolicy* out) {
    if (in == nullptr || out == nullptr) return LP_INVALID_ARGUMENT;
    out->min_free_disk_bytes =
        in->min_free_disk_bytes < 0 ? 0 : in->min_free_disk_bytes;
    float high = in->high_water_ratio;
    if (high < 0.50f) high = 0.50f;
    if (high > 0.99f) high = 0.99f;
    float low = in->low_water_ratio;
    if (low < 0.25f) low = 0.25f;
    if (low > high) low = high;
    out->high_water_ratio = high;
    out->low_water_ratio = low;
    out->max_asset_age_ms =
        in->max_asset_age_ms < 0 ? 0 : in->max_asset_age_ms;
    out->auto_purge_enabled = in->auto_purge_enabled;
    return LP_OK;
}

LpPurgeReason lp_disk_purge_reason_select(int stale_removed,
                                          int low_disk_removed,
                                          int high_water_removed,
                                          int force_sweep,
                                          int usage_over_high_water) {
    if (low_disk_removed > 0) return LP_PURGE_REASON_LOW_DISK_SPACE;
    if (high_water_removed > 0) {
        if (force_sweep && !usage_over_high_water)
            return LP_PURGE_REASON_MANUAL_MAINTENANCE;
        return LP_PURGE_REASON_CACHE_HIGH_WATER;
    }
    if (stale_removed > 0) return LP_PURGE_REASON_STALE_AGE;
    return LP_PURGE_REASON_NONE;
}

int64_t lp_disk_safety_headroom(int64_t min_free_disk_bytes) {
    if (min_free_disk_bytes <= 0) return 0;
    int64_t headroom = min_free_disk_bytes / 6;
    if (headroom > LP_DISK_POLICY_SAFETY_HEADROOM_CAP_BYTES)
        headroom = LP_DISK_POLICY_SAFETY_HEADROOM_CAP_BYTES;
    return headroom;
}

/* --- Predictive texture preloader --- */

int lp_predictive_significant_move(float speed_mps, float turn_dot) {
    return (speed_mps >= LP_PREDICTIVE_SIGNIFICANT_SPEED_MPS ||
            turn_dot < LP_PREDICTIVE_SIGNIFICANT_TURN_DOT)
               ? 1
               : 0;
}

float lp_predictive_motion_speed(float dist_moved_m, float dt_sec) {
    if (dist_moved_m > LP_PREDICTIVE_TELEPORT_JUMP_METERS) return 0.0f;
    if (dist_moved_m < 0.0f) dist_moved_m = 0.0f;
    float dt = dt_sec;
    if (dt < 0.016f) dt = 0.016f;
    if (dt > 2.0f) dt = 2.0f;
    float speed = dist_moved_m / dt;
    if (speed > LP_PREDICTIVE_MAX_SPEED_MPS)
        speed = LP_PREDICTIVE_MAX_SPEED_MPS;
    return speed;
}

float lp_predictive_approach_bonus(float dir_x, float dir_y, float dir_z,
                                   float inv_dist, float vel_x, float vel_y,
                                   float vel_z, float speed_mps,
                                   float turn_dir_x, float turn_dir_y,
                                   float turn_dir_z, float turn_dot) {
    (void)inv_dist; /* the trunk passes 1/dist but uses the
                     * normalized velocity dot only */
    float bonus = 0.0f;
    if (speed_mps >= 0.4f) {
        float len = std::sqrt(vel_x * vel_x + vel_y * vel_y + vel_z * vel_z);
        if (len > 0.0f) {
            float dot = (vel_x * dir_x + vel_y * dir_y + vel_z * dir_z) / len;
            if (dot > 0.0f) bonus += dot * 18.0f;
        }
    }
    if (turn_dot < LP_PREDICTIVE_LOOKAHEAD_TURN_DOT) {
        float dot = turn_dir_x * dir_x + turn_dir_y * dir_y +
                    turn_dir_z * dir_z;
        if (dot > 0.0f) bonus += dot * 22.0f;
    }
    return bonus;
}

float lp_predictive_avatar_score(int is_self, int in_outer_only, float dist_m,
                                 float approach_bonus) {
    if (is_self) return 0.0f;
    if (in_outer_only) return 10.0f + dist_m * 0.6f - approach_bonus;
    /* In-viewport avatars: 40 + dist * 0.8, NO approach bonus
     * (the trunk's in-viewport branch). */
    return 40.0f + dist_m * 0.8f;
}

float lp_predictive_world_score(float dist_m, float radius_m,
                                float approach_bonus) {
    float shrink = radius_m * 2.0f;
    if (shrink > 12.0f) shrink = 12.0f;
    return 100.0f + dist_m - shrink - approach_bonus;
}

/* --- Avatar-system support --- */

int lp_avatar_texture_is_unset(const char* texture_id) {
    if (texture_id == nullptr) return 1;
    auto eq_ci = [](const char* a, const char* b) {
        while (*a != '\0' && *b != '\0') {
            if (std::tolower(static_cast<unsigned char>(*a)) !=
                std::tolower(static_cast<unsigned char>(*b)))
                return false;
            a++;
            b++;
        }
        return *a == '\0' && *b == '\0';
    };
    return (eq_ci(texture_id, LP_AVATAR_TEXTURE_NULL_ID) ||
            eq_ci(texture_id, LP_AVATAR_TEXTURE_IMG_DEFAULT_AVATAR))
               ? 1
               : 0;
}

int lp_avatar_merge_take_default(int incoming_unset, int prev_unset,
                                 int authoritative) {
    return (!incoming_unset && (authoritative || prev_unset)) ? 1 : 0;
}

int lp_avatar_merge_take_face(int incoming_unset, int prev_concrete,
                              int authoritative) {
    return (!prev_concrete || (!incoming_unset && authoritative)) ? 1 : 0;
}

int lp_avatar_collision_volume_scale_apply(float sx, float sy, float sz,
                                           float r0, float r1, float r2) {
    bool unit_scale = sx == 1.0f && sy == 1.0f && sz == 1.0f;
    float max_row = r0;
    if (r1 > max_row) max_row = r1;
    if (r2 > max_row) max_row = r2;
    return (!unit_scale && max_row > 1.5f) ? 1 : 0;
}

float lp_avatar_pelvis_offset_effective(int anim_controls_pelvis,
                                        float pelvis_offset_z) {
    return anim_controls_pelvis ? 0.0f : pelvis_offset_z;
}

int lp_avatar_hidden_slot_ready_gated(int ready_set_present,
                                      int local_id_in_ready) {
    return (!ready_set_present || local_id_in_ready) ? 1 : 0;
}

/* --- Session verbs (counted, PROPOSED-ONLY) ---
 * All twenty return LP_NOT_LINKED: a real upload needs a
 * live session AND the region's NewFileAgentInventory
 * capability, which the stub cannot know. Out pointers are
 * never touched. */

LpStatus lp_upload_has_capability(int* out) {
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_upload_new_file_agent_inventory(
    const char* asset_type, const char* inventory_type,
    int32_t type_default_folder, const char* name,
    const unsigned char* payload, size_t payload_len,
    const char* description, int32_t expected_cost,
    const char* target_folder_id, int32_t next_owner_mask,
    char* out_asset_id, size_t out_len) {
    (void)asset_type;
    (void)inventory_type;
    (void)type_default_folder;
    (void)name;
    (void)payload;
    (void)payload_len;
    (void)description;
    (void)expected_cost;
    (void)target_folder_id;
    (void)next_owner_mask;
    (void)out_asset_id;
    (void)out_len;
    return LP_NOT_LINKED;
}

LpStatus lp_upload_texture(const char* name, const unsigned char* bytes,
                           size_t len, const char* description,
                           const char* target_folder_id,
                           int32_t next_owner_mask, char* out_asset_id,
                           size_t out_len) {
    (void)name;
    (void)bytes;
    (void)len;
    (void)description;
    (void)target_folder_id;
    (void)next_owner_mask;
    (void)out_asset_id;
    (void)out_len;
    return LP_NOT_LINKED;
}

LpStatus lp_upload_mesh_model(const char* name, const unsigned char* bytes,
                              size_t len, const char* description,
                              const char* target_folder_id,
                              int32_t next_owner_mask, char* out_asset_id,
                              size_t out_len) {
    (void)name;
    (void)bytes;
    (void)len;
    (void)description;
    (void)target_folder_id;
    (void)next_owner_mask;
    (void)out_asset_id;
    (void)out_len;
    return LP_NOT_LINKED;
}

LpStatus lp_upload_sound_asset(const char* name, const unsigned char* bytes,
                               size_t len, const char* description,
                               const char* target_folder_id,
                               int32_t next_owner_mask, char* out_asset_id,
                               size_t out_len) {
    (void)name;
    (void)bytes;
    (void)len;
    (void)description;
    (void)target_folder_id;
    (void)next_owner_mask;
    (void)out_asset_id;
    (void)out_len;
    return LP_NOT_LINKED;
}

LpStatus lp_upload_animation_asset(const char* name, const unsigned char* bytes,
                                   size_t len, const char* description,
                                   const char* target_folder_id,
                                   int32_t next_owner_mask,
                                   char* out_asset_id, size_t out_len) {
    (void)name;
    (void)bytes;
    (void)len;
    (void)description;
    (void)target_folder_id;
    (void)next_owner_mask;
    (void)out_asset_id;
    (void)out_len;
    return LP_NOT_LINKED;
}

LpStatus lp_upload_material_asset(const char* name, const unsigned char* bytes,
                                  size_t len, const char* description,
                                  const char* target_folder_id,
                                  int32_t next_owner_mask,
                                  char* out_asset_id, size_t out_len) {
    (void)name;
    (void)bytes;
    (void)len;
    (void)description;
    (void)target_folder_id;
    (void)next_owner_mask;
    (void)out_asset_id;
    (void)out_len;
    return LP_NOT_LINKED;
}

LpStatus lp_upload_notecard_asset(const char* name, const unsigned char* bytes,
                                  size_t len, const char* description,
                                  const char* target_folder_id,
                                  int32_t next_owner_mask,
                                  char* out_asset_id, size_t out_len) {
    (void)name;
    (void)bytes;
    (void)len;
    (void)description;
    (void)target_folder_id;
    (void)next_owner_mask;
    (void)out_asset_id;
    (void)out_len;
    return LP_NOT_LINKED;
}

LpStatus lp_upload_script_asset(const char* name, const unsigned char* bytes,
                                size_t len, const char* description,
                                const char* target_folder_id,
                                int32_t next_owner_mask, char* out_asset_id,
                                size_t out_len) {
    (void)name;
    (void)bytes;
    (void)len;
    (void)description;
    (void)target_folder_id;
    (void)next_owner_mask;
    (void)out_asset_id;
    (void)out_len;
    return LP_NOT_LINKED;
}

LpStatus lp_background_cache_start(void) {
    return LP_NOT_LINKED;
}

LpStatus lp_background_cache_stop(void) {
    return LP_NOT_LINKED;
}

LpStatus lp_background_cache_flush_pending_writes(void) {
    return LP_NOT_LINKED;
}

LpStatus lp_background_cache_run_maintenance_now(int force_sweep,
                                                 LpAutoPurgeSummary* out) {
    (void)force_sweep;
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_background_cache_gltf_asset(const char* asset_key,
                                         const unsigned char* payload,
                                         size_t len) {
    (void)asset_key;
    (void)payload;
    (void)len;
    return LP_NOT_LINKED;
}

LpStatus lp_background_cache_get_cached_gltf_asset(const char* asset_key,
                                                   unsigned char* out,
                                                   size_t out_cap,
                                                   size_t* out_len) {
    (void)asset_key;
    (void)out;
    (void)out_cap;
    (void)out_len;
    return LP_NOT_LINKED;
}

LpStatus lp_background_cache_prefetch_avatar_assets(int max_avatars,
                                                    int* out_requested) {
    (void)max_avatars;
    (void)out_requested;
    return LP_NOT_LINKED;
}

LpStatus lp_background_cache_telemetry_get(LpBackgroundCacheTelemetry* out) {
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_predictive_preload_tick(int* out_queued_count) {
    (void)out_queued_count;
    return LP_NOT_LINKED;
}

LpStatus lp_predictive_preload_set_enabled(int enabled) {
    (void)enabled;
    return LP_NOT_LINKED;
}

LpStatus lp_predictive_preload_telemetry_get(
    LpPredictivePreloadTelemetry* out) {
    (void)out;
    return LP_NOT_LINKED;
}

/* ---- O1 layout-model core (mirror cycle 122, Dec 3, 2026) -------- */
/* PURE MODEL — the stub implements the trunk model FOR REAL:
 * the 32-entry registry, the six pack geometries, and every
 * panel operation / rect / fraction / persistence rule from
 * PcLayoutModel.kt (linkpoint-pc remote main 6347fa00).
 * The real .so must reproduce the same numbers; the harness
 * vectors V-O1-1..V-O1-13 are the conformance suite.
 * Do NOT "fix" the model to reach 0.85: the measured default
 * fraction is 0.558 (G-O1-2, Joe/design's call). */

#define LP_LAYOUT_SLOT_BIT(slot) (1u << (unsigned)(slot))

struct O1RegistryRow {
    const char* id;
    const char* code; /* "" = bridge extra, no design screen */
    const char* title;
    LpDockSlot default_slot;
    uint32_t allowed_slots;
    int default_open;
    int can_float;
    int can_close;
    int can_minimise;
    int bridge_extra;
};

/* Registry order is the Kotlin REGISTRY order — it is the
 * stack order for side docks (stable sort by stackIndex) and
 * the persistence iteration order. */
static const O1RegistryRow kO1Registry[] = {
    {"world_3d", "1010", "3D VIEW", LP_DOCK_BASE,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_BASE), 1, 0, 0, 0, 0},
    {"radar", "1020", "RADAR", LP_DOCK_RIGHT,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     1, 1, 1, 1, 0},
    {"map", "1030", "MAP", LP_DOCK_RIGHT,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 0},
    {"teleport", "1040", "TELEPORT", LP_DOCK_FLOATING,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 0},
    {"parcel", "1050", "PARCEL", LP_DOCK_FLOATING,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 0},
    {"objects", "1060", "OBJECTS", LP_DOCK_RIGHT,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 0},
    {"chat", "2010", "CHAT", LP_DOCK_BOTTOM,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_BOTTOM) | LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     1, 1, 0, 1, 0},
    {"friends", "2020", "FRIENDS", LP_DOCK_LEFT,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     1, 1, 1, 1, 0},
    {"groups", "2030", "GROUPS", LP_DOCK_LEFT,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 0},
    {"notices", "2040", "NOTICES", LP_DOCK_LEFT,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 0},
    {"mute_list", "2050", "MUTE LIST", LP_DOCK_HIDDEN,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 0},
    {"inventory", "3010", "INVENTORY", LP_DOCK_RIGHT,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 0},
    {"outfits", "3020", "OUTFITS", LP_DOCK_RIGHT,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 0},
    {"profile", "3030", "PROFILE", LP_DOCK_FLOATING,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 0},
    {"transactions", "3040", "TRANSACTIONS", LP_DOCK_FLOATING,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 0},
    {"search", "4020", "SEARCH", LP_DOCK_FLOATING,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 0},
    {"settings", "4030", "SETTINGS", LP_DOCK_FLOATING,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 0},
    {"cache", "5010", "CACHE", LP_DOCK_HIDDEN,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 0},
    {"diagnostics", "5020", "DIAGNOSTICS", LP_DOCK_HIDDEN,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 0},
    {"offline_grid", "5030", "OFFLINE GRID", LP_DOCK_HIDDEN,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 0},
    {"grid_console", "5040", "GRID CONSOLE", LP_DOCK_HIDDEN,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 0},
    {"area_search", "", "AREA SEARCH", LP_DOCK_FLOATING,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 1},
    {"blacklist", "", "BLACKLIST", LP_DOCK_FLOATING,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 1},
    {"animation_override", "", "ANIMATION OVERRIDE", LP_DOCK_FLOATING,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 1},
    {"poser", "", "POSER", LP_DOCK_FLOATING,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 1},
    {"photo_tools", "", "PHOTO TOOLS", LP_DOCK_FLOATING,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 1},
    {"material_editor", "", "MATERIAL EDITOR", LP_DOCK_FLOATING,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 1},
    {"automation", "", "AUTOMATION", LP_DOCK_FLOATING,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 1},
    {"text_mode", "", "TEXT MODE", LP_DOCK_FLOATING,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 1},
    {"camera", "", "CAMERA", LP_DOCK_FLOATING,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 1},
    {"voice", "", "VOICE", LP_DOCK_FLOATING,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 1},
    {"offers", "", "OFFERS", LP_DOCK_FLOATING,
     LP_LAYOUT_SLOT_BIT(LP_DOCK_LEFT) | LP_LAYOUT_SLOT_BIT(LP_DOCK_RIGHT) |
         LP_LAYOUT_SLOT_BIT(LP_DOCK_FLOATING) | LP_LAYOUT_SLOT_BIT(LP_DOCK_HIDDEN),
     0, 1, 1, 1, 1},
};

/* Per-pack geometry (spec §5.2), same field order as
 * LpPackGeometry after pack_key. lcars rail 76 dp is the
 * standards-contract value; the rest are reasoned defaults
 * awaiting Joe's eye on his PC (O2 visual proof). */
struct O1GeometryRow {
    const char* pack_key;
    int dock_rail_width_dp;
    int dock_bar_height_dp;
    int chat_bar_height_dp;
    int toolbar_height_dp;
    int minimap_size_dp;
    int panel_gap_dp;
    int floating_default_width_dp;
    int floating_default_height_dp;
    int side_dock_min_width_dp;
    int side_dock_max_width_dp;
    int zen_hides_chrome;
    int min_metadata_dp;
};
static const O1GeometryRow kO1Geometry[] = {
    {"polished", 320, 56, 120, 56, 192, 8, 480, 360, 240, 480, 1, 0},
    {"terminal", 300, 48, 140, 48, 192, 8, 480, 360, 240, 480, 1, 12},
    {"lcars", 76, 48, 120, 48, 192, 4, 480, 360, 240, 480, 1, 0},
    {"metro", 320, 64, 120, 64, 192, 8, 480, 360, 240, 480, 1, 0},
    {"rule_rail", 280, 56, 110, 56, 192, 6, 480, 360, 240, 480, 1, 0},
    {"press", 300, 56, 110, 56, 192, 8, 480, 360, 240, 480, 1, 0},
};

/* The 24 known palette keys (PcPalettes.ALL, pc-seed Theme.kt),
 * in list order. Colours live in the layout-theme section;
 * the layout model only needs key membership. */
static const char* kO1PaletteKeys[] = {
    "ink", "lcars", "metro", "aero", "navy", "paper", "deco",
    "noir", "emerald", "amber", "crimson", "nouveau", "aurora",
    "burgundy", "calm", "charcoal", "deep", "forest", "rose",
    "royalb", "royals", "slatec", "slateg", "solarpunk",
};

static int o1_registry_index(const char* id) {
    if (id == nullptr) return -1;
    for (int i = 0; i < LP_LAYOUT_REGISTRY_COUNT; i++) {
        if (std::strcmp(kO1Registry[i].id, id) == 0) return i;
    }
    return -1;
}

static const O1GeometryRow* o1_geometry_row(const char* pack_key) {
    if (pack_key != nullptr) {
        for (size_t i = 0; i < sizeof(kO1Geometry) / sizeof(kO1Geometry[0]); i++) {
            if (std::strcmp(kO1Geometry[i].pack_key, pack_key) == 0) {
                return &kO1Geometry[i];
            }
        }
    }
    return &kO1Geometry[0]; /* polished default (D-O1-10) */
}

static void o1_fill_geometry(const O1GeometryRow* row, LpPackGeometry* out) {
    std::memset(out, 0, sizeof(*out));
    std::strncpy(out->pack_key, row->pack_key, sizeof(out->pack_key) - 1);
    out->dock_rail_width_dp = row->dock_rail_width_dp;
    out->dock_bar_height_dp = row->dock_bar_height_dp;
    out->chat_bar_height_dp = row->chat_bar_height_dp;
    out->toolbar_height_dp = row->toolbar_height_dp;
    out->minimap_size_dp = row->minimap_size_dp;
    out->panel_gap_dp = row->panel_gap_dp;
    out->floating_default_width_dp = row->floating_default_width_dp;
    out->floating_default_height_dp = row->floating_default_height_dp;
    out->side_dock_min_width_dp = row->side_dock_min_width_dp;
    out->side_dock_max_width_dp = row->side_dock_max_width_dp;
    out->zen_hides_chrome = row->zen_hides_chrome;
    out->min_metadata_dp = row->min_metadata_dp;
}

static void o1_fill_def(const O1RegistryRow* row, LpPanelDef* out) {
    std::memset(out, 0, sizeof(*out));
    std::strncpy(out->id, row->id, sizeof(out->id) - 1);
    std::strncpy(out->code, row->code, sizeof(out->code) - 1);
    std::strncpy(out->title, row->title, sizeof(out->title) - 1);
    out->default_slot = row->default_slot;
    out->allowed_slots = row->allowed_slots;
    out->default_open = row->default_open;
    out->min_width_dp = 0;
    out->min_height_dp = 0;
    out->can_float = row->can_float;
    out->can_close = row->can_close;
    out->can_minimise = row->can_minimise;
    out->bridge_extra = row->bridge_extra;
}

static int o1_clampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

static LpViewport o1_norm_viewport(LpViewport vp) {
    LpViewport out;
    out.width_px = vp.width_px < 1 ? 1 : vp.width_px;
    out.height_px = vp.height_px < 1 ? 1 : vp.height_px;
    return out;
}

int lp_layout_registry_count(void) {
    return LP_LAYOUT_REGISTRY_COUNT;
}

LpStatus lp_layout_panel_def(int index, LpPanelDef* out) {
    if (out == nullptr || index < 0 || index >= LP_LAYOUT_REGISTRY_COUNT) {
        return LP_INVALID_ARGUMENT;
    }
    o1_fill_def(&kO1Registry[index], out);
    return LP_OK;
}

LpStatus lp_layout_def_by_id(const char* id, LpPanelDef* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    int idx = o1_registry_index(id);
    if (idx < 0) return LP_INVALID_ARGUMENT;
    o1_fill_def(&kO1Registry[idx], out);
    return LP_OK;
}

LpStatus lp_layout_geometry(const char* pack_key, LpPackGeometry* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    o1_fill_geometry(o1_geometry_row(pack_key), out);
    return LP_OK;
}

LpStatus lp_layout_resolved_pack_key(const char* pack_key, char* out,
                                     size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    const O1GeometryRow* row = o1_geometry_row(pack_key);
    std::strncpy(out, row->pack_key, out_len - 1);
    out[out_len - 1] = '\0';
    return LP_OK;
}

int lp_layout_palette_known(const char* key) {
    if (key == nullptr) return 0;
    for (size_t i = 0; i < sizeof(kO1PaletteKeys) / sizeof(kO1PaletteKeys[0]); i++) {
        if (std::strcmp(kO1PaletteKeys[i], key) == 0) return 1;
    }
    return 0;
}

LpStatus lp_layout_resolved_palette_key(const char* palette_key,
                                        const char* current_palette_key,
                                        char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    const char* current = (current_palette_key != nullptr &&
                           current_palette_key[0] != '\0')
                              ? current_palette_key
                              : LP_LAYOUT_DEFAULT_PALETTE_KEY;
    const char* resolved = current;
    if (palette_key != nullptr && palette_key[0] != '\0' &&
        lp_layout_palette_known(palette_key)) {
        resolved = palette_key;
    }
    std::strncpy(out, resolved, out_len - 1);
    out[out_len - 1] = '\0';
    return LP_OK;
}

LpViewportClass lp_layout_viewport_class(LpViewport viewport) {
    LpViewport vp = o1_norm_viewport(viewport);
    return vp.width_px >= LP_LAYOUT_NARROW_BREAKPOINT_DP
               ? LP_VIEWPORT_WIDE
               : LP_VIEWPORT_NARROW;
}

int lp_layout_side_dock_width(const LpPackGeometry* geometry) {
    if (geometry == nullptr) return 0;
    return o1_clampi(geometry->dock_rail_width_dp,
                     geometry->side_dock_min_width_dp,
                     geometry->side_dock_max_width_dp);
}

LpStatus lp_layout_default_size_for(const char* panel_id,
                                    const LpPackGeometry* geometry,
                                    int* out_width_dp, int* out_height_dp) {
    if (out_width_dp == nullptr || out_height_dp == nullptr ||
        geometry == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    int idx = o1_registry_index(panel_id);
    if (idx < 0) return LP_INVALID_ARGUMENT;
    LpDockSlot slot = kO1Registry[idx].default_slot;
    switch (slot) {
        case LP_DOCK_LEFT:
        case LP_DOCK_RIGHT:
            *out_width_dp = lp_layout_side_dock_width(geometry);
            *out_height_dp = 0;
            break;
        case LP_DOCK_BOTTOM:
            *out_width_dp = 0;
            *out_height_dp = geometry->chat_bar_height_dp;
            break;
        case LP_DOCK_TOP:
            *out_width_dp = 0;
            *out_height_dp = geometry->dock_bar_height_dp;
            break;
        case LP_DOCK_FLOATING:
            *out_width_dp = geometry->floating_default_width_dp;
            *out_height_dp = geometry->floating_default_height_dp;
            break;
        default:
            *out_width_dp = 0;
            *out_height_dp = 0;
            break;
    }
    return LP_OK;
}

LpStatus lp_layout_clamp_float_rect(LpRect rect, LpViewport viewport,
                                    LpRect* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    LpViewport vp = o1_norm_viewport(viewport);
    int w = o1_clampi(rect.width_dp, 1, vp.width_px);
    int h = o1_clampi(rect.height_dp, 1, vp.height_px);
    out->x_dp = o1_clampi(rect.x_dp, 0, vp.width_px - w < 0 ? 0 : vp.width_px - w);
    out->y_dp = o1_clampi(rect.y_dp, 0, vp.height_px - h < 0 ? 0 : vp.height_px - h);
    out->width_dp = w;
    out->height_dp = h;
    return LP_OK;
}

int64_t lp_layout_union_area(const LpRect* rects, size_t count) {
    if (rects == nullptr || count == 0) return 0;
    /* X-slab sweep, verbatim from PcLayoutModel.unionArea. */
    std::vector<int> xs;
    for (size_t i = 0; i < count; i++) {
        xs.push_back(rects[i].x_dp);
        xs.push_back(rects[i].x_dp + rects[i].width_dp);
    }
    std::sort(xs.begin(), xs.end());
    xs.erase(std::unique(xs.begin(), xs.end()), xs.end());
    int64_t area = 0;
    for (size_t i = 0; i + 1 < xs.size(); i++) {
        int x0 = xs[i];
        int x1 = xs[i + 1];
        if (x1 <= x0) continue;
        std::vector<std::pair<int, int>> spans;
        for (size_t j = 0; j < count; j++) {
            if (rects[j].x_dp <= x0 &&
                rects[j].x_dp + rects[j].width_dp >= x1) {
                spans.push_back(std::make_pair(
                    rects[j].y_dp, rects[j].y_dp + rects[j].height_dp));
            }
        }
        std::sort(spans.begin(), spans.end());
        int64_t covered_y = 0;
        int cur_start = INT_MIN;
        int cur_end = INT_MIN;
        for (size_t k = 0; k < spans.size(); k++) {
            int y0 = spans[k].first;
            int y1 = spans[k].second;
            if (y0 > cur_end) {
                if (cur_end > INT_MIN) covered_y += (int64_t)(cur_end - cur_start);
                cur_start = y0;
                cur_end = y1;
            } else if (y1 > cur_end) {
                cur_end = y1;
            }
        }
        if (cur_end > INT_MIN) covered_y += (int64_t)(cur_end - cur_start);
        area += (int64_t)(x1 - x0) * covered_y;
    }
    return area;
}

/* ---- O1 state machine (pure; stub computes for real) ------------ */

struct LpLayoutState {
    std::string pack_key;
    std::string palette_key;
    bool zen;
    LpViewport viewport;
    LpPanelState panels[LP_LAYOUT_REGISTRY_COUNT];
};

static LpRect o1_centred_float_rect(int width_dp, int height_dp,
                                    LpViewport vp) {
    int w = width_dp > vp.width_px ? vp.width_px : width_dp;
    int h = height_dp > vp.height_px ? vp.height_px : height_dp;
    LpRect out;
    out.x_dp = (vp.width_px - w) / 2 < 0 ? 0 : (vp.width_px - w) / 2;
    out.y_dp = (vp.height_px - h) / 2 < 0 ? 0 : (vp.height_px - h) / 2;
    out.width_dp = w;
    out.height_dp = h;
    return out;
}

static void o1_clamp_float_rect_in_place(LpRect* rect, LpViewport vp) {
    LpRect clamped;
    lp_layout_clamp_float_rect(*rect, vp, &clamped);
    *rect = clamped;
}

/* defaultSizeFor with an overridden default slot (Kotlin's
 * panelDef.copy(defaultSlot = slot)). */
static void o1_default_size_for_slot(LpDockSlot slot,
                                     const LpPackGeometry* geometry,
                                     int* out_w, int* out_h) {
    switch (slot) {
        case LP_DOCK_LEFT:
        case LP_DOCK_RIGHT:
            *out_w = lp_layout_side_dock_width(geometry);
            *out_h = 0;
            break;
        case LP_DOCK_BOTTOM:
            *out_w = 0;
            *out_h = geometry->chat_bar_height_dp;
            break;
        case LP_DOCK_TOP:
            *out_w = 0;
            *out_h = geometry->dock_bar_height_dp;
            break;
        case LP_DOCK_FLOATING:
            *out_w = geometry->floating_default_width_dp;
            *out_h = geometry->floating_default_height_dp;
            break;
        default:
            *out_w = 0;
            *out_h = 0;
            break;
    }
}

static LpPanelState o1_default_panel_state(int idx,
                                           const LpPackGeometry* geometry,
                                           LpViewport vp) {
    LpPanelState st;
    std::memset(&st, 0, sizeof(st));
    const O1RegistryRow* row = &kO1Registry[idx];
    if (std::strcmp(row->id, "world_3d") == 0) {
        st.open = 1;
        st.slot = LP_DOCK_BASE;
        st.width_dp = 0;
        st.height_dp = 0;
        st.has_float_rect = 0;
        st.stack_index = 0;
        return st;
    }
    int w = 0;
    int h = 0;
    o1_default_size_for_slot(row->default_slot, geometry, &w, &h);
    /* Canonical closed representation (V-O1-6): a closed panel's
     * slot is HIDDEN and it carries no float rect. */
    st.open = row->default_open;
    st.slot = row->default_open ? row->default_slot : LP_DOCK_HIDDEN;
    st.width_dp = w;
    st.height_dp = h;
    st.has_float_rect = 0;
    if (row->default_open && row->default_slot == LP_DOCK_FLOATING) {
        st.float_rect = o1_centred_float_rect(w, h, vp);
        st.has_float_rect = 1;
    }
    st.stack_index = 0;
    st.minimised = 0;
    st.has_prev_slot = 0;
    st.has_prev_float_rect = 0;
    return st;
}

/* Narrow-viewport pass over a panel array (spec §3.2). */
static void o1_apply_narrow_rule_panels(LpPanelState* panels,
                                        LpViewport vp,
                                        const LpPackGeometry* geometry) {
    if (vp.width_px >= LP_LAYOUT_NARROW_BREAKPOINT_DP) return;
    int dock_w = geometry->side_dock_min_width_dp;
    for (int i = 0; i < LP_LAYOUT_REGISTRY_COUNT; i++) {
        if ((panels[i].slot == LP_DOCK_LEFT ||
             panels[i].slot == LP_DOCK_RIGHT) &&
            panels[i].open &&
            std::strcmp(kO1Registry[i].id, "world_3d") != 0) {
            panels[i].width_dp = dock_w;
        }
    }
    if (dock_w + dock_w + LP_LAYOUT_MIN_WORLD_WIDTH_DP > vp.width_px) {
        int cascade = 0;
        for (int i = 0; i < LP_LAYOUT_REGISTRY_COUNT; i++) {
            if (panels[i].slot == LP_DOCK_RIGHT && panels[i].open &&
                std::strcmp(kO1Registry[i].id, "world_3d") != 0) {
                LpRect rect = o1_centred_float_rect(
                    geometry->floating_default_width_dp,
                    geometry->floating_default_height_dp, vp);
                int max_x = vp.width_px - rect.width_dp;
                int max_y = vp.height_px - rect.height_dp;
                rect.x_dp = rect.x_dp + cascade * LP_LAYOUT_FLOAT_CASCADE_DP;
                if (rect.x_dp > (max_x < 0 ? 0 : max_x)) {
                    rect.x_dp = max_x < 0 ? 0 : max_x;
                }
                rect.y_dp = rect.y_dp + cascade * LP_LAYOUT_FLOAT_CASCADE_DP;
                if (rect.y_dp > (max_y < 0 ? 0 : max_y)) {
                    rect.y_dp = max_y < 0 ? 0 : max_y;
                }
                cascade++;
                panels[i].slot = LP_DOCK_FLOATING;
                panels[i].float_rect = rect;
                panels[i].has_float_rect = 1;
                panels[i].width_dp = rect.width_dp;
                panels[i].height_dp = rect.height_dp;
            }
        }
    }
}

static void o1_apply_narrow_rule(LpLayoutState* state) {
    LpPackGeometry geometry;
    lp_layout_geometry(state->pack_key.c_str(), &geometry);
    o1_apply_narrow_rule_panels(state->panels, state->viewport, &geometry);
}

LpStatus lp_layout_default_state(const char* pack_key,
                                 LpViewport viewport,
                                 LpLayoutState** out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    *out = nullptr;
    LpViewport vp = o1_norm_viewport(viewport);
    char resolved[16];
    lp_layout_resolved_pack_key(pack_key, resolved, sizeof(resolved));
    LpPackGeometry geometry;
    lp_layout_geometry(resolved, &geometry);
    LpLayoutState* state = new LpLayoutState();
    state->pack_key = resolved;
    state->palette_key = LP_LAYOUT_DEFAULT_PALETTE_KEY;
    state->zen = false;
    state->viewport = vp;
    for (int i = 0; i < LP_LAYOUT_REGISTRY_COUNT; i++) {
        state->panels[i] = o1_default_panel_state(i, &geometry, vp);
    }
    o1_apply_narrow_rule(state);
    *out = state;
    return LP_OK;
}

void lp_layout_destroy(LpLayoutState* state) {
    delete state;
}

LpStatus lp_layout_pack_key(const LpLayoutState* state, char* out,
                            size_t out_len) {
    if (state == nullptr || out == nullptr || out_len == 0) {
        return LP_INVALID_ARGUMENT;
    }
    std::strncpy(out, state->pack_key.c_str(), out_len - 1);
    out[out_len - 1] = '\0';
    return LP_OK;
}

LpStatus lp_layout_palette_key(const LpLayoutState* state, char* out,
                               size_t out_len) {
    if (state == nullptr || out == nullptr || out_len == 0) {
        return LP_INVALID_ARGUMENT;
    }
    std::strncpy(out, state->palette_key.c_str(), out_len - 1);
    out[out_len - 1] = '\0';
    return LP_OK;
}

int lp_layout_is_zen(const LpLayoutState* state) {
    return (state != nullptr && state->zen) ? 1 : 0;
}

LpStatus lp_layout_panel_state(const LpLayoutState* state,
                               const char* panel_id, LpPanelState* out) {
    if (state == nullptr || out == nullptr) return LP_INVALID_ARGUMENT;
    int idx = o1_registry_index(panel_id);
    if (idx < 0) return LP_INVALID_ARGUMENT;
    *out = state->panels[idx];
    return LP_OK;
}

LpStatus lp_layout_open_panel(LpLayoutState* state, const char* panel_id) {
    if (state == nullptr) return LP_INVALID_ARGUMENT;
    int idx = o1_registry_index(panel_id);
    if (idx < 0) return LP_INVALID_ARGUMENT;
    LpPanelState* cur = &state->panels[idx];
    if (cur->open) return LP_OK;
    LpPackGeometry geometry;
    lp_layout_geometry(state->pack_key.c_str(), &geometry);
    LpDockSlot slot = cur->has_prev_slot ? cur->prev_slot
                                         : kO1Registry[idx].default_slot;
    LpRect rect;
    int has_rect = 0;
    if (slot == LP_DOCK_FLOATING) {
        if (cur->has_prev_float_rect) {
            rect = cur->prev_float_rect;
            has_rect = 1;
        } else {
            rect = o1_centred_float_rect(
                geometry.floating_default_width_dp,
                geometry.floating_default_height_dp, state->viewport);
            has_rect = 1;
        }
    }
    int w = 0;
    int h = 0;
    if (slot == LP_DOCK_FLOATING && has_rect) {
        w = rect.width_dp;
        h = rect.height_dp;
    } else {
        o1_default_size_for_slot(slot, &geometry, &w, &h);
    }
    cur->open = 1;
    cur->slot = slot;
    cur->width_dp = w;
    cur->height_dp = h;
    cur->has_float_rect = has_rect;
    if (has_rect) cur->float_rect = rect;
    cur->has_prev_slot = 0;
    cur->has_prev_float_rect = 0;
    return LP_OK;
}

LpStatus lp_layout_close_panel(LpLayoutState* state, const char* panel_id) {
    if (state == nullptr) return LP_INVALID_ARGUMENT;
    int idx = o1_registry_index(panel_id);
    if (idx < 0) return LP_INVALID_ARGUMENT;
    LpPanelState* cur = &state->panels[idx];
    if (!kO1Registry[idx].can_close || !cur->open) return LP_OK;
    cur->prev_slot = cur->slot;
    cur->has_prev_slot = 1;
    cur->prev_float_rect = cur->float_rect;
    cur->has_prev_float_rect = cur->has_float_rect;
    cur->open = 0;
    cur->slot = LP_DOCK_HIDDEN;
    cur->has_float_rect = 0;
    return LP_OK;
}

LpStatus lp_layout_minimise_panel(LpLayoutState* state, const char* panel_id) {
    if (state == nullptr) return LP_INVALID_ARGUMENT;
    int idx = o1_registry_index(panel_id);
    if (idx < 0) return LP_INVALID_ARGUMENT;
    LpPanelState* cur = &state->panels[idx];
    if (!kO1Registry[idx].can_minimise || !cur->open || cur->minimised) {
        return LP_OK;
    }
    cur->minimised = 1;
    return LP_OK;
}

LpStatus lp_layout_unminimise_panel(LpLayoutState* state,
                                    const char* panel_id) {
    if (state == nullptr) return LP_INVALID_ARGUMENT;
    int idx = o1_registry_index(panel_id);
    if (idx < 0) return LP_INVALID_ARGUMENT;
    LpPanelState* cur = &state->panels[idx];
    if (!cur->minimised) return LP_OK;
    cur->minimised = 0;
    return LP_OK;
}

LpStatus lp_layout_move_panel(LpLayoutState* state, const char* panel_id,
                              LpDockSlot slot, int32_t stack_index) {
    if (state == nullptr) return LP_INVALID_ARGUMENT;
    int idx = o1_registry_index(panel_id);
    if (idx < 0) return LP_INVALID_ARGUMENT;
    if (std::strcmp(kO1Registry[idx].id, "world_3d") == 0) return LP_OK;
    LpPackGeometry geometry;
    lp_layout_geometry(state->pack_key.c_str(), &geometry);
    LpDockSlot target =
        (kO1Registry[idx].allowed_slots & LP_LAYOUT_SLOT_BIT(slot)) != 0
            ? slot
            : kO1Registry[idx].default_slot;
    int w = 0;
    int h = 0;
    o1_default_size_for_slot(target, &geometry, &w, &h);
    LpPanelState* cur = &state->panels[idx];
    LpRect rect;
    int has_rect = 0;
    if (target == LP_DOCK_FLOATING) {
        if (cur->has_float_rect) {
            rect = cur->float_rect;
            o1_clamp_float_rect_in_place(&rect, state->viewport);
            has_rect = 1;
        } else {
            rect = o1_centred_float_rect(w, h, state->viewport);
            has_rect = 1;
        }
    }
    cur->open = 1;
    cur->slot = target;
    cur->width_dp = w;
    cur->height_dp = h;
    cur->has_float_rect = has_rect;
    if (has_rect) cur->float_rect = rect;
    cur->stack_index = stack_index < 0 ? 0 : stack_index;
    cur->has_prev_slot = 0;
    cur->has_prev_float_rect = 0;
    return LP_OK;
}

LpStatus lp_layout_float_panel(LpLayoutState* state, const char* panel_id,
                               LpRect rect) {
    if (state == nullptr) return LP_INVALID_ARGUMENT;
    int idx = o1_registry_index(panel_id);
    if (idx < 0) return LP_INVALID_ARGUMENT;
    if (!kO1Registry[idx].can_float ||
        std::strcmp(kO1Registry[idx].id, "world_3d") == 0) {
        return LP_OK;
    }
    LpRect clamped;
    lp_layout_clamp_float_rect(rect, state->viewport, &clamped);
    LpPanelState* cur = &state->panels[idx];
    cur->open = 1;
    cur->slot = LP_DOCK_FLOATING;
    cur->width_dp = clamped.width_dp;
    cur->height_dp = clamped.height_dp;
    cur->float_rect = clamped;
    cur->has_float_rect = 1;
    cur->has_prev_slot = 0;
    cur->has_prev_float_rect = 0;
    return LP_OK;
}

LpStatus lp_layout_dock_panel(LpLayoutState* state, const char* panel_id,
                              LpDockSlot slot) {
    if (state == nullptr) return LP_INVALID_ARGUMENT;
    int idx = o1_registry_index(panel_id);
    if (idx < 0) return LP_INVALID_ARGUMENT;
    if (std::strcmp(kO1Registry[idx].id, "world_3d") == 0) return LP_OK;
    LpPackGeometry geometry;
    lp_layout_geometry(state->pack_key.c_str(), &geometry);
    LpDockSlot target =
        ((kO1Registry[idx].allowed_slots & LP_LAYOUT_SLOT_BIT(slot)) != 0 &&
         slot != LP_DOCK_FLOATING)
            ? slot
            : kO1Registry[idx].default_slot;
    int w = 0;
    int h = 0;
    o1_default_size_for_slot(target, &geometry, &w, &h);
    LpPanelState* cur = &state->panels[idx];
    cur->open = 1;
    cur->slot = target;
    cur->width_dp = w;
    cur->height_dp = h;
    cur->has_float_rect = 0;
    cur->has_prev_slot = 0;
    cur->has_prev_float_rect = 0;
    return LP_OK;
}

LpStatus lp_layout_apply_pack(LpLayoutState* state, const char* pack_key) {
    if (state == nullptr) return LP_INVALID_ARGUMENT;
    char resolved[16];
    lp_layout_resolved_pack_key(pack_key, resolved, sizeof(resolved));
    if (state->pack_key == resolved) return LP_OK;
    LpPackGeometry geometry;
    lp_layout_geometry(resolved, &geometry);
    for (int i = 0; i < LP_LAYOUT_REGISTRY_COUNT; i++) {
        LpPanelState* ps = &state->panels[i];
        if (ps->slot == LP_DOCK_FLOATING && ps->has_float_rect) {
            o1_clamp_float_rect_in_place(&ps->float_rect, state->viewport);
            ps->width_dp = ps->float_rect.width_dp;
            ps->height_dp = ps->float_rect.height_dp;
        } else if (ps->slot == LP_DOCK_LEFT || ps->slot == LP_DOCK_RIGHT) {
            ps->width_dp = lp_layout_side_dock_width(&geometry);
        } else if (ps->slot == LP_DOCK_BOTTOM) {
            ps->height_dp = geometry.chat_bar_height_dp;
        }
    }
    state->pack_key = resolved;
    o1_apply_narrow_rule_panels(state->panels, state->viewport, &geometry);
    return LP_OK;
}

LpStatus lp_layout_set_zen(LpLayoutState* state, int on) {
    if (state == nullptr) return LP_INVALID_ARGUMENT;
    state->zen = on ? true : false;
    return LP_OK;
}

int lp_layout_visible_count(const LpLayoutState* state) {
    if (state == nullptr || state->zen) return 0;
    int count = 0;
    for (int i = 0; i < LP_LAYOUT_REGISTRY_COUNT; i++) {
        if (std::strcmp(kO1Registry[i].id, "world_3d") != 0 &&
            state->panels[i].open) {
            count++;
        }
    }
    return count;
}

LpStatus lp_layout_visible_at(const LpLayoutState* state, int index,
                              char* out_id, size_t out_len) {
    if (state == nullptr || out_id == nullptr || out_len == 0) {
        return LP_INVALID_ARGUMENT;
    }
    if (state->zen) return LP_INVALID_ARGUMENT;
    int at = 0;
    for (int i = 0; i < LP_LAYOUT_REGISTRY_COUNT; i++) {
        if (std::strcmp(kO1Registry[i].id, "world_3d") != 0 &&
            state->panels[i].open) {
            if (at == index) {
                std::strncpy(out_id, kO1Registry[i].id, out_len - 1);
                out_id[out_len - 1] = '\0';
                return LP_OK;
            }
            at++;
        }
    }
    return LP_INVALID_ARGUMENT;
}

/* Open panels in a side dock, in stack order (stable sort
 * by stackIndex over registry order). */
static std::vector<int> o1_side_stack(const LpLayoutState* state,
                                      LpDockSlot slot) {
    std::vector<int> out;
    for (int i = 0; i < LP_LAYOUT_REGISTRY_COUNT; i++) {
        if (state->panels[i].open && state->panels[i].slot == slot) {
            out.push_back(i);
        }
    }
    std::stable_sort(out.begin(), out.end(), [&](int a, int b) {
        return state->panels[a].stack_index < state->panels[b].stack_index;
    });
    return out;
}

int lp_layout_panel_rect(const LpLayoutState* state, const char* panel_id,
                         LpRect* out) {
    if (state == nullptr || out == nullptr) return 0;
    int idx = o1_registry_index(panel_id);
    if (idx < 0) return 0;
    if (state->zen) return 0;
    const LpPanelState* ps = &state->panels[idx];
    if (!ps->open) return 0;
    LpPackGeometry geometry;
    lp_layout_geometry(state->pack_key.c_str(), &geometry);
    LpViewport vp = state->viewport;
    int top_h = geometry.toolbar_height_dp;
    int bottom_h = geometry.chat_bar_height_dp;
    LpRect rect;
    switch (ps->slot) {
        case LP_DOCK_BASE:
        case LP_DOCK_HIDDEN:
            return 0;
        case LP_DOCK_TOP:
            rect.x_dp = 0;
            rect.y_dp = 0;
            rect.width_dp = vp.width_px;
            rect.height_dp = geometry.dock_bar_height_dp;
            break;
        case LP_DOCK_BOTTOM:
            rect.x_dp = 0;
            rect.y_dp = vp.height_px - bottom_h;
            rect.width_dp = vp.width_px;
            rect.height_dp = ps->minimised ? LP_LAYOUT_HEADER_STRIP_DP : bottom_h;
            break;
        case LP_DOCK_LEFT:
        case LP_DOCK_RIGHT: {
            int width = lp_layout_side_dock_width(&geometry);
            int x = (ps->slot == LP_DOCK_LEFT) ? 0 : vp.width_px - width;
            std::vector<int> siblings = o1_side_stack(state, ps->slot);
            int avail_h = vp.height_px - top_h - bottom_h;
            if (avail_h < 0) avail_h = 0;
            int minimised_count = 0;
            for (size_t i = 0; i < siblings.size(); i++) {
                if (state->panels[siblings[i]].minimised) minimised_count++;
            }
            int full_count = (int)siblings.size() - minimised_count;
            if (full_count < 1) full_count = 1;
            int full_h = (avail_h - minimised_count * LP_LAYOUT_HEADER_STRIP_DP) /
                         full_count;
            if (full_h < LP_LAYOUT_HEADER_STRIP_DP) {
                full_h = LP_LAYOUT_HEADER_STRIP_DP;
            }
            int y = 0;
            int h = 0;
            if (ps->minimised) {
                int min_before = 0;
                for (size_t i = 0; i < siblings.size(); i++) {
                    if (siblings[i] == idx) break;
                    if (state->panels[siblings[i]].minimised) min_before++;
                }
                y = top_h + min_before * LP_LAYOUT_HEADER_STRIP_DP;
                h = LP_LAYOUT_HEADER_STRIP_DP;
            } else {
                int full_before = 0;
                for (size_t i = 0; i < siblings.size(); i++) {
                    if (siblings[i] == idx) break;
                    if (!state->panels[siblings[i]].minimised) full_before++;
                }
                y = top_h + minimised_count * LP_LAYOUT_HEADER_STRIP_DP +
                    full_before * full_h;
                h = full_h;
            }
            rect.x_dp = x;
            rect.y_dp = y;
            rect.width_dp = width;
            rect.height_dp = h;
            break;
        }
        case LP_DOCK_FLOATING: {
            if (ps->has_float_rect) {
                rect = ps->float_rect;
            } else {
                rect = o1_centred_float_rect(ps->width_dp, ps->height_dp, vp);
            }
            if (ps->minimised) rect.height_dp = LP_LAYOUT_HEADER_STRIP_DP;
            break;
        }
    }
    *out = rect;
    return 1;
}

int lp_layout_chrome_rect_count(const LpLayoutState* state) {
    if (state == nullptr || state->zen) return 0;
    return 2;
}

LpStatus lp_layout_chrome_rect_at(const LpLayoutState* state, int index,
                                  LpRect* out) {
    if (state == nullptr || out == nullptr || index < 0 || index > 1) {
        return LP_INVALID_ARGUMENT;
    }
    if (state->zen) return LP_INVALID_ARGUMENT;
    LpPackGeometry geometry;
    lp_layout_geometry(state->pack_key.c_str(), &geometry);
    LpViewport vp = state->viewport;
    if (index == 0) {
        out->x_dp = 0;
        out->y_dp = 0;
        out->width_dp = vp.width_px;
        out->height_dp = geometry.toolbar_height_dp;
    } else {
        int minimap = geometry.minimap_size_dp;
        out->x_dp = vp.width_px - minimap < 0 ? 0 : vp.width_px - minimap;
        out->y_dp = vp.height_px - geometry.chat_bar_height_dp - minimap < 0
                        ? 0
                        : vp.height_px - geometry.chat_bar_height_dp - minimap;
        out->width_dp = minimap;
        out->height_dp = minimap;
    }
    return LP_OK;
}

LpStatus lp_layout_unobstructed_fraction(const LpLayoutState* state,
                                         float* out) {
    if (state == nullptr || out == nullptr) return LP_INVALID_ARGUMENT;
    if (state->zen) {
        *out = 1.0f;
        return LP_OK;
    }
    LpViewport vp = state->viewport;
    int64_t total = (int64_t)vp.width_px * (int64_t)vp.height_px;
    if (total <= 0) {
        *out = 1.0f;
        return LP_OK;
    }
    std::vector<LpRect> rects;
    int chrome = lp_layout_chrome_rect_count(state);
    for (int i = 0; i < chrome; i++) {
        LpRect r;
        lp_layout_chrome_rect_at(state, i, &r);
        rects.push_back(r);
    }
    for (int i = 0; i < LP_LAYOUT_REGISTRY_COUNT; i++) {
        LpRect r;
        if (lp_layout_panel_rect(state, kO1Registry[i].id, &r)) {
            rects.push_back(r);
        }
    }
    int64_t covered = lp_layout_union_area(rects.data(), rects.size());
    if (covered > total) covered = total;
    *out = 1.0f - (float)covered / (float)total;
    return LP_OK;
}

static std::vector<std::string> o1_validate(const LpLayoutState* state) {
    std::vector<std::string> errors;
    std::vector<std::string> seen;
    for (int i = 0; i < LP_LAYOUT_REGISTRY_COUNT; i++) {
        const O1RegistryRow* row = &kO1Registry[i];
        bool dup = false;
        for (size_t j = 0; j < seen.size(); j++) {
            if (seen[j] == row->id) dup = true;
        }
        if (dup) {
            errors.push_back(std::string("duplicate panel id ") + row->id);
        }
        seen.push_back(row->id);
        if ((row->allowed_slots & LP_LAYOUT_SLOT_BIT(row->default_slot)) == 0) {
            errors.push_back(std::string("panel ") + row->id +
                             " default slot not in allowed slots");
        }
        if (row->default_slot == LP_DOCK_BASE &&
            std::strcmp(row->id, "world_3d") != 0) {
            errors.push_back(std::string("panel ") + row->id +
                             " claims BASE (only WORLD_3D may)");
        }
        if ((row->default_slot == LP_DOCK_TOP ||
             row->default_slot == LP_DOCK_BOTTOM) &&
            std::strcmp(row->id, "chat") != 0) {
            errors.push_back(std::string("panel ") + row->id +
                             " claims reserved slot (only CHAT may claim BOTTOM)");
        }
    }
    for (int i = 0; i < LP_LAYOUT_REGISTRY_COUNT; i++) {
        const O1RegistryRow* row = &kO1Registry[i];
        if (std::strcmp(row->id, "world_3d") == 0) continue;
        if ((row->allowed_slots & LP_LAYOUT_SLOT_BIT(LP_DOCK_BASE)) != 0) {
            errors.push_back(std::string("panel ") + row->id + " allows BASE");
        }
    }
    LpPackGeometry geometry;
    lp_layout_geometry(state->pack_key.c_str(), &geometry);
    char resolved[16];
    lp_layout_resolved_pack_key(state->pack_key.c_str(), resolved,
                                sizeof(resolved));
    if (std::strcmp(geometry.pack_key, resolved) != 0) {
        errors.push_back(std::string("no geometry for pack ") + state->pack_key);
    }
    return errors;
}

int lp_layout_validate_count(const LpLayoutState* state) {
    if (state == nullptr) return -1;
    return (int)o1_validate(state).size();
}

LpStatus lp_layout_validate_message(const LpLayoutState* state, int index,
                                    char* out, size_t out_len) {
    if (state == nullptr || out == nullptr || out_len == 0) {
        return LP_INVALID_ARGUMENT;
    }
    std::vector<std::string> errors = o1_validate(state);
    if (index < 0 || index >= (int)errors.size()) return LP_INVALID_ARGUMENT;
    std::strncpy(out, errors[index].c_str(), out_len - 1);
    out[out_len - 1] = '\0';
    return LP_OK;
}

/* ---- O1 persistence (spec §7, schemaVersion 1) ------------------ */

static const char* o1_slot_name(LpDockSlot slot) {
    switch (slot) {
        case LP_DOCK_TOP: return "TOP";
        case LP_DOCK_BOTTOM: return "BOTTOM";
        case LP_DOCK_LEFT: return "LEFT";
        case LP_DOCK_RIGHT: return "RIGHT";
        case LP_DOCK_FLOATING: return "FLOATING";
        case LP_DOCK_HIDDEN: return "HIDDEN";
        case LP_DOCK_BASE: return "BASE";
    }
    return "HIDDEN";
}

static int o1_slot_from_name(const char* name, LpDockSlot* out) {
    if (name == nullptr) return 0;
    if (std::strcmp(name, "TOP") == 0) { *out = LP_DOCK_TOP; return 1; }
    if (std::strcmp(name, "BOTTOM") == 0) { *out = LP_DOCK_BOTTOM; return 1; }
    if (std::strcmp(name, "LEFT") == 0) { *out = LP_DOCK_LEFT; return 1; }
    if (std::strcmp(name, "RIGHT") == 0) { *out = LP_DOCK_RIGHT; return 1; }
    if (std::strcmp(name, "FLOATING") == 0) { *out = LP_DOCK_FLOATING; return 1; }
    if (std::strcmp(name, "HIDDEN") == 0) { *out = LP_DOCK_HIDDEN; return 1; }
    if (std::strcmp(name, "BASE") == 0) { *out = LP_DOCK_BASE; return 1; }
    return 0;
}

/* Kotlin toIntOrNull: optional sign + digits, whole string, fits int. */
static int o1_parse_int(const char* s, int* out) {
    if (s == nullptr || *s == '\0') return 0;
    const char* p = s;
    int neg = 0;
    if (*p == '+' || *p == '-') {
        neg = (*p == '-');
        p++;
        if (*p == '\0') return 0;
    }
    long long v = 0;
    for (; *p != '\0'; p++) {
        if (*p < '0' || *p > '9') return 0;
        v = v * 10 + (*p - '0');
        if (v > 3000000000LL) return 0;
    }
    if (neg) v = -v;
    if (v > INT_MAX || v < INT_MIN) return 0;
    *out = (int)v;
    return 1;
}

/* Kotlin toBooleanStrictOrNull: only "true"/"false". */
static int o1_parse_bool_strict(const char* s, int* out) {
    if (s == nullptr) return 0;
    if (std::strcmp(s, "true") == 0) { *out = 1; return 1; }
    if (std::strcmp(s, "false") == 0) { *out = 0; return 1; }
    return 0;
}

static std::string o1_to_properties_text(const LpLayoutState* state) {
    std::string out;
    char buf[64];
    out += "layout.schemaVersion=1\n";
    out += "layout.packKey=" + state->pack_key + "\n";
    out += "layout.paletteKey=" + state->palette_key + "\n";
    out += std::string("layout.zen=") + (state->zen ? "true" : "false") + "\n";
    for (int i = 0; i < LP_LAYOUT_REGISTRY_COUNT; i++) {
        const LpPanelState* ps = &state->panels[i];
        std::string prefix = "layout.pack." + state->pack_key + ".panel." +
                             kO1Registry[i].id;
        std::snprintf(buf, sizeof(buf), "%d", ps->open ? 1 : 0);
        out += prefix + ".open=" + (ps->open ? "true" : "false") + "\n";
        out += prefix + ".slot=" + o1_slot_name(ps->slot) + "\n";
        std::snprintf(buf, sizeof(buf), "%d", ps->width_dp);
        out += prefix + ".widthDp=" + buf + "\n";
        std::snprintf(buf, sizeof(buf), "%d", ps->height_dp);
        out += prefix + ".heightDp=" + buf + "\n";
        std::snprintf(buf, sizeof(buf), "%d", ps->stack_index);
        out += prefix + ".stackIndex=" + buf + "\n";
        out += prefix + ".minimised=" + std::string(ps->minimised ? "true" : "false") + "\n";
        if (ps->has_float_rect) {
            std::snprintf(buf, sizeof(buf), "%d", ps->float_rect.x_dp);
            out += prefix + ".floatXdp=" + buf + "\n";
            std::snprintf(buf, sizeof(buf), "%d", ps->float_rect.y_dp);
            out += prefix + ".floatYdp=" + buf + "\n";
            std::snprintf(buf, sizeof(buf), "%d", ps->float_rect.width_dp);
            out += prefix + ".floatWidthDp=" + buf + "\n";
            std::snprintf(buf, sizeof(buf), "%d", ps->float_rect.height_dp);
            out += prefix + ".floatHeightDp=" + buf + "\n";
        }
        if (ps->has_prev_slot) {
            out += prefix + ".prevSlot=" + o1_slot_name(ps->prev_slot) + "\n";
        }
        if (ps->has_prev_float_rect) {
            std::snprintf(buf, sizeof(buf), "%d", ps->prev_float_rect.x_dp);
            out += prefix + ".prevFloatXdp=" + buf + "\n";
            std::snprintf(buf, sizeof(buf), "%d", ps->prev_float_rect.y_dp);
            out += prefix + ".prevFloatYdp=" + buf + "\n";
            std::snprintf(buf, sizeof(buf), "%d", ps->prev_float_rect.width_dp);
            out += prefix + ".prevFloatWidthDp=" + buf + "\n";
            std::snprintf(buf, sizeof(buf), "%d", ps->prev_float_rect.height_dp);
            out += prefix + ".prevFloatHeightDp=" + buf + "\n";
        }
    }
    return out;
}

LpStatus lp_layout_to_properties(const LpLayoutState* state, char* out,
                                 size_t out_cap, size_t* out_len) {
    if (state == nullptr) return LP_INVALID_ARGUMENT;
    std::string text = o1_to_properties_text(state);
    if (out_len != nullptr) *out_len = text.size() + 1;
    if (out == nullptr || out_cap == 0) return LP_INVALID_ARGUMENT;
    if (out_cap < text.size() + 1) return LP_INVALID_ARGUMENT;
    std::memcpy(out, text.c_str(), text.size() + 1);
    return LP_OK;
}

LpStatus lp_layout_from_properties(const char* text, LpViewport viewport,
                                   const char* current_palette_key,
                                   LpLayoutState** out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    *out = nullptr;
    LpViewport vp = o1_norm_viewport(viewport);
    const char* current =
        (current_palette_key != nullptr && current_palette_key[0] != '\0')
            ? current_palette_key
            : LP_LAYOUT_DEFAULT_PALETTE_KEY;
    /* Parse "key=value\n" lines into a map (unknown keys kept;
     * unknown panel ids are dropped by the per-panel loop). */
    std::map<std::string, std::string> map;
    if (text != nullptr) {
        std::string body(text);
        size_t pos = 0;
        while (pos < body.size()) {
            size_t eol = body.find('\n', pos);
            std::string line = body.substr(
                pos, eol == std::string::npos ? std::string::npos : eol - pos);
            if (!line.empty() && line[line.size() - 1] == '\r') {
                line.erase(line.size() - 1);
            }
            size_t eq = line.find('=');
            if (eq != std::string::npos) {
                map[line.substr(0, eq)] = line.substr(eq + 1);
            }
            if (eol == std::string::npos) break;
            pos = eol + 1;
        }
    }
    auto get = [&](const std::string& key) -> const std::string* {
        auto it = map.find(key);
        return it == map.end() ? nullptr : &it->second;
    };
    int version = 1;
    const std::string* v = get("layout.schemaVersion");
    if (v != nullptr) {
        int parsed = 0;
        if (o1_parse_int(v->c_str(), &parsed)) version = parsed;
    }
    if (version > 1) {
        return lp_layout_default_state(LP_LAYOUT_DEFAULT_PACK_KEY, vp, out);
    }
    char pack_resolved[16];
    {
        const std::string* pk = get("layout.packKey");
        lp_layout_resolved_pack_key(
            pk == nullptr ? LP_LAYOUT_DEFAULT_PACK_KEY : pk->c_str(),
            pack_resolved, sizeof(pack_resolved));
    }
    char palette_resolved[32];
    {
        const std::string* pal = get("layout.paletteKey");
        lp_layout_resolved_palette_key(
            pal == nullptr ? nullptr : pal->c_str(), current,
            palette_resolved, sizeof(palette_resolved));
    }
    int zen = 0;
    {
        const std::string* z = get("layout.zen");
        if (z != nullptr) {
            int b = 0;
            if (o1_parse_bool_strict(z->c_str(), &b)) zen = b;
        }
    }
    LpPackGeometry geometry;
    lp_layout_geometry(pack_resolved, &geometry);
    LpLayoutState* state = new LpLayoutState();
    state->pack_key = pack_resolved;
    state->palette_key = palette_resolved;
    state->zen = zen ? true : false;
    state->viewport = vp;
    for (int i = 0; i < LP_LAYOUT_REGISTRY_COUNT; i++) {
        const O1RegistryRow* row = &kO1Registry[i];
        LpPanelState def = o1_default_panel_state(i, &geometry, vp);
        if (std::strcmp(row->id, "world_3d") == 0) {
            state->panels[i] = def;
            continue;
        }
        std::string prefix = std::string("layout.pack.") + pack_resolved +
                             ".panel." + row->id;
        int open = def.open;
        {
            const std::string* s = get(prefix + ".open");
            if (s != nullptr) {
                int b = 0;
                if (o1_parse_bool_strict(s->c_str(), &b)) open = b;
            }
        }
        LpDockSlot slot = row->default_slot;
        {
            const std::string* s = get(prefix + ".slot");
            if (s != nullptr) {
                LpDockSlot parsed;
                if (o1_slot_from_name(s->c_str(), &parsed)) slot = parsed;
            }
        }
        LpDockSlot slot_ok =
            (row->allowed_slots & LP_LAYOUT_SLOT_BIT(slot)) != 0
                ? slot
                : row->default_slot;
        int width = def.width_dp;
        {
            const std::string* s = get(prefix + ".widthDp");
            if (s != nullptr) {
                int parsed = 0;
                if (o1_parse_int(s->c_str(), &parsed)) width = parsed;
            }
        }
        width = o1_clampi(width, 0, vp.width_px);
        int height = def.height_dp;
        {
            const std::string* s = get(prefix + ".heightDp");
            if (s != nullptr) {
                int parsed = 0;
                if (o1_parse_int(s->c_str(), &parsed)) height = parsed;
            }
        }
        height = o1_clampi(height, 0, vp.height_px);
        int stack_index = 0;
        {
            const std::string* s = get(prefix + ".stackIndex");
            if (s != nullptr) {
                int parsed = 0;
                if (o1_parse_int(s->c_str(), &parsed)) stack_index = parsed;
            }
        }
        if (stack_index < 0) stack_index = 0;
        int minimised = 0;
        {
            const std::string* s = get(prefix + ".minimised");
            if (s != nullptr) {
                int b = 0;
                if (o1_parse_bool_strict(s->c_str(), &b)) minimised = b;
            }
        }
        LpRect float_rect;
        int has_float = 0;
        /* O2 fix (linkpoint-pc eb41fed, PcLayoutModel.kt +7):
         * a closed panel carries NO float rect (O1 V-O1-6
         * canonical closed representation) — the read is
         * gated on open, so a closed panel whose def floats
         * no longer loads a centred rect the default state
         * does not have (that broke the persistence
         * round-trip; V-O2-9 garbage case). */
        if (open && slot_ok == LP_DOCK_FLOATING) {
            const std::string* fx = get(prefix + ".floatXdp");
            const std::string* fy = get(prefix + ".floatYdp");
            const std::string* fw = get(prefix + ".floatWidthDp");
            const std::string* fh = get(prefix + ".floatHeightDp");
            int x = 0, y = 0, w = 0, h = 0;
            if (fx != nullptr && fy != nullptr && fw != nullptr &&
                fh != nullptr && o1_parse_int(fx->c_str(), &x) &&
                o1_parse_int(fy->c_str(), &y) &&
                o1_parse_int(fw->c_str(), &w) &&
                o1_parse_int(fh->c_str(), &h)) {
                LpRect raw;
                raw.x_dp = x;
                raw.y_dp = y;
                raw.width_dp = w;
                raw.height_dp = h;
                lp_layout_clamp_float_rect(raw, vp, &float_rect);
                has_float = 1;
            } else {
                float_rect = o1_centred_float_rect(
                    geometry.floating_default_width_dp,
                    geometry.floating_default_height_dp, vp);
                has_float = 1;
            }
        }
        LpDockSlot prev_slot = LP_DOCK_HIDDEN;
        int has_prev_slot = 0;
        {
            const std::string* s = get(prefix + ".prevSlot");
            if (s != nullptr) {
                LpDockSlot parsed;
                if (o1_slot_from_name(s->c_str(), &parsed)) {
                    prev_slot = parsed;
                    has_prev_slot = 1;
                }
            }
        }
        LpRect prev_float;
        int has_prev_float = 0;
        {
            const std::string* fx = get(prefix + ".prevFloatXdp");
            const std::string* fy = get(prefix + ".prevFloatYdp");
            const std::string* fw = get(prefix + ".prevFloatWidthDp");
            const std::string* fh = get(prefix + ".prevFloatHeightDp");
            int x = 0, y = 0, w = 0, h = 0;
            if (fx != nullptr && fy != nullptr && fw != nullptr &&
                fh != nullptr && o1_parse_int(fx->c_str(), &x) &&
                o1_parse_int(fy->c_str(), &y) &&
                o1_parse_int(fw->c_str(), &w) &&
                o1_parse_int(fh->c_str(), &h)) {
                prev_float.x_dp = x;
                prev_float.y_dp = y;
                prev_float.width_dp = w;
                prev_float.height_dp = h;
                has_prev_float = 1;
            }
        }
        LpPanelState st;
        std::memset(&st, 0, sizeof(st));
        st.open = open;
        st.slot = open ? slot_ok : LP_DOCK_HIDDEN;
        st.width_dp = width;
        st.height_dp = height;
        st.has_float_rect = has_float;
        if (has_float) st.float_rect = float_rect;
        st.stack_index = stack_index;
        st.minimised = minimised;
        st.has_prev_slot = open ? 0 : has_prev_slot;
        if (st.has_prev_slot) st.prev_slot = prev_slot;
        st.has_prev_float_rect = open ? 0 : has_prev_float;
        if (st.has_prev_float_rect) st.prev_float_rect = prev_float;
        state->panels[i] = st;
    }
    o1_apply_narrow_rule(state);
    *out = state;
    return LP_OK;
}

/* ---- O2 docked session window (mirror cycle 125, Dec 4,
 * 2026: linkpoint-pc ee11e998 / local eb41fed) --------------
 * PURE ADAPTER DECISIONS — the stub implements the O2
 * contract FOR REAL: the 25 tab slots, the flag parse, the
 * V-O2-4 home chains, dialog visibility + rect, raise,
 * chat modes, minimap corner, guarded-builder texts. The
 * live Qt widgets (docked root, floating QDialogs) are
 * shell-side; the harness vectors V-O2-1..V-O2-12 are the
 * conformance suite the real .so must reproduce
 * number-for-number. The O1 loader fix above (float-rect
 * read gated on open) is part of this cycle. */

struct O2TabRow {
    const char* id;
    const char* title; /* Main.kt tab title */
};

/* The 25 Main.kt tab slots, in addTab order (26 addTab
 * calls at 2a4d10c — the 26th is the 3D fallback JLabel,
 * V-O2-5, not a 26th home). */
static const O2TabRow kO2Tabs[] = {
    {"world_3d", "3D view"},
    {"chat", "Local chat"},
    {"chat.im", "Messages"},
    {"friends", "Friends"},
    {"radar", "Nearby"},
    {"map", "Map"},
    {"offers", "Offers"},
    {"groups", "Groups"},
    {"transactions", "Transactions"},
    {"mute_list", "Mute"},
    {"inventory", "Inventory"},
    {"search", "Search"},
    {"profile", "Profile"},
    {"area_search", "Area search"},
    {"blacklist", "Blacklist"},
    {"animation_override", "Animation override"},
    {"poser", "Poser"},
    {"photo_tools", "Photo tools"},
    {"material_editor", "Material editor"},
    {"asset_upload", "Asset Upload"},
    {"settings", "Settings"},
    {"automation", "Automation"},
    {"text_mode", "Text mode"},
    {"camera", "Camera"},
    {"voice", "Voice"},
};

/* Migrated in O2 (PcDockedSessionWindow.buildLegacyStrip
 * `migrated` set): world_3d, chat, chat.im, friends, radar,
 * map, offers, settings, camera, voice. */
static const char* kO2Migrated[] = {
    "world_3d", "chat", "chat.im", "friends", "radar", "map",
    "offers", "settings", "camera", "voice",
};

static int o2_tab_index(const char* id) {
    if (id == nullptr) return -1;
    for (int i = 0; i < LP_LAYOUT_DOCKED_TAB_COUNT; i++) {
        if (std::strcmp(kO2Tabs[i].id, id) == 0) return i;
    }
    return -1;
}

static int o2_is_migrated_id(const char* id) {
    if (id == nullptr) return 0;
    for (size_t i = 0; i < sizeof(kO2Migrated) / sizeof(kO2Migrated[0]); i++) {
        if (std::strcmp(kO2Migrated[i], id) == 0) return 1;
    }
    return 0;
}

int lp_layout_docked_tab_count(void) {
    return LP_LAYOUT_DOCKED_TAB_COUNT;
}

LpStatus lp_layout_docked_tab_id(int index, char* out, size_t out_len) {
    if (out == nullptr || out_len == 0 || index < 0 ||
        index >= LP_LAYOUT_DOCKED_TAB_COUNT) {
        return LP_INVALID_ARGUMENT;
    }
    std::strncpy(out, kO2Tabs[index].id, out_len - 1);
    out[out_len - 1] = '\0';
    return LP_OK;
}

LpStatus lp_layout_docked_tab_title(const char* id, char* out,
                                   size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    int idx = o2_tab_index(id);
    const char* title = nullptr;
    if (idx >= 0) {
        title = kO2Tabs[idx].title;
    } else {
        /* Registry title is the fallback for ids the tab
         * list does not name (unknown ids still fail). */
        LpPanelDef def;
        if (lp_layout_def_by_id(id, &def) == LP_OK) title = def.title;
    }
    if (title == nullptr) return LP_INVALID_ARGUMENT;
    std::strncpy(out, title, out_len - 1);
    out[out_len - 1] = '\0';
    return LP_OK;
}

int lp_layout_docked_is_migrated(const char* id) {
    return o2_is_migrated_id(id);
}

int lp_layout_docked_in_legacy_strip(const char* id) {
    /* The strip carries the tab slots that have not
     * migrated — registry ids with no builder (teleport,
     * parcel, objects, notices, cache, diagnostics,
     * offline_grid, grid_console, outfits) are NOT in the
     * strip; they stay where they are today until their O4
     * migration reads their host (G-O2-1). */
    return o2_tab_index(id) >= 0 && !o2_is_migrated_id(id);
}

int lp_layout_docked_legacy_strip_index(const char* id) {
    if (!lp_layout_docked_in_legacy_strip(id)) return -1;
    /* Strip order is the trunk's buildLegacyStrip order:
     * registry order first, then non-registry builder
     * extras in builder order (asset_upload is the only
     * one today, last). */
    int index = 0;
    for (int i = 0; i < LP_LAYOUT_REGISTRY_COUNT; i++) {
        LpPanelDef def;
        if (lp_layout_panel_def(i, &def) != LP_OK) continue;
        if (!lp_layout_docked_in_legacy_strip(def.id)) continue;
        if (std::strcmp(def.id, id) == 0) return index;
        index++;
    }
    for (int i = 0; i < LP_LAYOUT_DOCKED_TAB_COUNT; i++) {
        const char* tab = kO2Tabs[i].id;
        if (o1_registry_index(tab) >= 0) continue;
        if (!lp_layout_docked_in_legacy_strip(tab)) continue;
        if (std::strcmp(tab, id) == 0) return index;
        index++;
    }
    return -1;
}

int lp_layout_docked_enabled_default(void) {
    return 0; /* OFF — scope §9, the overhaul never strands Joe. */
}

int lp_layout_docked_enabled_parse(const char* value) {
    /* Kotlin `== "true"`: only exactly "true" is on. */
    return value != nullptr && std::strcmp(value, "true") == 0;
}

LpStatus lp_layout_docked_enabled_serialize(int enabled, char* out,
                                           size_t out_cap, size_t* out_len) {
    std::string text = std::string(LP_LAYOUT_DOCKED_CONFIG_KEY) + "=" +
                       (enabled ? "true" : "false") + "\n";
    if (out_len != nullptr) *out_len = text.size() + 1;
    if (out == nullptr || out_cap == 0) return LP_INVALID_ARGUMENT;
    if (out_cap < text.size() + 1) return LP_INVALID_ARGUMENT;
    std::memcpy(out, text.c_str(), text.size() + 1);
    return LP_OK;
}

/* The V-O2-4 when-chain; with_raise_target = 1 keeps the
 * FLOATING-default arm (a closed floating panel's home is
 * the dialog it opens on raise), = 0 drops it (the live
 * slot: a closed panel maps NOWHERE — HIDDEN). */
static LpLayoutDockedHome o2_home_impl(const LpLayoutState* state,
                                       const char* panel_id,
                                       int has_builder,
                                       int with_raise_target) {
    if (state == nullptr || panel_id == nullptr ||
        panel_id[0] == '\0') {
        return LP_DOCKED_HOME_NOWHERE;
    }
    if (std::strcmp(panel_id, "world_3d") == 0) {
        return LP_DOCKED_HOME_BASE;
    }
    if (std::strcmp(panel_id, "chat.im") == 0) {
        return LP_DOCKED_HOME_CHAT_MODE;
    }
    int idx = o1_registry_index(panel_id);
    LpPanelState ps;
    if (idx < 0) {
        /* A non-registry id: a builder extra joins the
         * strip (asset_upload today); without a builder it
         * has no home. */
        return has_builder ? LP_DOCKED_HOME_STRIP
                           : LP_DOCKED_HOME_NOWHERE;
    }
    if (lp_layout_panel_state(state, panel_id, &ps) != LP_OK) {
        return LP_DOCKED_HOME_NOWHERE;
    }
    if (ps.open && ps.slot == LP_DOCK_FLOATING) {
        return LP_DOCKED_HOME_FLOATING;
    }
    if (std::strcmp(panel_id, "map") == 0 && !ps.open) {
        return LP_DOCKED_HOME_CORNER;
    }
    if (ps.open) return LP_DOCKED_HOME_DOCKED;
    /* STRIP is checked BEFORE the floating-default arm, so
     * unmigrated floating panels (profile/transactions)
     * map to the strip, where the adapter hosts them. */
    if (lp_layout_docked_in_legacy_strip(panel_id)) {
        return LP_DOCKED_HOME_STRIP;
    }
    if (with_raise_target) {
        LpPanelDef def;
        if (lp_layout_def_by_id(panel_id, &def) == LP_OK &&
            def.default_slot == LP_DOCK_FLOATING) {
            return LP_DOCKED_HOME_FLOATING;
        }
    }
    return LP_DOCKED_HOME_NOWHERE;
}

LpLayoutDockedHome lp_layout_docked_home(const LpLayoutState* state,
                                        const char* panel_id,
                                        int has_builder) {
    return o2_home_impl(state, panel_id, has_builder, 1);
}

LpLayoutDockedHome lp_layout_docked_live_home(const LpLayoutState* state,
                                             const char* panel_id,
                                             int has_builder) {
    return o2_home_impl(state, panel_id, has_builder, 0);
}

int lp_layout_docked_dialog_visible(const LpLayoutState* state,
                                   const char* panel_id) {
    if (state == nullptr) return 0;
    LpPanelState ps;
    if (lp_layout_panel_state(state, panel_id, &ps) != LP_OK) return 0;
    /* syncDialogVisibility: visible exactly when its panel
     * is open, floating, and Zen is off. */
    return !state->zen && ps.open && ps.slot == LP_DOCK_FLOATING;
}

LpStatus lp_layout_docked_float_rect(const LpLayoutState* state,
                                    const char* panel_id, LpRect* out) {
    if (state == nullptr || out == nullptr) return LP_INVALID_ARGUMENT;
    LpPanelDef def;
    if (lp_layout_def_by_id(panel_id, &def) != LP_OK) {
        return LP_INVALID_ARGUMENT;
    }
    if (!def.can_float) return LP_INVALID_ARGUMENT;
    LpPanelState ps;
    if (lp_layout_panel_state(state, panel_id, &ps) != LP_OK) {
        return LP_INVALID_ARGUMENT;
    }
    /* openFloating chain: the model's float rect, else the
     * panel rect, else the (100, 100, 480, 360) fallback. */
    if (ps.has_float_rect) {
        *out = ps.float_rect;
        return LP_OK;
    }
    LpRect rect;
    if (lp_layout_panel_rect(state, panel_id, &rect)) {
        *out = rect;
        return LP_OK;
    }
    out->x_dp = LP_LAYOUT_DOCKED_FLOAT_FALLBACK_X_DP;
    out->y_dp = LP_LAYOUT_DOCKED_FLOAT_FALLBACK_Y_DP;
    out->width_dp = LP_LAYOUT_DOCKED_FLOAT_FALLBACK_WIDTH_DP;
    out->height_dp = LP_LAYOUT_DOCKED_FLOAT_FALLBACK_HEIGHT_DP;
    return LP_OK;
}

LpStatus lp_layout_docked_raise_panel(LpLayoutState* state,
                                     const char* panel_id,
                                     int* out_is_floating) {
    if (state == nullptr || out_is_floating == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    if (o1_registry_index(panel_id) < 0) return LP_INVALID_ARGUMENT;
    LpPanelState before;
    if (lp_layout_panel_state(state, panel_id, &before) != LP_OK) {
        return LP_INVALID_ARGUMENT;
    }
    if (!before.open) {
        LpStatus st = lp_layout_open_panel(state, panel_id);
        if (st != LP_OK) return st;
    }
    /* Re-read the state AFTER opening: the captured
     * pre-open state still reads HIDDEN for a freshly
     * opened floating panel — without this, the first
     * raise opens it in the model but shows no dialog
     * (V-O2-11). */
    LpPanelState after;
    if (lp_layout_panel_state(state, panel_id, &after) != LP_OK) {
        return LP_INVALID_ARGUMENT;
    }
    *out_is_floating = (after.slot == LP_DOCK_FLOATING) ? 1 : 0;
    return LP_OK;
}

LpStatus lp_layout_docked_chat_mode(const char* mode_id, char* out,
                                   size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    const char* mode = "LOCAL";
    if (mode_id != nullptr) {
        if (std::strcmp(mode_id, "chat.im") == 0) mode = "IM";
        else if (std::strcmp(mode_id, "chat.group") == 0) mode = "GROUP";
    }
    if (std::strlen(mode) + 1 > out_len) return LP_INVALID_ARGUMENT;
    std::strcpy(out, mode);
    return LP_OK;
}

int lp_layout_docked_minimap_corner_shown(const LpLayoutState* state) {
    if (state == nullptr) return 0;
    LpPanelState map;
    if (lp_layout_panel_state(state, "map", &map) != LP_OK) return 0;
    /* The corner shows the map while the Map panel is
     * closed; in Zen the corner is hidden with the rest
     * of the chrome. */
    return !state->zen && !map.open;
}

LpStatus lp_layout_docked_unavailable_text(const char* panel_id,
                                          int builder_failed,
                                          char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    char title[64];
    if (lp_layout_docked_tab_title(panel_id, title, sizeof(title)) !=
        LP_OK) {
        return LP_INVALID_ARGUMENT;
    }
    std::string text;
    if (!builder_failed) {
        text = std::string("The ") + title +
               " panel is not available in this build.";
    } else if (std::strcmp(panel_id, "world_3d") == 0) {
        /* The M5.1 3D guard fallback, verbatim in Linux
         * wording: the log path is the shell's log
         * location, specified here. */
        text = "The 3D view could not start on this machine — see "
               "~/.config/linkpoint/linkpoint.log. Everything else "
               "works.";
    } else {
        text = std::string("The ") + title +
               " panel could not start — see "
               "~/.config/linkpoint/linkpoint.log. Everything else "
               "works.";
    }
    if (text.size() + 1 > out_len) return LP_INVALID_ARGUMENT;
    std::memcpy(out, text.c_str(), text.size() + 1);
    return LP_OK;
}

/* ---- Gamepad controller mapping visualizer (mirror cycle
 * 123, Dec 3, 2026: Linkpoint-Android 738b1860) ---- */

namespace {

struct GamepadPresetBinding {
    LpWorldAction action;
    int32_t code;
};

/* Transcribed from GamepadPreset.bindings (WorldInput.kt),
 * declaration order follows LpWorldAction. */
const GamepadPresetBinding kGamepadSlStandard[] = {
    {LP_WORLD_MOVE_FORWARD, LP_WORLD_PAD_DPAD_UP},
    {LP_WORLD_MOVE_BACKWARD, LP_WORLD_PAD_DPAD_DOWN},
    {LP_WORLD_TURN_LEFT, LP_WORLD_PAD_DPAD_LEFT},
    {LP_WORLD_TURN_RIGHT, LP_WORLD_PAD_DPAD_RIGHT},
    {LP_WORLD_JUMP_FLY_UP, LP_WORLD_PAD_A},
    {LP_WORLD_CROUCH_FLY_DOWN, LP_WORLD_PAD_B},
    {LP_WORLD_TOGGLE_FLY, LP_WORLD_PAD_Y},
    {LP_WORLD_TOGGLE_RUN, LP_WORLD_PAD_THUMBL},
    {LP_WORLD_TOGGLE_MOUSELOOK, LP_WORLD_PAD_R1},
    {LP_WORLD_RESET_CAMERA, LP_WORLD_PAD_THUMBR},
    {LP_WORLD_ZOOM_IN, LP_WORLD_PAD_R2},
    {LP_WORLD_ZOOM_OUT, LP_WORLD_PAD_L2},
    {LP_WORLD_INTERACT_RETICLE, LP_WORLD_PAD_X},
    {LP_WORLD_TOGGLE_VOICE_MUTE, LP_WORLD_PAD_L1},
    {LP_WORLD_TOGGLE_ZEN_HUD, LP_WORLD_PAD_SELECT},
    {LP_WORLD_OPEN_QUICK_MENU, LP_WORLD_PAD_START},
};

const GamepadPresetBinding kGamepadSlCameraOrbit[] = {
    {LP_WORLD_JUMP_FLY_UP, LP_WORLD_PAD_A},
    {LP_WORLD_CROUCH_FLY_DOWN, LP_WORLD_PAD_B},
    {LP_WORLD_TOGGLE_FLY, LP_WORLD_PAD_Y},
    {LP_WORLD_TOGGLE_RUN, LP_WORLD_PAD_THUMBL},
    {LP_WORLD_TOGGLE_MOUSELOOK, LP_WORLD_PAD_R1},
    {LP_WORLD_RESET_CAMERA, LP_WORLD_PAD_THUMBR},
    {LP_WORLD_ZOOM_IN, LP_WORLD_PAD_R2},
    {LP_WORLD_ZOOM_OUT, LP_WORLD_PAD_L2},
    {LP_WORLD_ORBIT_UP, LP_WORLD_PAD_DPAD_UP},
    {LP_WORLD_ORBIT_DOWN, LP_WORLD_PAD_DPAD_DOWN},
    {LP_WORLD_ORBIT_LEFT, LP_WORLD_PAD_DPAD_LEFT},
    {LP_WORLD_ORBIT_RIGHT, LP_WORLD_PAD_DPAD_RIGHT},
    {LP_WORLD_INTERACT_RETICLE, LP_WORLD_PAD_X},
    {LP_WORLD_SIT_OR_STAND, LP_WORLD_PAD_L1},
    {LP_WORLD_TOGGLE_ZEN_HUD, LP_WORLD_PAD_SELECT},
    {LP_WORLD_OPEN_QUICK_MENU, LP_WORLD_PAD_START},
};

int32_t gamepad_preset_binding_raw(LpGamepadPreset preset,
                                   LpWorldAction action) {
    const GamepadPresetBinding* table = nullptr;
    size_t n = 0;
    if (preset == LP_GAMEPAD_PRESET_SL_STANDARD) {
        table = kGamepadSlStandard;
        n = sizeof(kGamepadSlStandard) / sizeof(kGamepadSlStandard[0]);
    } else if (preset == LP_GAMEPAD_PRESET_SL_CAMERA_ORBIT) {
        table = kGamepadSlCameraOrbit;
        n = sizeof(kGamepadSlCameraOrbit) / sizeof(kGamepadSlCameraOrbit[0]);
    } else {
        return 0;
    }
    for (size_t i = 0; i < n; ++i) {
        if (table[i].action == action) return table[i].code;
    }
    return 0;
}

int32_t gamepad_preset_valid(LpGamepadPreset p) {
    return p >= 0 && p < LP_GAMEPAD_PRESET_COUNT;
}

struct GamepadCatalogEntry {
    int32_t code;
    const char* glyph;
    const char* name;
    LpGamepadZone zone;
    const char* hint;
};

/* Transcribed from GamepadButtonCatalog.ALL_BUTTONS
 * (WorldInput.kt), order preserved. */
const GamepadCatalogEntry kGamepadCatalog[] = {
    {LP_WORLD_PAD_L2, "LT", "Left Trigger (L2 / LT)", LP_GAMEPAD_ZONE_SHOULDERS, "SL Zoom Out"},
    {LP_WORLD_PAD_L1, "LB", "Left Bumper (L1 / LB)", LP_GAMEPAD_ZONE_SHOULDERS, "SL Voice Mic"},
    {LP_WORLD_PAD_R1, "RB", "Right Bumper (R1 / RB)", LP_GAMEPAD_ZONE_SHOULDERS, "SL Mouselook"},
    {LP_WORLD_PAD_R2, "RT", "Right Trigger (R2 / RT)", LP_GAMEPAD_ZONE_SHOULDERS, "SL Zoom In"},
    {LP_WORLD_PAD_DPAD_UP, "\xe2\x96\xb2", "D-Pad Up", LP_GAMEPAD_ZONE_DPAD, "SL Move Forward"},
    {LP_WORLD_PAD_DPAD_DOWN, "\xe2\x96\xbc", "D-Pad Down", LP_GAMEPAD_ZONE_DPAD, "SL Move Back"},
    {LP_WORLD_PAD_DPAD_LEFT, "\xe2\x97\x80", "D-Pad Left", LP_GAMEPAD_ZONE_DPAD, "SL Turn Left"},
    {LP_WORLD_PAD_DPAD_RIGHT, "\xe2\x96\xb6", "D-Pad Right", LP_GAMEPAD_ZONE_DPAD, "SL Turn Right"},
    {LP_WORLD_PAD_Y, "Y", "Y / Triangle", LP_GAMEPAD_ZONE_FACE, "SL Toggle Fly"},
    {LP_WORLD_PAD_X, "X", "X / Square", LP_GAMEPAD_ZONE_FACE, "SL Interact"},
    {LP_WORLD_PAD_B, "B", "B / Circle", LP_GAMEPAD_ZONE_FACE, "SL Crouch / Fly Down"},
    {LP_WORLD_PAD_A, "A", "A / Cross", LP_GAMEPAD_ZONE_FACE, "SL Jump / Fly Up"},
    {LP_WORLD_PAD_SELECT, "View", "Select / View", LP_GAMEPAD_ZONE_CENTER, "SL Hide HUD"},
    {LP_WORLD_PAD_START, "Menu", "Start / Menu", LP_GAMEPAD_ZONE_CENTER, "SL Quick Menu"},
    {LP_WORLD_PAD_THUMBL, "L3", "Left Stick Click (L3)", LP_GAMEPAD_ZONE_STICKS, "SL Always Run"},
    {LP_WORLD_PAD_THUMBR, "R3", "Right Stick Click (R3)", LP_GAMEPAD_ZONE_STICKS, "SL Reset Camera"},
};

/* Transcribed from ControllerMappingLabels.shortActionLabel,
 * indexed by LpWorldAction. */
const char* kGamepadShortActionLabels[LP_WORLD_ACTION_COUNT] = {
    "Move Fwd",    /* MOVE_FORWARD */
    "Move Back",   /* MOVE_BACKWARD */
    "Turn Left",   /* TURN_LEFT */
    "Turn Right",  /* TURN_RIGHT */
    "Strafe L",    /* STRAFE_LEFT */
    "Strafe R",    /* STRAFE_RIGHT */
    "Jump / Up",   /* JUMP_FLY_UP */
    "Crouch / Dn", /* CROUCH_FLY_DOWN */
    "Toggle Fly",  /* TOGGLE_FLY */
    "Always Run",  /* TOGGLE_RUN */
    "Mouselook",   /* TOGGLE_MOUSELOOK */
    "Reset Cam",   /* RESET_CAMERA */
    "Zoom In",     /* ZOOM_IN */
    "Zoom Out",    /* ZOOM_OUT */
    "Orbit Up",    /* ORBIT_UP */
    "Orbit Down",  /* ORBIT_DOWN */
    "Orbit Left",  /* ORBIT_LEFT */
    "Orbit Right", /* ORBIT_RIGHT */
    "Interact",    /* INTERACT_RETICLE */
    "Sit / Stand", /* SIT_OR_STAND */
    "Voice Mic",   /* TOGGLE_VOICE_MUTE */
    "Local Chat",  /* FOCUS_CHAT */
    "Hide HUD",    /* TOGGLE_ZEN_HUD */
    "Quick Menu",  /* OPEN_QUICK_MENU */
};

void gamepad_copy_spec(LpGamepadButtonSpec* out,
                       const GamepadCatalogEntry* e) {
    out->code = e->code;
    std::snprintf(out->short_glyph, sizeof(out->short_glyph), "%s",
                  e->glyph);
    std::snprintf(out->full_name, sizeof(out->full_name), "%s",
                  e->name);
    out->zone = e->zone;
    std::snprintf(out->sl_hint, sizeof(out->sl_hint), "%s", e->hint);
}

} // namespace

LpStatus lp_gamepad_preset_label(LpGamepadPreset preset,
                                 char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    if (!gamepad_preset_valid(preset)) return LP_INVALID_ARGUMENT;
    std::snprintf(out, out_len, "%s",
                  preset == LP_GAMEPAD_PRESET_SL_STANDARD
                      ? "SL Standard"
                      : "SL Camera & Flycam");
    return LP_OK;
}

LpStatus lp_gamepad_preset_summary(LpGamepadPreset preset,
                                   char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    if (!gamepad_preset_valid(preset)) return LP_INVALID_ARGUMENT;
    std::snprintf(out, out_len, "%s",
                  preset == LP_GAMEPAD_PRESET_SL_STANDARD
                      ? "Twin-stick movement & camera rotation, A Jump, B Crouch, X Interact, Y Fly, LT/RT Zoom, D-Pad Move"
                      : "Left stick Move & Turn, D-Pad Camera Orbit, LT/RT Zoom, LB Sit/Stand, RB Mouselook, R3 Reset Camera");
    return LP_OK;
}

LpStatus lp_gamepad_preset_left_stick_mode(
    LpGamepadPreset preset, LpLeftStickMode* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    if (!gamepad_preset_valid(preset)) return LP_INVALID_ARGUMENT;
    *out = preset == LP_GAMEPAD_PRESET_SL_STANDARD
               ? LP_LEFT_STICK_SL_STRAFE
               : LP_LEFT_STICK_SL_TURN;
    return LP_OK;
}

LpStatus lp_gamepad_preset_binding(LpGamepadPreset preset,
                                   LpWorldAction action,
                                   int32_t* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    if (!gamepad_preset_valid(preset)) return LP_INVALID_ARGUMENT;
    if (!world_action_valid(action)) return LP_INVALID_ARGUMENT;
    *out = gamepad_preset_binding_raw(preset, action);
    return LP_OK;
}

LpStatus lp_world_input_matching_gamepad_preset(
    const LpWorldInputConfig* config, int32_t* out) {
    if (config == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    *out = -1;
    for (int32_t p = 0; p < LP_GAMEPAD_PRESET_COUNT; ++p) {
        LpGamepadPreset preset = static_cast<LpGamepadPreset>(p);
        LpLeftStickMode mode = LP_LEFT_STICK_SL_STRAFE;
        lp_gamepad_preset_left_stick_mode(preset, &mode);
        if (config->left_stick_mode != mode) continue;
        int32_t matches = 1;
        for (int32_t a = 0; a < LP_WORLD_ACTION_COUNT; ++a) {
            if (config->gamepad[a] !=
                gamepad_preset_binding_raw(
                    preset, static_cast<LpWorldAction>(a))) {
                matches = 0;
                break;
            }
        }
        if (matches) {
            *out = p;
            return LP_OK;
        }
    }
    return LP_OK;
}

LpStatus lp_world_input_with_gamepad_preset(
    const LpWorldInputConfig* config, LpGamepadPreset preset,
    LpWorldInputConfig* out) {
    if (config == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    if (!gamepad_preset_valid(preset)) return LP_INVALID_ARGUMENT;
    *out = *config;
    for (int32_t a = 0; a < LP_WORLD_ACTION_COUNT; ++a) {
        out->gamepad[a] = gamepad_preset_binding_raw(
            preset, static_cast<LpWorldAction>(a));
    }
    LpLeftStickMode mode = LP_LEFT_STICK_SL_STRAFE;
    lp_gamepad_preset_left_stick_mode(preset, &mode);
    out->left_stick_mode = static_cast<int32_t>(mode);
    return LP_OK;
}

LpStatus lp_world_input_with_gamepad_button_mapped(
    const LpWorldInputConfig* config, int32_t button_code,
    int32_t action, LpWorldInputConfig* out) {
    if (config == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    if (action != -1 && !world_action_valid(
                             static_cast<LpWorldAction>(action))) {
        return LP_INVALID_ARGUMENT;
    }
    *out = *config;
    /* Button 0 is a no-op returning the config unchanged
     * (the trunk returns `this` when buttonCode == 0). */
    if (button_code == 0) return LP_OK;
    for (int32_t a = 0; a < LP_WORLD_ACTION_COUNT; ++a) {
        if (out->gamepad[a] == button_code) out->gamepad[a] = 0;
    }
    if (action >= 0) {
        out->gamepad[action] = button_code;
    }
    return LP_OK;
}

LpStatus lp_world_input_clear_gamepad(
    const LpWorldInputConfig* config, LpWorldInputConfig* out) {
    if (config == nullptr || out == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    *out = *config;
    for (int32_t a = 0; a < LP_WORLD_ACTION_COUNT; ++a) {
        out->gamepad[a] = 0;
    }
    return LP_OK;
}

int32_t lp_gamepad_catalog_count(void) {
    return LP_GAMEPAD_CATALOG_COUNT;
}

LpStatus lp_gamepad_catalog_at(int32_t index,
                               LpGamepadButtonSpec* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    if (index < 0 || index >= LP_GAMEPAD_CATALOG_COUNT) {
        return LP_INVALID_ARGUMENT;
    }
    gamepad_copy_spec(out, &kGamepadCatalog[index]);
    return LP_OK;
}

LpStatus lp_gamepad_catalog_by_code(int32_t code,
                                    LpGamepadButtonSpec* out) {
    if (out == nullptr) return LP_INVALID_ARGUMENT;
    for (int32_t i = 0; i < LP_GAMEPAD_CATALOG_COUNT; ++i) {
        if (kGamepadCatalog[i].code == code) {
            gamepad_copy_spec(out, &kGamepadCatalog[i]);
            return LP_OK;
        }
    }
    return LP_INVALID_ARGUMENT;
}

LpStatus lp_gamepad_button_label(int32_t code,
                                 char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    const char* label = nullptr;
    switch (code) {
        case 0: label = "Unbound"; break;
        case LP_WORLD_PAD_DPAD_UP: label = "D-Pad Up"; break;
        case LP_WORLD_PAD_DPAD_DOWN: label = "D-Pad Down"; break;
        case LP_WORLD_PAD_DPAD_LEFT: label = "D-Pad Left"; break;
        case LP_WORLD_PAD_DPAD_RIGHT: label = "D-Pad Right"; break;
        case LP_WORLD_PAD_A: label = "Pad A"; break;
        case LP_WORLD_PAD_B: label = "Pad B"; break;
        case LP_WORLD_PAD_X: label = "Pad X"; break;
        case LP_WORLD_PAD_Y: label = "Pad Y"; break;
        case LP_WORLD_PAD_L1: label = "L1 / LB"; break;
        case LP_WORLD_PAD_R1: label = "R1 / RB"; break;
        case LP_WORLD_PAD_L2: label = "L2 / LT"; break;
        case LP_WORLD_PAD_R2: label = "R2 / RT"; break;
        case LP_WORLD_PAD_THUMBL: label = "L3 (Left Stick)"; break;
        case LP_WORLD_PAD_THUMBR: label = "R3 (Right Stick)"; break;
        case LP_WORLD_PAD_START: label = "Start / Menu"; break;
        case LP_WORLD_PAD_SELECT: label = "Select / View"; break;
        default: break;
    }
    if (label != nullptr) {
        std::snprintf(out, out_len, "%s", label);
        return LP_OK;
    }
    /* Any other code falls back to lp_world_key_label
     * (the trunk's KeyChord.keyCodeLabel fallback). */
    return lp_world_key_label(code, out, out_len);
}

LpStatus lp_gamepad_short_action_label(int32_t action,
                                       char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    if (action == -1) {
        std::snprintf(out, out_len, "Unbound");
        return LP_OK;
    }
    if (!world_action_valid(static_cast<LpWorldAction>(action))) {
        return LP_INVALID_ARGUMENT;
    }
    std::snprintf(out, out_len, "%s",
                  kGamepadShortActionLabels[action]);
    return LP_OK;
}

LpStatus lp_gamepad_left_stick_summary(LpLeftStickMode mode,
                                       char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    if (mode != LP_LEFT_STICK_SL_STRAFE &&
        mode != LP_LEFT_STICK_SL_TURN) {
        return LP_INVALID_ARGUMENT;
    }
    std::snprintf(out, out_len, "%s",
                  mode == LP_LEFT_STICK_SL_STRAFE ? "Move & Strafe"
                                                  : "Move & Turn");
    return LP_OK;
}

LpStatus lp_gamepad_right_stick_summary(int32_t invert_x,
                                        int32_t invert_y,
                                        char* out, size_t out_len) {
    if (out == nullptr || out_len == 0) return LP_INVALID_ARGUMENT;
    std::string s = "Camera Rotate";
    if (invert_x || invert_y) {
        s += " (Inv";
        if (invert_x) s += " X";
        if (invert_y) s += " Y";
        s += ")";
    }
    std::snprintf(out, out_len, "%s", s.c_str());
    return LP_OK;
}

LpStatus lp_world_input_left_stick_axes(
    LpLeftStickMode mode, float left_x, float left_y,
    float* fwd, float* strafe, float* turn) {
    if (fwd == nullptr || strafe == nullptr || turn == nullptr) {
        return LP_INVALID_ARGUMENT;
    }
    if (mode != LP_LEFT_STICK_SL_STRAFE &&
        mode != LP_LEFT_STICK_SL_TURN) {
        return LP_INVALID_ARGUMENT;
    }
    *fwd = -left_y;
    *strafe = mode == LP_LEFT_STICK_SL_STRAFE ? -left_x : 0.0f;
    *turn = mode == LP_LEFT_STICK_SL_TURN ? -left_x : 0.0f;
    return LP_OK;
}

int32_t lp_gamepad_is_button_code(int32_t code) {
    return code >= LP_WORLD_PAD_A && code <= LP_WORLD_PAD_MODE
               ? 1
               : 0;
}

LpStatus lp_gamepad_visual_mapper_set_active(int32_t active) {
    (void)active;
    return LP_NOT_LINKED;
}

LpStatus lp_gamepad_live_get(LpGamepadLiveState* out) {
    (void)out;
    return LP_NOT_LINKED;
}

LpStatus lp_gamepad_dispatch_direct(int32_t button_code,
                                    int32_t down,
                                    int32_t is_gamepad,
                                    int32_t* consumed) {
    (void)button_code;
    (void)down;
    (void)is_gamepad;
    (void)consumed;
    return LP_NOT_LINKED;
}

} // extern "C"
