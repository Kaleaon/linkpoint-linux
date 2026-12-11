/*
 * renderer_crash_safety_harness — non-Qt check of mirror
 * cycle-427 sub-chunk B (Android e2584fd5 renderer
 * crash-safety: #71 refused material-destroy re-queue,
 * #51 CameraInsideAlphaPolicy glass hide, effective VRAM
 * budget 64..1024 MB + 40% heap cap, #50 breadcrumb
 * dedupe). Pure resolvers computed FOR REAL by the stub;
 * no renderer/session/socket verb (D-C427-1). Linux
 * translation: Filament on Vulkan, cap basis is the
 * process-memory budget, never Vulkan device-local heap.
 */
#include <cstdio>
#include <cstring>
#include "linkpoint_base.h"
static int failures = 0, checks = 0;
static void ck(const char* n, long long got, long long want) {
    checks++; const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got %lld want %lld\n", got, want); failures++; }
}
static void cks(const char* n, const char* got, const char* want) {
    checks++; const int ok = got && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got [%s] want [%s]\n", got ? got : "(null)", want); failures++; }
}
int main() {
    const long long MB = 1024LL * 1024LL;

    /* #71 retire decision: stale / active / destroyed / refused */
    LpRcsRetirePlan r{};
    ck("retire stale st", lp_rcs_retire_decision(0, 0, 0, &r), LP_OK);
    ck("stale action", r.action, LP_RCS_RETIRE_PURGE_STALE);
    ck("stale no destroy attempt", r.destroy_attempted, 0);
    ck("stale removes", r.remove_retired, 1);
    ck("stale purges tracking", r.purge_tracking, 1);
    ck("stale not counted reclaimed", r.count_reclaimed, 0);
    ck("stale no retry", r.retry_next_pass, 0);
    ck("stale no crash", r.crash, 0);
    lp_rcs_retire_decision(0, 1, 0, &r);
    ck("stale beats active", r.action, LP_RCS_RETIRE_PURGE_STALE);
    lp_rcs_retire_decision(0x1234, 1, 1, &r);
    ck("active action", r.action, LP_RCS_RETIRE_KEEP_ACTIVE);
    ck("active no destroy attempt", r.destroy_attempted, 0);
    ck("active keeps retired", r.remove_retired, 0);
    ck("active keeps tracking", r.purge_tracking, 0);
    ck("active not reclaimed", r.count_reclaimed, 0);
    ck("active reconsidered later", r.retry_next_pass, 1);
    lp_rcs_retire_decision(0xABCD0002LL, 0, 1, &r);
    ck("destroyed action", r.action, LP_RCS_RETIRE_DESTROYED);
    ck("destroyed attempted", r.destroy_attempted, 1);
    ck("destroyed removes", r.remove_retired, 1);
    ck("destroyed purges tracking", r.purge_tracking, 1);
    ck("destroyed counts reclaimed", r.count_reclaimed, 1);
    ck("destroyed no retry", r.retry_next_pass, 0);
    ck("destroyed no crash", r.crash, 0);
    /* Android #71 vector: refused instance stays, free one goes */
    lp_rcs_retire_decision(0xABCD0001LL, 0, 0, &r);
    ck("refused action", r.action, LP_RCS_RETIRE_KEEP_REFUSED);
    ck("refused attempted", r.destroy_attempted, 1);
    ck("refused stays retired", r.remove_retired, 0);
    ck("refused tracking intact", r.purge_tracking, 0);
    ck("refused not reclaimed", r.count_reclaimed, 0);
    ck("refused retries next pass", r.retry_next_pass, 1);
    ck("refused never crashes", r.crash, 0);
    lp_rcs_retire_decision(0xABCD0001LL, 0, 1, &r);
    ck("refused then detached destroys", r.action, LP_RCS_RETIRE_DESTROYED);
    ck("second pass counts", r.count_reclaimed, 1);
    ck("retire null", lp_rcs_retire_decision(1, 0, 1, nullptr),
       LP_INVALID_ARGUMENT);

    /* Destroy attempt + once-only refusal log */
    LpRcsDestroyAttemptPlan d{};
    ck("attempt st", lp_rcs_destroy_attempt_plan(0x99, &d), LP_OK);
    ck("attempt calls native", d.call_native_destroy, 1);
    ck("attempt no free success", d.report_success_without_call, 0);
    lp_rcs_destroy_attempt_plan(0, &d);
    ck("zero handle skips native", d.call_native_destroy, 0);
    ck("zero handle reports success", d.report_success_without_call, 1);
    ck("attempt null", lp_rcs_destroy_attempt_plan(1, nullptr),
       LP_INVALID_ARGUMENT);
    ck("refusal logs first time", lp_rcs_should_log_destroy_refusal(0), 1);
    ck("refusal log once only", lp_rcs_should_log_destroy_refusal(1), 0);
    ck("refusal log once pin", LP_RCS_DESTROY_REFUSAL_LOG_ONCE, 1);
    cks("refusal log tag", LP_RCS_DESTROY_REFUSAL_LOG_TAG,
        "LinkpointMaterials");
    cks("refusal log message", LP_RCS_DESTROY_REFUSAL_LOG_MESSAGE,
        "Retired MaterialInstance still in use; keeping it "
        "retired for a later pass");

    /* Avatar/attachment exemption inputs */
    ck("avatar none", lp_rcs_is_avatar_or_attachment(0,0,0,0), 0);
    ck("avatar owner", lp_rcs_is_avatar_or_attachment(1,0,0,0), 1);
    ck("avatar self", lp_rcs_is_avatar_or_attachment(0,1,0,0), 1);
    ck("avatar body attach", lp_rcs_is_avatar_or_attachment(0,0,1,0), 1);
    ck("avatar self attach", lp_rcs_is_avatar_or_attachment(0,0,0,1), 1);

    /* #51 CameraInsideAlphaPolicy (Android vectors verbatim) */
    const LpVec3 eye{128.f, 128.f, 30.f};
    const LpVec3 center{128.f, 128.f, 30.f};
    const LpVec3 half{0.05f, 11.f, 17.5f};
    const LpQuat ident{0.f, 0.f, 0.f, 1.f};
    const char* blend2[] = {"prim_blend", "prim_blend"};
    const char* lit[] = {"prim_lit"};
    const char* mixed[] = {"prim_blend", "prim_lit"};
    const char* blend1[] = {"prim_blend"};
    ck("glass containing camera hides",
       lp_rcs_camera_inside_alpha_should_hide_default(
           blend2, 2, 0, eye, center, half, ident), 1);
    ck("opaque room stays",
       lp_rcs_camera_inside_alpha_should_hide_default(
           lit, 1, 0, eye, center, half, ident), 0);
    ck("mixed opaque+blend stays",
       lp_rcs_camera_inside_alpha_should_hide_default(
           mixed, 2, 0, eye, center, half, ident), 0);
    ck("avatar never hides",
       lp_rcs_camera_inside_alpha_should_hide_default(
           blend1, 1, 1, eye, center, half, ident), 0);
    ck("camera outside stays",
       lp_rcs_camera_inside_alpha_should_hide_default(
           blend1, 1, 0, LpVec3{100.f,128.f,30.f}, center, half,
           ident), 0);
    const char* blend_hidden[] = {"prim_blend", "hidden"};
    const char* hidden_only[] = {"hidden", "hidden"};
    const char* with_null[] = {"prim_blend", nullptr};
    const char* masked[] = {"prim_blend", "prim_lit_masked"};
    ck("blend+hidden hides",
       lp_rcs_camera_inside_alpha_should_hide_default(
           blend_hidden, 2, 0, eye, center, half, ident), 1);
    ck("hidden only stays",
       lp_rcs_camera_inside_alpha_should_hide_default(
           hidden_only, 2, 0, eye, center, half, ident), 0);
    ck("empty paths stays",
       lp_rcs_camera_inside_alpha_should_hide_default(
           blend1, 0, 0, eye, center, half, ident), 0);
    ck("null paths stays",
       lp_rcs_camera_inside_alpha_should_hide_default(
           nullptr, 1, 0, eye, center, half, ident), 0);
    ck("negative count stays",
       lp_rcs_camera_inside_alpha_should_hide_default(
           blend1, -1, 0, eye, center, half, ident), 0);
    ck("null path entry stays",
       lp_rcs_camera_inside_alpha_should_hide_default(
           with_null, 2, 0, eye, center, half, ident), 0);
    ck("masked face stays",
       lp_rcs_camera_inside_alpha_should_hide_default(
           masked, 2, 0, eye, center, half, ident), 0);
    /* Margin boundary: half.x 0.05 + margin 0.05 = 0.10 */
    ck("at margin boundary hides",
       lp_rcs_camera_inside_alpha_should_hide_default(
           blend1, 1, 0, LpVec3{0.10f,0.f,0.f}, LpVec3{0.f,0.f,0.f}, half,
           ident), 1);
    ck("past margin stays",
       lp_rcs_camera_inside_alpha_should_hide_default(
           blend1, 1, 0, LpVec3{0.11f,0.f,0.f}, LpVec3{0.f,0.f,0.f}, half,
           ident), 0);
    ck("zero margin at face hides",
       lp_rcs_camera_inside_alpha_should_hide(
           blend1, 1, 0, LpVec3{0.05f,0.f,0.f}, LpVec3{0.f,0.f,0.f}, half,
           ident, 0.f), 1);
    ck("zero margin past face stays",
       lp_rcs_camera_inside_alpha_should_hide(
           blend1, 1, 0, LpVec3{0.06f,0.f,0.f}, LpVec3{0.f,0.f,0.f}, half,
           ident, 0.f), 0);
    ck("outside y stays",
       lp_rcs_camera_inside_alpha_should_hide_default(
           blend1, 1, 0, LpVec3{128.f,140.f,30.f}, center, half,
           ident), 0);
    ck("outside z stays",
       lp_rcs_camera_inside_alpha_should_hide_default(
           blend1, 1, 0, LpVec3{128.f,128.f,48.f}, center, half,
           ident), 0);
    /* Oriented bounds: 90-degree Z rotation swaps local x/y */
    const float s = 0.70710678f;
    const LpQuat rotz90{0.f, 0.f, s, s};
    const LpVec3 origin{0.f, 0.f, 0.f};
    const LpVec3 slab{2.f, 0.5f, 1.f};
    ck("rotated slab contains eye on world y",
       lp_rcs_camera_inside_alpha_should_hide_default(
           blend1, 1, 0, LpVec3{0.f,1.5f,0.f}, origin, slab,
           rotz90), 1);
    ck("rotated slab misses eye on world x",
       lp_rcs_camera_inside_alpha_should_hide_default(
           blend1, 1, 0, LpVec3{1.5f,0.f,0.f}, origin, slab,
           rotz90), 0);
    ck("unrotated slab contains eye on world x",
       lp_rcs_camera_inside_alpha_should_hide_default(
           blend1, 1, 0, LpVec3{1.5f,0.f,0.f}, origin, slab,
           ident), 1);
    ck("margin pin milli",
       (long long)(LP_RCS_CAMERA_INSIDE_NEAR_MARGIN * 1000.f), 50);
    cks("blend shader pin", LP_RCS_SHADER_PRIM_BLEND, "prim_blend");
    cks("hidden shader pin", LP_RCS_SHADER_HIDDEN, "hidden");

    /* Visibility transition: scene remove/add only on change */
    LpRcsVisibilityPlan v{};
    ck("vis st", lp_rcs_camera_inside_visibility_plan(0, 1, &v), LP_OK);
    ck("vis hides", v.hidden, 1);
    ck("vis hide changed", v.changed, 1);
    ck("vis hide removes entity", v.remove_from_scene, 1);
    ck("vis hide no add", v.add_to_scene, 0);
    lp_rcs_camera_inside_visibility_plan(1, 1, &v);
    ck("vis still hidden unchanged", v.changed, 0);
    ck("vis still hidden no remove", v.remove_from_scene, 0);
    lp_rcs_camera_inside_visibility_plan(1, 0, &v);
    ck("vis restore changed", v.changed, 1);
    ck("vis restore adds entity", v.add_to_scene, 1);
    ck("vis restore no remove", v.remove_from_scene, 0);
    lp_rcs_camera_inside_visibility_plan(0, 0, &v);
    ck("vis visible unchanged", v.changed, 0);
    ck("vis visible no add", v.add_to_scene, 0);
    ck("vis null", lp_rcs_camera_inside_visibility_plan(0, 1, nullptr),
       LP_INVALID_ARGUMENT);

    /* VRAM effective budget (Android vectors verbatim first) */
    ck("vram 256 on 256MB heap",
       lp_rcs_effective_vram_budget_mb(256, 256 * MB), 102);
    ck("vram 256 on 1024MB heap",
       lp_rcs_effective_vram_budget_mb(256, 1024 * MB), 256);
    ck("vram 64 on 128MB heap",
       lp_rcs_effective_vram_budget_mb(64, 128 * MB), 64);
    ck("vram 4096 on 8192MB heap",
       lp_rcs_effective_vram_budget_mb(4096, 8192 * MB), 1024);
    ck("vram below floor request",
       lp_rcs_effective_vram_budget_mb(32, 8192 * MB), 64);
    ck("vram zero request",
       lp_rcs_effective_vram_budget_mb(0, 8192 * MB), 64);
    ck("vram negative request",
       lp_rcs_effective_vram_budget_mb(-5, 8192 * MB), 64);
    ck("vram tiny heap floor wins",
       lp_rcs_effective_vram_budget_mb(256, 100 * MB), 64);
    ck("vram zero heap floor",
       lp_rcs_effective_vram_budget_mb(256, 0), 64);
    ck("vram negative heap floor",
       lp_rcs_effective_vram_budget_mb(256, -MB), 64);
    ck("vram heap trunc 255MB",
       lp_rcs_effective_vram_budget_mb(256, 255 * MB), 102);
    ck("vram heap trunc 254MB",
       lp_rcs_effective_vram_budget_mb(256, 254 * MB), 101);
    ck("vram cap 40pct of 200MB",
       lp_rcs_effective_vram_budget_mb(100, 200 * MB), 80);
    ck("vram request under cap untouched",
       lp_rcs_effective_vram_budget_mb(100, 1000 * MB), 100);
    ck("vram min pin", LP_RCS_VRAM_MIN_MB, 64);
    ck("vram max pin", LP_RCS_VRAM_MAX_MB, 1024);
    ck("vram cap numerator", LP_RCS_VRAM_HEAP_CAP_NUMERATOR, 2);
    ck("vram cap denominator", LP_RCS_VRAM_HEAP_CAP_DENOMINATOR, 5);
    ck("vram cap floor pin", LP_RCS_VRAM_HEAP_CAP_FLOOR_MB, 64);
    ck("vram basis not vulkan heap",
       LP_RCS_VRAM_CAP_BASIS_IS_VULKAN_DEVICE_LOCAL, 0);

    /* VRAM split plan: texture mb/2 clamp 32..256,
     * geometry mb/3 clamp 32..192 (MiB) */
    LpRcsVramBudgetPlan b{};
    ck("budget st", lp_rcs_vram_budget_plan(256, 256 * MB, &b), LP_OK);
    ck("budget effective 102", b.effective_mb, 102);
    ck("budget texture 51MiB", (long long)b.texture_cap_bytes, 51 * MB);
    ck("budget geometry 34MiB", (long long)b.geometry_cap_bytes, 34 * MB);
    lp_rcs_vram_budget_plan(4096, 8192 * MB, &b);
    ck("budget effective 1024", b.effective_mb, 1024);
    ck("budget texture capped 256MiB",
       (long long)b.texture_cap_bytes, 256 * MB);
    ck("budget geometry capped 192MiB",
       (long long)b.geometry_cap_bytes, 192 * MB);
    lp_rcs_vram_budget_plan(64, 128 * MB, &b);
    ck("budget effective 64", b.effective_mb, 64);
    ck("budget texture floor 32MiB",
       (long long)b.texture_cap_bytes, 32 * MB);
    ck("budget geometry floor 32MiB",
       (long long)b.geometry_cap_bytes, 32 * MB);
    ck("budget null", lp_rcs_vram_budget_plan(256, MB, nullptr),
       LP_INVALID_ARGUMENT);

    /* #50 breadcrumb consecutive-duplicate suppression */
    ck("crumb first records",
       lp_rcs_breadcrumb_should_record(0, nullptr, nullptr,
           "region", "Entered region A"), 1);
    ck("crumb consecutive dup suppressed",
       lp_rcs_breadcrumb_should_record(1, "region",
           "Entered region A", "region", "Entered region A"), 0);
    ck("crumb diff category records",
       lp_rcs_breadcrumb_should_record(1, "region",
           "Entered region A", "session", "Entered region A"), 1);
    ck("crumb diff message records",
       lp_rcs_breadcrumb_should_record(1, "region",
           "Entered region A", "region", "Entered region B"), 1);
    ck("crumb non-consecutive repeat records",
       lp_rcs_breadcrumb_should_record(1, "session",
           "Connection state -> CONNECTED", "region",
           "Entered region A"), 1);
    ck("crumb case sensitive",
       lp_rcs_breadcrumb_should_record(1, "region",
           "Entered region A", "region", "entered region A"), 1);
    ck("crumb trailing space differs",
       lp_rcs_breadcrumb_should_record(1, "region",
           "Entered region A", "region", "Entered region A "), 1);
    ck("crumb null category invalid",
       lp_rcs_breadcrumb_should_record(0, nullptr, nullptr,
           nullptr, "x"), -1);
    ck("crumb null message invalid",
       lp_rcs_breadcrumb_should_record(0, nullptr, nullptr,
           "region", nullptr), -1);
    ck("crumb null last invalid",
       lp_rcs_breadcrumb_should_record(1, nullptr, nullptr,
           "region", "x"), -1);
    ck("crumb message max pin", LP_RCS_BREADCRUMB_MESSAGE_MAX, 240);
    ck("crumb dedupe consecutive only pin",
       LP_RCS_BREADCRUMB_DEDUPE_CONSECUTIVE_ONLY, 1);
    cks("region category pin", LP_RCS_REGION_BREADCRUMB_CATEGORY,
        "region");
    cks("region prefix pin", LP_RCS_REGION_BREADCRUMB_PREFIX,
        "Entered region ");

    /* Breadcrumb ring: suppressed neither evicts nor appends */
    LpRcsBreadcrumbRingPlan g{};
    ck("ring st", lp_rcs_breadcrumb_ring_plan(0, 1, &g), LP_OK);
    ck("ring appends", g.append, 1);
    ck("ring no evict under cap", g.evict_oldest, 0);
    ck("ring size 1", g.new_size, 1);
    lp_rcs_breadcrumb_ring_plan(59, 1, &g);
    ck("ring 59 no evict", g.evict_oldest, 0);
    ck("ring 59 to 60", g.new_size, 60);
    lp_rcs_breadcrumb_ring_plan(60, 1, &g);
    ck("ring 60 evicts oldest", g.evict_oldest, 1);
    ck("ring 60 stays 60", g.new_size, 60);
    lp_rcs_breadcrumb_ring_plan(60, 0, &g);
    ck("ring suppressed no evict", g.evict_oldest, 0);
    ck("ring suppressed no append", g.append, 0);
    ck("ring suppressed size kept", g.new_size, 60);
    lp_rcs_breadcrumb_ring_plan(10, 0, &g);
    ck("ring suppressed small kept", g.new_size, 10);
    ck("ring negative invalid",
       lp_rcs_breadcrumb_ring_plan(-1, 1, &g), LP_INVALID_ARGUMENT);
    ck("ring null", lp_rcs_breadcrumb_ring_plan(0, 1, nullptr),
       LP_INVALID_ARGUMENT);
    ck("ring cap is diagnostics 60", LP_DIAGNOSTICS_MAX_BREADCRUMBS, 60);

    /* Region breadcrumb distinct on (handle, name) only */
    LpRcsRegionBreadcrumbPlan p{};
    ck("region st", lp_rcs_region_breadcrumb_plan(
           0, 0, 0, nullptr, 1, 1001, "Ahern", &p), LP_OK);
    ck("region first changed", p.pair_changed, 1);
    ck("region first emits", p.emit_breadcrumb, 1);
    ck("region first updates last known",
       p.update_last_known_region, 1);
    lp_rcs_region_breadcrumb_plan(1, 1, 1001, "Ahern",
                                  1, 1001, "Ahern", &p);
    ck("region same pair unchanged", p.pair_changed, 0);
    ck("region position sync no emit", p.emit_breadcrumb, 0);
    lp_rcs_region_breadcrumb_plan(1, 1, 1001, "Ahern",
                                  1, 1002, "Ahern", &p);
    ck("region handle change emits", p.emit_breadcrumb, 1);
    lp_rcs_region_breadcrumb_plan(1, 1, 1001, "Ahern",
                                  1, 1001, "Babbage", &p);
    ck("region name change emits", p.emit_breadcrumb, 1);
    lp_rcs_region_breadcrumb_plan(1, 1, 1001, "Ahern",
                                  1, 1002, "   ", &p);
    ck("region blank name changed", p.pair_changed, 1);
    ck("region blank name no emit", p.emit_breadcrumb, 0);
    ck("region blank name no update",
       p.update_last_known_region, 0);
    lp_rcs_region_breadcrumb_plan(1, 1, 1001, "Ahern",
                                  1, 1002, nullptr, &p);
    ck("region null name no emit", p.emit_breadcrumb, 0);
    lp_rcs_region_breadcrumb_plan(1, 1, 1001, "Ahern",
                                  0, 0, nullptr, &p);
    ck("region to null changed", p.pair_changed, 1);
    ck("region to null no emit", p.emit_breadcrumb, 0);
    lp_rcs_region_breadcrumb_plan(1, 0, 0, nullptr,
                                  0, 0, nullptr, &p);
    ck("region null to null unchanged", p.pair_changed, 0);
    lp_rcs_region_breadcrumb_plan(1, 0, 0, nullptr,
                                  1, 1001, "Ahern", &p);
    ck("region null to region emits", p.emit_breadcrumb, 1);
    lp_rcs_region_breadcrumb_plan(0, 0, 0, nullptr,
                                  0, 0, nullptr, &p);
    ck("region first null changed", p.pair_changed, 1);
    ck("region first null no emit", p.emit_breadcrumb, 0);
    lp_rcs_region_breadcrumb_plan(1, 1, 1001, nullptr,
                                  1, 1001, "Ahern", &p);
    ck("region null name to name emits", p.emit_breadcrumb, 1);
    ck("region null out", lp_rcs_region_breadcrumb_plan(
           0, 0, 0, nullptr, 1, 1, "A", nullptr),
       LP_INVALID_ARGUMENT);
    ck("region key includes handle",
       LP_RCS_REGION_KEY_INCLUDES_HANDLE, 1);
    ck("region key includes name", LP_RCS_REGION_KEY_INCLUDES_NAME, 1);
    ck("region key excludes position",
       LP_RCS_REGION_KEY_INCLUDES_POSITION, 0);

    std::printf("renderer_crash_safety_harness: %d checks, %d failures\n",
                checks, failures);
    return failures ? 1 : 0;
}
