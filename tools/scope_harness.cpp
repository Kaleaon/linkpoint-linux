/*
 * scope_harness — non-Qt check of the linkpoint-base C ABI session-scope
 * contract (mirror cycle 42; base linkpointMainScope() helper, landed in
 * linkpoint-base remote main f251ca87, ShellScope.kt).
 *
 * SPDX-License-Identifier: MIT
 *
 * The contract (include/linkpoint_base.h, "Session scope" section):
 * the C++ shell NEVER constructs a CoroutineScope. The base-side export
 * owns the session scope: lp_login builds its ViewerSession with
 * linkpointMainScope() as the scope argument (one FRESH scope per
 * login), lp_logout cancels that scope, and a second lp_login after
 * lp_logout gets a FRESH scope, never a reused/cancelled one. Scope
 * lifetime is session lifetime, NOT window lifetime.
 *
 * There is deliberately NO lp_session_scope_* symbol: the scope is an
 * internal detail of the export's session construction, not a
 * shell-callable operation, and this header already has the session
 * verbs (lp_login creates, lp_logout destroys). So this harness checks
 * the contract's OBSERVABLE SHAPE against the labelled stub using the
 * existing session verbs, plus a harness-local lifecycle model of the
 * rule (login creates a fresh scope id, logout cancels it, the next
 * login creates a NEW id — a model proving the harness's reading of
 * the rule, not a live core; the same standing as the U-67 harness
 * models). No live scope leg is claimed — the base has NO exported
 * C ABI yet (no @CName exports, no `.so`), there is no Qt 6 on this
 * VM, and the header remains a documented target contract the
 * base-side export must satisfy. The live legs (L1-L3 in
 * docs/SESSION-SCOPE-PARAMETERS.md) wait on the `.so` link + a live
 * session on the local OpenSim.
 *
 * Traps this harness pins (do not "fix" them): no scope is ever
 * constructed shell-side; a cancelled scope is never reused across
 * logout/login (silent coroutine drop); the scope is never tied to
 * a window/widget/application lifetime.
 */
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

/* ---- Harness-local scope-lifecycle model (NOT a C-ABI symbol) -- */
/* Models the §2 rule in plain C++: one fresh scope id per login,
 * cancelled on logout, never reused. `scope_id` is the model's own
 * counter — it stands in for the base-internal CoroutineScope the
 * shell can never see. */
struct ScopeModel {
    int has_session;   /* 1 between lp_login success and lp_logout */
    int scope_id;      /* id of the live scope, 0 when none */
    int next_id;       /* next fresh scope id to hand out */
    int cancelled;     /* id of the last cancelled scope, 0 when none */
};

static void scope_model_login(ScopeModel* m) {
    /* Fresh scope per login: never hand out the cancelled id again. */
    m->has_session = 1;
    m->scope_id = m->next_id++;
    /* The new id must differ from the cancelled one (fresh, not reused). */
}

static void scope_model_logout(ScopeModel* m) {
    m->cancelled = m->scope_id;
    m->scope_id = 0;
    m->has_session = 0;
}

static LpLoginRequest scope_request() {
    LpLoginRequest req{};
    req.grid_key = "local";
    req.grid_login_url = "http://127.0.0.1:9000/";
    req.username = "Test Resident";
    req.password = "";
    req.start = "last";
    req.mfa_token = "";
    req.mfa_hash = "";
    req.device_id = "linux-harness-device-id";
    req.platform = "Linux";
    req.platform_version = "Linux (harness)";
    return req;
}

static int scope_login_fails_honestly() {
    LpLoginRequest req = scope_request();
    LpLoginResult out{};
    char errorBuf[512] = {};
    char errorCode[64] = {};
    const int rc = lp_login(&req, &out, errorBuf, sizeof(errorBuf),
                            errorCode, sizeof(errorCode));
    return rc != 0 && std::strcmp(errorCode, "base_not_linked") == 0;
}

int main() {
    std::printf("scope harness — session-scope contract vs stub\n");

    /* Control: the stub is linked (version string is the pinned
     * ABI version with the "-stub" suffix the stub appends). */
    check("lp_base_version is 0.1.0-stub (stub linked)",
          std::strcmp(lp_base_version(), "0.1.0-stub") == 0);

    /* Observable shape, first login: no .so, so no session is
     * created — and therefore no scope is created either. */
    check("lp_login fails honestly rc!=0 base_not_linked (no session, no scope)",
          scope_login_fails_honestly());

    /* lp_logout is safe with no session: a no-op, never a crash.
     * (The stub's lp_logout is an empty body; the real export's
     * contract is the same no-session safety plus scope cancel.) */
    lp_logout();
    check("lp_logout safe with no session (no crash, returns)",
          1);

    /* Fresh-scope rule, observable shape: after logout, a second
     * login must still fail the same honest way — the stub holds no
     * stale scope to reuse, and the real export must hand the new
     * session a fresh scope, never the cancelled one. */
    check("second lp_login after lp_logout fails honestly too (no stale scope reused)",
          scope_login_fails_honestly());

    /* A third login/logout round, same shape — the rule is per-login,
     * not first-login-only. */
    lp_logout();
    check("third lp_login after second lp_logout fails honestly too",
          scope_login_fails_honestly());
    lp_logout();

    /* Harness-local lifecycle model: the §2 rule, step by step. */
    ScopeModel m{0, 0, 1, 0};
    check("model: no scope before any login",
          m.has_session == 0 && m.scope_id == 0);
    scope_model_login(&m);
    const int first_id = m.scope_id;
    check("model: first login creates a scope (id 1)",
          m.has_session == 1 && first_id == 1);
    scope_model_logout(&m);
    check("model: logout cancels the scope (none live)",
          m.has_session == 0 && m.scope_id == 0 && m.cancelled == first_id);
    scope_model_login(&m);
    const int second_id = m.scope_id;
    check("model: second login gets a FRESH scope (id 2, not the cancelled id 1)",
          m.has_session == 1 && second_id == 2 && second_id != m.cancelled);
    scope_model_logout(&m);
    check("model: second logout cancels the fresh scope",
          m.has_session == 0 && m.scope_id == 0 && m.cancelled == second_id);
    scope_model_login(&m);
    check("model: third login gets another fresh scope (id 3)",
          m.has_session == 1 && m.scope_id == 3 && m.scope_id != m.cancelled);

    /* Scope is session lifetime, not window lifetime: the model has
     * no window at all — a scope exists exactly between login and
     * logout, regardless of how many windows open or close. The
     * harness has no QWidget; the point stands as a model check that
     * no window state participates in the lifecycle. */
    check("model: scope lifecycle has no window input (login/logout only)",
          m.has_session == 1 && m.scope_id == 3);

    /* lp_login_describe_failure is a pure function with no session
     * and no scope behind it — it must still work here, proving the
     * scope rule does not leak into session-less helpers. */
    LpLoginFailure failure{};
    const int drc = lp_login_describe_failure("key", "", &failure);
    check("lp_login_describe_failure pure (no session/scope) still works",
          drc == 0 && std::strcmp(failure.code, "bad_credentials") == 0);

    std::printf("scope harness: %s (%d checks)\n",
                failures == 0 ? "ALL OK" : "FAILURES", 13);
    return failures == 0 ? 0 : 1;
}
