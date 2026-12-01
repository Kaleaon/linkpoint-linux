/*
 * teleport_ui_harness — non-Qt check of the linkpoint-base C ABI
 * teleport-overlay surface (design §5/§6, the shell UI layer on
 * top of the cycle-15 retryTeleport epoch-guard pieces; mirror
 * cycle 17).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_teleport_overlay_* declaration in
 * include/linkpoint_base.h against the labelled stub and
 * reports what each returns, and checks the overlay RULES
 * against an in-harness reference model that reproduces the
 * cycle-15 guard rule plus the overlay derivation:
 *   U-T1 in-flight attempt shows, Retry disabled
 *   U-T2 failed attempt shows the error and enables Retry;
 *        a connected retry starts a fresh attempt and
 *        disables Retry again
 *   U-T3 stale-attempt lookup failure is a no-op in the
 *        overlay; current-attempt lookup failure lands
 *   U-T4 disconnected retry stays FAILED with "Not
 *        connected to Second Life" and Retry stays enabled
 *   U-T5 dismiss hides the overlay and never touches the
 *        session (dismiss is NOT cancel)
 *   U-T6 teardown read is honest (no session after the
 *        trunk's literal delay(500) clear) and the
 *        FAILED / CANCELLED auto-clear decision is OPEN
 *   U-T7 display formatting from a canned payload
 *   U-T8 home-branch Retry is gated to FAILED too (the
 *        Android-found always-rendered retry/home control)
 * The reference model is NOT the base: it is the guard rule
 * transcribed from ViewerSession.kt (failTeleportSession /
 * retryTeleport / teleport) plus the overlay derivation from
 * the cycle-17 header comment, in plain C++ so the rules can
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
 *   - start a teleport, read lp_teleport_overlay_state
 *     mid-flight and confirm Retry is disabled (U-T1 live);
 *   - fail the attempt, confirm the error shows and Retry
 *     enables, press it connected and confirm a fresh
 *     attempt starts with Retry disabled again (U-T2 live);
 *   - start a second attempt while a lookup is in flight
 *     and confirm the stale lookup failure changes
 *     nothing in the overlay (U-T3 live);
 *   - disconnect, press Retry and confirm the session
 *     stays FAILED with "Not connected to Second Life"
 *     and Retry stays enabled (U-T4 live);
 *   - dismiss the overlay (Esc) mid-flight and confirm
 *     the session is untouched, then re-show it and
 *     confirm the same live state (U-T5 live);
 *   - start a home teleport and confirm Retry stays
 *     disabled until that session FAILS (U-T8 live).
 *
 * Traps this harness pins (do not "fix" them): Retry is
 * FAILED-only — never offer it during INITIATING (the
 * cycle-15 doc's looser wording is superseded), and the
 * home branch rides the same gate (the Android-found
 * always-rendered retry/home control is the gap this
 * closes); a stale-attempt lookup failure changes
 * NOTHING in the overlay (not even the error line);
 * dismiss never cancels, never clears, never fails, and
 * is never persisted; the attempt id is a diagnostic,
 * never shown to the user as a number; the overlay never
 * recomputes session state — display only; COMPLETED
 * clears after the trunk's literal delay(500)
 * (ViewerSession.kt:371-376) — settled, never presented
 * as undecided, and the OPEN decision is only whether
 * FAILED / CANCELLED also auto-clear and at what value;
 * there is no LOOKING_UP / REQUESTED / IN_PROGRESS phase
 * in the trunk enum (Models.kt:105-113) — the map-name
 * lookup runs inside teleport() while phase is INITIATING;
 * landmark retry does not exist yet (no session-level
 * landmark verb in the trunk) — never fake it.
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

/* Phase label, as the JSON snapshot contract names it
 * (LpTeleportPhase name without its prefix). */
static const char* phase_name(LpTeleportPhase phase) {
    switch (phase) {
        case LP_TELEPORT_INITIATING: return "INITIATING";
        case LP_TELEPORT_CONTACTING: return "CONTACTING";
        case LP_TELEPORT_PREPARING: return "PREPARING";
        case LP_TELEPORT_ARRIVING: return "ARRIVING";
        case LP_TELEPORT_COMPLETED: return "COMPLETED";
        case LP_TELEPORT_FAILED: return "FAILED";
        case LP_TELEPORT_CANCELLED: return "CANCELLED";
        default: return "?";
    }
}

