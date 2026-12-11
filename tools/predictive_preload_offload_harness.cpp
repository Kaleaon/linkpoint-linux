/* predictive_preload_offload_harness — mirror cycle 435
 * (Android PR77 74c8420e: offload + spatially index
 * PredictiveTexturePreloader off UI thread). Pure
 * resolvers computed FOR REAL by the stub; no
 * Qt/thread/session/HTTP/socket/GPU verb (D-C435-1). */
#include <cmath>
#include <cstdio>
#include <cstring>
#include "linkpoint_base.h"
static int failures = 0, checks = 0;
static void ck(const char* n, long long got, long long want) {
    checks++; const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got %lld want %lld\n", got, want); failures++; }
}
static void ckf(const char* n, double got, double want) {
    checks++; const int ok = std::fabs(got - want) < 1e-4;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got %f want %f\n", got, want); failures++; }
}
static void cks(const char* n, const char* got, const char* want) {
    checks++; const int ok = got && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got [%s] want [%s]\n", got ? got : "(null)", want); failures++; }
}
int main() {
    /* schedule: closed x busy x submit_fails */
    for (int c = 0; c < 2; c++) for (int b = 0; b < 2; b++)
        for (int f = 0; f < 2; f++) {
            LpPreloadScheduleStep s{};
            ck("sched rc", lp_preload_schedule_step(c, b, f, &s), LP_OK);
            ck("sched accepted", s.accepted, (!c && !b && !f) ? 1 : 0);
            ck("sched busy_after", s.busy_after,
                b ? 1 : ((!c && !f) ? 1 : 0));
            ck("sched dropped", s.dropped_overlap, (!c && b) ? 1 : 0);
        }
    ck("sched null", lp_preload_schedule_step(0, 0, 0, nullptr),
       LP_INVALID_ARGUMENT);
    /* enqueue ring cap 128 */
    const int qs[6] = {0, 1, 127, 128, 129, 500};
    for (int k = 0; k < 6; k++) for (int e = 0; e < 2; e++)
        for (int c = 0; c < 2; c++) {
            LpPreloadQueueStep q{};
            ck("enq rc", lp_preload_enqueue_step(qs[k], e, c, &q), LP_OK);
            const int add = (e && !c) ? 1 : 0;
            ck("enq added", q.added, add);
            ck("enq evict", q.evicted_first,
                (add && qs[k] >= 128) ? 1 : 0);
            ck("enq size", q.new_size,
                add ? (qs[k] >= 128 ? 128 : qs[k] + 1) : qs[k]);
        }
    LpPreloadQueueStep q{};
    ck("enq neg", lp_preload_enqueue_step(-1, 1, 0, &q),
       LP_INVALID_ARGUMENT);
    ck("enq null", lp_preload_enqueue_step(0, 1, 0, nullptr),
       LP_INVALID_ARGUMENT);
    /* drain FIFO counts */
    const int dq[5] = {0, 1, 5, 128, 200};
    const int dm[5] = {-1, 0, 1, 5, 128};
    for (int a = 0; a < 5; a++) for (int b = 0; b < 5; b++) {
        LpPreloadDrainStep d{};
        ck("drain rc", lp_preload_drain_step(dq[a], dm[b], &d), LP_OK);
        const int want = dm[b] <= 0 ? 0
            : (dm[b] < dq[a] ? dm[b] : dq[a]);
        ck("drain n", d.drained, want);
        ck("drain rem", d.remaining, dq[a] - want);
    }
    LpPreloadDrainStep d{};
    ck("drain neg", lp_preload_drain_step(-1, 1, &d),
       LP_INVALID_ARGUMENT);
    ck("drain null", lp_preload_drain_step(1, 1, nullptr),
       LP_INVALID_ARGUMENT);
    /* clear reasons */
    const int cl_latest[4] = {0, 1, 1, 0};
    for (int r = 0; r < 4; r++) {
        LpPreloadClearStep s{};
        ck("clear rc", lp_preload_clear_step(r, &s), LP_OK);
        ck("clear ids", s.clears_ids, 1);
        ck("clear latest", s.clears_latest, cl_latest[r]);
        ck("clear closed", s.sets_closed, r == 2 ? 1 : 0);
        ck("clear executor", s.stops_executor, r == 2 ? 1 : 0);
    }
    LpPreloadClearStep cs{};
    ck("clear bad", lp_preload_clear_step(4, &cs), LP_INVALID_ARGUMENT);
    ck("clear badneg", lp_preload_clear_step(-1, &cs),
       LP_INVALID_ARGUMENT);
    ck("clear null", lp_preload_clear_step(0, nullptr),
       LP_INVALID_ARGUMENT);
    /* renderer step: backend x budget x enabled x structural
     * x elapsed x streamer */
    const long long el[4] = {0, 99, 100, 1000};
    for (int be = 0; be < 2; be++) for (int bud = 0; bud < 2; bud++)
        for (int en = 0; en < 2; en++) for (int st = 0; st < 2; st++)
            for (int ei = 0; ei < 4; ei++) for (int sw = 0; sw < 4; sw++) {
                LpPreloadRendererStep s{};
                ck("rend rc", lp_preload_renderer_step(
                    be, bud, en, st, el[ei], sw, &s), LP_OK);
                const int gate = (bud && en) ? 1 : 0;
                const int sched = (gate && (st || el[ei] >= 100)) ? 1 : 0;
                ck("rend sched", s.schedule_attempt, sched);
                ck("rend stamp", s.stamp_schedule, sched);
                ck("rend drain", s.drain_ids, en);
                ck("rend clear", s.clear_queues, en ? 0 : 1);
                ck("rend cap", s.warm_cap, be == 0 ? 48 : 128);
                ck("rend slab", s.prepare_top_down_slab, be == 0 ? 1 : 0);
                ck("rend peek", s.peek_material, be == 0 ? 1 : 0);
                ck("rend warm", s.max_warm,
                   (en && 2 - sw > 0) ? 2 - sw : 0);
            }
    LpPreloadRendererStep rs{};
    ck("rend bad backend", lp_preload_renderer_step(2, 1, 1, 1, 0, 0, &rs),
       LP_INVALID_ARGUMENT);
    ck("rend bad streamer", lp_preload_renderer_step(0, 1, 1, 1, 0, -1, &rs),
       LP_INVALID_ARGUMENT);
    ck("rend null", lp_preload_renderer_step(0, 1, 1, 1, 0, 0, nullptr),
       LP_INVALID_ARGUMENT);
    /* resident-full events x flags */
    for (int ev = 0; ev < 6; ev++) for (int pv = 0; pv < 2; pv++)
        for (int mp = 0; mp < 2; mp++) for (int tf = 0; tf < 2; tf++) {
            LpPreloadResidentStep s{};
            ck("res rc", lp_preload_resident_step(ev, pv, mp, tf, &s),
               LP_OK);
            int want = 0;
            if (ev == 0 || ev == 5) want = pv ? 0 : 1;
            else if (ev == 1) want = 1;
            else if (ev == 2) want = tf;
            else if (ev == 3) want = mp;
            else want = 0;
            ck("res after", s.resident_after, want);
        }
    LpPreloadResidentStep res{};
    ck("res bad", lp_preload_resident_step(6, 0, 0, 0, &res),
       LP_INVALID_ARGUMENT);
    ck("res null", lp_preload_resident_step(0, 0, 0, 0, nullptr),
       LP_INVALID_ARGUMENT);
    /* spatial queries */
    const int q_culler[3] = {0, 1, 1};
    const int q_guar[3] = {0, 1, 1};
    const int q_pre[3] = {64, 256, 128};
    for (int k = 0; k < 3; k++) {
        LpPreloadQueryStep s{};
        ck("query rc", lp_preload_query_step(k, &s), LP_OK);
        ck("query culler", s.has_culler, q_culler[k]);
        ck("query exclude", s.exclude_viewport, 1);
        ck("query guaranteed", s.guaranteed, q_guar[k]);
        ck("query presize", s.presize_hint, q_pre[k]);
    }
    LpPreloadQueryStep qs2{};
    ck("query bad", lp_preload_query_step(3, &qs2), LP_INVALID_ARGUMENT);
    ck("query null", lp_preload_query_step(0, nullptr),
       LP_INVALID_ARGUMENT);
    /* octree emit order */
    for (int dist = 0; dist < 3; dist++) for (int cr = 0; cr < 2; cr++)
        for (int ex = 0; ex < 2; ex++) {
            LpOctreeEmitStep s{};
            ck("oct rc", lp_octree_emit_step(dist, cr, ex, &s), LP_OK);
            ck("oct emit", s.emit,
               (dist < 2 && !cr && !ex) ? 1 : 0);
            ck("oct culled", s.culled_counted,
               (dist < 2 && cr) ? 1 : 0);
        }
    LpOctreeEmitStep os{};
    ck("oct bad", lp_octree_emit_step(3, 0, 0, &os),
       LP_INVALID_ARGUMENT);
    ck("oct null", lp_octree_emit_step(0, 0, 0, nullptr),
       LP_INVALID_ARGUMENT);
    /* frustum plane order + sphere */
    for (int i = 0; i < 6; i++) {
        int32_t kind = -1;
        ck("plane rc", lp_frustum_plane_order(i, &kind), LP_OK);
        ck("plane kind", kind, i);
    }
    int32_t iv = 0;
    ck("plane bad", lp_frustum_plane_order(6, &iv), LP_INVALID_ARGUMENT);
    ck("plane null", lp_frustum_plane_order(0, nullptr),
       LP_INVALID_ARGUMENT);
    const float sd[6] = {-10.f, -2.f, -1.f, -0.5f, 0.f, 5.f};
    const float rad[4] = {-1.f, 0.f, 1.f, 2.f};
    for (int a = 0; a < 6; a++) for (int b = 0; b < 4; b++) {
        int32_t hit = -1;
        ck("sphere rc", lp_frustum_sphere_step(sd[a], rad[b], &hit),
           LP_OK);
        const float r = rad[b] > 0.f ? rad[b] : 0.f;
        ck("sphere hit", hit, sd[a] < -r ? 0 : 1);
    }
    ck("sphere null", lp_frustum_sphere_step(0.f, 1.f, nullptr),
       LP_INVALID_ARGUMENT);
    /* top-K cutoff */
    const long long scores[4] = {50000, 100000, 100001, 200000};
    const int dims[3] = {32, 64, 128};
    for (int filled = 0; filled < 2; filled++)
        for (int isnew = 0; isnew < 2; isnew++)
            for (int si = 0; si < 4; si++) for (int di = 0; di < 3; di++) {
                LpPreloadTopkStep s{};
                ck("topk rc", lp_preload_topk_step(
                    filled, isnew, scores[si], 100000, dims[di], &s),
                    LP_OK);
                const int over = (filled && scores[si] > 100000) ? 1 : 0;
                ck("topk admit", s.admit, (isnew && over) ? 0 : 1);
                ck("topk early", s.early_skip_world,
                   (over && dims[di] == 32) ? 1 : 0);
            }
    ck("topk null", lp_preload_topk_step(1, 1, 1, 1, 32, nullptr),
       LP_INVALID_ARGUMENT);
    /* merge existing texture */
    for (int nd = 0; nd < 3; nd++) for (int ns = 0; ns < 3; ns++)
        for (int na = 0; na < 2; na++) for (int no = 0; no < 2; no++) {
            const int new_dim = dims[nd];
            const long long new_score = scores[ns];
            LpPreloadMergeStep s{};
            ck("merge rc", lp_preload_merge_step(
                64, 100000, 0, 1, new_dim, new_score, na, no, &s), LP_OK);
            ck("merge dim", s.dim, new_dim > 64 ? new_dim : 64);
            ck("merge score", s.score_milli,
               new_score < 100000 ? new_score : 100000);
            ck("merge avatar", s.is_avatar, na);
            ck("merge outer", s.in_outer, 1);
            const int changed = (s.dim != 64 ||
                s.score_milli != 100000 || s.is_avatar != 0) ? 1 : 0;
            ck("merge changed", s.changed, changed);
        }
    ck("merge null", lp_preload_merge_step(64, 1, 0, 0, 64, 1, 0, 0,
       nullptr), LP_INVALID_ARGUMENT);
    /* tick gate / throttle */
    const long long elapsed[4] = {0, 119, 120, 240};
    for (int en = 0; en < 2; en++) for (int lz = 0; lz < 2; lz++)
        for (int ei = 0; ei < 4; ei++) for (int sig = 0; sig < 2; sig++) {
            LpPreloadTickStep s{};
            ck("tick rc", lp_preload_tick_step(
                en, lz, elapsed[ei], 240, sig, &s), LP_OK);
            const long long eff = sig ? 120 : 240;
            ck("tick eff", s.effective_interval_ms, eff);
            if (!en) {
                ck("tick disabled run", s.run, 0);
                ck("tick disabled throttle", s.throttled, 0);
                ck("tick disabled stamp", s.stamp_last_pass, 0);
                ck("tick disabled telem", s.telemetry_enabled, 0);
                ck("tick disabled queued0", s.queued_this_pass_zeroed, 1);
            } else {
                const int throttled = (!lz && elapsed[ei] < eff) ? 1 : 0;
                ck("tick run", s.run, throttled ? 0 : 1);
                ck("tick throttled", s.throttled, throttled);
                ck("tick stamp", s.stamp_last_pass, throttled ? 0 : 1);
                ck("tick telem", s.telemetry_enabled, 1);
                ck("tick queued0", s.queued_this_pass_zeroed, 0);
            }
        }
    LpPreloadTickStep tk{};
    ck("tick bad interval", lp_preload_tick_step(1, 1, 0, -1, 0, &tk),
       LP_INVALID_ARGUMENT);
    ck("tick null", lp_preload_tick_step(1, 1, 0, 240, 0, nullptr),
       LP_INVALID_ARGUMENT);
    /* approach bonus */
    const float speeds[4] = {0.f, 0.39f, 0.4f, 2.f};
    const float turns[4] = {0.9f, 0.996f, 0.997f, 1.f};
    for (int a = 0; a < 4; a++) for (int b = 0; b < 4; b++) {
        LpPreloadApproachStep s{};
        ck("approach rc", lp_preload_approach_step(
            speeds[a], turns[b], 0.5f, 0.25f, &s), LP_OK);
        const int hv = speeds[a] >= 0.4f ? 1 : 0;
        const int ht = turns[b] < 0.997f ? 1 : 0;
        ck("approach vel", s.has_vel, hv);
        ck("approach turn", s.has_turn, ht);
        ckf("approach bonus", s.bonus,
            (hv ? 0.5 * 18.0 : 0.0) + (ht ? 0.25 * 22.0 : 0.0));
    }
    LpPreloadApproachStep ap{};
    ck("approach neg vel dot", lp_preload_approach_step(
        2.f, 1.f, -0.5f, 0.f, &ap), LP_OK);
    ckf("approach neg clamped", ap.bonus, 0.0);
    ck("approach null", lp_preload_approach_step(1.f, 0.9f, 0.f, 0.f,
       nullptr), LP_INVALID_ARGUMENT);
    /* descendant BFS generations */
    for (int gen = 0; gen <= 11; gen++) for (int hd = 0; hd < 2; hd++)
        for (int vis = 0; vis < 2; vis++) for (int miss = 0; miss < 2;
             miss++) {
            int32_t inc = -1;
            ck("desc rc", lp_scene_descendant_step(
                gen, hd, vis, miss, &inc), LP_OK);
            ck("desc inc", inc,
               (hd && !vis && !miss && gen >= 1 && gen <= 9) ? 1 : 0);
        }
    ck("desc bad", lp_scene_descendant_step(-1, 1, 0, 0, &iv),
       LP_INVALID_ARGUMENT);
    ck("desc null", lp_scene_descendant_step(1, 1, 0, 0, nullptr),
       LP_INVALID_ARGUMENT);
    /* constants + strings */
    const long long want_c[15] = {100000000LL, 128, 48, 128, 2, 6,
        24, 100, 1000, 5292, 15000, 4, 80, 200, 32};
    for (int i = 0; i < 15; i++) {
        int64_t v = -1;
        ck("const rc", lp_preload_constant(i, &v), LP_OK);
        ck("const val", v, want_c[i]);
    }
    int64_t cv = 0;
    ck("const bad", lp_preload_constant(15, &cv), LP_INVALID_ARGUMENT);
    ck("const null", lp_preload_constant(0, nullptr),
       LP_INVALID_ARGUMENT);
    const char* want_s[11] = {"linkpoint-frame-prep",
        "linkpoint-gles-frame-prep", "test-preload-worker",
        "test-dispatch-bench", "near-halo", "outer", "look-ahead",
        "viewport-exclude", "resident-full", "preview-mip",
        "predictive_texture_preloading"};
    for (int i = 0; i < 11; i++) {
        const char* t = nullptr;
        ck("str rc", lp_preload_string(i, &t), LP_OK);
        cks("str val", t, want_s[i]);
    }
    const char* tp = nullptr;
    ck("str bad", lp_preload_string(11, &tp), LP_INVALID_ARGUMENT);
    ck("str null", lp_preload_string(0, nullptr), LP_INVALID_ARGUMENT);
    std::printf("predictive_preload_offload_harness: %d checks, "
                "%d failures\n", checks, failures);
    return failures ? 1 : 0;
}
