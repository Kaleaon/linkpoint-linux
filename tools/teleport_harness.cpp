/*
 * teleport_harness — non-Qt check of the linkpoint-base C ABI
 * teleport-attempt epoch guard surface (design §5/§6, Android
 * sessions 236/237 — retryTeleport race hardening, landed
 * Linkpoint-Android remote main 37e6d3af; mirror cycle 15).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_teleport_* declaration in
 * include/linkpoint_base.h against the labelled stub and
 * reports what each returns, and checks the epoch-guard
 * RULE against an in-harness reference model that
 * reproduces the two new Android tests
 * (TeleportSessionLifecycleTest, now 5/5) vector-for-vector
 * plus the disconnected-retry determinism test:
 *   R-T1 staleAttemptFailureDoesNotClobberNewerSession
 *   R-T2 guardedFailureDoesNotResurrectClearedSession
 *   R-T3 retryTeleportOnDisconnectedSessionFailsSynchronously
 * The reference model is NOT the base: it is the guard rule
 * transcribed from ViewerSession.kt (failTeleportSession /
 * retryTeleport / teleport) into plain C++ so the rule can
 * be checked here before any .so exists. The stub carries
 * no session state, so every stateful call fails honestly
 * as base_not_linked; the real-.so leg (same vectors
 * against the live session) is a named pending check, not
 * claimed here.
 *
 * Against the real linkpoint-base.so (once the base
 * exports the ABI) the same binary shape exercises the
 * real surface; run it then after a login against the
 * local OpenSim (http://127.0.0.1:9000/):
 *   - start a teleport to a region, retry while a lookup
 *     is in flight, and confirm the stale failure is a
 *     no-op on the newer session (R-T1 live);
 *   - cancel a session, then deliver the late guarded
 *     failure and confirm the session stays cleared
 *     (R-T2 live);
 *   - disconnect, call lp_teleport_retry, and confirm the
 *     session is observably FAILED with error
 *     "Not connected to Second Life" and does not move
 *     afterwards (R-T3 live);
 *   - confirm the grid-visible traffic is unchanged
 *     (MapNameRequest, then TeleportLocationRequest with
 *     the region handle) — the guard is session-state
 *     determinism only.
 *
 * Traps this harness pins (do not "fix" them): the epoch
 * counter is base-internal and monotonic — never reset it,
 * never reuse an id, never mint one shell-side (a minted
 * id advances the counter; lp_teleport_next_attempt_id is
 * a diagnostic, not a peek); a guarded failure on a stale
 * id is a silent no-op by design, not an error; the
 * disconnected retry path launches NO coroutine, so a
 * caller must not wait for async work that will never
 * come; teleport() failing under its own attempt id means
 * the retry catch is pre-start-only; the unguarded path
 * keeps its legacy fabricate-on-null behaviour for message
 * handlers and timeouts — do not "fix" that either.
 */
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

/* ---- Reference model: the guard rule, transcribed ---------- */
/* Mirrors ViewerSession.kt (session 236) in plain C++:
 *   - counter: AtomicLong, starts at 0, ++ per attempt.
 *   - start(destination): stamps the state with the next id,
 *     phase INITIATING.
 *   - fail(reason, attemptId): guarded (id >= 0) applies only
 *     while the current state's id still matches; on a null
 *     session it returns early (no resurrection). Unguarded
 *     (id == LP_TELEPORT_ATTEMPT_UNGUARDED) applies always and
 *     fabricates a FAILED state when no session exists.
 *   - cancel(): clears the session.
 *   - retry(connected): disconnected fails synchronously with
 *     "Not connected to Second Life" and launches nothing;
 *     connected starts a new attempt (fresh id). No async work
 *     is modelled — that is the point of R-T3: the state after
 *     the call returns is the state, full stop.
 * The model has no network, no grid, no coroutines; it proves
 * the RULE, not the base. */
enum class RefPhase { kInitiating, kFailed };

struct RefSession {
    bool present = false;
    char destination[256] = {};
    RefPhase phase = RefPhase::kInitiating;
    char error[256] = {};
    int64_t attempt_id = 0;
};

struct RefTeleport {
    int64_t counter = 0;
    RefSession session;

    int64_t next_id() { return ++counter; }

    void start(const char* destination) {
        session.present = true;
        std::strncpy(session.destination, destination,
                     sizeof(session.destination) - 1);
        session.destination[sizeof(session.destination) - 1] = '\0';
        session.phase = RefPhase::kInitiating;
        session.error[0] = '\0';
        session.attempt_id = next_id();
    }

