/*
 * seed_reuse_handover_harness — mirror cycle 431 (Android
 * PR87 d51a1c19: never re-POST a consumed seed capability,
 * fail fast on permanent 4xx, escalate failed UDP rebind
 * cleanly). Pure resolvers computed FOR REAL by the stub;
 * no Qt/session/HTTP/socket verb (D-C431-1).
 */
#include <cstdio>
#include <cstring>
#include <initializer_list>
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
    ck("408 const", LP_SEED_REUSE_HTTP_REQUEST_TIMEOUT, 408);
    ck("429 const", LP_SEED_REUSE_HTTP_TOO_MANY_REQUESTS, 429);
    ck("probe poll 50", LP_SEED_REUSE_PROBE_POLL_MS, 50);
    ck("circuit timeout retries 2", LP_SEED_REUSE_CIRCUIT_TIMEOUT_MAX_RETRIES, 2);
    ck("default retries 3", LP_SEED_REUSE_DEFAULT_MAX_RETRIES, 3);
    ck("retry cap 3", LP_SEED_REUSE_MAX_RETRIES_CAP, 3);
    ck("fetch timeout 30s", LP_SEED_REUSE_FETCH_TIMEOUT_MS, 30000);
    ck("reconnecting 4", LP_SEED_REUSE_RECONNECTING, 4);

    /* Permanent 4xx: 400..499 except 408/429. */
    const int perm[] = {400,401,403,404,405,409,410,418,451,499};
    const int trans[] = {0,200,204,301,408,429,500,502,503,504,-1};
    for (int s : perm) { int32_t v=-1; char b[64];
        std::snprintf(b,sizeof b,"perm %d rc",s);
        ck(b, lp_seed_reuse_http_permanent(s,&v), LP_OK);
        std::snprintf(b,sizeof b,"perm %d",s); ck(b, v, 1); }
    for (int s : trans) { int32_t v=-1; char b[64];
        lp_seed_reuse_http_permanent(s,&v);
        std::snprintf(b,sizeof b,"transient %d",s); ck(b, v, 0); }
    ck("perm null", lp_seed_reuse_http_permanent(404,nullptr), LP_INVALID_ARGUMENT);

    /* isNonRetryable: any permanent cause or permanent 4xx. */
    struct NR {int perm; int status; int want;} nrs[] = {
        {1,0,1},{1,503,1},{0,404,1},{0,410,1},{0,403,1},
        {0,408,0},{0,429,0},{0,503,0},{0,0,0},{0,200,0}};
    for (auto& t : nrs) { int32_t v=-1; char b[64];
        std::snprintf(b,sizeof b,"nonretry p%d s%d",t.perm,t.status);
        lp_seed_reuse_non_retryable(t.perm,t.status,&v); ck(b,v,t.want); }
    ck("nonretry null", lp_seed_reuse_non_retryable(0,404,nullptr), LP_INVALID_ARGUMENT);

    /* Retry outcomes (ErrorRecoveryTest vectors). */
    LpSeedReuseRetryOutcome o{};
    lp_seed_reuse_retry_outcome(LP_CAP_FAILURE_GENERIC,404,3,1,&o);
    ck("404 attempts 1",o.attempts,1); ck("404 gone tel",o.telemetry_gone,1);
    ck("404 no exhausted",o.telemetry_exhausted,0); ck("404 no active",o.active_error,0);
    ck("404 dequeued",o.remove_from_queue,1); ck("404 retrying recompute",o.recompute_is_retrying,1);
    lp_seed_reuse_retry_outcome(LP_CAP_FAILURE_GENERIC,410,3,0,&o);
    ck("410 attempts 1",o.attempts,1); ck("410 no active",o.active_error,0);
    lp_seed_reuse_retry_outcome(LP_CAP_FAILURE_PERMANENT,0,3,1,&o);
    ck("permanent attempts 1",o.attempts,1); ck("permanent gone tel",o.telemetry_gone,1);
    ck("permanent no active",o.active_error,0);
    lp_seed_reuse_retry_outcome(LP_CAP_FAILURE_CAPABILITY_GONE,404,3,1,&o);
    ck("gone attempts 1",o.attempts,1);
    /* Transient 429 then 503 then success = 3 attempts: each
     * status alone is retryable, budget 3. */
    lp_seed_reuse_retry_outcome(LP_CAP_FAILURE_GENERIC,429,3,1,&o);
    ck("429 exhausted attempts 3",o.attempts,3); ck("429 exhausted tel",o.telemetry_exhausted,1);
    ck("429 active when reported",o.active_error,1);
    lp_seed_reuse_retry_outcome(LP_CAP_FAILURE_GENERIC,503,3,1,&o);
    ck("503 attempts 3",o.attempts,3);
    /* Silent exhaustion: CIRCUIT_TIMEOUT budget 2, report off. */
    lp_seed_reuse_retry_outcome(LP_CAP_FAILURE_GENERIC,0,
        LP_SEED_REUSE_CIRCUIT_TIMEOUT_MAX_RETRIES,0,&o);
    ck("silent attempts 2",o.attempts,2); ck("silent no active",o.active_error,0);
    ck("silent exhausted tel",o.telemetry_exhausted,1);
    lp_seed_reuse_retry_outcome(LP_CAP_FAILURE_GENERIC,0,9,1,&o);
    ck("budget capped 3",o.attempts,3);
    lp_seed_reuse_retry_outcome(LP_CAP_FAILURE_CANCELLATION,0,3,1,&o);
    ck("cancel rethrow",o.rethrow,1); ck("cancel no active",o.active_error,0);
    ck("retry null",lp_seed_reuse_retry_outcome(0,0,3,1,nullptr),LP_INVALID_ARGUMENT);
    ck("retry negative",lp_seed_reuse_retry_outcome(0,0,-1,1,&o),LP_INVALID_ARGUMENT);
    char buf[256];
    lp_seed_reuse_exhausted_message(2,buf,sizeof buf);
    cks("exhausted msg 2",buf,"Operation failed after 2 retries");
    lp_seed_reuse_exhausted_message(9,buf,sizeof buf);
    cks("exhausted msg capped",buf,"Operation failed after 3 retries");
    ck("exhausted short buf",lp_seed_reuse_exhausted_message(2,buf,8),LP_INVALID_ARGUMENT);

    /* Rebind caps decision: never re-POST consumed seed. */
    struct RB{int caps;int job;int eq;int blank;int consumed;int want;} rbs[]={
        {1,1,1,0,1,LP_SEED_REUSE_KEEP_CAPS},
        {1,0,1,0,1,LP_SEED_REUSE_RESTART_EQ_REUSE},
        {1,0,0,0,1,LP_SEED_REUSE_KEEP_CAPS},
        {1,1,0,1,0,LP_SEED_REUSE_KEEP_CAPS},
        {0,0,0,0,0,LP_SEED_REUSE_POST_SEED},
        {0,0,0,0,1,LP_SEED_REUSE_NO_CAPS_ACTION},
        {0,0,0,1,0,LP_SEED_REUSE_NO_CAPS_ACTION},
        {0,1,0,0,0,LP_SEED_REUSE_NO_CAPS_ACTION}};
    for (auto& t:rbs){int32_t v=-1;char b[80];
        std::snprintf(b,sizeof b,"rebind c%d j%d eq%d bl%d cons%d",t.caps,t.job,t.eq,t.blank,t.consumed);
        lp_seed_reuse_rebind_caps(t.caps,t.job,t.eq,t.blank,t.consumed,&v);ck(b,v,t.want);}
    ck("rebind null",lp_seed_reuse_rebind_caps(1,1,1,0,1,nullptr),LP_INVALID_ARGUMENT);

    /* startCaps plan. */
    LpSeedReuseStartCaps sc{};
    lp_seed_reuse_start_caps(0,0,0,0,1,1,0,&sc);
    ck("new region reset consumed",sc.reset_seed_consumed,1);
    ck("new region reset env",sc.reset_environment,1);
    ck("new region publish",sc.publish_caps,1);
    ck("new region media",sc.mark_media_dirty,1);
    ck("new region gestures",sc.fetch_gestures,1);
    ck("new region voice",sc.voice_region_entry,1);
    ck("new region env install",sc.install_env_base,1);
    ck("new region env request",sc.request_environment,1);
    ck("new region no early",sc.early_return,0);
    lp_seed_reuse_start_caps(1,1,1,0,1,1,0,&sc);
    ck("reuse no reset consumed",sc.reset_seed_consumed,0);
    ck("reuse no reset env",sc.reset_environment,0);
    ck("reuse initial caps",sc.has_initial_caps,1);
    ck("reuse no publish",sc.publish_caps,0);
    ck("reuse no media",sc.mark_media_dirty,0);
    ck("reuse no gestures",sc.fetch_gestures,0);
    ck("reuse no voice",sc.voice_region_entry,0);
    ck("reuse no env install",sc.install_env_base,0);
    lp_seed_reuse_start_caps(1,0,0,0,0,1,0,&sc);
    ck("preserve fresh publish",sc.publish_caps,1);
    ck("preserve env no request",sc.request_environment,0);
    lp_seed_reuse_start_caps(1,0,0,0,0,1,1,&sc);
    ck("preserve fallback env request",sc.request_environment,1);
    lp_seed_reuse_start_caps(0,0,0,1,0,0,0,&sc);
    ck("blank seed early return",sc.early_return,1);
    lp_seed_reuse_start_caps(1,1,1,1,0,0,0,&sc);
    ck("blank seed reuse runs",sc.early_return,0);
    ck("startcaps null",lp_seed_reuse_start_caps(0,0,0,0,0,0,0,nullptr),LP_INVALID_ARGUMENT);

    /* Seed fetch with features. */
    LpSeedReuseSeedResult sr{};
    lp_seed_reuse_seed_fetch(200,1,1,&sr);
    ck("seed ok",sr.outcome,LP_SEED_REUSE_SEED_OK);
    ck("seed consumed marked",sr.mark_seed_consumed,1);
    ck("seed probes reset",sr.reset_gone_probes,1);
    ck("seed inline features",sr.has_inline_features,1);
    cks("wanted features",sr.wanted_simulator_features,"SimulatorFeatures");
    lp_seed_reuse_seed_fetch(200,1,0,&sr);
    ck("seed no inline",sr.has_inline_features,0);
    lp_seed_reuse_seed_fetch(200,0,0,&sr);
    ck("seed empty body",sr.outcome,LP_SEED_REUSE_SEED_EMPTY);
    ck("seed empty still consumed",sr.mark_seed_consumed,1);
    for (int s:{404,410}){char b[64];lp_seed_reuse_seed_fetch(s,0,0,&sr);
        std::snprintf(b,sizeof b,"seed %d gone",s);ck(b,sr.outcome,LP_SEED_REUSE_SEED_GONE);
        std::snprintf(b,sizeof b,"seed %d not consumed",s);ck(b,sr.mark_seed_consumed,0);}
    for (int s:{400,403,429,500,503}){char b[64];lp_seed_reuse_seed_fetch(s,0,0,&sr);
        std::snprintf(b,sizeof b,"seed %d http err",s);ck(b,sr.outcome,LP_SEED_REUSE_SEED_HTTP_ERROR);
        std::snprintf(b,sizeof b,"seed %d err not consumed",s);ck(b,sr.mark_seed_consumed,0);}
    ck("seed null",lp_seed_reuse_seed_fetch(200,1,1,nullptr),LP_INVALID_ARGUMENT);

    /* Voice features source priority. */
    struct FS{int blank;int pre;int capblank;int fetched;int want;} fss[]={
        {1,0,1,0,LP_SEED_REUSE_FEATURES_NONE},
        {0,1,0,1,LP_SEED_REUSE_FEATURES_PREFETCHED},
        {1,1,1,0,LP_SEED_REUSE_FEATURES_PREFETCHED},
        {0,0,0,1,LP_SEED_REUSE_FEATURES_CAP_GET},
        {0,0,1,1,LP_SEED_REUSE_FEATURES_NONE},
        {0,0,1,0,LP_SEED_REUSE_FEATURES_SEED_POST}};
    for(auto&t:fss){int32_t v=-1;char b[80];
        std::snprintf(b,sizeof b,"features bl%d pre%d cap%d f%d",t.blank,t.pre,t.capblank,t.fetched);
        lp_seed_reuse_features_source(t.blank,t.pre,t.capblank,t.fetched,&v);ck(b,v,t.want);}
    int32_t hf=-1,sub=-1;
    lp_seed_reuse_features_cap_get(1,1,1,&hf,&sub);
    ck("cap get ok",hf,1); ck("cap get submap",sub,1);
    lp_seed_reuse_features_cap_get(1,1,0,&hf,&sub);
    ck("cap get root",hf,1); ck("cap get no submap",sub,0);
    lp_seed_reuse_features_cap_get(0,1,1,&hf,&sub);
    ck("cap get http fail null",hf,0);
    lp_seed_reuse_features_cap_get(1,0,1,&hf,&sub);
    ck("cap get parse fail null",hf,0);

    /* ExtEnvironment step. */
    LpSeedReuseEnvStep es{};
    lp_seed_reuse_env_step(404,1,&es);
    ck("env 404 gone",es.action,LP_SEED_REUSE_ENV_GONE);
    ck("env 404 forget",es.forget_environment_base,1);
    ck("env 404 telemetry",es.telemetry,1);
    ck("env 404 no retry",es.enqueue_retry,0);
    ck("env 404 no disconnect",es.disconnect,0);
    lp_seed_reuse_env_step(403,1,&es);
    ck("env 403 permanent",es.action,LP_SEED_REUSE_ENV_PERMANENT);
    ck("env 403 forget",es.forget_environment_base,1);
    ck("env 403 no retry",es.enqueue_retry,0);
    lp_seed_reuse_env_step(403,0,&es);
    ck("env 403 stale base kept",es.forget_environment_base,0);
    for(int s:{408,429,500,503}){char b[64];lp_seed_reuse_env_step(s,1,&es);
        std::snprintf(b,sizeof b,"env %d silent retry",s);ck(b,es.action,LP_SEED_REUSE_ENV_RETRY_SILENT);
        std::snprintf(b,sizeof b,"env %d report off",s);ck(b,es.report_error_on_failure,0);}
    lp_seed_reuse_env_message(403,buf,sizeof buf);
    cks("env msg",buf,"ExtEnvironment unavailable (HTTP 403); keeping the current environment");
    ck("env null",lp_seed_reuse_env_step(404,1,nullptr),LP_INVALID_ARGUMENT);

    /* EQ 404 recovery. */
    int32_t act=-1,rep=-1;
    lp_seed_reuse_eq_recovery(4,4,0,1,1,0,&act,&rep);
    ck("eq cap reached stop",act,LP_SEED_REUSE_EQ_ERROR_STOP);
    lp_seed_reuse_eq_recovery(1,4,1,1,1,0,&act,&rep);
    ck("eq blank seed stop",act,LP_SEED_REUSE_EQ_ERROR_STOP);
    lp_seed_reuse_eq_recovery(1,4,0,1,1,0,&act,&rep);
    ck("eq consumed reuse",act,LP_SEED_REUSE_EQ_REUSE_CAPS);
    ck("eq recovery silent",rep,0);
    lp_seed_reuse_eq_recovery(1,4,0,0,1,0,&act,&rep);
    ck("eq unconsumed post+reuse",act,LP_SEED_REUSE_EQ_POST_THEN_REUSE);
    lp_seed_reuse_eq_recovery(1,4,0,0,1,1,&act,&rep);
    ck("eq seed gone supervisor",act,LP_SEED_REUSE_EQ_SUPERVISOR_PROBE);
    lp_seed_reuse_eq_recovery(1,4,0,1,0,0,&act,&rep);
    ck("eq consumed no EQ post+reuse",act,LP_SEED_REUSE_EQ_POST_THEN_REUSE);

    /* Supervisor gone escalation vs C430 reprobe. */
    LpSeedReuseSupervisorStep ss{};
    lp_seed_reuse_supervisor_gone(1,LP_CAP_GONE_CONNECTED,1,1,1,&ss);
    ck("sup escalate disconnect",ss.action,LP_SEED_REUSE_SUP_ESCALATE_DISCONNECT);
    ck("sup clear caps",ss.clear_capabilities,1);
    ck("sup clear env",ss.clear_environment_base,1);
    ck("sup telemetry",ss.telemetry,1);
    ck("sup disconnected notice",ss.notice_disconnected,1);
    ck("sup teardown",ss.teardown,1);
    cks("sup notice text",ss.notice_text,"The region's capabilities expired and could not be restored");
    lp_seed_reuse_supervisor_gone(1,LP_CAP_GONE_CONNECTED,1,1,0,&ss);
    ck("sup no manager error",ss.action,LP_SEED_REUSE_SUP_ESCALATE_ERROR);
    ck("sup no manager no teardown",ss.teardown,0);
    cks("sup error text",ss.notice_text,"The event queue is gone (HTTP 404)");
    lp_seed_reuse_supervisor_gone(1,LP_CAP_GONE_CONNECTED,0,1,1,&ss);
    ck("sup first gone reprobe",ss.action,LP_SEED_REUSE_SUP_REPROBE);
    lp_seed_reuse_supervisor_gone(1,LP_CAP_GONE_CONNECTED,1,0,1,&ss);
    ck("sup unconsumed reprobe",ss.action,LP_SEED_REUSE_SUP_REPROBE);
    lp_seed_reuse_supervisor_gone(0,LP_CAP_GONE_CONNECTED,1,1,1,&ss);
    ck("sup stale ignore",ss.action,LP_SEED_REUSE_SUP_IGNORE);
    ck("sup stale no clear",ss.clear_capabilities,0);
    lp_seed_reuse_supervisor_gone(1,LP_CAP_GONE_DISCONNECTED,1,1,1,&ss);
    ck("sup disconnected ignore",ss.action,LP_SEED_REUSE_SUP_IGNORE);
    lp_seed_reuse_supervisor_gone(1,LP_CAP_GONE_LOGGING_OUT,1,1,1,&ss);
    ck("sup logout ignore",ss.action,LP_SEED_REUSE_SUP_IGNORE);
    /* Generic failures. */
    lp_seed_reuse_supervisor_generic(1,1,1,LP_CAP_GONE_CONNECTED,&ss);
    ck("sup nonretryable stop",ss.action,LP_SEED_REUSE_SUP_NONRETRYABLE_STOP);
    ck("sup nonretryable telemetry",ss.telemetry,1);
    ck("sup nonretryable no notice w manager",ss.notice_error,0);
    lp_seed_reuse_supervisor_generic(1,0,1,LP_CAP_GONE_CONNECTED,&ss);
    ck("sup nonretryable notice no manager",ss.notice_error,1);
    lp_seed_reuse_supervisor_generic(0,1,0,LP_CAP_GONE_CONNECTED,&ss);
    ck("sup retryable enqueue",ss.action,LP_SEED_REUSE_SUP_ENQUEUE_CAPS_FETCH);
    ck("sup enqueue flag",ss.enqueue_retry,1);
    lp_seed_reuse_supervisor_generic(0,1,1,LP_CAP_GONE_CONNECTED,&ss);
    ck("sup consumed no retry",ss.action,LP_SEED_REUSE_SUP_NO_RETRY);
    lp_seed_reuse_supervisor_generic(0,0,0,LP_CAP_GONE_CONNECTED,&ss);
    ck("sup no manager no retry",ss.action,LP_SEED_REUSE_SUP_NO_RETRY);
    lp_seed_reuse_supervisor_generic(0,1,0,LP_CAP_GONE_DISCONNECTED,&ss);
    ck("sup disconnected no retry",ss.action,LP_SEED_REUSE_SUP_NO_RETRY);

    /* Handover probe escalation. */
    LpSeedReuseHandoverStep hs{};
    lp_seed_reuse_handover(1,LP_CAP_GONE_CONNECTED,1,1,1,1,1,LP_CAP_GONE_CONNECTED,&hs);
    ck("handover busy",hs.action,LP_SEED_REUSE_HANDOVER_BUSY);
    ck("handover busy clears flag",hs.clear_in_progress,1);
    lp_seed_reuse_handover(0,LP_SEED_REUSE_RECONNECTING,1,1,1,1,1,LP_SEED_REUSE_RECONNECTING,&hs);
    ck("handover not connected",hs.action,LP_SEED_REUSE_HANDOVER_NOT_CONNECTED);
    lp_seed_reuse_handover(0,LP_CAP_GONE_CONNECTED,0,1,1,1,1,LP_CAP_GONE_CONNECTED,&hs);
    ck("handover no circuit",hs.action,LP_SEED_REUSE_HANDOVER_NO_CIRCUIT);
    lp_seed_reuse_handover(0,LP_CAP_GONE_CONNECTED,1,0,0,0,0,LP_CAP_GONE_CONNECTED,&hs);
    ck("handover rebind failed",hs.action,LP_SEED_REUSE_HANDOVER_REBIND_FAILED);
    ck("handover rebind failed count",hs.rebind_count,0);
    lp_seed_reuse_handover(0,LP_CAP_GONE_CONNECTED,1,1,1,0,0,LP_CAP_GONE_CONNECTED,&hs);
    ck("handover answered",hs.action,LP_SEED_REUSE_HANDOVER_ANSWERED);
    ck("handover answered one rebind",hs.rebind_count,1);
    ck("handover answered no reconnecting",hs.entered_reconnecting,0);
    lp_seed_reuse_handover(0,LP_CAP_GONE_CONNECTED,1,1,0,1,1,LP_SEED_REUSE_RECONNECTING,&hs);
    ck("handover recovered",hs.action,LP_SEED_REUSE_HANDOVER_RECOVERED);
    ck("handover recovered two rebinds",hs.rebind_count,2);
    ck("handover recovered reconnecting",hs.entered_reconnecting,1);
    ck("handover recovered restored",hs.restored_connected,1);
    ck("handover recovered clears error",hs.clear_active_error,1);
    ck("handover recovered no teardown",hs.teardown,0);
    lp_seed_reuse_handover(0,LP_CAP_GONE_CONNECTED,1,1,0,1,0,LP_SEED_REUSE_RECONNECTING,&hs);
    ck("handover escalate",hs.action,LP_SEED_REUSE_HANDOVER_ESCALATE);
    ck("handover escalate telemetry",hs.telemetry,1);
    ck("handover escalate notice",hs.notice_disconnected,1);
    ck("handover escalate teardown",hs.teardown,1);
    cks("handover notice text",hs.notice_text,"The simulator stopped responding");
    lp_seed_reuse_handover(0,LP_CAP_GONE_CONNECTED,1,1,0,0,0,LP_SEED_REUSE_RECONNECTING,&hs);
    ck("handover second rebind failed escalates",hs.action,LP_SEED_REUSE_HANDOVER_ESCALATE);
    ck("handover second rebind failed count",hs.rebind_count,1);
    lp_seed_reuse_handover(0,LP_CAP_GONE_CONNECTED,1,1,0,1,0,LP_CAP_GONE_DISCONNECTED,&hs);
    ck("handover already down",hs.action,LP_SEED_REUSE_HANDOVER_ALREADY_DOWN);
    ck("handover already down no teardown",hs.teardown,0);
    lp_seed_reuse_handover(0,LP_CAP_GONE_CONNECTED,1,1,0,1,0,LP_CAP_GONE_LOGGING_OUT,&hs);
    ck("handover logging out down",hs.action,LP_SEED_REUSE_HANDOVER_ALREADY_DOWN);

    /* Circuit-lost notice suppression. */
    int32_t emit=-1;
    lp_seed_reuse_circuit_lost_notice(1,0,LP_CAP_GONE_CONNECTED,0,&emit);
    ck("lost notice emits",emit,1);
    lp_seed_reuse_circuit_lost_notice(0,0,LP_CAP_GONE_CONNECTED,0,&emit);
    ck("lost other msg no emit",emit,0);
    lp_seed_reuse_circuit_lost_notice(1,1,LP_CAP_GONE_CONNECTED,0,&emit);
    ck("lost teleport retry suppress",emit,0);
    lp_seed_reuse_circuit_lost_notice(1,0,LP_SEED_REUSE_RECONNECTING,0,&emit);
    ck("lost reconnecting suppress",emit,0);
    lp_seed_reuse_circuit_lost_notice(1,0,LP_CAP_GONE_CONNECTED,12345,&emit);
    ck("lost after rebind suppress",emit,0);

    /* ViewerHost shell rules. */
    LpSeedReuseHostStep host{};
    lp_seed_reuse_host_handover(1,1,LP_CAP_GONE_CONNECTED,&host);
    ck("host probe launch",host.launch_probe,1);
    lp_seed_reuse_host_handover(1,1,LP_SEED_REUSE_RECONNECTING,&host);
    ck("host reconnecting no probe",host.launch_probe,0);
    lp_seed_reuse_host_handover(0,1,LP_CAP_GONE_CONNECTED,&host);
    ck("host same gen no probe",host.launch_probe,0);
    lp_seed_reuse_host_handover(1,0,LP_CAP_GONE_CONNECTED,&host);
    ck("host offline no probe",host.launch_probe,0);
    lp_seed_reuse_host_notice(LP_SEED_REUSE_RECONNECTING,
        "The simulator did not answer the circuit request",&host);
    ck("host noise breadcrumb",host.breadcrumb_only,1);
    ck("host noise no sound",host.alert_sound,0);
    ck("host noise no capture",host.capture_event,0);
    lp_seed_reuse_host_notice(LP_CAP_GONE_CONNECTED,
        "The simulator did not answer the circuit request",&host);
    ck("host connected circuit error captures",host.capture_event,1);
    ck("host connected circuit error sound",host.alert_sound,1);
    lp_seed_reuse_host_notice(LP_SEED_REUSE_RECONNECTING,"Other error",&host);
    ck("host other error captures",host.capture_event,1);
    lp_seed_reuse_host_active_error(0,"CAPS_FETCH",&host);
    ck("host offline breadcrumb",host.breadcrumb_only,1);
    lp_seed_reuse_host_active_error(1,"CIRCUIT_TIMEOUT",&host);
    ck("host circuit timeout breadcrumb",host.breadcrumb_only,1);
    ck("host circuit timeout no capture",host.capture_event,0);
    lp_seed_reuse_host_active_error(1,"TRANSPORT_REBIND",&host);
    ck("host transport rebind breadcrumb",host.breadcrumb_only,1);
    lp_seed_reuse_host_active_error(1,"CAPS_FETCH",&host);
    ck("host caps fetch captures",host.capture_event,1);
    lp_seed_reuse_host_auto_reconnect(0,1,1,LP_CAP_GONE_DISCONNECTED,&host);
    ck("host auto waits online",host.wait_for_online,1);
    lp_seed_reuse_host_auto_reconnect(1,1,1,LP_CAP_GONE_DISCONNECTED,&host);
    ck("host auto online proceeds",host.wait_for_online,0);
    lp_seed_reuse_host_auto_reconnect(0,0,1,LP_CAP_GONE_DISCONNECTED,&host);
    ck("host auto not wanted no wait",host.wait_for_online,0);
    lp_seed_reuse_host_auto_reconnect(0,1,0,LP_CAP_GONE_DISCONNECTED,&host);
    ck("host auto pref off no wait",host.wait_for_online,0);
    lp_seed_reuse_host_auto_reconnect(0,1,1,LP_CAP_GONE_CONNECTED,&host);
    ck("host auto connected no wait",host.wait_for_online,0);
    ck("host notice null",lp_seed_reuse_host_notice(0,nullptr,&host),LP_INVALID_ARGUMENT);
    ck("host code null",lp_seed_reuse_host_active_error(1,nullptr,&host),LP_INVALID_ARGUMENT);

    /* Exact strings. */
    const char* want_strings[] = {
        "Network handover (gen=%d); probing active transport",
        "Suppressed transient rebind error: %s",
        "Transient recovery notice [%s]: %s (attempts=%d)",
        "Auto-reconnect waiting for network connectivity",
        "The simulator did not answer the circuit request",
        "The simulator stopped responding",
        "HANDOVER_RECONNECT_ESCALATED",
        "Simulator did not answer after network handover; escalating to full reconnect",
        "Region capabilities expired (%s); disconnecting for re-login",
        "Seed capability unavailable: %s",
        "Could not reach the region's capabilities: %s",
        "The region's capabilities expired and could not be restored",
        "The event queue is gone (HTTP 404)",
        "ENV_FETCH_GONE","EVENT_QUEUE_RECOVERY","CAPS_FETCH",
        "CAPS_FETCH_GONE","CIRCUIT_TIMEOUT","SimulatorFeatures",
        "Seed capability answered HTTP %d",
        "ExtEnvironment answered HTTP %d"};
    for (int i=0;i<21;i++){const char* t=nullptr;char b[64];
        std::snprintf(b,sizeof b,"string %d rc",i);
        ck(b,lp_seed_reuse_string(i,&t),LP_OK);
        std::snprintf(b,sizeof b,"string %d",i);cks(b,t,want_strings[i]);}
    const char* t=nullptr;
    ck("string oob",lp_seed_reuse_string(21,&t),LP_INVALID_ARGUMENT);
    ck("string negative",lp_seed_reuse_string(-1,&t),LP_INVALID_ARGUMENT);
    ck("string null out",lp_seed_reuse_string(0,nullptr),LP_INVALID_ARGUMENT);

    std::printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
