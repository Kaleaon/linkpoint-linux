/*
 * capability_gone_harness — mirror cycle 430 (Android
 * 4fb59a32: seed/ExtEnvironment 404/410 = capability-gone,
 * not retryable). Pure resolvers computed FOR REAL by the
 * stub; no Qt/session/HTTP/socket verb (D-C430-1).
 */
#include <cstdio>
#include <initializer_list>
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
    ck("404 const", LP_CAP_GONE_HTTP_NOT_FOUND, 404);
    ck("410 const", LP_CAP_GONE_HTTP_GONE, 410);
    ck("max probes 6", LP_CAP_GONE_MAX_SEED_PROBES, 6);
    ck("total fetches 7", LP_CAP_GONE_TOTAL_SEED_FETCHES, 7);
    ck("timeout 30s", LP_CAP_GONE_FETCH_TIMEOUT_MS, 30000);

    /* Classification: only 404/410 gone, both whats. */
    const int gone_statuses[] = {404, 410};
    const int other_statuses[] = {200, 400, 401, 403, 408, 429, 499, 500, 502, 503, 504, 0, -1};
    for (int what = 0; what <= 1; what++) {
        for (int s : gone_statuses) {
            LpCapGoneClassification c{};
            char b[96];
            std::snprintf(b, sizeof b, "classify %d what%d rc", s, what);
            ck(b, lp_cap_gone_classify(s, what, &c), LP_OK);
            std::snprintf(b, sizeof b, "%d what%d gone", s, what);
            ck(b, c.is_capability_gone, 1);
            std::snprintf(b, sizeof b, "%d what%d permanent", s, what);
            ck(b, c.is_permanent_failure, 1);
            std::snprintf(b, sizeof b, "%d what%d not retryable", s, what);
            ck(b, c.retryable, 0);
            std::snprintf(b, sizeof b, "%d what%d kind", s, what);
            ck(b, c.failure_kind, LP_CAP_FAILURE_CAPABILITY_GONE);
        }
        for (int s : other_statuses) {
            LpCapGoneClassification c{};
            char b[96];
            lp_cap_gone_classify(s, what, &c);
            std::snprintf(b, sizeof b, "%d what%d not gone", s, what);
            ck(b, c.is_capability_gone, 0);
            std::snprintf(b, sizeof b, "%d what%d retryable generic", s, what);
            ck(b, c.retryable, 1);
            std::snprintf(b, sizeof b, "%d what%d generic kind", s, what);
            ck(b, c.failure_kind, LP_CAP_FAILURE_GENERIC);
        }
    }
    LpCapGoneClassification c{};
    lp_cap_gone_classify(404, LP_CAP_GONE_SEED, &c);
    cks("seed what", c.what, "Seed capability");
    lp_cap_gone_classify(410, LP_CAP_GONE_EXT_ENVIRONMENT, &c);
    cks("env what", c.what, "ExtEnvironment");
    ck("classify bad what", lp_cap_gone_classify(404, 2, &c), LP_INVALID_ARGUMENT);
    ck("classify null out", lp_cap_gone_classify(404, 0, nullptr), LP_INVALID_ARGUMENT);

    /* Exact messages. */
    char buf[256];
    ck("msg seed 404 rc", lp_cap_gone_message(404, LP_CAP_GONE_SEED, buf, sizeof buf), LP_OK);
    cks("msg seed 404", buf, "Seed capability answered HTTP 404 (capability gone)");
    lp_cap_gone_message(410, LP_CAP_GONE_SEED, buf, sizeof buf);
    cks("msg seed 410", buf, "Seed capability answered HTTP 410 (capability gone)");
    lp_cap_gone_message(404, LP_CAP_GONE_EXT_ENVIRONMENT, buf, sizeof buf);
    cks("msg env 404", buf, "ExtEnvironment answered HTTP 404 (capability gone)");
    lp_cap_gone_message(500, LP_CAP_GONE_SEED, buf, sizeof buf);
    cks("msg seed 500 generic", buf, "Seed capability answered HTTP 500");
    lp_cap_gone_message(503, LP_CAP_GONE_EXT_ENVIRONMENT, buf, sizeof buf);
    cks("msg env 503 generic", buf, "ExtEnvironment answered HTTP 503");
    ck("msg short buf", lp_cap_gone_message(404, 0, buf, 8), LP_INVALID_ARGUMENT);
    ck("msg null buf", lp_cap_gone_message(404, 0, nullptr, 8), LP_INVALID_ARGUMENT);

    /* ErrorRecoveryManager: permanent = 1 attempt, *_GONE
     * telemetry, no active error / bug report (Android
     * ErrorRecoveryTest vector, maxRetries=3). */
    for (int kind : {LP_CAP_FAILURE_PERMANENT, LP_CAP_FAILURE_CAPABILITY_GONE}) {
        for (int mr : {1, 3, 10}) {
            LpCapGoneRecovery r{};
            char b[96];
            std::snprintf(b, sizeof b, "recovery kind%d mr%d rc", kind, mr);
            ck(b, lp_cap_gone_recovery(kind, mr, &r), LP_OK);
            std::snprintf(b, sizeof b, "kind%d mr%d one attempt", kind, mr);
            ck(b, r.attempts, 1);
            std::snprintf(b, sizeof b, "kind%d mr%d no retry", kind, mr);
            ck(b, r.retry, 0);
            std::snprintf(b, sizeof b, "kind%d mr%d dequeued", kind, mr);
            ck(b, r.remove_from_queue, 1);
            std::snprintf(b, sizeof b, "kind%d mr%d retrying recomputed", kind, mr);
            ck(b, r.recompute_is_retrying, 1);
            std::snprintf(b, sizeof b, "kind%d mr%d no active error", kind, mr);
            ck(b, r.active_error, 0);
            std::snprintf(b, sizeof b, "kind%d mr%d no bug report", kind, mr);
            ck(b, r.bug_report, 0);
            std::snprintf(b, sizeof b, "kind%d mr%d telemetry", kind, mr);
            ck(b, r.telemetry, 1);
            std::snprintf(b, sizeof b, "kind%d mr%d no rethrow", kind, mr);
            ck(b, r.rethrow, 0);
        }
    }
    LpCapGoneRecovery r{};
    lp_cap_gone_recovery(LP_CAP_FAILURE_GENERIC, 3, &r);
    ck("generic attempts=maxRetries", r.attempts, 3);
    ck("generic retries", r.retry, 1);
    ck("generic active error", r.active_error, 1);
    ck("generic bug report path", r.bug_report, 1);
    lp_cap_gone_recovery(LP_CAP_FAILURE_CANCELLATION, 3, &r);
    ck("cancellation rethrown", r.rethrow, 1);
    ck("cancellation no telemetry", r.telemetry, 0);
    ck("cancellation no active error", r.active_error, 0);
    ck("recovery bad kind", lp_cap_gone_recovery(9, 3, &r), LP_INVALID_ARGUMENT);
    ck("recovery negative retries", lp_cap_gone_recovery(1, -1, &r), LP_INVALID_ARGUMENT);
    ck("telemetry code rc", lp_cap_gone_telemetry_code("CAPS_FETCH", buf, sizeof buf), LP_OK);
    cks("telemetry code CAPS_FETCH_GONE", buf, "CAPS_FETCH_GONE");
    lp_cap_gone_telemetry_code("ENV_FETCH", buf, sizeof buf);
    cks("telemetry code ENV_FETCH_GONE", buf, "ENV_FETCH_GONE");
    lp_cap_gone_telemetry_message("Refresh region capabilities",
        "Seed capability answered HTTP 404 (capability gone)", buf, sizeof buf);
    cks("telemetry message exact", buf,
        "Refresh region capabilities cannot succeed by retrying: "
        "Seed capability answered HTTP 404 (capability gone)");

    /* Supervisor: probes 1..6 re-probe with doubling
     * backoff (base 5 ms = Android test), probe 7
     * disconnects for re-login. Total fetches = 7. */
    const long long want_delay[] = {10, 20, 40, 80, 160, 320};
    for (int before = 0; before <= 6; before++) {
        LpCapGoneSupervisorStep st{};
        char b[96];
        std::snprintf(b, sizeof b, "supervisor before%d rc", before);
        ck(b, lp_cap_gone_supervisor_step(1, LP_CAP_GONE_CONNECTED, before, 5, &st), LP_OK);
        std::snprintf(b, sizeof b, "probe count %d", before + 1);
        ck(b, st.probes_after, before + 1);
        std::snprintf(b, sizeof b, "probe%d caps dropped", before + 1);
        ck(b, st.clear_capabilities, 1);
        std::snprintf(b, sizeof b, "probe%d env base dropped", before + 1);
        ck(b, st.clear_environment_base, 1);
        std::snprintf(b, sizeof b, "probe%d telemetry", before + 1);
        ck(b, st.telemetry, 1);
        if (before < 6) {
            std::snprintf(b, sizeof b, "probe%d reprobe", before + 1);
            ck(b, st.action, LP_CAP_GONE_REPROBE);
            std::snprintf(b, sizeof b, "probe%d delay doubles", before + 1);
            ck(b, (long long)st.delay_ms, want_delay[before]);
            std::snprintf(b, sizeof b, "probe%d continues", before + 1);
            ck(b, st.continue_loop, 1);
            std::snprintf(b, sizeof b, "probe%d no teardown", before + 1);
            ck(b, st.teardown, 0);
        } else {
            ck("probe7 disconnects", st.action, LP_CAP_GONE_DISCONNECT_RELOGIN);
            ck("probe7 teardown", st.teardown, 1);
            ck("probe7 no continue", st.continue_loop, 0);
            ck("probe7 no delay", (long long)st.delay_ms, 0);
            ck("probe7 disconnected notice", st.notice, LP_CAP_GONE_NOTICE_DISCONNECTED);
            cks("probe7 notice text", st.notice_text,
                "The region's capabilities expired and could not be restored");
        }
    }
    LpCapGoneSupervisorStep st{};
    lp_cap_gone_supervisor_step(1, LP_CAP_GONE_CONNECTED, 0, 5, &st);
    ck("probe1 error notice", st.notice, LP_CAP_GONE_NOTICE_ERROR);
    cks("probe1 notice text", st.notice_text,
        "The region's capabilities expired; trying to restore them\xe2\x80\xa6");
    for (int before = 1; before <= 5; before++) {
        char b[96];
        lp_cap_gone_supervisor_step(1, LP_CAP_GONE_CONNECTED, before, 5, &st);
        std::snprintf(b, sizeof b, "probe%d no notice", before + 1);
        ck(b, st.notice, LP_CAP_GONE_NOTICE_NONE);
    }
    /* Zero base backoff: no delay at all. */
    lp_cap_gone_supervisor_step(1, LP_CAP_GONE_CONNECTED, 0, 0, &st);
    ck("zero base no delay", (long long)st.delay_ms, 0);
    ck("zero base still reprobes", st.action, LP_CAP_GONE_REPROBE);
    /* Stale seed wins over teardown state (Android order). */
    lp_cap_gone_supervisor_step(0, LP_CAP_GONE_CONNECTED, 3, 5, &st);
    ck("stale seed ignored", st.action, LP_CAP_GONE_IGNORE_STALE_SEED);
    ck("stale seed probes unchanged", st.probes_after, 3);
    ck("stale seed caps kept", st.clear_capabilities, 0);
    ck("stale seed no telemetry", st.telemetry, 0);
    lp_cap_gone_supervisor_step(0, LP_CAP_GONE_DISCONNECTED, 3, 5, &st);
    ck("stale seed checked first", st.action, LP_CAP_GONE_IGNORE_STALE_SEED);
    for (int state : {LP_CAP_GONE_DISCONNECTED, LP_CAP_GONE_LOGGING_OUT}) {
        char b[96];
        lp_cap_gone_supervisor_step(1, state, 3, 5, &st);
        std::snprintf(b, sizeof b, "state%d ignored", state);
        ck(b, st.action, LP_CAP_GONE_IGNORE_TEARDOWN_STATE);
        std::snprintf(b, sizeof b, "state%d probes unchanged", state);
        ck(b, st.probes_after, 3);
        std::snprintf(b, sizeof b, "state%d no teardown", state);
        ck(b, st.teardown, 0);
    }
    lp_cap_gone_supervisor_step(1, LP_CAP_GONE_OTHER, 0, 5, &st);
    ck("other state reprobes", st.action, LP_CAP_GONE_REPROBE);
    ck("supervisor bad state", lp_cap_gone_supervisor_step(1, 9, 0, 5, &st), LP_INVALID_ARGUMENT);
    ck("supervisor negative probes", lp_cap_gone_supervisor_step(1, 0, -1, 5, &st), LP_INVALID_ARGUMENT);
    ck("supervisor negative base", lp_cap_gone_supervisor_step(1, 0, 0, -5, &st), LP_INVALID_ARGUMENT);
    int32_t probes = 99;
    ck("seed success rc", lp_cap_gone_seed_success_probes(&probes), LP_OK);
    ck("seed success resets probes", probes, 0);
    lp_cap_gone_supervisor_telemetry(1, buf, sizeof buf);
    cks("supervisor telemetry 1/6", buf, "Seed capability is gone (probe 1/6)");
    lp_cap_gone_supervisor_telemetry(7, buf, sizeof buf);
    cks("supervisor telemetry 7/6", buf, "Seed capability is gone (probe 7/6)");

    /* Refresh-task handoff: swallowed, supervisor restarts
     * with environment preserved, no own telemetry. */
    LpCapGoneRefreshHandoff h{};
    ck("handoff rc", lp_cap_gone_refresh_handoff(&h), LP_OK);
    ck("handoff swallowed", h.swallow, 1);
    ck("handoff restarts caps", h.restart_caps, 1);
    ck("handoff preserves env", h.preserve_environment, 1);
    ck("handoff no telemetry", h.telemetry, 0);
    ck("handoff no disconnect", h.disconnect, 0);

    /* Gone ExtEnvironment: once, forgotten, never
     * disconnects, current environment kept. */
    LpCapGoneEnvironmentStep e{};
    ck("env step rc", lp_cap_gone_environment_step(1, &e), LP_OK);
    ck("env base forgotten", e.forget_environment_base, 1);
    ck("env never retried", e.retry, 0);
    ck("env never disconnects", e.disconnect, 0);
    ck("env current kept", e.keep_current_environment, 1);
    ck("env telemetry", e.telemetry, 1);
    cks("env telemetry category", e.telemetry_category, "environment");
    cks("env telemetry code", e.telemetry_code, "ENV_FETCH_GONE");
    cks("env telemetry message", e.telemetry_message,
        "ExtEnvironment capability is gone; keeping the current environment");
    lp_cap_gone_environment_step(0, &e);
    ck("env newer base not forgotten", e.forget_environment_base, 0);
    ck("env still no disconnect", e.disconnect, 0);

    /* Teardown clears cap URLs before job cancellation. */
    LpCapGoneTeardown t{};
    ck("teardown rc", lp_cap_gone_teardown(&t), LP_OK);
    ck("teardown clears caps", t.clear_capabilities, 1);
    ck("teardown clears env base", t.clear_environment_base, 1);
    ck("teardown clears seed", t.clear_seed_capability, 1);
    ck("teardown clears circuit", t.clear_circuit_code, 1);
    ck("teardown before job cancel", t.before_job_cancel, 1);

    std::printf("capability_gone_harness: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
