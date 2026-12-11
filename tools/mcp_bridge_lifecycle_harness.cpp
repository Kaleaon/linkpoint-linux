/* mcp_bridge_lifecycle_harness — mirror cycle 436
 * (Android PR80 ea44e024: Android 15+ FGS timeout +
 * McpBridgeService lifecycle). Pure resolvers
 * computed FOR REAL by the stub; no Qt/thread/
 * session/HTTP/socket verb (D-C436-1). CONTRACT
 * CHECK ONLY (docs/C436-MCP-BRIDGE-LIFECYCLE-
 * PARAMETERS.md). */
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
    /* bridge step: every event x start_throws x
     * status_failed; expected table per event */
    /* fields: clear,set,status,cancel,stopSR,stopFG,
     * stopSelf,startWD,kill,notif,writePrefs,stopSvc
     * for (throws=0,failed=0) */
    static const int kExp[11][12] = {
        {0,0,0,1,1,1,1,0,0,0,0,0}, /* null intent */
        {0,0,3,0,0,0,0,0,1,1,0,0}, /* kill switch */
        {1,0,0,1,1,1,1,0,0,0,0,0}, /* disabled */
        {0,0,2,0,0,1,1,0,0,0,0,0}, /* missing D-C436-2 */
        {0,1,1,1,1,0,0,1,0,1,1,0}, /* enabled start */
        {1,0,0,1,1,1,2,0,0,0,0,0}, /* timeout API35 */
        {1,0,0,1,1,1,2,0,0,0,0,0}, /* timeout API34 */
        {1,0,0,1,1,1,2,0,0,0,0,0}, /* task removed */
        {0,0,0,1,1,1,0,0,0,0,0,0}, /* destroy */
        {1,0,2,0,0,0,0,0,0,0,0,0}, /* host start throws */
        {0,0,0,0,0,0,0,0,0,0,0,1}, /* host disable */
    };
    for (int e = 0; e < 11; e++)
        for (int t = 0; t < 2; t++)
            for (int f = 0; f < 2; f++) {
                LpMcpBridgeStep s{};
                ck("bridge rc", lp_mcp_bridge_step(e, t, f, &s), LP_OK);
                ck("never sticky", s.return_not_sticky, 1);
                int exp[12];
                for (int i = 0; i < 12; i++) exp[i] = kExp[e][i];
                if (e == 4 && t) { /* start throws D-C436-3 */
                    exp[0]=1; exp[2]=2; exp[5]=1;
                    exp[6]=1; exp[7]=0; exp[9]=0;
                }
                if (e == 8 && f) exp[2] = 3; /* Failed kept */
                const int got[12] = {
                    s.clear_enabled_pref, s.set_enabled_pref,
                    s.status, s.cancel_watchdog,
                    s.stop_server_relay, s.stop_foreground,
                    s.stop_self_mode, s.start_watchdog,
                    s.trigger_kill_switch,
                    s.update_notification,
                    s.write_prefs_first, s.stop_service_call};
                for (int i = 0; i < 12; i++)
                    ck("bridge field", got[i], exp[i]);
            }
    LpMcpBridgeStep bs{};
    ck("bridge neg", lp_mcp_bridge_step(-1, 0, 0, &bs),
       LP_INVALID_ARGUMENT);
    ck("bridge over", lp_mcp_bridge_step(11, 0, 0, &bs),
       LP_INVALID_ARGUMENT);
    ck("bridge null", lp_mcp_bridge_step(0, 0, 0, nullptr),
       LP_INVALID_ARGUMENT);
    /* idempotent restart/shutdown: repeated enabled
     * start and repeated timeout give identical steps */
    for (int rep = 0; rep < 3; rep++) {
        LpMcpBridgeStep a{}, b{};
        lp_mcp_bridge_step(4, 0, 0, &a);
        lp_mcp_bridge_step(5, 0, 0, &b);
        ck("restart cancels watchdog", a.cancel_watchdog, 1);
        ck("restart stops old server", a.stop_server_relay, 1);
        ck("restart starts watchdog", a.start_watchdog, 1);
        ck("reshutdown unconditional", b.stop_self_mode, 2);
        ck("reshutdown clears pref", b.clear_enabled_pref, 1);
    }
    /* idle watchdog: boundaries both thresholds,
     * probe-throws = disconnected, clock skew clamp,
     * no-server never stops */
    const long long kIdle[] = {-60000, 0, 599999, 899999,
        900000, 900001, 1800000, 3599999, 3600000,
        3600001, 7200000};
    for (int has = 0; has < 2; has++)
        for (int conn = 0; conn < 2; conn++)
            for (int thr = 0; thr < 2; thr++)
                for (unsigned k = 0;
                     k < sizeof(kIdle)/sizeof(kIdle[0]); k++) {
                    LpMcpIdleStep s{};
                    const long long now = 10000000LL;
                    ck("idle rc", lp_mcp_idle_step(has, now,
                        now - kIdle[k], conn, thr, &s), LP_OK);
                    const long long thrMs =
                        (conn && !thr) ? 3600000LL : 900000LL;
                    const long long idle =
                        kIdle[k] < 0 ? 0 : kIdle[k];
                    const int stop =
                        (has && idle >= thrMs) ? 1 : 0;
                    ck("idle_ms clamped", s.idle_ms, idle);
                    ck("idle threshold", s.threshold_ms, thrMs);
                    ck("idle stop", s.stop, stop);
                    ck("idle clear pref", s.clear_enabled_pref, stop);
                    ck("idle status stopped", s.status_stopped, stop);
                    ck("idle unconditional", s.unconditional_stop, stop);
                }
    ck("idle null", lp_mcp_idle_step(1, 0, 0, 0, 0, nullptr),
       LP_INVALID_ARGUMENT);
    /* Android test vectors verbatim: disconnected
     * 10min keep, activity refresh, +15min stop;
     * connected 30min keep, 60min stop */
    {
        LpMcpIdleStep s{};
        lp_mcp_idle_step(1, 10000 + 600000, 10000, 0, 0, &s);
        ck("vec disc 10m keep", s.stop, 0);
        lp_mcp_idle_step(1, 610000 + 900000, 610000, 0, 0, &s);
        ck("vec disc 15m stop", s.stop, 1);
        lp_mcp_idle_step(1, 10000 + 1800000, 10000, 1, 0, &s);
        ck("vec conn 30m keep", s.stop, 0);
        lp_mcp_idle_step(1, 10000 + 3600000, 10000, 1, 0, &s);
        ck("vec conn 60m stop", s.stop, 1);
    }
    /* activity refresh events */
    for (int e = 0; e < 6; e++) {
        int32_t r = -1;
        ck("activity rc", lp_mcp_activity_step(e, &r), LP_OK);
        ck("activity refresh", r, e <= 2 ? 1 : 0);
    }
    int32_t rv = 0;
    ck("activity neg", lp_mcp_activity_step(-1, &rv),
       LP_INVALID_ARGUMENT);
    ck("activity over", lp_mcp_activity_step(6, &rv),
       LP_INVALID_ARGUMENT);
    ck("activity null", lp_mcp_activity_step(0, nullptr),
       LP_INVALID_ARGUMENT);
    /* watchdog executor shape */
    for (int e = 0; e < 3; e++) {
        LpMcpWatchdogStep s{};
        ck("watchdog rc", lp_mcp_watchdog_step(e, &s), LP_OK);
        ck("watchdog daemon", s.daemon, e == 0 ? 1 : 0);
        ck("watchdog single", s.single_thread, e == 0 ? 1 : 0);
        ck("watchdog initial", s.initial_delay_ms,
           e == 0 ? 60000 : 0);
        ck("watchdog period", s.period_ms, e == 0 ? 60000 : 0);
        ck("watchdog fixed-delay", s.fixed_delay, e == 0 ? 1 : 0);
        ck("watchdog cancel(false)", s.cancel_may_interrupt, 0);
        ck("watchdog no shutdownNow", s.shutdown_now, 0);
        ck("watchdog swallows", s.swallow_exception, 1);
    }
    LpMcpWatchdogStep ws{};
    ck("watchdog neg", lp_mcp_watchdog_step(-1, &ws),
       LP_INVALID_ARGUMENT);
    ck("watchdog over", lp_mcp_watchdog_step(3, &ws),
       LP_INVALID_ARGUMENT);
    ck("watchdog null", lp_mcp_watchdog_step(0, nullptr),
       LP_INVALID_ARGUMENT);
    /* connected probe wiring */
    for (int w = 0; w < 2; w++)
        for (int c = 0; c < 2; c++) {
            int32_t o = -1;
            ck("connected rc",
               lp_mcp_connected_step(w, c, &o), LP_OK);
            ck("connected value", o, (w && c) ? 1 : 0);
        }
    ck("connected null", lp_mcp_connected_step(1, 1, nullptr),
       LP_INVALID_ARGUMENT);
    /* suppressLogoutReply test fixture */
    for (int sup = 0; sup < 2; sup++) {
        int32_t o = -1;
        ck("logout rc", lp_mcp_logout_reply_step(sup, &o), LP_OK);
        ck("logout reply sent", o, sup ? 0 : 1);
    }
    ck("logout null", lp_mcp_logout_reply_step(0, nullptr),
       LP_INVALID_ARGUMENT);
    /* constants */
    static const long long kC[7] = {900000, 3600000, 60000,
        3, 1, 0, 2};
    for (int i = 0; i < 7; i++) {
        int64_t v = -1;
        ck("constant rc", lp_mcp_bridge_constant(i, &v), LP_OK);
        ck("constant value", v, kC[i]);
    }
    int64_t cv = 0;
    ck("constant neg", lp_mcp_bridge_constant(-1, &cv),
       LP_INVALID_ARGUMENT);
    ck("constant over", lp_mcp_bridge_constant(7, &cv),
       LP_INVALID_ARGUMENT);
    ck("constant null", lp_mcp_bridge_constant(0, nullptr),
       LP_INVALID_ARGUMENT);
    /* strings */
    static const char* kS[16] = {
        "McpBridgeService", "mcp_enabled", "mcp_lan_enabled",
        "mcp_scope", "mcp_public_url", "mcp_relay_url",
        "mcp_port",
        "app.linkpoint.viewer.action.MCP_KILL_SWITCH",
        "mcp_bridge", "dataSync",
        "linkpoint-mcp-idle-watchdog",
        "Viewer session is not initialized yet.",
        "Could not start MCP server",
        "Could not start MCP foreground service",
        "Kill Switch engaged \xe2\x80\x94 agent actions halted",
        "Notification",
    };
    for (int i = 0; i < 16; i++) {
        const char* t = nullptr;
        ck("string rc", lp_mcp_bridge_string(i, &t), LP_OK);
        cks("string value", t, kS[i]);
    }
    const char* tv = nullptr;
    ck("string neg", lp_mcp_bridge_string(-1, &tv),
       LP_INVALID_ARGUMENT);
    ck("string over", lp_mcp_bridge_string(16, &tv),
       LP_INVALID_ARGUMENT);
    ck("string null", lp_mcp_bridge_string(0, nullptr),
       LP_INVALID_ARGUMENT);
    std::printf("%s: %d checks, %d failures\n",
        failures ? "FAIL" : "PASS", checks, failures);
    return failures ? 1 : 0;
}
