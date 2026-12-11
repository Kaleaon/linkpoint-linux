/*
 * gpu_skinning_harness — mirror cycle 429 (Android PR73
 * bc125f74: GPU skinning alpha/BoM/fullbright/Bento +
 * dynamic VB churn elimination). Pure resolvers computed
 * FOR REAL by the stub; no Qt/Filament/session/socket
 * verb (D-C429-1). GLES caps translated as intent only.
 */
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
#include "linkpoint_base.h"
static int failures = 0, checks = 0;
static void ck(const char* n, long long got, long long want) {
    checks++; const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got %lld want %lld\n", got, want); failures++; }
}
static void ckf(const char* n, double got, double want, double tol) {
    checks++; const int ok = std::fabs(got - want) <= tol;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got %f want %f\n", got, want); failures++; }
}
static void cks(const char* n, const char* got, const char* want) {
    checks++; const int ok = got && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got [%s] want [%s]\n", got ? got : "(null)", want); failures++; }
}
static LpGpuSkinFaceInput face() {
    LpGpuSkinFaceInput in{};
    in.alpha = 1.0f; in.alpha_mode = LP_GPU_SKIN_ALPHA_NONE;
    in.has_masked_skinned_shader = 1;
    in.has_unlit_skinned_shader = 1;
    return in;
}
static void req(const char* n, LpGpuSkinFaceInput in,
                long long want_req, long long want_variant) {
    int32_t r = -1, v = -1;
    ck(n, lp_gpu_skin_face_requires_cpu(&in, &r, &v), LP_OK);
    char buf[128];
    std::snprintf(buf, sizeof buf, "%s requires", n);
    ck(buf, r, want_req);
    std::snprintf(buf, sizeof buf, "%s variant", n);
    ck(buf, v, want_variant);
}
int main() {
    ck("max bones 255", LP_GPU_SKIN_MAX_BONES, 255);
    ck("es3 cap 56", LP_GPU_SKIN_GLES_ES3_MAX_BONES, 56);
    ck("es2 cap 24", LP_GPU_SKIN_GLES_ES2_MAX_BONES, 24);
    ck("stride 28", LP_GPU_SKIN_STRIDE, 28);
    ck("skin stride 20", LP_GPU_SKIN_SKIN_STRIDE, 20);

    /* shouldHide exact */
    int32_t h = -1;
    ck("hide hud never", lp_gpu_skin_should_hide(1,1,0,0,-1,1,&h), LP_OK); ck("hud val", h, 0);
    lp_gpu_skin_should_hide(0,1,1,0,0,0,&h); ck("invisible hides even opaque", h, 1);
    lp_gpu_skin_should_hide(0,0,0,0,0,1,&h); ck("pbr opaque never hides", h, 0);
    lp_gpu_skin_should_hide(0,0,0.01f,0,-1,0,&h); ck("alpha .01 hides", h, 1);
    lp_gpu_skin_should_hide(0,0,0.02f,0,-1,0,&h); ck("alpha .02 shows", h, 0);
    lp_gpu_skin_should_hide(0,0,1,0,-1,1,&h); ck("fully transp non-bom hides", h, 1);
    lp_gpu_skin_should_hide(0,0,1,1,-1,1,&h); ck("fully transp bom shows", h, 0);
    ck("hide null", lp_gpu_skin_should_hide(0,0,1,0,-1,0,nullptr), LP_INVALID_ARGUMENT);

    /* faceRequiresCpuSkinning: Android vectors */
    { auto in = face(); req("opaque plain", in, 0, LP_GPU_SKIN_LIT); }
    { auto in = face(); in.texture_has_alpha = 1; req("alpha tex cutout", in, 0, LP_GPU_SKIN_UNLIT); }
    { auto in = face(); in.is_bom = 1; in.texture_has_alpha = 1; req("bom cutout", in, 0, LP_GPU_SKIN_LIT_MASK); }
    { auto in = face(); in.is_bom = 1; req("bom opaque", in, 0, LP_GPU_SKIN_LIT); }
    { auto in = face(); in.is_invisible = 1; in.is_bom = 1; req("hidden bom", in, 0, LP_GPU_SKIN_LIT_MASK); }
    { auto in = face(); in.fullbright = 1; req("fullbright", in, 0, LP_GPU_SKIN_UNLIT); }
    { auto in = face(); in.alpha = 0.5f; req("translucent", in, 0, LP_GPU_SKIN_UNLIT); }
    { auto in = face(); in.is_bom = 1; in.alpha = 0.5f; req("bom translucent", in, 0, LP_GPU_SKIN_UNLIT); }
    { auto in = face(); in.fullbright = 1; in.has_unlit_skinned_shader = 0; req("fullbright no unlit", in, 1, LP_GPU_SKIN_UNLIT); }
    { auto in = face(); in.alpha = 0.5f; in.has_unlit_skinned_shader = 0; req("translucent no unlit", in, 1, LP_GPU_SKIN_UNLIT); }
    { auto in = face(); in.alpha_mode = LP_GPU_SKIN_ALPHA_OPAQUE; req("pbr opaque", in, 0, LP_GPU_SKIN_LIT); }
    { auto in = face(); in.alpha_mode = LP_GPU_SKIN_ALPHA_MASK; req("pbr mask", in, 0, LP_GPU_SKIN_LIT_MASK); }
    { auto in = face(); in.alpha_mode = LP_GPU_SKIN_ALPHA_BLEND; req("pbr blend", in, 0, LP_GPU_SKIN_UNLIT); }
    { auto in = face(); in.alpha_mode = LP_GPU_SKIN_ALPHA_MASK; in.has_masked_skinned_shader = 0; req("pbr mask no shader", in, 1, LP_GPU_SKIN_LIT_MASK); }
    { auto in = face(); in.alpha_mode = LP_GPU_SKIN_ALPHA_BLEND; in.has_unlit_skinned_shader = 0; req("pbr blend no shader", in, 1, LP_GPU_SKIN_UNLIT); }
    { auto in = face(); in.alpha = 0.0f; in.has_unlit_skinned_shader = 0; req("hidden alpha0 masked not unlit", in, 0, LP_GPU_SKIN_LIT_MASK); }
    { auto in = face(); in.alpha = 0.0f; in.has_masked_skinned_shader = 0; req("hidden alpha0 no mask", in, 1, LP_GPU_SKIN_LIT_MASK); }
    { auto in = face(); in.texture_has_alpha = 1; in.texture_fully_transparent = 1; in.has_masked_skinned_shader = 0; req("fully transp no mask", in, 1, LP_GPU_SKIN_LIT_MASK); }
    { auto in = face(); in.is_bom = 1; in.alpha = 0.5f; in.has_masked_skinned_shader = 0; req("bom translucent needs unlit only", in, 0, LP_GPU_SKIN_UNLIT); }
    { auto in = face(); in.is_bom = 1; in.alpha = 0.5f; in.has_unlit_skinned_shader = 0; req("bom translucent no unlit", in, 1, LP_GPU_SKIN_UNLIT); }
    { auto in = face(); in.is_bom = 1; in.fullbright = 1; in.texture_has_alpha = 1; in.has_masked_skinned_shader = 0; req("bom before fullbright", in, 1, LP_GPU_SKIN_LIT_MASK); }
    { auto in = face(); in.alpha_mode = LP_GPU_SKIN_ALPHA_MASK; in.glow = 0.25f; in.has_masked_skinned_shader = 0; req("mask+glow unlit", in, 0, LP_GPU_SKIN_UNLIT); }
    { auto in = face(); in.alpha_mode = LP_GPU_SKIN_ALPHA_MASK; in.glow = 0.25f; in.has_unlit_skinned_shader = 0; req("mask+glow no unlit", in, 1, LP_GPU_SKIN_UNLIT); }
    { auto in = face(); in.is_bom = 1; in.alpha_mode = LP_GPU_SKIN_ALPHA_OPAQUE; in.alpha = 0.5f; in.texture_has_alpha = 1; req("bom pbr opaque cutout masked", in, 0, LP_GPU_SKIN_LIT_MASK); }
    ck("req null", lp_gpu_skin_face_requires_cpu(nullptr, &h, &h), LP_INVALID_ARGUMENT);

    /* canUse + avatar gate */
    int32_t can = -1;
    lp_gpu_skin_can_use(1,1,0,26,1,0,&can); ck("can use 26", can, 1);
    lp_gpu_skin_can_use(1,1,0,255,1,0,&can); ck("can use 255", can, 1);
    lp_gpu_skin_can_use(1,1,0,256,1,0,&can); ck("can use 256 no", can, 0);
    lp_gpu_skin_can_use(1,1,0,0,1,0,&can); ck("can use 0 no", can, 0);
    lp_gpu_skin_can_use(0,1,0,26,1,0,&can); ck("disabled no", can, 0);
    lp_gpu_skin_can_use(1,0,0,26,1,0,&can); ck("material not ready no", can, 0);
    lp_gpu_skin_can_use(1,1,1,26,1,0,&can); ck("cpu required no", can, 0);
    lp_gpu_skin_can_use(1,1,0,26,0,0,&can); ck("partially rigged no", can, 0);
    lp_gpu_skin_can_use(1,1,0,26,1,1,&can); ck("any cpu face no", can, 0);
    int32_t use = -1, max_idx = -1, bones = -1;
    lp_gpu_skin_avatar_gate(1,1,1,90,&use,&max_idx,&bones);
    ck("avatar gpu", use, 1); ck("avatar maxIdx 89", max_idx, 89); ck("avatar bones 90", bones, 90);
    lp_gpu_skin_avatar_gate(1,1,0,90,&use,&max_idx,&bones);
    ck("avatar no mask no gpu", use, 0); ck("avatar bones 0 cpu", bones, 0);
    lp_gpu_skin_avatar_gate(1,0,1,90,&use,&max_idx,&bones); ck("avatar no lit no gpu", use, 0);
    lp_gpu_skin_avatar_gate(0,1,1,90,&use,&max_idx,&bones); ck("avatar disabled", use, 0);
    lp_gpu_skin_avatar_gate(1,1,1,300,&use,&max_idx,&bones); ck("avatar maxIdx clamp 255", max_idx, 255);
    lp_gpu_skin_avatar_gate(1,1,1,0,&use,&max_idx,&bones); ck("avatar maxIdx floor 0", max_idx, 0);

    /* dispatch */
    LpGpuSkinDispatch d{};
    { auto in = face(); lp_gpu_skin_dispatch(&in, &d);
      ck("dispatch lit", d.variant, LP_GPU_SKIN_LIT); cks("dispatch lit path", d.shader_path, "prim_lit_skinned");
      ck("dispatch lit not transparent", d.transparent_priority, 0); }
    { auto in = face(); in.is_invisible = 1; lp_gpu_skin_dispatch(&in, &d);
      ck("dispatch hidden mask", d.variant, LP_GPU_SKIN_LIT_MASK); ckf("hidden cutoff 1", d.cutoff, 1.0, 1e-6);
      cks("hidden path", d.shader_path, "prim_lit_skinned_mask"); }
    { auto in = face(); in.is_invisible = 1; in.has_masked_skinned_shader = 0; lp_gpu_skin_dispatch(&in, &d);
      ck("hidden no mask cpu fallback", d.variant, LP_GPU_SKIN_CPU_FALLBACK); }
    { auto in = face(); in.alpha_mode = LP_GPU_SKIN_ALPHA_MASK; lp_gpu_skin_dispatch(&in, &d);
      ckf("mask cutoff default .5", d.cutoff, 0.5, 1e-6); }
    { auto in = face(); in.alpha_mode = LP_GPU_SKIN_ALPHA_MASK; in.has_resolved_cutoff = 1; in.resolved_alpha_cutoff = 0.33f;
      lp_gpu_skin_dispatch(&in, &d); ckf("mask cutoff resolved", d.cutoff, 0.33, 1e-6); }
    { auto in = face(); in.fullbright = 1; lp_gpu_skin_dispatch(&in, &d);
      ck("dispatch unlit", d.variant, LP_GPU_SKIN_UNLIT); ck("unlit transparent priority", d.transparent_priority, 1);
      cks("unlit path", d.shader_path, "prim_unlit_skinned"); }

    /* compactFaceJoints: Bento 90-joint, 28-vertex face */
    {
        const int total = 90, vc = 28;
        std::vector<int32_t> joints(vc * 4, 0), remapped(vc * 4, -1), active(56, -1);
        std::vector<float> weights(vc * 4, 0.0f);
        for (int v = 0; v < vc; v++) {
            joints[v*4] = (v * 3) % total; joints[v*4+1] = ((v * 3) + 1) % total;
            weights[v*4] = 0.65f; weights[v*4+1] = 0.35f;
        }
        int32_t ac = -1;
        ck("compact bento st", lp_gpu_skin_compact_face(joints.data(), weights.data(), vc, total, 56,
           remapped.data(), active.data(), &ac), LP_OK);
        ck("compact active <=56", ac <= 56, 1); ck("compact active >=28", ac >= 28, 1);
        int in_range = 1, first_seen = active[0] == 0 && active[1] == 1;
        for (int i = 0; i < vc * 4; i++) if (remapped[i] < 0 || remapped[i] >= ac) in_range = 0;
        ck("remapped in palette", in_range, 1); ck("first-seen order", first_seen, 1);
        ck("unweighted slot remaps 0", remapped[2], 0);
        /* parity: compacted palette skinning == full palette */
        std::vector<float> full(total * 16, 0.0f);
        for (int j = 0; j < total; j++) {
            full[j*16] = 1; full[j*16+5] = 1; full[j*16+10] = 1; full[j*16+15] = 1;
            full[j*16+12] = j * 0.01f; full[j*16+13] = -j * 0.02f;
        }
        std::vector<float> flat(ac * 16, -9.0f);
        int32_t needed = 0, reused = 0;
        lp_gpu_skin_flatten_compacted(full.data(), total, active.data(), ac, flat.data(), ac * 16, &needed, &reused);
        ck("flatten needed", needed, ac * 16); ck("flatten reused scratch", reused, 1);
        double max_err = 0;
        for (int v = 0; v < vc; v++) {
            double fx = 0, cx = 0;
            for (int k = 0; k < 4; k++) {
                float w = weights[v*4+k]; if (w <= 0) continue;
                fx += w * full[joints[v*4+k]*16+12];
                cx += w * flat[remapped[v*4+k]*16+12];
            }
            if (std::fabs(fx - cx) > max_err) max_err = std::fabs(fx - cx);
        }
        ckf("compact parity x", max_err, 0.0, 1e-5);
        std::vector<float> small(4, 7.0f);
        lp_gpu_skin_flatten_compacted(full.data(), total, active.data(), ac, small.data(), 4, &needed, &reused);
        ck("flatten small not reused", reused, 0); ck("flatten small untouched", small[0] == 7.0f, 1);
        ck("flatten needed still reported", needed, ac * 16);
    }
    {   /* 60 distinct > 56 null, <=64 ok (Android vector) */
        std::vector<int32_t> joints(60 * 4, 0), remapped(60 * 4), active(64);
        std::vector<float> weights(60 * 4, 0.0f);
        for (int v = 0; v < 60; v++) { joints[v*4] = v; weights[v*4] = 1.0f; }
        int32_t ac = 0;
        ck("60 bones >56 fallback", lp_gpu_skin_compact_face(joints.data(), weights.data(), 60, 90, 56,
           remapped.data(), active.data(), &ac), LP_INVALID_ARGUMENT);
        ck("fallback active -1", ac, -1);
        ck("60 bones <=64 ok", lp_gpu_skin_compact_face(joints.data(), weights.data(), 60, 90, 64,
           remapped.data(), active.data(), &ac), LP_OK);
        ck("60 active", ac, 60);
        ck("compact maxBones 0 invalid", lp_gpu_skin_compact_face(joints.data(), weights.data(), 60, 90, 0,
           remapped.data(), active.data(), &ac), LP_INVALID_ARGUMENT);
        ck("compact vertex 0 invalid", lp_gpu_skin_compact_face(joints.data(), weights.data(), 0, 90, 56,
           remapped.data(), active.data(), &ac), LP_INVALID_ARGUMENT);
    }
    {   /* zero weighted => joint 0; eps + out-of-range skipped */
        int32_t joints[8] = {5, 999, -1, 7, 3, 3, 3, 3};
        float weights[8] = {1e-7f, 1.0f, 1.0f, 0.0f, 0, 0, 0, 0};
        int32_t remapped[8], active[56], ac = 0;
        ck("zero-active st", lp_gpu_skin_compact_face(joints, weights, 2, 90, 56, remapped, active, &ac), LP_OK);
        ck("zero-active count 1", ac, 1); ck("zero-active joint 0", active[0], 0);
        ck("out-of-range remap 0", remapped[1], 0);
    }

    /* tangent quat packing (Android normals) */
    const float normals[][3] = {{0,0,1},{0,0,-1},{1,0,0},{0,1,0},
        {0.57735f,0.57735f,0.57735f},{0,0,0}};
    for (int i = 0; i < 6; i++) {
        int16_t q[4];
        ck("quat st", lp_gpu_skin_pack_normal_quat(normals[i][0], normals[i][1], normals[i][2], q), LP_OK);
        double n = 0; for (int k = 0; k < 4; k++) { double c = q[k] / 32767.0; n += c * c; }
        ckf("quat unit norm", std::sqrt(n), 1.0, 0.01);
        ck("quat qw positive", q[3] >= 1, 1);
    }
    ck("quat null", lp_gpu_skin_pack_normal_quat(0,0,1,nullptr), LP_INVALID_ARGUMENT);

    /* packDynamicVerticesInto (Android triangle) */
    {
        float pos[9] = {0,0,0, 1,0,0, 0,1,0};
        float nrm[9] = {0,0,1, 0,0,1, 0,0,1};
        float uv[6] = {0,0, 1,0, 0,1};
        uint8_t buf[3 * 28]; float center[3], half[3]; int32_t bytes = 0;
        ck("pack dynamic st", lp_gpu_skin_pack_dynamic(pos, nrm, 9, uv, 6, 3, 3, buf, sizeof buf, center, half, &bytes), LP_OK);
        ck("pack bytes 84", bytes, 84);
        ckf("center x .5", center[0], 0.5, 1e-5); ckf("half x .5", half[0], 0.5, 1e-5);
        ckf("half z floor", half[2], 1e-4, 1e-9);
        float x1; std::memcpy(&x1, buf + 28, 4); ckf("v1 x packed", x1, 1.0, 1e-6);
        ck("pack count mismatch invalid", lp_gpu_skin_pack_dynamic(pos, nrm, 9, uv, 6, 3, 4, buf, sizeof buf, center, half, &bytes), LP_INVALID_ARGUMENT);
        ck("pack zero invalid", lp_gpu_skin_pack_dynamic(pos, nrm, 9, uv, 6, 0, 0, buf, sizeof buf, center, half, &bytes), LP_INVALID_ARGUMENT);
        ck("pack short buf invalid", lp_gpu_skin_pack_dynamic(pos, nrm, 9, uv, 6, 3, 3, buf, 10, center, half, &bytes), LP_INVALID_ARGUMENT);
        ck("pack missing nrm/uv ok", lp_gpu_skin_pack_dynamic(pos, nullptr, 0, nullptr, 0, 3, 3, buf, sizeof buf, center, half, &bytes), LP_OK);
    }

    /* dynamic buffer double-buffer plan */
    LpGpuSkinDynamicBufferPlan plan{};
    lp_gpu_skin_dynamic_buffer_plan(0, 84, 0, &plan);
    ck("first alloc pair", plan.allocate_pair, 1); ck("first use 0", plan.use_index, 0);
    ck("first next 1", plan.next_index, 1); ck("first cap 84", plan.capacity, 84);
    lp_gpu_skin_dynamic_buffer_plan(84, 84, 1, &plan);
    ck("steady no alloc", plan.allocate_pair, 0); ck("steady use 1", plan.use_index, 1); ck("steady next 0", plan.next_index, 0);
    lp_gpu_skin_dynamic_buffer_plan(84, 50, 0, &plan);
    ck("smaller no alloc", plan.allocate_pair, 0); ck("smaller cap kept", plan.capacity, 84);
    lp_gpu_skin_dynamic_buffer_plan(84, 200, 1, &plan);
    ck("grow alloc", plan.allocate_pair, 1); ck("grow resets index", plan.use_index, 0); ck("grow cap", plan.capacity, 200);
    ck("plan zero bytes invalid", lp_gpu_skin_dynamic_buffer_plan(84, 0, 0, &plan), LP_INVALID_ARGUMENT);

    /* cache keys */
    float color[2] = {0.5f, 0.25f};
    LpGpuSkinLitKey lk{}, lk2{};
    lp_gpu_skin_lit_key_build(0, 0, 0.1f, color, 2, 42, 1,1,0,0,0, 0.8f, 0.0f, nullptr, 0, nullptr, 0, 1, 2, 3, 0, &lk);
    ckf("lit key color default b", lk.color[2], 1.0, 1e-6);
    ckf("lit key base default", lk.base_color[0], 1.0, 1e-6);
    ckf("lit key emissive default", lk.emissive[0], 0.0, 1e-6);
    lk2 = lk; int32_t eq = -1;
    lp_gpu_skin_lit_key_equal(&lk, &lk2, &eq); ck("lit key equal self", eq, 1);
    lk2.masked = 1; lp_gpu_skin_lit_key_equal(&lk, &lk2, &eq); ck("masked distinguishes", eq, 0);
    lk2 = lk; lk2.cutoff = 0.5f; lp_gpu_skin_lit_key_equal(&lk, &lk2, &eq); ck("cutoff distinguishes", eq, 0);
    lk2 = lk; lk2.texture_native = 43; lp_gpu_skin_lit_key_equal(&lk, &lk2, &eq); ck("texture distinguishes", eq, 0);
    lk2 = lk; lk2.double_sided = 1; lp_gpu_skin_lit_key_equal(&lk, &lk2, &eq); ck("double sided distinguishes", eq, 0);
    LpGpuSkinUnlitKey uk{}, uk2{};
    lp_gpu_skin_unlit_key_build(color, 2, 0.2f, 1, 42, 1,1,0,0,0, 0, &uk);
    uk2 = uk; lp_gpu_skin_unlit_key_equal(&uk, &uk2, &eq); ck("unlit key equal self", eq, 1);
    uk2.fullbright = 0; lp_gpu_skin_unlit_key_equal(&uk, &uk2, &eq); ck("fullbright distinguishes", eq, 0);
    uk2 = uk; uk2.glow = 0.3f; lp_gpu_skin_unlit_key_equal(&uk, &uk2, &eq); ck("glow distinguishes", eq, 0);

    /* rigged geometry key + avatar body asset */
    LpGpuSkinRiggedKey rk{LP_GPU_SKIN_AVATAR_BODY_ASSET_HI, LP_GPU_SKIN_AVATAR_BODY_ASSET_LO, 0, 89, 255};
    LpGpuSkinRiggedKey rk2 = rk;
    lp_gpu_skin_rigged_key_equal(&rk, &rk2, &eq); ck("rigged key equal", eq, 1);
    rk2.max_bones_limit = 56; lp_gpu_skin_rigged_key_equal(&rk, &rk2, &eq); ck("maxBonesLimit distinguishes", eq, 0);
    rk2 = rk; rk2.max_bone_index = 90; lp_gpu_skin_rigged_key_equal(&rk, &rk2, &eq); ck("maxBoneIndex distinguishes", eq, 0);

    /* baseColorFactor alpha product */
    float app[4] = {1, 0.5f, 1, 0.5f}, res[4] = {0.5f, 1, 1, 0.5f}, out4[4];
    lp_gpu_skin_base_color_factor(app, res, out4);
    ckf("factor r", out4[0], 0.5, 1e-6); ckf("factor a product", out4[3], 0.25, 1e-6);

    /* .mat facts */
    LpGpuSkinMatInfo mi{};
    lp_gpu_skin_mat_info(LP_GPU_SKIN_LIT_MASK, &mi);
    cks("mask mat name", mi.name, "prim_lit_skinned_mask");
    cks("mask shading lit", mi.shading_model, "lit");
    cks("mask blending masked", mi.blending, "masked");
    ckf("mask threshold .5", mi.mask_threshold, 0.5, 1e-6);
    ck("mask requires bones", mi.requires_bone_indices && mi.requires_bone_weights, 1);
    ck("mask params 15", mi.parameter_count, 15);
    lp_gpu_skin_mat_info(LP_GPU_SKIN_UNLIT, &mi);
    cks("unlit mat name", mi.name, "prim_unlit_skinned");
    cks("unlit shading", mi.shading_model, "unlit");
    cks("unlit blending transparent", mi.blending, "transparent");
    ck("unlit depthWrite false", mi.depth_write, 0);
    ck("unlit params 10", mi.parameter_count, 10);
    ck("mat cpu variant invalid", lp_gpu_skin_mat_info(LP_GPU_SKIN_CPU_FALLBACK, &mi), LP_INVALID_ARGUMENT);

    std::printf("%s: %d checks, %d failures\n", failures ? "FAIL" : "PASS", checks, failures);
    return failures ? 1 : 0;
}