    void fail(const char* reason, int64_t attempt_id) {
        if (attempt_id != LP_TELEPORT_ATTEMPT_UNGUARDED) {
            if (!session.present) return;
            if (session.attempt_id != attempt_id) return;
        }
        if (!session.present) {
            session.present = true;
            std::strncpy(session.destination, "Destination",
                         sizeof(session.destination) - 1);
            session.attempt_id = next_id();
        }
        session.phase = RefPhase::kFailed;
        std::strncpy(session.error, reason,
                     sizeof(session.error) - 1);
        session.error[sizeof(session.error) - 1] = '\0';
    }

    void cancel() { session.present = false; }

    void retry(bool connected) {
        if (!session.present) return;
        if (!connected) {
            /* Synchronous disconnected fail: no coroutine,
             * no async work — the post-call state is final. */
            fail("Not connected to Second Life",
                 LP_TELEPORT_ATTEMPT_UNGUARDED);
            return;
        }
        char dest[256] = {};
        std::strncpy(dest, session.destination, sizeof(dest) - 1);
        start(dest);
    }
};

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());
    std::printf("LP_TELEPORT_ATTEMPT_UNGUARDED: %lld (expect -1)\n",
                static_cast<long long>(LP_TELEPORT_ATTEMPT_UNGUARDED));

    /* ---- Constants ------------------------------------------- */
    check("LP_TELEPORT_ATTEMPT_UNGUARDED is -1",
          LP_TELEPORT_ATTEMPT_UNGUARDED == -1);
    check("phase enum order matches TeleportPhase",
          LP_TELEPORT_INITIATING == 0 &&
              LP_TELEPORT_CONTACTING == 1 &&
              LP_TELEPORT_PREPARING == 2 &&
              LP_TELEPORT_ARRIVING == 3 &&
              LP_TELEPORT_COMPLETED == 4 &&
              LP_TELEPORT_FAILED == 5 &&
              LP_TELEPORT_CANCELLED == 6);

    /* ---- Stub behaviour: every call fails honestly ------------ */
    int64_t next = lp_teleport_next_attempt_id();
    std::printf("lp_teleport_next_attempt_id: %lld (expect -1, "
                "base_not_linked)\n",
                static_cast<long long>(next));
    check("next_attempt_id is -1 vs stub", next == -1);

    LpTeleportSessionState state = {};
    int rc = lp_teleport_session(&state);
    std::printf("lp_teleport_session: rc=%d (expect non-zero)\n", rc);
    check("teleport_session fails honestly vs stub", rc != 0);
    rc = lp_teleport_session(nullptr);
    check("teleport_session(NULL) fails without crashing", rc != 0);

    int64_t cur = lp_teleport_attempt_id();
    std::printf("lp_teleport_attempt_id: %lld (expect -1)\n",
                static_cast<long long>(cur));
    check("teleport_attempt_id is -1 vs stub (no session)", cur == -1);

    rc = lp_teleport_fail_session("stale lookup failed", 1);
    std::printf("lp_teleport_fail_session(guarded): rc=%d "
                "(expect non-zero)\n",
                rc);
    check("fail_session (guarded) fails honestly vs stub", rc != 0);
    rc = lp_teleport_fail_session(
        "message handler failure", LP_TELEPORT_ATTEMPT_UNGUARDED);
    check("fail_session (unguarded) fails honestly vs stub", rc != 0);
    rc = lp_teleport_fail_session(nullptr, 1);
    check("fail_session (NULL reason) fails without crashing",
          rc != 0);

    rc = lp_teleport_retry();
    std::printf("lp_teleport_retry: rc=%d (expect non-zero)\n", rc);
    check("teleport_retry fails honestly vs stub", rc != 0);
    cur = lp_teleport_attempt_id();
    check("no session appears after a stub retry", cur == -1);

    rc = lp_teleport("Pailistia", 128.0f, 128.0f, 30.0f);
    std::printf("lp_teleport(\"Pailistia\"): rc=%d (expect non-zero, "
                "no request sent)\n",
                rc);
    check("teleport fails honestly vs stub", rc != 0);
    rc = lp_teleport(nullptr, 128.0f, 128.0f, 30.0f);
    check("teleport(NULL) fails without crashing", rc != 0);
    rc = lp_teleport("", 128.0f, 128.0f, 30.0f);
    check("teleport(\"\") fails without crashing", rc != 0);

    /* ---- R-T1: stale failure must not clobber a newer -------- */
    /* TeleportSessionLifecycleTest.staleAttemptFailureDoesNot-
     * ClobberNewerSession, reproduced vector-for-vector. */
    {
        RefTeleport t;
        t.start("First Target");
        int64_t first = t.session.attempt_id;
        t.start("Second Target");
        int64_t second = t.session.attempt_id;
        check("R-T1: second attempt id is greater than the first",
              second > first);
        t.fail("stale lookup failed", first);
        check("R-T1: stale failure is a no-op (still Second Target)",
              t.session.present &&
                  std::strcmp(t.session.destination,
                              "Second Target") == 0);
        check("R-T1: session still INITIATING after stale failure",
              t.session.phase == RefPhase::kInitiating);
        check("R-T1: no error set by the stale failure",
              t.session.error[0] == '\0');
        t.fail("current lookup failed", second);
        check("R-T1: current failure lands (still Second Target)",
              t.session.present &&
                  std::strcmp(t.session.destination,
                              "Second Target") == 0);
        check("R-T1: session FAILED after the current failure",
              t.session.phase == RefPhase::kFailed);
        check("R-T1: current error text kept",
              std::strcmp(t.session.error, "current lookup failed") ==
                  0);
    }

    /* ---- R-T2: guarded failure must not resurrect a ---------- */
    /* TeleportSessionLifecycleTest.guardedFailureDoesNot-
     * ResurrectClearedSession, reproduced vector-for-vector. */
    {
        RefTeleport t;
        t.start("Gone Target");
        int64_t started = t.session.attempt_id;
        t.cancel();
        check("R-T2: session cleared after cancel",
              !t.session.present);
        t.fail("late lookup failure", started);
        check("R-T2: guarded failure does not resurrect the "
              "cleared session",
              !t.session.present);
        /* The unguarded path keeps its legacy fabricate-on-null
         * behaviour for message handlers — pinned, not fixed. */
        t.fail("message handler failure",
               LP_TELEPORT_ATTEMPT_UNGUARDED);
        check("R-T2: unguarded failure still fabricates a FAILED "
              "state (legacy)",
              t.session.present &&
                  t.session.phase == RefPhase::kFailed);
    }

    /* ---- R-T3: disconnected retry fails synchronously -------- */
    /* TeleportSessionLifecycleTest.retryTeleportOnDisconnected-
     * SessionFailsSynchronously, reproduced vector-for-vector. */
    {
        RefTeleport t;
        t.start("Retry Target");
        t.fail("Connection lost", LP_TELEPORT_ATTEMPT_UNGUARDED);
        check("R-T3: session FAILED before the retry",
              t.session.phase == RefPhase::kFailed);
        t.retry(false); /* disconnected */
        check("R-T3: session still present after the retry",
              t.session.present);
        check("R-T3: destination kept across the retry",
              std::strcmp(t.session.destination, "Retry Target") ==
                  0);
        check("R-T3: session FAILED after the retry",
              t.session.phase == RefPhase::kFailed);
        check("R-T3: error is \"Not connected to Second Life\"",
              std::strcmp(t.session.error,
                          "Not connected to Second Life") == 0);
        /* No async work was launched: the state must not move
         * after the call returns (second observation). */
        RefSession later = t.session;
        check("R-T3: state does not move after the call returns",
              later.present && later.phase == RefPhase::kFailed &&
                  std::strcmp(later.error,
                              "Not connected to Second Life") == 0);
    }

    /* ---- R-T4: unguarded fail still lands on the current ----- */
    /* Message handlers and timeouts keep the legacy path. */
    {
        RefTeleport t;
        t.start("Live Target");
        t.fail("TeleportFailed message",
               LP_TELEPORT_ATTEMPT_UNGUARDED);
        check("R-T4: unguarded failure lands on the current session",
              t.session.present &&
                  t.session.phase == RefPhase::kFailed &&
                  std::strcmp(t.session.error,
                              "TeleportFailed message") == 0);
    }

    /* ---- R-T5: attempt ids are strictly monotonic ------------- */
    {
        RefTeleport t;
        t.start("A");
        int64_t a = t.session.attempt_id;
        t.start("B");
        int64_t b = t.session.attempt_id;
        t.start("C");
        int64_t c = t.session.attempt_id;
        check("R-T5: attempt ids strictly increase (1 < 2 < 3)",
              a == 1 && b == 2 && c == 3);
    }

    std::printf("Teleport epoch guard surface: base_not_linked "
                "(stub) — guard rule proven against the reference "
                "model, no live teleport claimed\n");
    std::printf("  (R-T1/R-T2/R-T3 live legs + the grid-visible "
                "traffic check are real-.so checks, recorded in "
                "the header comment above; the stub has no session "
                "to run them on)\n");
    if (failures != 0) {
        std::printf("teleport_harness: %d check(s) FAILED\n", failures);
        return 1;
    }
    std::printf("teleport_harness: all stub checks passed\n");
    return 0;
}
