/*
 * account_creation_harness — non-Qt check of the linkpoint-base
 * C ABI U-64 account-creation surface (design §14 U-64;
 * Windows session 175 shell spec
 * hidden_files/u64-account-creation-spec.md §§0–14, read in
 * full this cycle; design §14 U-64 lines ~3555–3623).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_join_* / lp_is_second_life_login_server
 * declaration in include/linkpoint_base.h against the
 * labelled stub and reports what each returns. The gate and
 * the scheme parser are PURE string functions (D-U64-L1), so
 * the stub computes them — the same standing as the camera
 * presets and the LOD resolver — and the spec's §12 vectors
 * T1–T16 (+ T13 gate hosts, T17 LINKS-row gating, T18
 * prefill discipline) are checked against them. A caller
 * that mistakes the stub's gate/parse answers for a live
 * join flow is still wrong about everything else: no web
 * frame exists, no modal opens, no prefill ever reaches a
 * login form through this surface, and no live join leg is
 * claimed — never attempt a live join against
 * join.secondlife.com (a real account creation is
 * JOE-GATED, spec §11.6).
 *
 * NO-LOG RULE (spec §4.3, load-bearing): the join handoff
 * carries the plaintext password in the URL. This harness
 * NEVER prints a password — password checks compare
 * strcmp() results only. The sentinel prefill below is
 * filled with a marker username and an EMPTY password, and
 * every rejected / ignored / non-intercepted parse must
 * leave it untouched.
 *
 * Against the real linkpoint-base.so (once the base exports
 * the ABI) the same binary shape exercises the real surface;
 * the live legs (spec §11.5–6, recorded in
 * docs/U64-ACCOUNT-CREATION-PARAMETERS.md §6) are:
 *   L1 modal leg (Joe's PC): CREATE ACCOUNT on Agni opens
 *     the modal on the real JoinURL page; closes via Esc /
 *     CLOSE / close; the row is absent on OSgrid / Kitely /
 *     custom; a join/… handoff prefills name + password and
 *     the password is absent from the log afterwards (grep
 *     the test password — it must not appear).
 *   L2 runtime-missing leg (T19): no Qt WebEngine on the
 *     machine -> the honest "needs a web engine" line +
 *     system-browser fallback, no crash, no blank modal.
 *   L3 offline leg (T20): JoinURL unreachable -> load
 *     failure + RETRY + CLOSE; RETRY reloads only the
 *     JoinURL.
 *   L4 live-grid gate (JOE-GATED): a real account creation
 *     on Agni is never attempted by an agent.
 *
 * Traps this harness pins (do not "fix" them): the gate
 * function is isSecondLifeLoginServer (K-U64-1 — the
 * survey's isLindenHost name is wrong); lp_grid_create_
 * account is the OFFLINE-grid feature, NOT the Linden web
 * join (K-U64-2 — no reuse, zero new C-ABI names for it);
 * the official floater has no close control but every
 * shell keeps Esc + a labelled CLOSE (K-U64-3); remember-
 * password has no M2 effect (K-U64-4); no canonical LCARS
 * code — the modal sits over LOGIN · 4010, no invented
 * code (K-U64-5); split-then-decode (T5/T6) — %2F cannot
 * smuggle a segment; the forgot-password URL is UNPINNED
 * (G-U64-1 — no symbol for it exists); the Registration
 * API is NOT the viewer path and must not be built
 * against; the join page owns its step order, the shell
 * must not assume one.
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

/* Sentinel prefill: marker username, EMPTY password (never a
 * real password anywhere in this file). A parse that must not
 * hand off must leave both fields byte-identical. */
static LpJoinPrefill sentinel_prefill() {
    LpJoinPrefill p{};
    std::strncpy(p.username, "<untouched>", sizeof(p.username) - 1);
    p.username[sizeof(p.username) - 1] = '\0';
    p.password[0] = '\0';
    return p;
}

