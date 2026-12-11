/* weather_precip_harness — mirror cycle 438
 * (Android PR63 e3118ece, issue 47: weather_precip.mat
 * GLSL ES 3.00 fix for filamat). Pure audit/eval
 * computed FOR REAL by the stub; no Qt/Filament/
 * Vulkan/GPU verb (D-C438-4). CONTRACT CHECK ONLY
 * (see docs/C438-WEATHER-PRECIP-PARAMETERS.md).
 * Replays Android WeatherPrecipMaterialTest vectors
 * plus mutated-source regressions and shader math. */
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include "linkpoint_base.h"
static int failures = 0, checks = 0;
static void ck(const char* n, long long got, long long want) {
    checks++; const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got %lld want %lld\n", got, want); failures++; }
}
static void ckd(const char* n, double got, double want) {
    checks++; const int ok = std::fabs(got - want) < 1e-9;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got %.12g want %.12g\n", got, want); failures++; }
}
static void cks(const char* n, const char* got, const char* want) {
    checks++; const int ok = got && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got [%s] want [%s]\n", got ? got : "(null)", want); failures++; }
}
static std::string read_mat() {
    const char* paths[] = {"materials/weather_precip.mat",
        "../materials/weather_precip.mat",
        "app/src/main/assets/materials/weather_precip.mat"};
    for (const char* p : paths) {
        std::FILE* f = std::fopen(p, "rb");
        if (!f) continue;
        std::string s; char buf[4096]; size_t n;
        while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) s.append(buf, n);
        std::fclose(f); return s;
    }
    return std::string();
}
static LpWeatherPrecipAudit audit(const std::string& s) {
    LpWeatherPrecipAudit a{};
    ck("audit rc", lp_weather_precip_audit(s.c_str(), &a), LP_OK);
    return a;
}
static std::string mutated(std::string s, const char* from, const char* to) {
    size_t p = s.find(from);
    ck("mutation anchor found", p != std::string::npos, 1);
    if (p != std::string::npos) s.replace(p, std::strlen(from), to);
    return s;
}
static LpWeatherPrecipEval eval(double sx, double sy, double dens,
    double kind, double cx, double cy, double dist) {
    LpWeatherPrecipEval e{};
    ck("eval rc", lp_weather_precip_eval(sx, sy, dens, kind, cx, cy,
        dist, 1.0, 0.5, 0.25, 0.0, &e), LP_OK);
    return e;
}
int main() {
    std::string mat = read_mat();
    ck("weather_precip.mat found", !mat.empty(), 1);
    LpWeatherPrecipAudit a = audit(mat);
    ck("all audit flags", a.flags, LP_WPRECIP_F_ALL);
    ck("param count 11", a.param_count, 11);
    ck("params matching 11", a.params_matching, 11);
    ck("no reserved active", a.reserved_active_count, 0);
    ck("no vertex getUV", a.vertex_getuv_count, 0);
    ck("dropActive decl+uses >=4", a.dropactive_count >= 4, 1);
    const int bits[] = {LP_WPRECIP_F_NAME, LP_WPRECIP_F_SHADING,
        LP_WPRECIP_F_BLENDING, LP_WPRECIP_F_DOMAIN,
        LP_WPRECIP_F_DEPTH_CULL, LP_WPRECIP_F_NO_DEPTH_WRITE,
        LP_WPRECIP_F_DOUBLE_SIDED, LP_WPRECIP_F_FLIP_UV_FALSE,
        LP_WPRECIP_F_REQUIRES, LP_WPRECIP_F_PARAMS,
        LP_WPRECIP_F_VERTEX_UV, LP_WPRECIP_F_NO_VERTEX_GETUV,
        LP_WPRECIP_F_NO_RESERVED_ACTIVE, LP_WPRECIP_F_DROPACTIVE,
        LP_WPRECIP_F_FRAGMENT_GETUV, LP_WPRECIP_F_PREMULTIPLY};
    for (int b : bits) ck("flag bit set", (a.flags & b) != 0, 1);

    /* expected uniforms, exact Android test map */
    const char* names[11] = {"uCameraPos","uVolumeSize","uTime",
        "uDensity","uKind","uFallSpeed","uWindDrift","uDropSize",
        "uSwayAmp","uTint","uLightningBoost"};
    const char* types[11] = {"float3","float3","float","float",
        "float","float","float2","float2","float","float3","float"};
    for (int i = 0; i < 11; i++) {
        const char* n = nullptr; const char* t = nullptr;
        ck("param rc", lp_weather_precip_param(i, &n, &t), LP_OK);
        cks("param name", n, names[i]);
        cks("param type", t, types[i]);
    }
    const char* dummy = nullptr;
    ck("param -1 invalid", lp_weather_precip_param(-1, &dummy, &dummy),
       LP_INVALID_ARGUMENT);
    ck("param 11 invalid", lp_weather_precip_param(11, &dummy, &dummy),
       LP_INVALID_ARGUMENT);
    ck("audit null invalid", lp_weather_precip_audit(nullptr, &a),
       LP_INVALID_ARGUMENT);
    ck("audit null out invalid",
       lp_weather_precip_audit(mat.c_str(), nullptr), LP_INVALID_ARGUMENT);

    /* regressions: each pre-PR63 defect must fail its flag */
    LpWeatherPrecipAudit m;
    m = audit(mutated(mat, "    flipUV : false,\n", ""));
    ck("no flipUV line fails flip flag",
       (m.flags & LP_WPRECIP_F_FLIP_UV_FALSE) != 0, 0);
    m = audit(mutated(mat, "flipUV : false", "flipUV : true"));
    ck("flipUV true fails flip flag",
       (m.flags & LP_WPRECIP_F_FLIP_UV_FALSE) != 0, 0);
    m = audit(mutated(mat, "vec2 corner = material.uv0;",
                      "vec2 corner = getUV0();"));
    ck("vertex getUV0 fails vertex-uv flag",
       (m.flags & LP_WPRECIP_F_VERTEX_UV) != 0, 0);
    ck("vertex getUV0 fails no-getuv flag",
       (m.flags & LP_WPRECIP_F_NO_VERTEX_GETUV) != 0, 0);
    ck("vertex getUV count 1", m.vertex_getuv_count, 1);
    m = audit(mutated(mat, "vec2 seed = material.uv1;",
                      "vec2 seed = getUV1();"));
    ck("vertex getUV1 fails no-getuv flag",
       (m.flags & LP_WPRECIP_F_NO_VERTEX_GETUV) != 0, 0);
    std::string old = mat;
    for (size_t p = 0; (p = old.find("dropActive", p)) != std::string::npos;)
        old.replace(p, 10, "active");
    m = audit(old);
    ck("reserved active fails flag",
       (m.flags & LP_WPRECIP_F_NO_RESERVED_ACTIVE) != 0, 0);
    ck("reserved active counted", m.reserved_active_count >= 4, 1);
    ck("reserved active fails dropActive flag",
       (m.flags & LP_WPRECIP_F_DROPACTIVE) != 0, 0);
    /* dropActive contains no word-boundary active (already 0 above);
     * a longer identifier must not false-positive */
    m = audit(mutated(mat, "float dropActive = step(seed.x, clamp(materialParams.uDensity, 0.0, 1.0));\n\n        vec3 vol",
                      "float dropActiveX = step(seed.x, clamp(materialParams.uDensity, 0.0, 1.0));\n        float dropActive = dropActiveX;\n\n        vec3 vol"));
    ck("dropActiveX not reserved", m.reserved_active_count, 0);
    m = audit(mutated(mat, "name : uTint", "name : uTintX"));
    ck("renamed uniform fails params flag",
       (m.flags & LP_WPRECIP_F_PARAMS) != 0, 0);
    ck("renamed uniform matching 10", m.params_matching, 10);
    m = audit(mutated(mat, "type : float3, name : uTint",
                      "type : float, name : uTint"));
    ck("wrong uniform type fails params flag",
       (m.flags & LP_WPRECIP_F_PARAMS) != 0, 0);
    m = audit(mutated(mat, "    depthWrite : false,", "    depthWrite : true,"));
    ck("depthWrite true fails flag",
       (m.flags & LP_WPRECIP_F_NO_DEPTH_WRITE) != 0, 0);
    m = audit(mutated(mat, "vec4(litTint * finalAlpha, finalAlpha)",
                      "vec4(litTint, finalAlpha)"));
    ck("unpremultiplied fails flag",
       (m.flags & LP_WPRECIP_F_PREMULTIPLY) != 0, 0);
    m = audit("");
    ck("empty source no flags except vacuous",
       m.flags, LP_WPRECIP_F_NO_RESERVED_ACTIVE);
    ck("empty param count", m.param_count, 0);

    /* shader math */
    LpWeatherPrecipEval e = eval(0.5, 0.0, 1.0, 1.0, 0, 0, 5.0);
    ckd("rain centre dropActive", e.drop_active, 1.0);
    ckd("rain centre sizeScale seedY0", e.size_scale, 0.75);
    ckd("rain centre alpha", e.alpha, 0.42);
    ckd("nearKeep far", e.near_keep, 1.0);
    ckd("nearFade far", e.near_fade, 1.0);
    ckd("farFade mid", e.far_fade, 1.0);
    ckd("rain finalAlpha density1", e.final_alpha, 0.42);
    ck("rain no discard", e.discard, 0);
    ckd("premultiplied r", e.base_r, 0.42);
    ckd("premultiplied g", e.base_g, 0.21);
    ckd("premultiplied b", e.base_b, 0.105);
    e = eval(0.5, 1.0, 0.5, 1.0, 0, 0, 5.0);
    ckd("step edge equal active", e.drop_active, 1.0);
    ckd("sizeScale seedY1", e.size_scale, 1.30);
    ckd("finalAlpha density0.5", e.final_alpha, 0.42 * 0.725);
    e = eval(0.51, 1.0, 0.5, 1.0, 0, 0, 5.0);
    ckd("seed above density inactive", e.drop_active, 0.0);
    ckd("inactive sizeScale 0", e.size_scale, 0.0);
    ckd("inactive finalAlpha 0", e.final_alpha, 0.0);
    ck("inactive discard", e.discard, 1);
    e = eval(0.0, 0.0, 2.0, 1.0, 0, 0, 5.0);
    ckd("density clamped for step", e.drop_active, 1.0);
    e = eval(0.0, 0.0, 1.0, 2.0, 0, 0, 5.0);
    ckd("snow centre alpha", e.alpha, 0.76);
    ckd("snow finalAlpha", e.final_alpha, 0.76);
    e = eval(0.0, 0.0, 1.0, 3.0, 0, 0, 5.0);
    ckd("sleet centre alpha", e.alpha, 0.52);
    e = eval(0.0, 0.0, 1.0, 1.49, 0, 0, 5.0);
    ckd("kind 1.49 rain", e.alpha, 0.42);
    e = eval(0.0, 0.0, 1.0, 1.5, 0, 0, 5.0);
    ckd("kind 1.5 snow", e.alpha, 0.76);
    e = eval(0.0, 0.0, 1.0, 2.5, 0, 0, 5.0);
    ckd("kind 2.5 sleet", e.alpha, 0.52);
    e = eval(0.0, 0.0, 1.0, 1.0, 1.0, 0, 5.0);
    ckd("rain edge alpha 0", e.alpha, 0.0);
    ck("rain edge discard", e.discard, 1);
    e = eval(0.0, 0.0, 1.0, 1.0, 0, 0, 0.0);
    ckd("nearKeep at lens", e.near_keep, 0.0);
    ckd("nearFade at lens", e.near_fade, 0.0);
    ckd("finalAlpha at lens", e.final_alpha, 0.0);
    e = eval(0.0, 0.0, 1.0, 1.0, 0, 0, 20.0);
    ckd("farFade beyond", e.far_fade, 0.0);
    ck("far discard", e.discard, 1);
    LpWeatherPrecipEval le{};
    ck("eval lightning rc", lp_weather_precip_eval(0, 0, 1, 1, 0, 0,
        5.0, 1.0, 1.0, 1.0, 1.0, &le), LP_OK);
    ckd("lightning premultiply", le.base_r, 1.65 * 0.42);
    ck("eval null invalid", lp_weather_precip_eval(0,0,1,1,0,0,5,
        1,1,1,0,nullptr), LP_INVALID_ARGUMENT);

    const double consts[20] = {4,0.80,0.40,0.75,0.55,0.65,1.45,
        0.85,2.1,10,16.5,0.85,0.004,0.45,0.55,0.65,0.42,0.76,0.52,11};
    for (int i = 0; i < 20; i++) {
        double v = -1;
        ck("constant rc", lp_weather_precip_constant(i, &v), LP_OK);
        ckd("constant value", v, consts[i]);
    }
    double dv;
    ck("constant 20 invalid", lp_weather_precip_constant(20, &dv),
       LP_INVALID_ARGUMENT);
    const char* strs[] = {"weather_precip","unlit","transparent",
        "world","flipUV","material.uv0","material.uv1","dropActive",
        "getUV0","getUV1","active","filamat","GLSL ES 3.00"};
    for (int i = 0; i < 13; i++) {
        const char* s = nullptr;
        ck("string rc", lp_weather_precip_string(i, &s), LP_OK);
        cks("string value", s, strs[i]);
    }
    ck("string 13 invalid", lp_weather_precip_string(13, &dummy),
       LP_INVALID_ARGUMENT);

    std::printf("weather_precip_harness: %d checks, %d failures\n",
                checks, failures);
    return failures ? 1 : 0;
}