/* Display formatter — the card the Qt 6 widget renders from
 * an LpTeleportOverlayState (doc §4.2). The attempt id is
 * deliberately never rendered: it is a diagnostic, not a
 * user-facing number. */
static void format_overlay_card(const LpTeleportOverlayState* s,
                                char* out, size_t out_len) {
    if (s == nullptr || !s->active) {
        std::snprintf(out, out_len, "No teleport in progress");
        return;
    }
    std::snprintf(out, out_len, "%s | %s | %d%% | %s%s%s | Retry [%s]",
                  s->destination, phase_name(s->phase),
                  static_cast<int>(s->step_percent),
                  s->status_text,
                  s->error[0] != '\0' ? " | Error: " : "",
                  s->error,
                  s->retry_enabled ? "enabled" : "disabled");
}

/* ---- Reference model: guard rule + overlay derivation ------- */
/* Mirrors ViewerSession.kt (session 236) plus the cycle-17
 * overlay derivation, in plain C++:
 *   - counter: AtomicLong, starts at 0, ++ per attempt.
 *   - start(destination): stamps the state with the next id,
 *     phase INITIATING, step 0.
 *   - set_phase(p): a message-driven phase move (the trunk
 *     moves phase on TeleportStart / TeleportProgress).
 *   - fail(reason, attemptId): guarded (id >= 0) applies only
 *     while the current state's id still matches; on a null
 *     session it returns early (no resurrection). Unguarded
 *     (id == LP_TELEPORT_ATTEMPT_UNGUARDED) applies always and
 *     fabricates a FAILED state when no session exists.
 *   - cancel(): clears the session (teardown).
 *   - complete(): phase COMPLETED; clear(): the ~500 ms
 *     post-completion session clear.
 *   - retry(connected): no session is a no-op; disconnected
 *     fails synchronously with "Not connected to Second Life"
 *     and launches nothing; connected starts a new attempt
 *     (fresh id) on the same destination.
 *   - overlay_state(): the display derivation — active,
 *     phase, destination, step, status, error, attempt id,
 *     retry_enabled = present && phase == FAILED,
 *     dismissable = present.
 *   - dismiss() / show(): shell-side visibility only. The
 *     session is untouched by either; dismiss is never
 *     persisted (no persisted flag exists in the model).
 * The model has no network, no grid, no coroutines; it proves
 * the RULES, not the base. */
struct RefSession {
    bool present = false;
    char destination[256] = {};
    char region_name[256] = {};
    LpTeleportPhase phase = LP_TELEPORT_INITIATING;
    int step_percent = 0;
    char status_text[256] = {};
    char error[256] = {};
    int64_t attempt_id = 0;
};

struct RefTeleport {
    int64_t counter = 0;
    RefSession session;
    bool overlay_visible = false;

    int64_t next_id() { return ++counter; }

    void start(const char* destination) {
        session.present = true;
        std::strncpy(session.destination, destination,
                     sizeof(session.destination) - 1);
        session.destination[sizeof(session.destination) - 1] = '\0';
        std::strncpy(session.region_name, destination,
                     sizeof(session.region_name) - 1);
        session.region_name[sizeof(session.region_name) - 1] = '\0';
        session.phase = LP_TELEPORT_INITIATING;
        session.step_percent = 0;
        std::strncpy(session.status_text, "Teleporting",
                     sizeof(session.status_text) - 1);
        session.error[0] = '\0';
        session.attempt_id = next_id();
        overlay_visible = true; /* session start shows the overlay */
    }

    void set_phase(LpTeleportPhase phase, int step_percent) {
        if (!session.present) return;
        session.phase = phase;
        session.step_percent = step_percent;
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
        session.phase = LP_TELEPORT_FAILED;
        std::strncpy(session.error, reason,
                     sizeof(session.error) - 1);
        session.error[sizeof(session.error) - 1] = '\0';
    }

