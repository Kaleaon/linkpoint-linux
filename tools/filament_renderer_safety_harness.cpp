/* filament_renderer_safety_harness — mirror
 * cycle 441 (Android PR70 3e699e62: prevent
 * Filament MaterialInstance/texture/shadow-cascade
 * crashes, #53/#48/#38/#49). Pure plans computed
 * FOR REAL by the stub; no Qt/Filament/Vulkan/GPU
 * verb (D-C441-2). CONTRACT CHECK ONLY (see
 * docs/C441-FILAMENT-RENDERER-SAFETY-PARAMETERS.md).
 * Replays FilamentRendererSafetyTest vectors. */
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
int main() {
    /* safe handle */
    for (int kind = 0; kind < 2; kind++) {
        int64_t h = -1;
        ck("safe rc", lp_filament_safety_safe_handle(kind,1,0,0xBEEF,&h), LP_OK);
        ck("safe live", h, 0xBEEF);
        ck("safe null rc", lp_filament_safety_safe_handle(kind,0,0,0xBEEF,&h), LP_OK);
        ck("safe null 0", h, 0);
        ck("safe destroyed rc", lp_filament_safety_safe_handle(kind,1,1,0xBEEF,&h), LP_OK);
        ck("safe destroyed 0", h, 0);
    }
    { int64_t h; ck("safe bad kind", lp_filament_safety_safe_handle(9,1,0,1,&h), LP_INVALID_ARGUMENT);
      ck("safe null out", lp_filament_safety_safe_handle(0,1,0,1,nullptr), LP_INVALID_ARGUMENT); }

    /* collect: 8-prim renderable (index7 bound),
     * instance-0 skip, dup + zero drop */
    {
        int32_t present[3] = {1,0,1};
        int32_t prims[3] = {8,3,2};
        int64_t handles[13] = {0xBEEF0000LL,0xAAAA0001,0xAAAA0002,0xAAAA0003,
            0xAAAA0004,0xAAAA0005,0xAAAA0006,0xBEEF0007LL,
            111,222,333, 0xBEEF0007LL,0};
        int64_t out[16]; int32_t n=-1, scanned=-1;
        ck("collect rc", lp_filament_safety_collect_active(present,prims,handles,3,out,16,&n,&scanned), LP_OK);
        ck("collect scanned all prims", scanned, 10);
        ck("collect dedup zero", n, 8);
        ck("collect idx0", out[0], 0xBEEF0000LL);
        ck("collect idx7 present", out[7], 0xBEEF0007LL);
        ck("collect small cap", lp_filament_safety_collect_active(present,prims,handles,3,out,2,&n,&scanned), LP_INVALID_ARGUMENT);
        ck("collect empty rc", lp_filament_safety_collect_active(nullptr,nullptr,nullptr,0,out,16,&n,&scanned), LP_OK);
        ck("collect empty n", n, 0);
    }
    /* collect plan matrix */
    for (int hud = 0; hud < 2; hud++)
    for (int be = 0; be < 2; be++)
    for (int bi = 0; bi < 2; bi++)
    for (int custom = 0; custom < 2; custom++) {
        LpFilamentSafetyCollectPlan p{};
        ck("plan rc", lp_filament_safety_collect_plan(7,hud,be,bi,custom,4242,&p), LP_OK);
        ck("plan world", p.include_world, 1);
        ck("plan hud", p.include_hud, hud?0:1);
        ck("plan beacon ri", p.include_beacon_renderable, (be&&bi)?1:0);
        ck("plan beacon mat", p.include_beacon_material, custom?0:1);
        ck("plan beacon handle", p.beacon_material_handle, custom?0:4242);
        ck("plan capacity drawn*2", p.capacity_hint, 14);
    }
    { LpFilamentSafetyCollectPlan p{};
      ck("plan dead beacon mat", lp_filament_safety_collect_plan(0,0,0,0,0,0,&p), LP_OK);
      ck("plan dead handle 0", p.beacon_material_handle, 0); }

    /* reclaim: Android test 1 + 2 + recheck */
    {
        int64_t retired[3] = {0xBEEF0007LL,0xBEEF0000LL,0xDEAD0001LL};
        int64_t recheck[3] = {0xBEEF0007LL,0xBEEF0000LL,0xDEAD0001LL};
        int64_t active[8] = {0xBEEF0000LL,0xAAAA0001,0xAAAA0002,0xAAAA0003,
            0xAAAA0004,0xAAAA0005,0xAAAA0006,0xBEEF0007LL};
        int32_t act[3], dc[3]; LpFilamentSafetyReclaimSummary s{};
        ck("reclaim rc", lp_filament_safety_reclaim(retired,recheck,3,active,8,act,dc,&s), LP_OK);
        ck("reclaim count 1", s.reclaimed, 1);
        ck("reclaim keep idx7", act[0], LP_FSAFETY_KEEP);
        ck("reclaim keep idx0", act[1], LP_FSAFETY_KEEP);
        ck("reclaim destroy unused", act[2], LP_FSAFETY_DESTROY);
        ck("reclaim destroy call", dc[2], 1);
        ck("reclaim kept", s.kept, 2);
        ck("reclaim batch", s.batch_called, 1);
        ck("reclaim binding purge", s.binding_purge_count, 1);
        ck("reclaim engine calls", s.engine_destroy_calls, 1);
    }
    {
        int64_t retired[2] = {0,0x1234};
        int64_t recheck[2] = {0,0x1234};
        int64_t active[1] = {0x1234};
        int32_t act[2], dc[2]; LpFilamentSafetyReclaimSummary s{};
        ck("reclaim zero rc", lp_filament_safety_reclaim(retired,recheck,2,active,1,act,dc,&s), LP_OK);
        ck("reclaim zero not counted", s.reclaimed, 0);
        ck("reclaim zero purged", s.purged_zero, 1);
        ck("reclaim zero action", act[0], LP_FSAFETY_PURGE_ZERO);
        ck("reclaim zero no destroy", dc[0], 0);
        ck("reclaim zero batch still called", s.batch_called, 1);
        ck("reclaim zero binding purge", s.binding_purge_count, 1);
        ck("reclaim zero kept", act[1], LP_FSAFETY_KEEP);
    }
    { /* empty + all-kept: no batch; recheck-0 candidate */
        int32_t act[1], dc[1]; LpFilamentSafetyReclaimSummary s{};
        ck("reclaim empty rc", lp_filament_safety_reclaim(nullptr,nullptr,0,nullptr,0,nullptr,nullptr,&s), LP_OK);
        ck("reclaim empty no batch", s.batch_called, 0);
        int64_t retired[1]={55}, recheck[1]={55}, active[1]={55};
        ck("reclaim kept rc", lp_filament_safety_reclaim(retired,recheck,1,active,1,act,dc,&s), LP_OK);
        ck("reclaim kept no batch", s.batch_called, 0);
        recheck[0]=0;
        ck("reclaim recheck0 rc", lp_filament_safety_reclaim(retired,recheck,1,nullptr,0,act,dc,&s), LP_OK);
        ck("reclaim recheck0 counted D-C441-6", s.reclaimed, 1);
        ck("reclaim recheck0 no engine call", s.engine_destroy_calls, 0);
        ck("reclaim recheck0 dc", dc[0], 0);
    }

    /* rebind: eviction, promotion+eviction, dead skip,
     * white/cubemap/dead replacement (D-C441-5) */
    {
        LpFilamentSafetySlot slots[2] = {{100,1,1},{100,1,1}};
        LpFilamentSafetyReplacement r{0,0,0,0,1};
        LpFilamentSafetySlotPlan p[2]; LpFilamentSafetyRebindSummary s{};
        ck("rebind evict rc", lp_filament_safety_rebind_slots(slots,2,&r,p,&s), LP_OK);
        ck("rebind evict count", s.rebound, 2);
        for (int i=0;i<2;i++) {
            ck("rebind to white", p[i].target_handle, 1);
            ck("rebind clear use", p[i].clear_use_flag, 1);
            ck("rebind no track", p[i].track_replacement, 0);
            ck("rebind retire ABA", p[i].retire_slot, 1);
        }
        r = {1,20,0,0,1};
        ck("rebind promote rc", lp_filament_safety_rebind_slots(slots,1,&r,p,&s), LP_OK);
        ck("rebind promote target", p[0].target_handle, 20);
        ck("rebind promote keep use", p[0].clear_use_flag, 0);
        ck("rebind promote track", p[0].track_replacement, 1);
        ck("rebind promote retire", p[0].retire_slot, 1);
        /* second eviction of promoted texture */
        r = {0,0,0,0,1};
        ck("rebind re-evict rc", lp_filament_safety_rebind_slots(slots,1,&r,p,&s), LP_OK);
        ck("rebind re-evict white", p[0].target_handle, 1);
        ck("rebind re-evict clear", p[0].clear_use_flag, 1);
    }
    {
        LpFilamentSafetySlot slots[2] = {{0,1,1},{300,1,1}};
        LpFilamentSafetyReplacement r{0,0,0,0,1};
        LpFilamentSafetySlotPlan p[2]; LpFilamentSafetyRebindSummary s{};
        ck("rebind dead rc", lp_filament_safety_rebind_slots(slots,2,&r,p,&s), LP_OK);
        ck("rebind dead count 1", s.rebound, 1);
        ck("rebind dead skipped", p[0].rebound, 0);
        ck("rebind dead no retire", p[0].retire_slot, 0);
        ck("rebind live rebound", p[1].rebound, 1);
        ck("rebind empty rc", lp_filament_safety_rebind_slots(nullptr,0,&r,p,&s), LP_OK);
        ck("rebind empty 0", s.rebound, 0);
        LpFilamentSafetySlot bad[1] = {{1,9,1}};
        ck("rebind bad kind", lp_filament_safety_rebind_slots(bad,1,&r,p,&s), LP_INVALID_ARGUMENT);
    }
    for (int variant = 0; variant < 4; variant++) {
        /* 0 white repl, 1 cubemap repl, 2 dead repl, 3 no-use-flag slot */
        LpFilamentSafetySlot slots[1] = {{100,0,variant==3?0:1}};
        LpFilamentSafetyReplacement r{1,1,1,0,1};
        if (variant==1) r = {1,2,0,1,1};
        if (variant==2) r = {1,0,0,0,1};
        if (variant==3) r = {0,0,0,0,1};
        LpFilamentSafetySlotPlan p[1]; LpFilamentSafetyRebindSummary s{};
        ck("rebind variant rc", lp_filament_safety_rebind_slots(slots,1,&r,p,&s), LP_OK);
        ck("rebind variant valid", s.valid_replacement_present, variant==2||variant==3?0:1);
        ck("rebind variant track", p[0].track_replacement, 0);
        ck("rebind variant clear", p[0].clear_use_flag, variant==2?1:0);
        ck("rebind variant target", p[0].target_handle, variant==1?2:1);
    }

    /* projector rebind */
    {
        int64_t inst[3] = {10,0,30}; int32_t w[3];
        LpFilamentSafetyReplacement r{0,0,0,0,1};
        LpFilamentSafetyProjectorSummary s{};
        ck("proj evict rc", lp_filament_safety_projector_rebind(1,99,&r,inst,3,w,&s), LP_OK);
        ck("proj matched", s.matched, 1);
        ck("proj written live only", s.written, 2);
        ck("proj dead not written", w[1], 0);
        ck("proj clear use", s.clear_use_projector, 1);
        ck("proj current cleared", s.new_current_present, 0);
        ck("proj lastApplied cleared", s.clear_last_applied, 1);
        ck("proj target white", s.target_handle, 1);
        r = {1,77,0,0,1};
        ck("proj promote rc", lp_filament_safety_projector_rebind(1,99,&r,inst,3,w,&s), LP_OK);
        ck("proj promote current", s.new_current_handle, 77);
        ck("proj promote keep use", s.clear_use_projector, 0);
        ck("proj promote keep last", s.clear_last_applied, 0);
        ck("proj nomatch rc", lp_filament_safety_projector_rebind(0,99,&r,inst,3,w,&s), LP_OK);
        ck("proj nomatch", s.matched, 0);
        ck("proj nomatch written", s.written, 0);
        ck("proj nomatch current kept", s.new_current_handle, 99);
        r = {1,0,0,0,1};
        ck("proj dead repl rc", lp_filament_safety_projector_rebind(1,99,&r,inst,3,w,&s), LP_OK);
        ck("proj dead repl clears", s.clear_last_applied, 1);
    }

    /* validated textures: every kind x slot state */
    for (int kind = 0; kind < 5; kind++) {
        int32_t present[4] = {1,1,0,1};
        int64_t handles[4] = {1000,0,3000,4000};
        LpFilamentSafetyValidated v{};
        ck("valid rc", lp_filament_safety_validated_textures(kind,1,present,handles,1,&v), LP_OK);
        int slots = (kind==0||kind==4)?1:4;
        for (int i=0;i<slots;i++) {
            int want = (present[i]&&handles[i])?1:0;
            ck("valid present", v.valid_present[i], want);
            ck("valid cache native", v.cache_native[i], want?handles[i]:0);
            if (kind!=4) {
                ck("valid bind", v.bind_handle[i], want?handles[i]:1);
                ck("valid use flag", v.use_flag[i], want);
            }
        }
        if (kind==4) { ck("reproject active", v.active, 1);
                       ck("reproject bind", v.bind_handle[0], 1000); }
        if (slots==1) { ck("valid unused slot", v.valid_present[1], 0); }
    }
    { /* reproject inactive variants */
        int32_t present[4]={1,0,0,0}; int64_t handles[4]={1000,0,0,0};
        LpFilamentSafetyValidated v{};
        ck("reproject no proj rc", lp_filament_safety_validated_textures(4,0,present,handles,1,&v), LP_OK);
        ck("reproject no proj inactive", v.active, 0);
        ck("reproject no proj bind 0", v.bind_handle[0], 0);
        handles[0]=0;
        ck("reproject dead rc", lp_filament_safety_validated_textures(4,1,present,handles,1,&v), LP_OK);
        ck("reproject dead inactive", v.active, 0);
        ck("valid bad kind", lp_filament_safety_validated_textures(9,0,present,handles,1,&v), LP_INVALID_ARGUMENT);
    }

    /* resident resolve Elvis matrix per slot */
    for (int id=0;id<2;id++) for (int res=0;res<2;res++) for (int fet=0;fet<2;fet++) {
        int32_t idp[4]={id,id,id,id}, resp[4]={res,res,res,res}, fetp[4]={fet,fet,fet,fet};
        int64_t resh[4]={200,200,200,200}, feth[4]={100,100,100,100};
        LpFilamentSafetyResident o{};
        ck("resident rc", lp_filament_safety_resident_resolve(idp,resp,resh,fetp,feth,&o), LP_OK);
        int fromRes = (id&&res)?1:0;
        for (int i=0;i<4;i++) {
            ck("resident source", o.from_resident[i], fromRes);
            ck("resident live", o.live_handle[i], fromRes?200:(fet?100:0));
            ck("resident present", o.live_present[i], fromRes?1:fet);
        }
    }

    /* shadow plan: Android cascade matrix */
    {
        const float inputs[6][3] = {
            {0.06f,0.22f,0.54f},{0.05f,0.20f,0.f},
            {0.10f,0.f,0.f},{0.f,0.f,0.f},
            {NAN,INFINITY,-INFINITY},{-0.5f,0.f,2.0f}};
        /* short arrays modelled with 0 tail in C ABI;
         * formula clamps still strictly increasing */
        const int cascades[7] = {-1,0,1,2,3,4,5};
        for (int a=0;a<6;a++) for (int b=0;b<7;b++) {
            LpFilamentSafetyShadowPlan p{};
            ck("shadow rc", lp_filament_safety_shadow_plan(cascades[b],2048,4096,inputs[a],500.f,1,&p), LP_OK);
            int wantC = cascades[b]<1?1:(cascades[b]>4?4:cascades[b]);
            ck("shadow clamped", p.clamped_cascades, wantC);
            ck("shadow applied unclamped", p.applied_cascades, cascades[b]);
            ck("shadow write gate", p.write_splits, wantC>1?1:0);
            ck("shadow s0 in (0,1)", (p.splits[0]>0&&p.splits[0]<1)?1:0, 1);
            ck("shadow s1>s0", (p.splits[1]>p.splits[0]&&p.splits[1]<1)?1:0, 1);
            ck("shadow s2>s1", (p.splits[2]>p.splits[1]&&p.splits[2]<1)?1:0, 1);
            ck("shadow stable", p.stable, 1);
            ckf("shadow const bias", p.constant_bias, 0.001);
            ckf("shadow normal bias", p.normal_bias, 1.0);
        }
        float good[3]={0.06f,0.22f,0.54f};
        LpFilamentSafetyShadowPlan p{};
        ck("shadow map low rc", lp_filament_safety_shadow_plan(4,256,4096,good,500.f,0,&p), LP_OK);
        ck("shadow map min 512", p.map_size, 512);
        ck("shadow map high rc", lp_filament_safety_shadow_plan(4,8192,4096,good,500.f,0,&p), LP_OK);
        ck("shadow map max clamp", p.map_size, 4096);
        ckf("shadow far passthrough", p.shadow_far, 500.0);
        ck("shadow contact off", p.contact_shadows, 0);
        ckf("shadow 4c s0", p.splits[0], 0.06);
        ckf("shadow 4c s1", p.splits[1], 0.22);
        ckf("shadow 4c s2", p.splits[2], 0.54);
        ck("shadow 2c rc", lp_filament_safety_shadow_plan(2,2048,4096,good,500.f,0,&p), LP_OK);
        ckf("shadow 2c s0=s1in", p.splits[0], 0.22);
        ck("shadow 3c rc", lp_filament_safety_shadow_plan(3,2048,4096,good,500.f,0,&p), LP_OK);
        ckf("shadow 3c s0", p.splits[0], 0.06);
        ckf("shadow 3c s1=s2in", p.splits[1], 0.54);
    }

    /* destroy all identity dedupe + zero skip */
    {
        int64_t ids[5]={1,2,1,3,4}, h[5]={10,0,10,30,0};
        int32_t d[5]; LpFilamentSafetyDestroySummary s{};
        ck("destroy rc", lp_filament_safety_destroy_all(ids,h,5,d,&s), LP_OK);
        ck("destroy considered", s.considered, 4);
        ck("destroy destroyed", s.destroyed, 2);
        ck("destroy skipped zero", s.skipped_zero, 2);
        ck("destroy dup identity", s.duplicate_identity, 1);
        ck("destroy dup no call", d[2], 0);
        ck("destroy zero no call", d[1], 0);
    }

    /* guard audit: per-kind expected + mutations */
    {
        const char* materials =
            "safeMaterialNativeObject safeTextureNativeObject "
            "MaterialRetirementLogic.reclaimUnused(activeNativeObjects "
            "TextureRebindLogic.rebindSlots "
            "fun reclaimUnusedRetired(activeNativeObjects: Set<Long>) "
            "validTex validNormal validMr validEmissive "
            "if (safeMaterialNativeObject(mi) != 0L) engine.destroyMaterialInstance(mi)";
        const char* world =
            "HashSet<Long> rm.getPrimitiveCount(ri) safeMaterialNativeObject "
            "gpuTextures.peekResident instanceForWithLabel(o, f, liveTex "
            "cascades.coerceIn(1, 4) "
            "selectCascadeSplitPositions(options.splitFractions, clampedCascades)";
        const char* hud =
            "MutableSet<Long> rm.getPrimitiveCount(ri) safeMaterialNativeObject";
        int32_t f=0;
        ck("guard materials rc", lp_filament_safety_guard_audit(materials,0,&f), LP_OK);
        ck("guard materials flags", f,
           LP_FSAFETY_G_SAFE_MATERIAL|LP_FSAFETY_G_SAFE_TEXTURE|
           LP_FSAFETY_G_RETIRE_LOGIC|LP_FSAFETY_G_REBIND_LOGIC|
           LP_FSAFETY_G_RECLAIM_LONG|LP_FSAFETY_G_VALIDATED_TEX|
           LP_FSAFETY_G_DESTROY_GUARD);
        ck("guard world rc", lp_filament_safety_guard_audit(world,1,&f), LP_OK);
        ck("guard world flags", f,
           LP_FSAFETY_G_SAFE_MATERIAL|LP_FSAFETY_G_RECLAIM_LONG|
           LP_FSAFETY_G_PRIM_COUNT|LP_FSAFETY_G_PEEK_RESIDENT|
           LP_FSAFETY_G_CASCADE_CLAMP);
        ck("guard hud rc", lp_filament_safety_guard_audit(hud,2,&f), LP_OK);
        ck("guard hud flags", f,
           LP_FSAFETY_G_SAFE_MATERIAL|LP_FSAFETY_G_PRIM_COUNT);
        const char* old = "IdentityHashMap<MaterialInstance d.faces.indices";
        ck("guard old rc", lp_filament_safety_guard_audit(old,1,&f), LP_OK);
        ck("guard old flags 0", f, 0);
        ck("guard bad kind", lp_filament_safety_guard_audit(world,9,&f), LP_INVALID_ARGUMENT);
    }

    /* constants + strings */
    {
        const long long want[12]={4,555,88,318,3,1,4,512,4,4,4,14};
        for (int i=0;i<12;i++){ int64_t v=-1;
            ck("const rc", lp_filament_safety_constant(i,&v), LP_OK);
            ck("const value", v, want[i]); }
        int64_t v; ck("const oob", lp_filament_safety_constant(12,&v), LP_INVALID_ARGUMENT);
        const char* wantS[25]={"Materials.kt","WorldRenderer.kt","HudRenderer.kt",
            "FilamentRendererSafetyTest.kt","safeMaterialNativeObject",
            "safeTextureNativeObject","MaterialRetirementLogic","TextureRebindLogic",
            "uTexture","uUseTexture","uNormalMap","uUseNormalMap",
            "uMetallicRoughnessMap","uEmissiveMap","baseColorMap","useBaseColorMap",
            "normalMap","mrMap","emissiveMap","uProjMap","uUseProjector",
            "textureBindings.clear()","engine.destroyTexture(white)",
            "engine.destroyTexture(whiteCubemap)","FilamentRendererSafety.cpp"};
        for (int i=0;i<25;i++){ const char* t=nullptr;
            ck("string rc", lp_filament_safety_string(i,&t), LP_OK);
            cks("string value", t, wantS[i]); }
        const char* t; ck("string oob", lp_filament_safety_string(25,&t), LP_INVALID_ARGUMENT);
    }
    std::printf("filament_renderer_safety_harness: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
