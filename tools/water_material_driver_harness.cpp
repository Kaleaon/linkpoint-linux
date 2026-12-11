/* water_material_driver_harness — mirror cycle 440
 * (Android PR61 cd40b9cb: shared WaterMaterialDriver
 * deduping EnvironmentRenderer/WaterPrimRenderer).
 * Pure state/plans computed FOR REAL by the stub;
 * no Qt/Filament/Vulkan/GPU verb (D-C440-3).
 * CONTRACT CHECK ONLY (see
 * docs/C440-WATER-MATERIAL-DRIVER-PARAMETERS.md).
 * Replays the 5 moved guard tests + driver logic. */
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
static void ckf(const char* n, double got, double want) {
    checks++; const int ok = std::fabs(got - want) < 1e-6;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got %f want %f\n", got, want); failures++; }
}
static void cks(const char* n, const char* got, const char* want) {
    checks++; const int ok = got && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got [%s] want [%s]\n", got ? got : "(null)", want); failures++; }
}
static LpWaterSurfaceParams base_params() {
    LpWaterSurfaceParams p{};
    ck("defaults rc", lp_water_surface_params_defaults(
        42, LP_WATER_DISPLACER_REGION, &p), LP_OK);
    p.fog_r = 0.1f; p.fog_g = 0.2f; p.fog_b = 0.3f;
    p.fog_density = 0.04f; p.fog_modifier = 1.5;
    p.fresnel_scale = 0.9f; p.fresnel_offset = 0.05f;
    p.time_seconds = 12.5f; p.pixel_angle = 0.001f;
    p.water_height = 20.f;
    p.wave_dir1_x = 1; p.wave_dir1_y = 0;
    p.wave_dir2_x = 0; p.wave_dir2_y = 1;
    p.normal_scale_map_x = 2; p.normal_scale_map_y = 3;
    p.normal_scale_map_z = 4;
    p.blur_multiplier = 0.7;
    p.refraction_above = 0.11f; p.refraction_below = 0.22f;
    return p;
}
static LpWaterUpdateInputs base_inputs() {
    LpWaterUpdateInputs in{};
    in.light_dir[0] = 0.1f; in.light_dir[1] = 0.2f;
    in.light_dir[2] = 0.9f;
    in.light_diffuse[0] = 1; in.light_diffuse[1] = 0.9f;
    in.light_diffuse[2] = 0.8f;
    in.sun_ambient[0] = 0.3f; in.sun_ambient[1] = 0.3f;
    in.sun_ambient[2] = 0.3f;
    in.moon_ambient[0] = 0.05f; in.moon_ambient[1] = 0.06f;
    in.moon_ambient[2] = 0.07f;
    in.sun_up = 1;
    in.camera[0] = 128; in.camera[1] = 128;
    in.camera[2] = 25;
    in.normal_cur_tex = -1; in.normal_next_tex = -1;
    in.roughness = 0.42f; in.reflection_lod = 3;
    in.specular[0] = 0.5f; in.specular[1] = 0.4f;
    in.specular[2] = 0.3f;
    in.refr_offset = 0.11f; in.refr_eta = 0.75f;
    in.refr_eta_present = 1; in.refr_dispersion = 0.01f;
    in.refr_depth = 2.5f;
    in.uw_fog_density = 0.06f; in.uw_fog_ks = 0.8f;
    in.entity_instance_present = 1;
    return in;
}
int main() {
    /* --- defaults --- */
    {
        auto p = base_params();
        ck("next defaults current", (long long)p.normal_map_next, 42);
        ckf("blend default 0", p.water_blend, 0);
        ck("mode absent", p.refraction_mode_present, 0);
        ck("depth absent", p.refraction_depth_present, 0);
        ck("dispersion absent", p.dispersion_present, 0);
        ckf("turbulence default 0", p.turbulence, 0);
        ck("dynamic default true", p.dynamic_waves, 1);
        ckf("caustics default 0", p.caustics, 0);
        ck("volumetric default false", p.volumetric_lighting, 0);
        ck("displacers empty", p.displacer_count, 0);
        ck("target region", p.displacer_target, 0);
        ck("bad target", lp_water_surface_params_defaults(
            1, 7, &p), LP_INVALID_ARGUMENT);
        ck("null out", lp_water_surface_params_defaults(
            1, 0, nullptr), LP_INVALID_ARGUMENT);
    }
    /* --- region vs prim population --- */
    {
        auto in = base_params();
        in.normal_map_next = 43; in.water_blend = 0.4f;
        in.turbulence = 9; in.caustics = 9;
        in.volumetric_lighting = 1; in.dynamic_waves = 0;
        in.refraction_mode_present = 1;
        LpWaterSurfaceParams r{};
        ck("region rc", lp_water_params_region(&in, &r), LP_OK);
        ck("region next kept", (long long)r.normal_map_next, 43);
        ckf("region blend kept", r.water_blend, 0.4);
        ck("region target", r.displacer_target, 0);
        ckf("region turbulence default", r.turbulence, 0);
        ck("region dynamic true", r.dynamic_waves, 1);
        ckf("region caustics 0", r.caustics, 0);
        ck("region volumetric false", r.volumetric_lighting, 0);
        ck("region mode absent", r.refraction_mode_present, 0);
        LpWaterPrimOptionals opt{};
        LpWaterSurfaceParams q{};
        ck("prim rc", lp_water_params_prim(&in, &opt, &q), LP_OK);
        ck("prim next=current", (long long)q.normal_map_next, 42);
        ckf("prim blend 0", q.water_blend, 0);
        ck("prim target", q.displacer_target, 1);
        ckf("prim turbulence absent 0", q.turbulence, 0);
        ck("prim dynamic absent true", q.dynamic_waves, 1);
        ckf("prim caustics absent 0", q.caustics, 0);
        ck("prim volumetric absent false", q.volumetric_lighting, 0);
        opt.has_turbulence = 1; opt.turbulence = 0.6f;
        opt.has_dynamic_waves = 1; opt.dynamic_waves = 0;
        opt.has_caustics = 1; opt.caustics = 0.8f;
        opt.has_volumetric = 1; opt.volumetric = 1;
        ck("prim opt rc", lp_water_params_prim(&in, &opt, &q), LP_OK);
        ckf("prim turbulence", q.turbulence, 0.6);
        ck("prim dynamic false", q.dynamic_waves, 0);
        ckf("prim caustics", q.caustics, 0.8);
        ck("prim volumetric true", q.volumetric_lighting, 1);
        ck("prim null opt", lp_water_params_prim(&in, nullptr, &q),
           LP_INVALID_ARGUMENT);
    }
    /* --- init: wave tables + explicit defaults --- */
    {
        LpWaterDriverState st{}; LpWaterDriverInit d{};
        ck("init rc", lp_water_driver_init(-1, -1, &st, &d), LP_OK);
        const float freq[4] = {17.951958f,12.566371f,8.975979f,15.707963f};
        const float phase[4] = {1.73f,0.64f,1.27f,0.9f};
        const float amp[4] = {0.5f,0.5f,0.3f,0.4f};
        const float d01[4] = {1,0.3f,0.4f,0.75f};
        const float d23[4] = {-0.5f,0.7f,0.63f,-0.3f};
        for (int i = 0; i < 4; i++) {
            ckf("uFrequency", d.frequency[i], freq[i]);
            ckf("uPhase", d.phase[i], phase[i]);
            ckf("uAmplitude", d.amplitude[i], amp[i]);
            ckf("uDirection01", d.direction01[i], d01[i]);
            ckf("uDirection23", d.direction23[i], d23[i]);
        }
        ckf("uNormalScale", d.normal_scale, 0.06);
        ckf("uSunUp 1 (D-C440-4)", d.sun_up, 1);
        ck("normal white", (long long)d.normal_map_tex, -1);
        ck("normal2 white", (long long)d.normal_map2_tex, -1);
        ckf("uUseNormalMap 0", d.use_normal_map, 0);
        ckf("uWaterBlend 0", d.water_blend, 0);
        ck("env white cubemap", (long long)d.env_tex, -1);
        ckf("uUseEnvironmentMap 0", d.use_env, 0);
        ck("refr white", (long long)d.refr_tex, -1);
        ckf("uUseRefraction 0", d.use_refraction, 0);
        ckf("uRefractionOffset 0", d.refr_offset, 0);
        ckf("uRefractionEta 0", d.refr_eta, 0);
        ckf("uRefractionDispersion 0", d.refr_dispersion, 0);
        ckf("uRefractionDepth 1", d.refr_depth, 1);
        ckf("uDynamicWaves 1", d.dynamic_waves, 1);
        ckf("uTurbulence 0", d.turbulence, 0);
        ckf("uCaustics 0", d.caustics, 0);
        ckf("uDisplacerCount 0", d.displacer_count, 0);
        ckf("uw uLightDir z", d.uw_light_dir[2], 1);
        ckf("uw uVolumetric 0", d.uw_volumetric, 0);
        ck("env sampler repeat", d.env_sampler, 0);
        ck("refr sampler clamp", d.refr_sampler, 1);
        ck("seed env no-change", d.seed_env_changed, 0);
        ck("seed refr no-change", d.seed_refr_changed, 0);
        ck("state above water", st.underwater_applied, 0);
        /* mid-session creation seeds active textures */
        ck("init seeded rc", lp_water_driver_init(7, 8, &st, &d), LP_OK);
        ck("seed env changed", d.seed_env_changed, 1);
        ck("seed env tex", (long long)d.env_tex, 7);
        ckf("seed env use 1", d.use_env, 1);
        ck("seed refr changed", d.seed_refr_changed, 1);
        ck("seed refr tex", (long long)d.refr_tex, 8);
        ckf("seed refr use 1", d.use_refraction, 1);
        ck("init null", lp_water_driver_init(-1,-1,nullptr,&d),
           LP_INVALID_ARGUMENT);
    }
    /* --- identity-gated binds --- */
    {
        LpWaterDriverState st{}; LpWaterDriverInit d{};
        lp_water_driver_init(-1, -1, &st, &d);
        LpWaterBindPlan b{};
        ck("env null-null rc", lp_water_driver_bind_env(&st,-1,&b), LP_OK);
        ck("env null-null no change", b.changed, 0);
        ck("env bind rc", lp_water_driver_bind_env(&st,7,&b), LP_OK);
        ck("env bind changed", b.changed, 1);
        ck("env bind tex", (long long)b.bind_tex, 7);
        ckf("env use 1", b.use_flag, 1);
        ck("env sampler", b.sampler, LP_WATER_SAMPLER_REPEAT_MIP);
        lp_water_driver_bind_env(&st, 7, &b);
        ck("env same identity no-op", b.changed, 0);
        lp_water_driver_bind_env(&st, 9, &b);
        ck("env fresh identity rebinds", b.changed, 1);
        lp_water_driver_bind_env(&st, -1, &b);
        ck("env unbind changed", b.changed, 1);
        ck("env unbind white cubemap", (long long)b.bind_tex, -1);
        ckf("env unbind use 0", b.use_flag, 0);
        lp_water_driver_bind_refraction(&st, 8, &b);
        ck("refr bind changed", b.changed, 1);
        ck("refr sampler clamp (D-C440-6)", b.sampler,
           LP_WATER_SAMPLER_CLAMP_LINEAR);
        ckf("refr use 1", b.use_flag, 1);
        lp_water_driver_bind_refraction(&st, 8, &b);
        ck("refr same identity no-op", b.changed, 0);
        lp_water_driver_bind_refraction(&st, -1, &b);
        ck("refr unbind white", (long long)b.bind_tex, -1);
        ckf("refr unbind use 0", b.use_flag, 0);
        ck("bind null state", lp_water_driver_bind_env(nullptr,1,&b),
           LP_INVALID_ARGUMENT);
    }
    /* --- update: uniform plan + swap --- */
    {
        LpWaterDriverState st{}; LpWaterDriverInit d{};
        lp_water_driver_init(-1, -1, &st, &d);
        auto p = base_params(); auto in = base_inputs();
        LpWaterUpdatePlan u{};
        ck("update rc", lp_water_driver_update(&st,&p,&in,&u), LP_OK);
        ckf("uFogColor r", u.fog_color[0], 0.1);
        ckf("uFogDensity", u.fog_density, 0.04);
        ckf("uFresnelScale", u.fresnel_scale, 0.9);
        ckf("uFresnelOffset", u.fresnel_offset, 0.05);
        ckf("uLightDir z", u.light_dir[2], 0.9);
        ckf("uLightColor g", u.light_color[1], 0.9);
        ckf("ambient sun", u.surface_ambient[0], 0.3);
        ckf("uCameraPos z", u.camera_pos[2], 25);
        ckf("uTime", u.time_seconds, 12.5);
        ckf("uPixelAngle", u.pixel_angle, 0.001);
        ckf("uWaterHeight", u.water_height, 20);
        ckf("uWaveDir1 x", u.wave_dir1[0], 1);
        ckf("uWaveDir2 y", u.wave_dir2[1], 1);
        ckf("uNormalScaleMap z", u.normal_scale_map[2], 4);
        ckf("uDynamicWaves 1", u.dynamic_waves, 1);
        ck("normal not ready no bind", u.bind_normal, 0);
        ck("use-normal not written", u.write_use_normal, 0);
        ckf("uRoughness", u.roughness, 0.42);
        ckf("uReflectionLod", u.reflection_lod, 3);
        ckf("uSpecular r", u.specular[0], 0.5);
        ck("camera above", u.camera_below_water, 0);
        ckf("uRefractionOffset", u.refr_offset, 0.11);
        ckf("uRefractionEta", u.refr_eta, 0.75);
        ckf("uRefractionDepth", u.refr_depth, 2.5);
        ckf("uw fog density modified", u.uw_fog_density, 0.06);
        ckf("uw fog KS", u.uw_fog_ks, 0.8);
        ckf("uw height", u.uw_water_height, 20);
        ckf("uw volumetric 0", u.uw_volumetric, 0);
        ck("no swap above", u.swap, 0);
        ck("isUnderwater false", u.is_underwater, 0);
        /* moon ambient + eta absent + below + swap */
        in.sun_up = 0; in.refr_eta_present = 0;
        in.camera[2] = 10; in.want_underwater = 1;
        p.volumetric_lighting = 1;
        lp_water_driver_update(&st,&p,&in,&u);
        ckf("ambient moon", u.surface_ambient[1], 0.06);
        ckf("eta absent -> 0", u.refr_eta, 0);
        ck("camera below", u.camera_below_water, 1);
        ckf("uw volumetric 1", u.uw_volumetric, 1);
        ck("swap to underwater", u.swap, 1);
        ck("swap call made", u.swap_call, 1);
        ck("swap direction", u.swap_to_underwater, 1);
        ck("isUnderwater true", u.is_underwater, 1);
        lp_water_driver_update(&st,&p,&in,&u);
        ck("steady underwater no swap", u.swap, 0);
        /* instance 0: flag flips, no call (D-C440-5) */
        in.want_underwater = 0; in.entity_instance_present = 0;
        lp_water_driver_update(&st,&p,&in,&u);
        ck("swap back planned", u.swap, 1);
        ck("no call without instance", u.swap_call, 0);
        ck("flag still flips", u.is_underwater, 0);
        ck("update null", lp_water_driver_update(&st,&p,nullptr,&u),
           LP_INVALID_ARGUMENT);
    }
    /* --- normal-map bind lifecycle --- */
    {
        LpWaterDriverState st{}; LpWaterDriverInit d{};
        lp_water_driver_init(-1, -1, &st, &d);
        auto p = base_params(); auto in = base_inputs();
        p.normal_map_next = 43;
        LpWaterUpdatePlan u{};
        in.normal_cur_tex = 100; /* next not ready */
        lp_water_driver_update(&st,&p,&in,&u);
        ck("cur binds", u.bind_normal, 1);
        ck("cur tex", (long long)u.normal_tex, 100);
        ck("next slot binds cur (both slots)", u.bind_normal2, 1);
        ck("next slot tex = cur", (long long)u.normal2_tex, 100);
        ck("use-normal written", u.write_use_normal, 1);
        ckf("use-normal 1", u.use_normal, 1);
        lp_water_driver_update(&st,&p,&in,&u);
        ck("steady no rebind", u.bind_normal + u.bind_normal2, 0);
        ck("steady use not rewritten", u.write_use_normal, 0);
        in.normal_next_tex = 101; /* cross-fade ready */
        lp_water_driver_update(&st,&p,&in,&u);
        ck("cur steady", u.bind_normal, 0);
        ck("next binds real tex", u.bind_normal2, 1);
        ck("next tex", (long long)u.normal2_tex, 101);
        in.normal_cur_tex = 102; /* same id, fresh texture */
        lp_water_driver_update(&st,&p,&in,&u);
        ck("identity move rebinds cur", u.bind_normal, 1);
        in.normal_cur_tex = -1; /* current lost */
        lp_water_driver_update(&st,&p,&in,&u);
        ck("lost cur unbinds both", u.bind_normal + u.bind_normal2, 2);
        ck("unbind white", (long long)u.normal_tex, -1);
        ckf("use-normal 0", u.use_normal, 0);
        lp_water_driver_update(&st,&p,&in,&u);
        ck("already disabled quiet", u.bind_normal + u.write_use_normal, 0);
        /* single-map prim: next == current */
        p.normal_map_next = p.normal_map_current;
        in.normal_cur_tex = 100; in.normal_next_tex = -1;
        lp_water_driver_update(&st,&p,&in,&u);
        ck("prim single map binds", u.bind_normal, 1);
        ck("prim both slots same tex", (long long)u.normal2_tex, 100);
        /* onBeforeDestroyTexture */
        LpWaterDestroyTexPlan dp{};
        ck("destroy-tex rc", lp_water_driver_on_before_destroy_texture(
            &st, 999, 200, &dp), LP_OK);
        ck("no match no writes", dp.rebind_normal + dp.rebind_normal2, 0);
        lp_water_driver_on_before_destroy_texture(&st, 100, 200, &dp);
        ck("both slots rebind", dp.rebind_normal + dp.rebind_normal2, 2);
        ck("replacement bound", (long long)dp.normal_tex, 200);
        ck("use stays enabled", dp.write_use_normal, 0);
        lp_water_driver_on_before_destroy_texture(&st, 200, -1, &dp);
        ck("null replacement white", (long long)dp.normal_tex, -1);
        ck("use-normal written off", dp.write_use_normal, 1);
        ckf("use-normal 0 on destroy", dp.use_normal, 0);
        ck("state disabled", st.normal_enabled, 0);
        ck("state id cleared", (long long)st.applied_normal_id, -1);
    }
    /* --- destroy + world fan-out --- */
    {
        int32_t steps[2] = {0, 0};
        ck("destroy rc", lp_water_driver_destroy_plan(steps), LP_OK);
        ck("destroy water first", steps[0], 1);
        ck("destroy underwater second", steps[1], 2);
        ck("destroy null", lp_water_driver_destroy_plan(nullptr),
           LP_INVALID_ARGUMENT);
        LpWaterWorldBindPlan w{};
        ck("world env rc", lp_water_world_bind_plan(0, 7, &w), LP_OK);
        ck("forward region", w.forward_region, 1);
        ck("forward prim", w.forward_prim, 1);
        ck("same tex", (long long)w.tex, 7);
        ck("bind not unbind", w.unbind_before_uninstall, 0);
        lp_water_world_bind_plan(0, -1, &w);
        ck("null env unbind before uninstall",
           w.unbind_before_uninstall, 1);
        lp_water_world_bind_plan(1, -1, &w);
        ck("null refraction no uninstall rule",
           w.unbind_before_uninstall, 0);
        ck("world bad kind", lp_water_world_bind_plan(9, 1, &w),
           LP_INVALID_ARGUMENT);
    }
    /* --- guard audit: 5 Android guard tests --- */
    {
        const std::string driver =
            "waterMi.setParameter(\"uCaustics\", params.caustics)\n"
            "waterMi.setParameter(\"uDynamicWaves\", 1f)\n"
            "waterMi.setParameter(\"uDynamicWaves\", if (params.dynamicWaves) 1f else 0f)\n"
            "underwaterMi.setParameter(\"uVolumetric\", if (params.volumetricLighting) 1f else 0f)\n"
            "underwaterMi.setParameter(\"uLightDir\", ld0, ld1, ld2)\n"
            "fun bindRefractionMap(texture: Texture?) {\n"
            "resolveEnvironmentMapBind(texture, appliedRefractionMap)\n"
            "WaterPrimRefraction.resolve(\n"
            "waterMi.setParameter(\"uRefractionOffset\", refraction.offsetScale)\n"
            "waterMi.setParameter(\"uRefractionEta\", refraction.eta ?: 0f)\n"
            "waterMi.setParameter(\"uRefractionDispersion\", refraction.dispersion)\n"
            "waterMi.setParameter(\"uRefractionDepth\", refraction.depthMeters)\n"
            "waterMi.setParameter(\"uRefractionMap\", bind.texture, materials.clampLinearSampler)\n"
            "waterMi.setParameter(\"uRefractionMap\", materials.white, materials.clampLinearSampler)\n";
        int32_t f = 0;
        ck("audit driver rc", lp_water_driver_guard_audit(
            driver.c_str(), 0, &f), LP_OK);
        ck("driver caustics", !!(f & LP_WDG_DRIVER_CAUSTICS), 1);
        ck("driver dynamic", !!(f & LP_WDG_DRIVER_DYNAMIC), 1);
        ck("driver volumetric", !!(f & LP_WDG_DRIVER_VOLUMETRIC), 1);
        ck("driver refr bind", !!(f & LP_WDG_DRIVER_REFR_BIND), 1);
        ck("driver refr clamp", !!(f & LP_WDG_DRIVER_REFR_CLAMP), 1);
        ck("driver direct refr (expected)", !!(f & LP_WDG_NO_DIRECT_REFR), 0);
        const std::string prim =
            "caustics = p.caustics ?: 0f\n"
            "volumetricLighting = p.volumetricLighting == true\n"
            "pw.water.bindRefractionMap(texture)\n";
        lp_water_driver_guard_audit(prim.c_str(), 2, &f);
        ck("prim delegates", !!(f & LP_WDG_DELEGATES), 1);
        ck("prim no direct refr", !!(f & LP_WDG_NO_DIRECT_REFR), 1);
        const std::string region =
            "WaterMaterialDriver(engine, materials, gpuTextures)\n"
            "waterDriver.bindRefractionMap(texture)\n";
        lp_water_driver_guard_audit(region.c_str(), 1, &f);
        ck("region delegates", !!(f & LP_WDG_DELEGATES), 1);
        ck("region no direct refr", !!(f & LP_WDG_NO_DIRECT_REFR), 1);
        const std::string world =
            "environmentRenderer.bindEnvironmentMap(texture)\n"
            "waterPrimRenderer.bindEnvironmentMap(texture)\n"
            "bindWaterEnvironmentMap(null)\n"
            "bindWaterRefractionMap(activeMonoRefraction)\n"
            "environmentRenderer.bindRefractionMap(texture)\n"
            "waterPrimRenderer.bindRefractionMap(texture)\n";
        lp_water_driver_guard_audit(world.c_str(), 3, &f);
        ck("world fanout", !!(f & LP_WDG_WORLD_FANOUT), 1);
        /* mutated sources must fail */
        std::string mut = driver;
        mut.replace(mut.find("clampLinearSampler"), 18, "sampler");
        lp_water_driver_guard_audit(mut.c_str(), 0, &f);
        ck("mutated sampler fails clamp", !!(f & LP_WDG_DRIVER_REFR_CLAMP), 0);
        lp_water_driver_guard_audit(
            "mi.setParameter(\"uRefractionMap\", texture, materials.sampler)",
            2, &f);
        ck("direct refr in prim fails", !!(f & LP_WDG_NO_DIRECT_REFR), 0);
        ck("audit null", lp_water_driver_guard_audit(nullptr, 0, &f),
           LP_INVALID_ARGUMENT);
        ck("audit bad kind", lp_water_driver_guard_audit("x", 9, &f),
           LP_INVALID_ARGUMENT);
    }
    /* --- constants + strings --- */
    {
        const long long want[7] = {9,521,553,319,5,9,32};
        for (int i = 0; i < 7; i++) {
            int64_t v = 0;
            ck("constant rc", lp_water_driver_constant(i, &v), LP_OK);
            ck("constant value", (long long)v, want[i]);
        }
        int64_t v; ck("constant oob", lp_water_driver_constant(7, &v),
                      LP_INVALID_ARGUMENT);
        const char* s = nullptr;
        ck("string rc", lp_water_driver_string(0, &s), LP_OK);
        cks("string driver", s, "WaterMaterialDriver.kt");
        lp_water_driver_string(8, &s);
        cks("string clamp", s, "clampLinearSampler");
        lp_water_driver_string(13, &s);
        cks("string linux file", s, "WaterMaterialDriver.cpp");
        ck("string oob", lp_water_driver_string(14, &s),
           LP_INVALID_ARGUMENT);
    }
    std::printf("%s: %d checks, %d failures\n",
        failures ? "FAIL" : "PASS", checks, failures);
    return failures ? 1 : 0;
}