    void cancel() { session.present = false; }
    void complete() {
        if (!session.present) return;
        session.phase = LP_TELEPORT_COMPLETED;
        session.step_percent = 100;
    }
    void clear() { session.present = false; } /* ~500 ms clear */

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

    /* Overlay derivation: display only, never recomputed. */
    LpTeleportOverlayState overlay_state() const {
        LpTeleportOverlayState o = {};
        o.active = session.present ? 1 : 0;
        o.phase = session.phase;
        std::strncpy(o.destination, session.destination,
                     sizeof(o.destination) - 1);
        std::strncpy(o.region_name, session.region_name,
                     sizeof(o.region_name) - 1);
        o.step_percent = session.step_percent;
        std::strncpy(o.status_text, session.status_text,
                     sizeof(o.status_text) - 1);
        std::strncpy(o.error, session.error, sizeof(o.error) - 1);
        o.attempt_id = session.attempt_id;
        o.retry_enabled =
            (session.present && session.phase == LP_TELEPORT_FAILED)
                ? 1
                : 0;
        o.dismissable = session.present ? 1 : 0;
        return o;
    }

    int overlay_retry_enabled() const {
        if (!session.present) return 0;
        return session.phase == LP_TELEPORT_FAILED ? 1 : 0;
    }

    void dismiss() { overlay_visible = false; } /* hides only */
    void show() { overlay_visible = true; }     /* re-reads live */
};

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());
    std::printf("LP_TELEPORT_OVERLAY_AUTO_CLEAR_MS_OPEN: %d "
                "(expect 1 — the timeout is OPEN, no number)\n",
                LP_TELEPORT_OVERLAY_AUTO_CLEAR_MS_OPEN);

    /* ---- Constants ------------------------------------------- */
    check("LP_TELEPORT_OVERLAY_AUTO_CLEAR_MS_OPEN is 1 (OPEN seam)",
          LP_TELEPORT_OVERLAY_AUTO_CLEAR_MS_OPEN == 1);
    check("phase enum order matches TeleportPhase",
          LP_TELEPORT_INITIATING == 0 &&
              LP_TELEPORT_CONTACTING == 1 &&
              LP_TELEPORT_PREPARING == 2 &&
              LP_TELEPORT_ARRIVING == 3 &&
              LP_TELEPORT_COMPLETED == 4 &&
              LP_TELEPORT_FAILED == 5 &&
              LP_TELEPORT_CANCELLED == 6);

    /* ---- Stub behaviour: every call fails honestly ------------ */
    LpTeleportOverlayState state = {};
    int rc = lp_teleport_overlay_state(&state);
    std::printf("lp_teleport_overlay_state: rc=%d (expect non-zero)\n",
                rc);
    check("overlay_state fails honestly vs stub", rc != 0);
    rc = lp_teleport_overlay_state(nullptr);
    check("overlay_state(NULL) fails without crashing", rc != 0);

    int enabled = lp_teleport_overlay_retry_enabled();
    std::printf("lp_teleport_overlay_retry_enabled: %d (expect -1, "
                "base_not_linked)\n",
                enabled);
    check("retry_enabled is -1 vs stub (no base to ask)",
          enabled == -1);

    char json[1024] = {};
    rc = lp_teleport_overlay_json(json, sizeof(json));
    std::printf("lp_teleport_overlay_json: rc=%d (expect non-zero)\n",
                rc);
    check("overlay_json fails honestly vs stub", rc != 0);
    rc = lp_teleport_overlay_json(nullptr, 0);
    check("overlay_json(NULL, 0) fails without crashing", rc != 0);

    /* ---- U-T1: in-flight attempt shows, Retry disabled ------- */
    {
        RefTeleport t;
        t.start("Pailistia");
        LpTeleportOverlayState o = t.overlay_state();
        check("U-T1: overlay active while the attempt is in flight",
              o.active == 1);
        check("U-T1: phase INITIATING shown",
              o.phase == LP_TELEPORT_INITIATING);
        check("U-T1: destination shown",
              std::strcmp(o.destination, "Pailistia") == 0);
        check("U-T1: attempt id shown (diagnostic)",
              o.attempt_id == 1);
        check("U-T1: Retry DISABLED while the attempt is in flight",
              o.retry_enabled == 0 &&
                  t.overlay_retry_enabled() == 0);
        check("U-T1: overlay dismissable while a session exists",
              o.dismissable == 1);
        t.set_phase(LP_TELEPORT_ARRIVING, 80);
        o = t.overlay_state();
        check("U-T1: Retry still disabled at ARRIVING 80%",
              o.phase == LP_TELEPORT_ARRIVING &&
                  o.step_percent == 80 && o.retry_enabled == 0);
    }

    /* ---- U-T2: FAILED enables Retry; connected retry restarts - */
    {
        RefTeleport t;
        t.start("Pailistia");
        int64_t first = t.session.attempt_id;
        t.fail("Region not found", first);
        LpTeleportOverlayState o = t.overlay_state();
        check("U-T2: phase FAILED shown after the failure",
              o.phase == LP_TELEPORT_FAILED);
        check("U-T2: error text shown",
              std::strcmp(o.error, "Region not found") == 0);
        check("U-T2: Retry ENABLED on FAILED",
              o.retry_enabled == 1 &&
                  t.overlay_retry_enabled() == 1);
        t.retry(true); /* connected */
        o = t.overlay_state();
        check("U-T2: retry starts a fresh attempt (new id)",
              o.attempt_id > first);
        check("U-T2: fresh attempt is INITIATING",
              o.phase == LP_TELEPORT_INITIATING);
        check("U-T2: error cleared on the fresh attempt",
              o.error[0] == '\0');
        check("U-T2: destination kept across the retry",
              std::strcmp(o.destination, "Pailistia") == 0);
        check("U-T2: Retry disabled again on the fresh attempt",
              o.retry_enabled == 0);
    }

    /* ---- U-T3: stale lookup failure is a no-op in the overlay - */
    {
        RefTeleport t;
        t.start("First Target");
        int64_t first = t.session.attempt_id;
        t.start("Second Target");
        int64_t second = t.session.attempt_id;
        t.fail("lookup failed", first); /* stale attempt */
        LpTeleportOverlayState o = t.overlay_state();
        check("U-T3: stale lookup failure leaves the destination",
              std::strcmp(o.destination, "Second Target") == 0);
        check("U-T3: stale lookup failure leaves the phase",
              o.phase == LP_TELEPORT_INITIATING);
        check("U-T3: stale lookup failure sets NO error line",
              o.error[0] == '\0');
        check("U-T3: stale lookup failure leaves the attempt id",
              o.attempt_id == second);
        check("U-T3: stale lookup failure does not enable Retry",
              o.retry_enabled == 0);
        t.fail("lookup failed", second); /* current attempt */
        o = t.overlay_state();
        check("U-T3: current lookup failure lands (FAILED)",
              o.phase == LP_TELEPORT_FAILED);
        check("U-T3: current lookup failure shows its error",
              std::strcmp(o.error, "lookup failed") == 0);
        check("U-T3: current lookup failure enables Retry",
              o.retry_enabled == 1);
    }

    /* ---- U-T4: disconnected retry stays FAILED, Retry on ------ */
    {
        RefTeleport t;
        t.start("Retry Target");
        t.fail("Connection lost", LP_TELEPORT_ATTEMPT_UNGUARDED);
        check("U-T4: session FAILED before the retry",
              t.overlay_state().phase == LP_TELEPORT_FAILED);
        t.retry(false); /* disconnected */
        LpTeleportOverlayState o = t.overlay_state();
        check("U-T4: session still present after the retry",
              o.active == 1);
        check("U-T4: destination kept across the retry",
              std::strcmp(o.destination, "Retry Target") == 0);
        check("U-T4: session FAILED after the retry",
              o.phase == LP_TELEPORT_FAILED);
        check("U-T4: error is \"Not connected to Second Life\"",
              std::strcmp(o.error, "Not connected to Second Life") ==
                  0);
        check("U-T4: Retry STAYS enabled (pressing again "
              "re-applies the sync fail, it must not spin)",
              o.retry_enabled == 1 &&
                  t.overlay_retry_enabled() == 1);
        /* No async work was launched: the state must not move
         * after the call returns (second observation). */
        LpTeleportOverlayState later = t.overlay_state();
        check("U-T4: state does not move after the call returns",
              later.active == 1 &&
                  later.phase == LP_TELEPORT_FAILED &&
                  std::strcmp(later.error,
                              "Not connected to Second Life") == 0 &&
                  later.retry_enabled == 1);
    }

    /* ---- U-T5: dismiss hides the overlay, never the session --- */
    {
        RefTeleport t;
        t.start("Pailistia");
        t.set_phase(LP_TELEPORT_PREPARING, 45);
        check("U-T5: overlay visible while the session is live",
              t.overlay_visible);
        t.dismiss(); /* Esc / close control */
        check("U-T5: dismiss hides the overlay",
              !t.overlay_visible);
        check("U-T5: dismiss does NOT cancel the session",
              t.session.present);
        check("U-T5: dismiss does NOT fail the session",
              t.session.phase == LP_TELEPORT_PREPARING);
        check("U-T5: dismiss does NOT clear the attempt",
              t.session.attempt_id == 1);
        t.show(); /* re-show while the session is active */
        LpTeleportOverlayState o = t.overlay_state();
        check("U-T5: re-show re-reads the live state",
              t.overlay_visible && o.active == 1 &&
                  std::strcmp(o.destination, "Pailistia") == 0 &&
                  o.phase == LP_TELEPORT_PREPARING &&
                  o.step_percent == 45 && o.attempt_id == 1);
        /* Dismiss on a FAILED session: Retry stays available
         * when the overlay comes back. */
        t.fail("Region not found", t.session.attempt_id);
        t.dismiss();
        t.show();
        o = t.overlay_state();
        check("U-T5: dismissed FAILED session still offers Retry "
              "on re-show",
              o.phase == LP_TELEPORT_FAILED && o.retry_enabled == 1);
    }

    /* ---- U-T6: teardown read is honest; FAILED/CANCELLED ----- */
    /* auto-clear is OPEN (COMPLETED's delay(500) is settled). */
    {
        RefTeleport t;
        t.start("Pailistia");
        t.complete();
        LpTeleportOverlayState o = t.overlay_state();
        check("U-T6: COMPLETED shown at 100%",
              o.phase == LP_TELEPORT_COMPLETED &&
                  o.step_percent == 100);
        check("U-T6: Retry disabled on COMPLETED",
              o.retry_enabled == 0);
        t.clear(); /* the trunk's literal delay(500) clear */
        o = t.overlay_state();
        check("U-T6: no session after the clear (overlay closes "
              "/ shows \"No teleport in progress\")",
              o.active == 0 && o.retry_enabled == 0 &&
                  o.dismissable == 0);
        /* The COMPLETED 500 ms is SETTLED trunk behaviour
         * (ViewerSession.kt:371-376, unnamed literal) — never
         * presented as undecided. OPEN is only whether FAILED /
         * CANCELLED sessions also auto-clear and at what value
         * (plus the overlay's own hide timer): only the named
         * constant exists, no numeric timeout, no auto-clear
         * symbol — the overlay re-reads, it does not time. */
        check("U-T6: FAILED/CANCELLED auto-clear is OPEN "
              "(constant == 1, no number)",
              LP_TELEPORT_OVERLAY_AUTO_CLEAR_MS_OPEN == 1);
    }

    /* ---- U-T7: display formatting from a canned payload ------- */
    {
        /* Canned lp_teleport_overlay_json payload (the shape
         * the widget parses; the stub has no session to fill). */
        const char* canned =
            "{\"active\":true,\"phase\":\"FAILED\","
            "\"destination\":\"Pailistia\","
            "\"region_name\":\"Pailistia\",\"step_percent\":0,"
            "\"status_text\":\"Teleporting\","
            "\"error\":\"Region not found\",\"attempt_id\":7,"
            "\"retry_enabled\":true,\"dismissable\":true}";
        check("U-T7: payload carries the phase",
              std::strstr(canned, "\"phase\":\"FAILED\"") != nullptr);
        check("U-T7: payload carries the destination",
              std::strstr(canned, "\"destination\":\"Pailistia\"") !=
                  nullptr);
        check("U-T7: payload carries the error",
              std::strstr(canned, "\"error\":\"Region not found\"") !=
                  nullptr);
        check("U-T7: payload carries retry_enabled",
              std::strstr(canned, "\"retry_enabled\":true") !=
                  nullptr);
        check("U-T7: payload carries dismissable",
              std::strstr(canned, "\"dismissable\":true") != nullptr);
        /* The rendered card: destination, phase, error and the
         * Retry state — but never the attempt id as a number. */
        LpTeleportOverlayState s = {};
        s.active = 1;
        s.phase = LP_TELEPORT_FAILED;
        std::strncpy(s.destination, "Pailistia",
                     sizeof(s.destination) - 1);
        std::strncpy(s.status_text, "Teleporting",
                     sizeof(s.status_text) - 1);
        std::strncpy(s.error, "Region not found",
                     sizeof(s.error) - 1);
        s.attempt_id = 7;
        s.retry_enabled = 1;
        s.dismissable = 1;
        char card[1024] = {};
        format_overlay_card(&s, card, sizeof(card));
        std::printf("  card: %s\n", card);
        check("U-T7: card shows the destination",
              std::strstr(card, "Pailistia") != nullptr);
        check("U-T7: card shows the phase",
              std::strstr(card, "FAILED") != nullptr);
        check("U-T7: card shows the error",
              std::strstr(card, "Region not found") != nullptr);
        check("U-T7: card shows Retry enabled",
              std::strstr(card, "Retry [enabled]") != nullptr);
        check("U-T7: card never shows the attempt id (7)",
              std::strstr(card, "7") == nullptr);
        char empty[256] = {};
        format_overlay_card(nullptr, empty, sizeof(empty));
        check("U-T7: no session renders \"No teleport in progress\"",
              std::strcmp(empty, "No teleport in progress") == 0);
    }

    /* ---- U-T8: home-branch Retry is gated to FAILED too ------ */
    /* Android cycle 17 found the retry/home control rendering
     * always, including mid-flight — a real hardening gap.
     * The gate is phase-based, so the home branch rides the
     * same FAILED-only rule: the model starts a home session
     * (destination "Home") and the overlay must not offer
     * Retry until that session FAILS. */
    {
        RefTeleport t;
        t.start("Home");
        LpTeleportOverlayState o = t.overlay_state();
        check("U-T8: home attempt in flight shows, Retry disabled",
              o.active == 1 &&
                  o.phase == LP_TELEPORT_INITIATING &&
                  std::strcmp(o.destination, "Home") == 0 &&
                  o.retry_enabled == 0);
        t.set_phase(LP_TELEPORT_CONTACTING, 30);
        o = t.overlay_state();
        check("U-T8: home attempt still in flight (CONTACTING) — "
              "Retry still disabled",
              o.phase == LP_TELEPORT_CONTACTING &&
                  o.retry_enabled == 0);
        t.fail("Home teleport failed", t.session.attempt_id);
        o = t.overlay_state();
        check("U-T8: FAILED home session enables Retry",
              o.phase == LP_TELEPORT_FAILED && o.retry_enabled == 1);
        t.retry(true); /* connected: home branch re-issued */
        o = t.overlay_state();
        check("U-T8: home retry starts a fresh attempt, Retry "
              "disabled again",
              o.phase == LP_TELEPORT_INITIATING &&
                  o.attempt_id == 2 && o.retry_enabled == 0);
    }

    std::printf("Teleport overlay surface: base_not_linked "
                "(stub) — overlay rules proven against the "
                "reference model, no live teleport claimed\n");
    std::printf("  (U-T1..U-T8 live legs are real-.so checks, "
                "recorded in the header comment above; the stub "
                "has no session to run them on)\n");
    if (failures != 0) {
        std::printf("teleport_ui_harness: %d check(s) FAILED\n",
                    failures);
        return 1;
    }
    std::printf("teleport_ui_harness: all stub checks passed\n");
    return 0;
}