static int prefill_is_sentinel(const LpJoinPrefill* p) {
    return std::strcmp(p->username, "<untouched>") == 0 &&
           p->password[0] == '\0';
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* ---- URL + modal constants ---------------------------------- */
    check("JoinURL is https://join.secondlife.com/",
          std::strcmp(LP_JOIN_URL, "https://join.secondlife.com/") == 0);
    check("ToS URL is https://lindenlab.com/tos",
          std::strcmp(LP_JOIN_TOS_URL, "https://lindenlab.com/tos") == 0);
    check("T&C URL is the lindenlab.com legal page",
          std::strcmp(LP_JOIN_TC_URL,
                      "https://lindenlab.com/legal/second-life-terms-and-conditions") == 0);
    check("Privacy URL is https://lindenlab.com/privacy",
          std::strcmp(LP_JOIN_PRIVACY_URL,
                      "https://lindenlab.com/privacy") == 0);
    check("bridge prefix is secondlife:///app/floaterjoin/",
          std::strcmp(LP_JOIN_BRIDGE_PREFIX,
                      "secondlife:///app/floaterjoin/") == 0);
    check("modal reference size is 1024x768 (floater_join.xml)",
          LP_JOIN_MODAL_WIDTH == 1024 && LP_JOIN_MODAL_HEIGHT == 768);
    check("modal dimming is 0.8 (official default)",
          LP_JOIN_MODAL_DIM_OPACITY == 0.8f);
    /* No forgot-password URL constant exists to check — G-U64-1:
     * the URL is unpinned, the button is spec-only. (Checked by
     * inspection: grep the header for "forgot" finds only this
     * comment and the NOT-DECLARED section.) */

    /* ---- Gate vectors (T13 + extras) ---------------------------- */
    /* Agni / Aditi are system grids; OSgrid / Kitely / custom
     * are not. Evil hosts and near-misses are false. */
    check("T13: login.agni.lindenlab.com is a system grid",
          lp_is_second_life_login_server(
              "https://login.agni.lindenlab.com/cgi-bin/login.cgi") == 1);
    check("T13: login.aditi.lindenlab.com is a system grid",
          lp_is_second_life_login_server(
              "https://login.aditi.lindenlab.com/cgi-bin/login.cgi") == 1);
    check("T13: login.osgrid.org is NOT a system grid",
          lp_is_second_life_login_server("http://login.osgrid.org/") == 0);
    check("T13: login.kitely.com is NOT a system grid",
          lp_is_second_life_login_server("http://login.kitely.com/") == 0);
    check("T13: lindenlab.com.evil.example is NOT a system grid",
          lp_is_second_life_login_server(
              "https://lindenlab.com.evil.example/") == 0);
    check("T13: notlindenlab.com is NOT a system grid",
          lp_is_second_life_login_server(
              "https://notlindenlab.com/") == 0);
    check("T13: custom grid login.example.com:8002 is NOT a system grid",
          lp_is_second_life_login_server(
              "http://login.example.com:8002/") == 0);
    check("gate: bare lindenlab.com host is a system grid",
          lp_is_second_life_login_server("https://lindenlab.com/") == 1);
    check("gate: bare secondlife.com host is a system grid",
          lp_is_second_life_login_server("https://secondlife.com/") == 1);
    check("gate: join.secondlife.com subdomain is a system grid",
          lp_is_second_life_login_server(
              "https://join.secondlife.com/") == 1);
    check("gate: host match is case-insensitive",
          lp_is_second_life_login_server(
              "https://LOGIN.AGNI.LINDENLAB.COM/cgi-bin/login.cgi") == 1);
    check("gate: port is stripped before the match",
          lp_is_second_life_login_server(
              "https://login.agni.lindenlab.com:12043/cgi-bin/login.cgi") == 1);
    check("gate: scheme-less login URL still gates on the host",
          lp_is_second_life_login_server(
              "login.agni.lindenlab.com/cgi-bin/login.cgi") == 1);
    check("gate: NULL login URL is NOT a system grid",
          lp_is_second_life_login_server(nullptr) == 0);
    check("gate: empty login URL is NOT a system grid",
          lp_is_second_life_login_server("") == 0);
    check("gate: local OpenSim http://127.0.0.1:9000/ is NOT a system grid",
          lp_is_second_life_login_server("http://127.0.0.1:9000/") == 0);
    check("gate: secondlife.com.evil.example is NOT a system grid",
          lp_is_second_life_login_server(
              "https://secondlife.com.evil.example/") == 0);

    /* ---- Scheme parser: the five actions (T1–T4) ---------------- */
    LpJoinPrefill prefill = sentinel_prefill();
    LpJoinAction action;
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/close", &prefill);
    check("T1: close parses to CLOSE", action == LP_JOIN_ACTION_CLOSE);
    check("T1: close leaves the prefill untouched",
          prefill_is_sentinel(&prefill));
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/tos", &prefill);
    check("T2: tos parses to TOS", action == LP_JOIN_ACTION_TOS);
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/tc", &prefill);
    check("T3: tc parses to TC", action == LP_JOIN_ACTION_TC);
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/privacy", &prefill);
    check("T4: privacy parses to PRIVACY",
          action == LP_JOIN_ACTION_PRIVACY);

    /* ---- Scheme parser: join handoff (T5/T6/T14) ---------------- */
    prefill = sentinel_prefill();
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/join/Ruth%20Resident/hunter2",
        &prefill);
    check("T5: join/Ruth%20Resident/hunter2 parses to JOIN",
          action == LP_JOIN_ACTION_JOIN);
    check("T5: username decodes to 'Ruth Resident'",
          std::strcmp(prefill.username, "Ruth Resident") == 0);
    /* The password is compared, never printed (no-log rule). */
    check("T5: password decodes to the handoff value",
          std::strcmp(prefill.password, "hunter2") == 0);
    prefill = sentinel_prefill();
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/join/a/b%2Fc", &prefill);
    check("T6: join/a/b%2Fc parses to JOIN",
          action == LP_JOIN_ACTION_JOIN);
    check("T6: %2F stays INSIDE the password segment (b/c)",
          std::strcmp(prefill.password, "b/c") == 0);
    check("T6: username is 'a'", std::strcmp(prefill.username, "a") == 0);
    prefill = sentinel_prefill();
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/join/ruth.resident/p%40ss%21",
        &prefill);
    check("T14: join/ruth.resident/p%40ss%21 parses to JOIN",
          action == LP_JOIN_ACTION_JOIN);
    check("T14: username stays 'ruth.resident' verbatim (no parseName)",
          std::strcmp(prefill.username, "ruth.resident") == 0);
    check("T14: password decodes %40/%21",
          std::strcmp(prefill.password, "p@ss!") == 0);
    /* G-U64-6: a %2F inside the USERNAME decodes to '/' — the
     * prefill carries an invalid name and the normal login
     * validation rejects it (harmless, pinned here). */
    prefill = sentinel_prefill();
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/join/user%2Fname/pass",
        &prefill);
    check("G-U64-6: join/user%2Fname/pass parses to JOIN",
          action == LP_JOIN_ACTION_JOIN);
    check("G-U64-6: username decodes to 'user/name'",
          std::strcmp(prefill.username, "user/name") == 0);

    /* ---- Scheme parser: rejections (T7/T8/T15/T16) -------------- */
    prefill = sentinel_prefill();
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/join/onlyuser", &prefill);
    check("T7: join/onlyuser is REJECTED (one segment)",
          action == LP_JOIN_ACTION_REJECTED);
    check("T7: rejected join leaves the prefill untouched",
          prefill_is_sentinel(&prefill));
    prefill = sentinel_prefill();
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/join/", &prefill);
    check("T8: join/ is REJECTED (zero segments)",
          action == LP_JOIN_ACTION_REJECTED);
    check("T8: rejected join leaves the prefill untouched",
          prefill_is_sentinel(&prefill));
    prefill = sentinel_prefill();
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/join", &prefill);
    check("T8b: bare join (no slash) is REJECTED (zero segments)",
          action == LP_JOIN_ACTION_REJECTED);
    check("T8b: rejected join leaves the prefill untouched",
          prefill_is_sentinel(&prefill));
    prefill = sentinel_prefill();
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/join/a/b/c", &prefill);
    check("T15: join/a/b/c is REJECTED (three segments)",
          action == LP_JOIN_ACTION_REJECTED);
    check("T15: rejected join leaves the prefill untouched",
          prefill_is_sentinel(&prefill));
    prefill = sentinel_prefill();
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/join//pass", &prefill);
    check("T16: join//pass is REJECTED (empty username)",
          action == LP_JOIN_ACTION_REJECTED);
    check("T16: rejected join leaves the prefill untouched",
          prefill_is_sentinel(&prefill));

    /* ---- Scheme parser: ignored / not intercepted (T9–T12) ------ */
    prefill = sentinel_prefill();
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/unknown", &prefill);
    check("T9: unknown action is IGNORED",
          action == LP_JOIN_ACTION_IGNORED);
    check("T9: ignored action leaves the prefill untouched",
          prefill_is_sentinel(&prefill));
    prefill = sentinel_prefill();
    action = lp_join_action_parse("https://join.secondlife.com/",
                                  &prefill);
    check("T10: https://join.secondlife.com/ is NOT intercepted",
          action == LP_JOIN_ACTION_NONE);
    check("T10: non-intercepted URL leaves the prefill untouched",
          prefill_is_sentinel(&prefill));
    prefill = sentinel_prefill();
    action = lp_join_action_parse("secondlife:///app/other", &prefill);
    check("T11: secondlife:///app/other is NOT intercepted",
          action == LP_JOIN_ACTION_NONE);
    prefill = sentinel_prefill();
    action = lp_join_action_parse(
        "secondlife:///app/FloaterJoin/close", &prefill);
    check("T12: FloaterJoin (capital) is NOT intercepted (case-sensitive)",
          action == LP_JOIN_ACTION_NONE);
    prefill = sentinel_prefill();
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/Close", &prefill);
    check("T12b: Close (capital) is an unknown action -> IGNORED",
          action == LP_JOIN_ACTION_IGNORED);
    prefill = sentinel_prefill();
    action = lp_join_action_parse(nullptr, &prefill);
    check("NULL URL is NOT intercepted", action == LP_JOIN_ACTION_NONE);
    check("NULL URL leaves the prefill untouched",
          prefill_is_sentinel(&prefill));
    prefill = sentinel_prefill();
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/", &prefill);
    check("bare prefix is IGNORED (no action)",
          action == LP_JOIN_ACTION_IGNORED);
    check("bare prefix leaves the prefill untouched",
          prefill_is_sentinel(&prefill));

    /* ---- Edge cases (spec gaps, decided here) ------------------- */
    /* G-U64-L2: an empty password is accepted as a JOIN — the
     * spec names only the empty username as a rejection, and
     * the normal login path rejects an empty password. */
    prefill = sentinel_prefill();
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/join/user/", &prefill);
    check("G-U64-L2: join/user/ parses to JOIN (empty password)",
          action == LP_JOIN_ACTION_JOIN);
    check("G-U64-L2: username is 'user'",
          std::strcmp(prefill.username, "user") == 0);
    check("G-U64-L2: password is empty",
          prefill.password[0] == '\0');
    /* G-U64-L3: trailing segments after a no-argument action
     * are ignored — the action still fires. */
    prefill = sentinel_prefill();
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/close/extra", &prefill);
    check("G-U64-L3: close/extra still parses to CLOSE",
          action == LP_JOIN_ACTION_CLOSE);
    /* A JOIN with a NULL prefill has nowhere to hand off. */
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/join/user/pass", nullptr);
    check("JOIN with NULL prefill is REJECTED",
          action == LP_JOIN_ACTION_REJECTED);
    /* A non-join action with a NULL prefill is fine. */
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/close", nullptr);
    check("close with NULL prefill still parses to CLOSE",
          action == LP_JOIN_ACTION_CLOSE);
    /* '+' is NOT a space in a path segment (only %20 is). */
    prefill = sentinel_prefill();
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/join/a+b/c+d", &prefill);
    check("'+' is literal in path segments (a+b, c+d)",
          action == LP_JOIN_ACTION_JOIN &&
              std::strcmp(prefill.username, "a+b") == 0 &&
              std::strcmp(prefill.password, "c+d") == 0);
    /* An invalid % sequence is left literal. */
    prefill = sentinel_prefill();
    action = lp_join_action_parse(
        "secondlife:///app/floaterjoin/join/a%zzb/c", &prefill);
    check("invalid %zz is left literal in the username",
          action == LP_JOIN_ACTION_JOIN &&
              std::strcmp(prefill.username, "a%zzb") == 0);

    /* ---- T17 LINKS-row gating (via the gate function) ----------- */
    /* The row is visible iff the SELECTED grid passes the gate;
     * switching grids recomputes it immediately. The harness
     * proves the predicate side; the Qt widget side is
     * specified in docs/U64-ACCOUNT-CREATION-PARAMETERS.md. */
    check("T17: OSgrid selected -> row absent",
          lp_is_second_life_login_server("http://login.osgrid.org/") == 0);
    check("T17: Agni selected -> row present",
          lp_is_second_life_login_server(
              "https://login.agni.lindenlab.com/cgi-bin/login.cgi") == 1);
    check("T17: custom grid selected -> row absent",
          lp_is_second_life_login_server("http://login.example.com:8002/") == 0);

    /* ---- T18 prefill discipline --------------------------------- */
    /* The password lives ONLY in the form field: the parse
     * fills the LpJoinPrefill struct and nothing else. There
     * is no storage symbol and no log symbol for it in this
     * header (checked by inspection — grep finds no
     * lp_join_store / lp_join_log / password-store symbol),
     * and every non-JOIN parse above left the sentinel
     * prefill byte-identical. If the app closes without
     * logging in, the password is gone — that is the rule. */

    std::printf("U-64 account creation: base_not_linked (stub) — "
                "pure gate + parser proven against the spec "
                "vectors, no live join claimed\n");
    std::printf("  (L1-L4 live legs are real-.so / Qt checks, "
                "recorded in the header comment above; the stub "
                "has no web frame, no modal, no session)\n");
    if (failures != 0) {
        std::printf("account_creation_harness: %d check(s) FAILED\n",
                    failures);
        return 1;
    }
    std::printf("account_creation_harness: all stub checks passed\n");
    return 0;
}
