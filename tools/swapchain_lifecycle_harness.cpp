/* swapchain_lifecycle_harness — mirror cycle 437
 * (Android PR81 97376346, issue 36: bounded
 * SwapChain teardown + beginFrame gating). Stateful
 * coordinator model computed FOR REAL by the stub;
 * no Qt/Filament/Vulkan/thread/timer verb
 * (D-C437-1). CONTRACT CHECK ONLY (see
 * docs/C437-SWAPCHAIN-LIFECYCLE-PARAMETERS.md).
 * Replays the Android SwapChainLifecycleTest
 * vectors plus the D-C437-2..8 quirks. */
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
static const long long kDestroyNs = 1200000000LL;
static const long long kProbeNs = 2000000LL;
static int32_t new_coord() {
    int32_t h = 0;
    ck("coord new rc", lp_swapchain_coordinator_new(
        kDestroyNs, kProbeNs, 50, &h), LP_OK);
    ck("coord handle positive", h > 0, 1);
    return h;
}
static LpSwapChainStep step(int32_t h, int32_t event,
    int64_t new_id, const int32_t* flush, int32_t nflush) {
    LpSwapChainStep s{};
    ck("step rc", lp_swapchain_coordinator_step(h, event,
        new_id, 0, -1, flush, nflush, &s), LP_OK);
    return s;
}
static void ck_destroyed(int32_t h, int32_t idx, long long want) {
    int64_t id = -1;
    ck("destroyed_at rc",
       lp_swapchain_destroyed_at(h, idx, &id), LP_OK);
    ck("destroyed_at id", id, want);
}
static void ck_pending(int32_t h, int32_t idx, long long want) {
    int64_t id = -1;
    ck("pending_at rc",
       lp_swapchain_pending_at(h, idx, &id), LP_OK);
    ck("pending_at id", id, want);
}
static void ck_flush_timeout(int32_t h, int32_t idx,
    long long want) {
    int64_t t = -1;
    ck("flush_timeout_at rc",
       lp_swapchain_flush_timeout_at(h, idx, &t), LP_OK);
    ck("flush_timeout_at value", t, want);
}
int main() {
    const int32_t kYes[] = {1};
    const int32_t kNo[] = {0};
    const int32_t kNoNo[] = {0, 0};
    const int32_t kYesYes[] = {1, 1};
    /* 1: synchronous destroy when flush succeeds */
    {
        int32_t h = new_coord();
        LpSwapChainStep s = step(h, 0, 101, nullptr, 0);
        ck("create returned", s.returned_id, 101);
        ck("create window", s.window_id, 101);
        ck("create no flush", s.flush_calls_this_call, 0);
        ck("create creator invoked", s.creator_invoked, 1);
        s = step(h, 1, 0, kYes, 1);
        ck("sync destroy result", s.result, 1);
        ck("window cleared", s.window_id, 0);
        ck("destroyed this call", s.destroyed_this_call, 1);
        ck("pending empty", s.pending_count, 0);
        ck("no schedule", s.schedule_calls, 0);
        ck_destroyed(h, 0, 101);
        ck_flush_timeout(h, 0, kDestroyNs);
        lp_swapchain_coordinator_free(h);
    }
    /* 2: stalled backend defers, retry, then drains */
    {
        int32_t h = new_coord();
        step(h, 0, 102, nullptr, 0);
        LpSwapChainStep s = step(h, 1, 0, kNo, 1);
        ck("stalled result false", s.result, 0);
        ck("window cleared at once", s.window_id, 0);
        ck("not destroyed yet", s.destroyed_this_call, 0);
        ck("pending one", s.pending_count, 1);
        ck("has pending", s.has_pending, 1);
        ck("scheduled once", s.schedule_calls, 1);
        ck("retry delay 50", s.last_schedule_delay_ms, 50);
        ck("drain scheduled flag", s.drain_scheduled, 1);
        ck_pending(h, 0, 102);
        s = step(h, 4, 0, kNo, 1);
        ck("drain stalled count", s.result, 0);
        ck("still pending", s.pending_count, 1);
        ck("rescheduled", s.schedule_calls, 2);
        ck_flush_timeout(h, 1, kProbeNs);
        s = step(h, 4, 0, kYes, 1);
        ck("drain drained count", s.result, 1);
        ck("pending cleared", s.pending_count, 0);
        ck("has pending cleared", s.has_pending, 0);
        ck("cancel called once", s.cancel_calls, 1);
        ck("scheduled flag cleared", s.drain_scheduled, 0);
        ck_destroyed(h, 0, 102);
        lp_swapchain_coordinator_free(h);
    }
    /* 3: rapid destroy/create while stalled, FIFO;
     * D-C437-2: second destroy does not even flush */
    {
        int32_t h = new_coord();
        step(h, 0, 201, nullptr, 0);
        LpSwapChainStep s = step(h, 1, 0, kNo, 1);
        ck("first deferred", s.result, 0);
        s = step(h, 0, 202, kNo, 1);
        ck("second window live", s.window_id, 202);
        ck("first still pending", s.pending_count, 1);
        ck("create drained probe", s.flush_calls_this_call, 1);
        ck_flush_timeout(h, 1, kProbeNs);
        s = step(h, 1, 0, kYes, 1);
        ck("second deferred behind", s.result, 0);
        ck("no flush when pending (D-C437-2)",
           s.flush_calls_this_call, 0);
        ck("pending two", s.pending_count, 2);
        ck_pending(h, 0, 201);
        ck_pending(h, 1, 202);
        s = step(h, 4, 0, kYes, 1);
        ck("drain both", s.result, 2);
        ck_destroyed(h, 0, 201);
        ck_destroyed(h, 1, 202);
        lp_swapchain_coordinator_free(h);
    }
    /* 4: duplicate surfaceCreated retires previous */
    {
        int32_t h = new_coord();
        step(h, 0, 301, nullptr, 0);
        LpSwapChainStep s = step(h, 0, 302, kYes, 1);
        ck("new window", s.window_id, 302);
        ck("previous destroyed sync", s.destroyed_this_call, 1);
        ck("one flush at destroy budget",
           s.flush_calls_this_call, 1);
        ck_flush_timeout(h, 0, kDestroyNs);
        ck_destroyed(h, 0, 301);
        lp_swapchain_coordinator_free(h);
    }
    /* 5: duplicate created stalled, next create's
     * opportunistic drain reclaims FIFO (prev window
     * queues behind with no flush, D-C437-2) */
    {
        int32_t h = new_coord();
        step(h, 0, 401, nullptr, 0);
        LpSwapChainStep s = step(h, 0, 402, kNoNo, 2);
        ck("window 402 live", s.window_id, 402);
        ck("401 pending", s.pending_count, 1);
        ck("retire+drain flushes", s.flush_calls_this_call, 2);
        ck_flush_timeout(h, 0, kDestroyNs);
        ck_flush_timeout(h, 1, kProbeNs);
        s = step(h, 0, 403, kYesYes, 2);
        ck("window 403 live", s.window_id, 403);
        ck("both reclaimed in create", s.destroyed_this_call, 2);
        ck("only drain flush ran", s.flush_calls_this_call, 1);
        ck_flush_timeout(h, 2, kProbeNs);
        ck_destroyed(h, 0, 401);
        ck_destroyed(h, 1, 402);
        ck("pending empty after", s.pending_count, 0);
        lp_swapchain_coordinator_free(h);
    }
    /* 6: headless lifecycle */
    {
        int32_t h = new_coord();
        step(h, 0, 501, nullptr, 0);
        LpSwapChainStep s = step(h, 2, 502, nullptr, 0);
        ck("headless blocked by window", s.returned_id, 0);
        ck("creator not invoked", s.creator_invoked, 0);
        ck("headless still none", s.headless_id, 0);
        s = step(h, 1, 0, kYes, 1);
        ck("window destroyed", s.result, 1);
        s = step(h, 2, 0, nullptr, 0);
        ck("headless create fail returns 0", s.returned_id, 0);
        ck("failed creator invoked", s.creator_invoked, 1);
        ck("headless still none after fail", s.headless_id, 0);
        s = step(h, 2, 503, nullptr, 0);
        ck("headless created", s.returned_id, 503);
        ck("headless stored", s.headless_id, 503);
        s = step(h, 2, 504, nullptr, 0);
        ck("existing headless returned", s.returned_id, 503);
        ck("creator not re-invoked", s.creator_invoked, 0);
        /* return to surface while stalled: headless
         * retire probes (2ms) then queues */
        s = step(h, 0, 505, kNoNo, 2);
        ck("window 505 live", s.window_id, 505);
        ck("headless cleared", s.headless_id, 0);
        ck("headless pending", s.pending_count, 1);
        ck_flush_timeout(h, 1, kProbeNs);
        s = step(h, 4, 0, kYes, 1);
        ck("headless drained", s.result, 1);
        ck_destroyed(h, 0, 501);
        ck_destroyed(h, 1, 503);
        /* retire headless: none, drained, stalled */
        s = step(h, 3, 0, kYes, 1);
        ck("retire none true", s.result, 1);
        ck("retire none no flush", s.flush_calls_this_call, 0);
        step(h, 1, 0, kYes, 1);
        step(h, 2, 506, nullptr, 0);
        s = step(h, 3, 0, kYes, 1);
        ck("retire drained true", s.result, 1);
        ck("retire probe budget", s.last_flush_timeout_ns,
           kProbeNs);
        step(h, 2, 507, nullptr, 0);
        s = step(h, 3, 0, kNo, 1);
        ck("retire stalled false", s.result, 0);
        ck("retire stalled pending", s.pending_count, 1);
        lp_swapchain_coordinator_free(h);
    }
    /* 7: destroyAll exact order + idempotent cancel,
     * no flush inside (D-C437-5) */
    {
        int32_t h = new_coord();
        step(h, 0, 601, nullptr, 0);
        step(h, 1, 0, kNo, 1);
        step(h, 2, 602, nullptr, 0);
        LpSwapChainStep s = step(h, 0, 603, kNo, 1);
        ck("pending two before destroyAll", s.pending_count, 2);
        ck("window live before destroyAll", s.window_id, 603);
        s = step(h, 5, 0, nullptr, 0);
        ck("destroyAll window cleared", s.window_id, 0);
        ck("destroyAll headless cleared", s.headless_id, 0);
        ck("destroyAll pending cleared", s.pending_count, 0);
        ck("destroyAll destroyed three",
           s.destroyed_this_call, 3);
        ck("destroyAll no flush", s.flush_calls_this_call, 0);
        ck("destroyAll cancelled", s.cancel_calls, 1);
        ck_destroyed(h, 0, 603);
        ck_destroyed(h, 1, 601);
        ck_destroyed(h, 2, 602);
        s = step(h, 5, 0, nullptr, 0);
        ck("second destroyAll destroys none",
           s.destroyed_this_call, 0);
        ck("second destroyAll cancels again", s.cancel_calls, 2);
        lp_swapchain_coordinator_free(h);
    }
    /* 8: empty-state no-ops (D-C437-3) */
    {
        int32_t h = new_coord();
        LpSwapChainStep s = step(h, 1, 0, kYes, 1);
        ck("destroy none true", s.result, 1);
        ck("destroy none no flush", s.flush_calls_this_call, 0);
        ck("destroy none no schedule", s.schedule_calls, 0);
        s = step(h, 4, 0, kYes, 1);
        ck("drain empty zero", s.result, 0);
        ck("drain empty no flush", s.flush_calls_this_call, 0);
        ck("drain empty no cancel (D-C437-3)", s.cancel_calls, 0);
        s = step(h, 6, 0, nullptr, 0);
        ck("query window none", s.window_id, 0);
        ck("query result n/a", s.result, -1);
        lp_swapchain_coordinator_free(h);
    }
    /* 9: custom budgets + explicit drain timeout */
    {
        int32_t h = 0;
        ck("custom new rc", lp_swapchain_coordinator_new(
            123, 456, 7, &h), LP_OK);
        step(h, 0, 701, nullptr, 0);
        LpSwapChainStep s = step(h, 1, 0, kNo, 1);
        ck("custom destroy timeout", s.last_flush_timeout_ns, 123);
        ck("custom retry delay", s.last_schedule_delay_ms, 7);
        ck("drain explicit rc", lp_swapchain_coordinator_step(
            h, 4, 0, 0, 999, kNo, 1, &s), LP_OK);
        ck("explicit drain timeout", s.last_flush_timeout_ns, 999);
        s = step(h, 4, 0, kYes, 1);
        ck("default drain probe timeout",
           s.last_flush_timeout_ns, 456);
        lp_swapchain_coordinator_free(h);
    }
    /* 10: create throws after retirements (D-C437-4) */
    {
        int32_t h = new_coord();
        step(h, 0, 801, nullptr, 0);
        LpSwapChainStep s{};
        ck("create throws rc", lp_swapchain_coordinator_step(
            h, 0, 802, 1, -1, kYes, 1, &s), LP_OK);
        ck("create threw flag", s.create_threw, 1);
        ck("window null after throw", s.window_id, 0);
        ck("returned none after throw", s.returned_id, 0);
        ck("previous still destroyed", s.destroyed_this_call, 1);
        ck_destroyed(h, 0, 801);
        lp_swapchain_coordinator_free(h);
    }
    /* 11: ensure headless while a destroy is pending
     * (no pending check in ensure) + script exhausted */
    {
        int32_t h = new_coord();
        step(h, 0, 901, nullptr, 0);
        LpSwapChainStep s = step(h, 1, 0, nullptr, 0);
        ck("exhausted script defers", s.result, 0);
        ck("exhausted counted", s.flush_script_exhausted, 1);
        s = step(h, 2, 902, nullptr, 0);
        ck("headless despite pending", s.returned_id, 902);
        ck("pending untouched", s.pending_count, 1);
        lp_swapchain_coordinator_free(h);
    }
    /* 12: long FIFO queue, single drain reclaims all */
    {
        int32_t h = new_coord();
        for (int i = 0; i < 20; i++) {
            step(h, 0, 1000 + i, kNo, 1);
            step(h, 1, 0, kNo, 1);
        }
        LpSwapChainStep s = step(h, 6, 0, nullptr, 0);
        ck("twenty pending", s.pending_count, 20);
        for (int i = 0; i < 20; i++)
            ck_pending(h, i, 1000 + i);
        s = step(h, 4, 0, kYes, 1);
        ck("drain twenty", s.result, 20);
        for (int i = 0; i < 20; i++)
            ck_destroyed(h, i, 1000 + i);
        lp_swapchain_coordinator_free(h);
    }
    /* invalid arguments */
    {
        LpSwapChainStep s{};
        ck("step bad handle", lp_swapchain_coordinator_step(
            0, 1, 0, 0, -1, kYes, 1, &s), LP_INVALID_ARGUMENT);
        ck("step handle over", lp_swapchain_coordinator_step(
            17, 1, 0, 0, -1, kYes, 1, &s), LP_INVALID_ARGUMENT);
        int32_t h = new_coord();
        ck("step bad event", lp_swapchain_coordinator_step(
            h, 7, 0, 0, -1, kYes, 1, &s), LP_INVALID_ARGUMENT);
        ck("step neg event", lp_swapchain_coordinator_step(
            h, -1, 0, 0, -1, kYes, 1, &s), LP_INVALID_ARGUMENT);
        ck("step null out", lp_swapchain_coordinator_step(
            h, 1, 0, 0, -1, kYes, 1, nullptr),
           LP_INVALID_ARGUMENT);
        ck("step null script with count",
           lp_swapchain_coordinator_step(h, 1, 0, 0, -1,
               nullptr, 1, &s), LP_INVALID_ARGUMENT);
        int64_t v = 0;
        ck("pending oob", lp_swapchain_pending_at(h, 0, &v),
           LP_INVALID_ARGUMENT);
        ck("destroyed oob", lp_swapchain_destroyed_at(h, 0, &v),
           LP_INVALID_ARGUMENT);
        ck("flush log oob",
           lp_swapchain_flush_timeout_at(h, 0, &v),
           LP_INVALID_ARGUMENT);
        ck("pending null", lp_swapchain_pending_at(h, 0, nullptr),
           LP_INVALID_ARGUMENT);
        ck("free rc", lp_swapchain_coordinator_free(h), LP_OK);
        ck("double free", lp_swapchain_coordinator_free(h),
           LP_INVALID_ARGUMENT);
        ck("step after free", lp_swapchain_coordinator_step(
            h, 1, 0, 0, -1, kYes, 1, &s), LP_INVALID_ARGUMENT);
        ck("new null out", lp_swapchain_coordinator_new(
            1, 2, 3, nullptr), LP_INVALID_ARGUMENT);
    }
    /* shell steps: exhaustive flag combinations */
    for (int prev = 0; prev < 2; prev++)
        for (int same = 0; same < 2; same++) {
            LpSwapChainShellStep s{};
            ck("attach rc", lp_swapchain_shell_step(
                0, prev, same, 0, 0, 0, 0, 0, &s), LP_OK);
            ck("attach remove prev", s.remove_prev_callback,
               (prev && !same) ? 1 : 0);
            ck("attach assigns", s.assign_surface, 1);
            ck("attach display", s.update_display, 1);
            ck("attach vsync dirty", s.vsync_dirty, 1);
        }
    for (int destroyed = 0; destroyed < 2; destroyed++)
        for (int valid = 0; valid < 2; valid++) {
            LpSwapChainShellStep s{};
            ck("created cb rc", lp_swapchain_shell_step(
                1, destroyed, valid, 0, 0, 0, 0, 0, &s), LP_OK);
            const int proceed = (!destroyed && valid) ? 1 : 0;
            ck("created proceed", s.proceed, proceed);
            ck("created early", s.early_return, proceed ? 0 : 1);
            ck("created via coordinator",
               s.create_via_coordinator, proceed);
            ck("created warmup reset", s.reset_warmup_clock,
               proceed);
            ck("created rate reset",
               s.applied_frame_rate_reset, proceed);
            ck("created vsync dirty", s.vsync_dirty, proceed);
        }
    for (int destroyed = 0; destroyed < 2; destroyed++) {
        LpSwapChainShellStep s{};
        ck("destroyed cb rc", lp_swapchain_shell_step(
            2, destroyed, 0, 0, 0, 0, 0, 0, &s), LP_OK);
        ck("destroyed early", s.early_return, destroyed);
        ck("destroyed coordinator", s.coordinator_destroy,
           destroyed ? 0 : 1);
        ck("destroyed rate reset", s.applied_frame_rate_reset,
           destroyed ? 0 : 1);
        ck("destroyed warmup reset", s.reset_warmup_clock,
           destroyed ? 0 : 1);
        ck("no eager headless (D-C437-7)",
           s.eager_headless_create, 0);
        ck("no direct destroy", s.direct_destroy_swapchain, 0);
    }
    for (int started = 0; started < 2; started++)
    for (int destroyed = 0; destroyed < 2; destroyed++)
    for (int pending = 0; pending < 2; pending++)
    for (int window = 0; window < 2; window++)
    for (int warm = 0; warm < 2; warm++)
    for (int saver = 0; saver < 2; saver++)
    for (int headless = 0; headless < 2; headless++) {
        LpSwapChainShellStep s{};
        ck("doFrame rc", lp_swapchain_shell_step(3, started,
            destroyed, pending, window, warm, saver, headless,
            &s), LP_OK);
        const int run = (started && !destroyed) ? 1 : 0;
        ck("doFrame early", s.early_return, run ? 0 : 1);
        ck("doFrame posts callback", s.post_frame_callback, run);
        ck("doFrame drains first", s.drain_pending_first,
           (run && pending) ? 1 : 0);
        int path = 0;
        if (run) {
            if (window) path = 4;
            else if (warm && !saver) path = 1;
            else if (headless) path = 2;
            else path = 3;
        }
        ck("doFrame path", s.path, path);
        ck("doFrame ensure headless", s.ensure_headless,
           path == 1 ? 1 : 0);
        ck("doFrame retire headless", s.retire_headless,
           path == 2 ? 1 : 0);
    }
    for (int due = 0; due < 2; due++)
        for (int begin = 0; begin < 2; begin++) {
            LpSwapChainShellStep s{};
            ck("headless frame rc", lp_swapchain_shell_step(
                4, due, begin, 0, 0, 0, 0, 0, &s), LP_OK);
            ck("headless begin called", s.begin_frame_called, due);
            const int inside = (due && begin) ? 1 : 0;
            ck("headless update inside", s.update_inside_begin,
               inside);
            ck("headless end finally", s.end_frame_in_finally,
               inside);
            ck("headless timestamps", s.timestamps_consumed,
               inside);
        }
    for (int begin = 0; begin < 2; begin++)
    for (int adaptive = 0; adaptive < 2; adaptive++)
    for (int saver = 0; saver < 2; saver++)
    for (int cubemap = 0; cubemap < 2; cubemap++)
    for (int health = 0; health < 2; health++) {
        LpSwapChainShellStep s{};
        ck("window frame rc", lp_swapchain_shell_step(5, begin,
            adaptive, saver, cubemap, health, 0, 0, &s), LP_OK);
        ck("window begin called", s.begin_frame_called, 1);
        ck("work start before begin",
           s.work_start_before_begin, 1);
        ck("fps window always runs", s.fps_window_runs, 1);
        ck("window update inside", s.update_inside_begin, begin);
        ck("window render", s.render_called, begin);
        ck("window end finally", s.end_frame_in_finally, begin);
        ck("window frames inc", s.frames_increment, begin);
        ck("window governor", s.governor_record, begin);
        ck("window timestamps", s.timestamps_consumed, begin);
        const int report =
            (!begin && adaptive && !saver && !cubemap) ? 1 : 0;
        ck("backpressure health report (D-C437-6)",
           s.record_health_true, report);
        ck("health vsync dirty", s.vsync_dirty,
           (report && health) ? 1 : 0);
    }
    for (int already = 0; already < 2; already++) {
        LpSwapChainShellStep s{};
        ck("destroy rc", lp_swapchain_shell_step(
            6, already, 0, 0, 0, 0, 0, 0, &s), LP_OK);
        ck("destroy early", s.early_return, already);
        ck("destroy sets flag", s.set_destroyed, already ? 0 : 1);
        ck("destroy detaches (D-C437-8)", s.detach_callback,
           already ? 0 : 1);
        ck("destroy nulls attached", s.null_attached_surface,
           already ? 0 : 1);
        ck("destroy via coordinator",
           s.destroy_all_via_coordinator, already ? 0 : 1);
        ck("destroyAll before engine destroy",
           s.destroy_all_before_engine_destroy, already ? 0 : 1);
        ck("destroy no direct", s.direct_destroy_swapchain, 0);
    }
    for (int destroyed = 0; destroyed < 2; destroyed++) {
        LpSwapChainShellStep s{};
        ck("runnable rc", lp_swapchain_shell_step(
            7, destroyed, 0, 0, 0, 0, 0, 0, &s), LP_OK);
        ck("runnable drains unless destroyed", s.drain_called,
           destroyed ? 0 : 1);
    }
    {
        LpSwapChainShellStep s{};
        ck("schedule cb rc", lp_swapchain_shell_step(
            8, 0, 0, 0, 0, 0, 0, 0, &s), LP_OK);
        ck("schedule removes first", s.remove_callbacks_first, 1);
        ck("schedule posts delayed", s.post_delayed, 1);
        ck("cancel cb rc", lp_swapchain_shell_step(
            9, 0, 0, 0, 0, 0, 0, 0, &s), LP_OK);
        ck("cancel removes", s.remove_callbacks, 1);
        ck("shell bad event", lp_swapchain_shell_step(
            10, 0, 0, 0, 0, 0, 0, 0, &s), LP_INVALID_ARGUMENT);
        ck("shell null out", lp_swapchain_shell_step(
            0, 0, 0, 0, 0, 0, 0, 0, nullptr),
           LP_INVALID_ARGUMENT);
    }
    /* dt rules, compared in microseconds */
    {
        static const struct {
            int headless; long long last, frame, want_us;
        } kDt[] = {
            {1, 0, 5000000000LL, 50000},
            {0, 0, 5000000000LL, 16000},
            {1, 1000000000LL, 900000000LL, 0},
            {0, 1000000000LL, 1000000000LL, 0},
            {1, 1000000000LL, 1100000000LL, 100000},
            {0, 1000000000LL, 1050000000LL, 50000},
            {1, 1000000000LL, 1250000000LL, 250000},
            {1, 1000000000LL, 2000000000LL, 250000},
            {0, 1000000000LL, 1100000000LL, 100000},
            {0, 1000000000LL, 2000000000LL, 100000},
        };
        for (unsigned i = 0; i < sizeof(kDt)/sizeof(kDt[0]); i++) {
            double dt = -1;
            ck("dt rc", lp_swapchain_dt(kDt[i].headless,
                kDt[i].last, kDt[i].frame, &dt), LP_OK);
            ck("dt value us", (long long)(dt * 1e6 + 0.5),
               kDt[i].want_us);
        }
        ck("dt null", lp_swapchain_dt(0, 0, 0, nullptr),
           LP_INVALID_ARGUMENT);
    }
    /* constants + strings */
    {
        static const long long kC[7] = {
            1200000000LL, 2000000LL, 50, 5000, 1, 1, 0};
        for (int i = 0; i < 7; i++) {
            int64_t v = -1;
            ck("constant rc", lp_swapchain_constant(i, &v), LP_OK);
            ck("constant value", v, kC[i]);
        }
        ck("destroy budget positive", kC[0] > 0, 1);
        ck("destroy budget under half ANR",
           kC[0] <= 2500000000LL, 1);
        ck("destroy budget under ANR",
           kC[0] < kC[3] * 1000000LL, 1);
        ck("probe under destroy budget", kC[1] < kC[0], 1);
        int64_t cv = 0;
        ck("constant neg", lp_swapchain_constant(-1, &cv),
           LP_INVALID_ARGUMENT);
        ck("constant over", lp_swapchain_constant(7, &cv),
           LP_INVALID_ARGUMENT);
        ck("constant null", lp_swapchain_constant(0, nullptr),
           LP_INVALID_ARGUMENT);
        static const char* kS[14] = {
            "SwapChainLifecycleCoordinator", "windowSwapChain",
            "headlessSwapChain", "pendingDestroy", "drainPending",
            "onSurfaceCreated", "onSurfaceDestroyed",
            "ensureHeadlessSwapChain", "retireHeadlessSwapChain",
            "destroyAll", "surfaceDestroyed", "beginFrame",
            "endFrame", "recordFrameHealth",
        };
        for (int i = 0; i < 14; i++) {
            const char* t = nullptr;
            ck("string rc", lp_swapchain_string(i, &t), LP_OK);
            cks("string value", t, kS[i]);
        }
        const char* tv = nullptr;
        ck("string neg", lp_swapchain_string(-1, &tv),
           LP_INVALID_ARGUMENT);
        ck("string over", lp_swapchain_string(14, &tv),
           LP_INVALID_ARGUMENT);
        ck("string null", lp_swapchain_string(0, nullptr),
           LP_INVALID_ARGUMENT);
    }
    std::printf("%s: %d checks, %d failures\n",
        failures ? "FAIL" : "PASS", checks, failures);
    return failures ? 1 : 0;
}
