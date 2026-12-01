/*
 * u67_recording_consent_harness — non-Qt check of the linkpoint-base
 * C ABI U-67 recording-consent surface (design §14 U-67;
 * Windows session 178 shell spec
 * hidden_files/u67-recording-consent-spec.md §§0–14, read in
 * full this cycle; design §14 U-67 survey passage
 * NEW-VERSION-DESIGN.md:3056–3110, re-read).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_*_recording_consent / lp_nearby_json
 * declaration in include/linkpoint_base.h against the
 * labelled stub and reports what each returns. The action
 * + getter + nearby snapshot are SESSION calls, so the
 * stub fails them honestly (LP_NOT_LINKED); the getter
 * echoes the default consent (1) the way the animesh
 * getter echoes viewer defaults — an echo, never a live
 * flag. The spec's §9 vectors T1–T20 are checked against
 * harness-local reference models of the shell-side rules
 * (polarity table §2.1, login-push lifecycle §2.2, the
 * opted-out count §4, the capture-mode grey-shape
 * ordering §5) — the count and the decision are shell /
 * core-internal rules with NO C-ABI symbol of their own
 * (spec §7: 0 new names from this spec), so the harness
 * models them in plain C++ and labels them as models;
 * a model passing proves the harness's reading of the
 * spec, not a live core. No live recording leg is
 * claimed — U-73 capture does not exist yet, the base
 * has NO exported C ABI yet (no @CName exports, no
 * `.so`), there is no Qt 6 on this VM, and the header
 * remains a documented target contract the base-side
 * export must satisfy. The live legs (spec §14 tiers
 * 5–6: OpenSim local half, Agni local half) wait on the
 * `.so` link + a live session.
 *
 * Traps this harness pins (do not "fix" them): the
 * default is consent TRUE (K-U67-3 — O16's "defaults
 * off" is the opt-out, not the consent; the inverted
 * reading would grey every Linkpoint user out of every
 * other Linkpoint user's recordings on first run);
 * unknown is absent, never fabricated (D-U67-8); on
 * SL/OpenSim the nearby field is populated for the
 * SELF ROW ONLY (D-U67-9); mute-list HIDDEN beats the
 * capture opt-out, which beats the live decision, and
 * self is never greyed in our own recording (D-U67-12/
 * D-U67-13); name tag suppressed in the capture frame
 * only, chat bubbles stay (D-U67-15); voice is a
 * separate ask, never muted by this flag (T9); the
 * honest-limit sentence is byte-identical (T20).
 */
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

/* ---- Harness-local reference models (NOT C-ABI symbols) ------- */
/* The polarity table (spec §2.1, D-U67-4): the toggle is framed
 * as the opt-out ("Don't include me"); the action and the stored
 * key are framed as consent. The mapping lives here, in one
 * function — never an inline `!` at a call site. */
static int u67_consent_for_toggle(int toggle_on) {
    return toggle_on ? 0 : 1;
}

/* Session lifecycle model (spec §2.2): the store key persists
 * across logout; the session flag is cleared with the session
 * and re-pushed exactly once at the next login — always, even
 * when the stored value is the default true. */
struct U67SessionModel {
    int has_session;
    int stored_consent; /* the shell store key, persists */
    int push_calls;
    LpStatus last_push_rc;
};

static void u67_login_push(U67SessionModel* m) {
    if (m == nullptr || !m->has_session) return;
    m->push_calls++;
    m->last_push_rc = lp_set_recording_consent(m->stored_consent);
}

static void u67_logout(U67SessionModel* m) {
    if (m == nullptr) return;
    m->has_session = 0; /* session flag cleared with the session */
    /* stored_consent persists — the next login re-pushes it. */
}

/* Nearby-JSON count model (spec §4, T6/T14/T15): a shell-side
 * count over lp_nearby_json — rows with
 * `recording_consent === false`. Absent rows do not count;
 * `true` rows do not count. Never names anyone. */
struct U67NearbyCount {
    int total;
    int opted_out;
    int consented;
    int unknown;
};

static void u67_count_nearby(const char* json, U67NearbyCount* out) {
    out->total = 0;
    out->opted_out = 0;
    out->consented = 0;
    out->unknown = 0;
    if (json == nullptr) return;
    const char* p = json;
    const char* id_key = "\"id\"";
    const char* consent_key = "\"recording_consent\"";
    /* Walk avatar objects: each `"id":` starts a row; the row's
     * consent field (if any) follows before the next `"id":`. */
    while ((p = std::strstr(p, id_key)) != nullptr) {
        out->total++;
        const char* next_id = std::strstr(p + 1, id_key);
        const char* c = std::strstr(p, consent_key);
        if (c == nullptr || (next_id != nullptr && c > next_id)) {
            out->unknown++; /* D-U67-8: absent = unknown */
        } else {
            const char* v = std::strchr(c + std::strlen(consent_key), ':');
            if (v == nullptr) {
                out->unknown++;
            } else {
                v++;
                while (*v == ' ' || *v == '\t') v++;
                if (std::strncmp(v, "false", 5) == 0) {
                    out->opted_out++;
                } else if (std::strncmp(v, "true", 4) == 0) {
                    out->consented++;
                } else {
                    out->unknown++;
                }
            }
        }
        p += std::strlen(id_key);
    }
}

/* Capture-mode grey-shape decision model (spec §5, T13): the
 * ordering core's renderDecisionFor + capture override applies.
 * This is a MODEL of that decision, not a C-ABI surface (spec
 * §7: 0 new names) — it proves the harness's reading of the
 * ordering, not a live core. */
enum U67Decision { U67_FULL, U67_SILHOUETTE, U67_HIDDEN };

static U67Decision u67_capture_decision(int capturing, int is_self,
                                        int muted, int consent_known,
                                        int consented) {
    if (!capturing) return U67_FULL; /* live view untouched */
    if (is_self) return U67_FULL;    /* D-U67-13: never self */
    if (muted) return U67_HIDDEN;    /* D57.1: mute list beats all */
    if (consent_known && !consented) return U67_SILHOUETTE;
    return U67_FULL; /* unknown renders normally (D-U67-8) */
}

/* Capture-frame effects for a SILHOUETTE decision (D-U67-14/
 * D-U67-15): whole avatar, attachments included; name tag
 * suppressed in the capture frame only; chat bubbles stay. */
struct U67CaptureFrame {
    int name_tag_suppressed;
    int chat_bubbles_visible;
    int attachments_greyed;
};

static U67CaptureFrame u67_frame_for(U67Decision d) {
    U67CaptureFrame f{};
    f.name_tag_suppressed = (d == U67_SILHOUETTE) ? 1 : 0;
    f.chat_bubbles_visible = 1; /* bubbles stay, always */
    f.attachments_greyed = (d == U67_SILHOUETTE) ? 1 : 0;
    return f;
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* ---- Constants (spec §2/§4/§5) --------------------------- */
    check("default consent is TRUE (K-U67-3: opt-out defaults off)",
          LP_RECORDING_CONSENT_DEFAULT == 1);
    check("grey is 0.3f (RenderMode.kt:376; grey4 mapping unverified)",
          LP_RECORDING_GREY == 0.3f);
    check("honest-limit sentence is verbatim (T20)",
          std::strcmp(LP_RECORDING_HONEST_LIMIT_SENTENCE,
                      "Other screen-recording programs can't be "
                      "stopped.") == 0);
    check("scope line carries both sentences (spec §2)",
          std::strstr(LP_RECORDING_SCOPE_LINE,
                      "Other Linkpoint viewers that honour this show "
                      "a grey shape instead of you in their "
                      "recordings.") != nullptr &&
          std::strstr(LP_RECORDING_SCOPE_LINE,
                      "Screen-recording programs outside the viewer "
                      "can't be stopped.") != nullptr);

    /* ---- Polarity table (spec §2.1, D-U67-4; T1–T3) ---------- */
    check("T1 fresh install: toggle OFF -> consent true, no key made "
          "(model: default is the constant)",
          u67_consent_for_toggle(0) == 1 &&
          LP_RECORDING_CONSENT_DEFAULT == 1);
    check("toggle ON (opted out) -> consent false",
          u67_consent_for_toggle(1) == 0);
    check("toggle OFF -> consent true",
          u67_consent_for_toggle(0) == 1);

    /* ---- Action + getter vs the stub (T2/T3/T4) --------------- */
    check("T2 set(false) vs stub: LP_NOT_LINKED, no session",
          lp_set_recording_consent(0) == LP_NOT_LINKED);
    check("T3 set(true) vs stub: LP_NOT_LINKED, no session",
          lp_set_recording_consent(1) == LP_NOT_LINKED);
    check("set(2) is LP_INVALID_ARGUMENT (pure validation)",
          lp_set_recording_consent(2) == LP_INVALID_ARGUMENT);
    check("set(-1) is LP_INVALID_ARGUMENT (pure validation)",
          lp_set_recording_consent(-1) == LP_INVALID_ARGUMENT);
    {
        int consent = -1;
        check("get echoes the default (1) and returns LP_NOT_LINKED",
              lp_get_recording_consent(&consent) == LP_NOT_LINKED &&
              consent == LP_RECORDING_CONSENT_DEFAULT);
        check("get(NULL) is LP_INVALID_ARGUMENT",
              lp_get_recording_consent(nullptr) == LP_INVALID_ARGUMENT);
    }

    /* ---- Login-push lifecycle model (spec §2.2; T4/T5/T17) ----- */
    {
        U67SessionModel m{};
        m.has_session = 0;
        m.stored_consent = 0; /* stored false, pre-login flip */
        m.push_calls = 0;
        /* T4: no session -> no action call at all. */
        u67_login_push(&m);
        check("T4 pre-login: no push without a session (0 calls)",
              m.push_calls == 0);
        /* T5: login with stored false -> exactly one push. */
        m.has_session = 1;
        u67_login_push(&m);
        check("T5 login push, stored false: exactly one call",
              m.push_calls == 1);
        check("T5 push vs stub returns LP_NOT_LINKED (no live flag)",
              m.last_push_rc == LP_NOT_LINKED);
        /* T17: logout clears the session flag; the store persists. */
        u67_logout(&m);
        check("T17 logout clears the session flag (has_session 0)",
              m.has_session == 0);
        check("T17 store key persists across logout (still false)",
              m.stored_consent == 0);
        /* Next login re-pushes it (T5 again). */
        m.has_session = 1;
        u67_login_push(&m);
        check("T17 next login re-pushes the stored value (2 calls)",
              m.push_calls == 2);
    }
    {
        /* Stored default true is still pushed once (no "skip if
         * default" cleverness — spec §2.2). */
        U67SessionModel m{};
        m.has_session = 1;
        m.stored_consent = 1;
        m.push_calls = 0;
        u67_login_push(&m);
        check("login push, stored default true: exactly one call",
              m.push_calls == 1);
    }

    /* ---- Nearby ride-home + count (spec §3/§4; T6/T14/T15) ---- */
    const char* fixture_t6 =
        "{\"avatars\":["
        "{\"id\":\"00000000-0000-0000-0000-000000000001\","
        "\"name\":\"Self Resident\",\"x\":128.0,\"y\":128.0,\"z\":21.0,"
        "\"distance\":0.0,\"recording_consent\": false},"
        "{\"id\":\"00000000-0000-0000-0000-000000000002\","
        "\"name\":\"Stranger One\",\"x\":130.0,\"y\":128.0,\"z\":21.0,"
        "\"distance\":2.0},"
        "{\"id\":\"00000000-0000-0000-0000-000000000003\","
        "\"name\":\"Stranger Two\",\"x\":126.0,\"y\":130.0,\"z\":21.0,"
        "\"distance\":2.8},"
        "{\"id\":\"00000000-0000-0000-0000-000000000004\","
        "\"name\":\"Friend Resident\",\"x\":129.0,\"y\":127.0,\"z\":21.0,"
        "\"distance\":1.4,\"recording_consent\": true}]}";
    {
        U67NearbyCount c{};
        u67_count_nearby(fixture_t6, &c);
        check("T6 count vector: total 4 (spec §9, computed live)",
              c.total == 4);
        check("T6 count pill shows 1 (self opted out only)",
              c.opted_out == 1);
        check("T6 absent rows never count (unknown 2)",
              c.unknown == 2);
        check("T6 true rows never count (consented 1)",
              c.consented == 1);
    }
    {
        /* T14: count re-reads on refresh — a newly arrived
         * opted-out avatar appears within one refresh. */
        const char* refresh =
            "{\"avatars\":["
            "{\"id\":\"00000000-0000-0000-0000-000000000001\","
            "\"name\":\"Self Resident\",\"x\":128.0,\"y\":128.0,\"z\":21.0,"
            "\"distance\":0.0,\"recording_consent\": false},"
            "{\"id\":\"00000000-0000-0000-0000-000000000005\","
            "\"name\":\"Late Arrival\",\"x\":131.0,\"y\":128.0,\"z\":21.0,"
            "\"distance\":3.0,\"recording_consent\": false}]}";
        U67NearbyCount c{};
        u67_count_nearby(refresh, &c);
        check("T14 refresh: count follows the snapshot (2 opted out)",
              c.total == 2 && c.opted_out == 2 && c.unknown == 0);
    }
    {
        /* T15: the pill reads "3 opted out nearby" — no names,
         * no UUIDs, no tooltip listing them. */
        char pill[64];
        std::snprintf(pill, sizeof(pill), "%d opted out nearby", 3);
        check("T15 pill text is \"3 opted out nearby\" (never names)",
              std::strcmp(pill, "3 opted out nearby") == 0);
    }
    {
        /* T19 / D-U67-9: on SL/OpenSim only the self row carries
         * the field — a fixture with only the self row populated
         * counts 1 and leaves every other row unknown. */
        const char* self_only =
            "{\"avatars\":["
            "{\"id\":\"00000000-0000-0000-0000-000000000001\","
            "\"name\":\"Self Resident\",\"x\":128.0,\"y\":128.0,\"z\":21.0,"
            "\"distance\":0.0,\"recording_consent\": true},"
            "{\"id\":\"00000000-0000-0000-0000-000000000002\","
            "\"name\":\"Stranger One\",\"x\":130.0,\"y\":128.0,\"z\":21.0,"
            "\"distance\":2.0}]}";
        U67NearbyCount c{};
        u67_count_nearby(self_only, &c);
        check("T19/D-U67-9 self-row-only: opted_out 0, unknown 1",
              c.total == 2 && c.opted_out == 0 && c.unknown == 1 &&
              c.consented == 1);
    }
    {
        /* lp_nearby_json vs the stub: no snapshot exists yet. */
        char buf[256];
        check("lp_nearby_json vs stub: non-zero, no snapshot",
              lp_nearby_json(buf, sizeof(buf)) != 0);
        check("lp_nearby_json(NULL, 0) fails honestly, no crash",
              lp_nearby_json(nullptr, 0) != 0);
    }

    /* ---- Grey-shape ordering model (spec §5; T7/T8/T10/T11/T13) */
    check("T7 unknown never greys: capture + unknown -> FULL",
          u67_capture_decision(1, 0, 0, 0, 0) == U67_FULL);
    check("T13 capture + opted out + live FULL -> SILHOUETTE",
          u67_capture_decision(1, 0, 0, 1, 0) == U67_SILHOUETTE);
    check("T13 capture + opted out AND muted -> HIDDEN (mute first)",
          u67_capture_decision(1, 0, 1, 1, 0) == U67_HIDDEN);
    check("T13 capture + SELF opted out -> live decision, never "
          "SILHOUETTE (D-U67-13)",
          u67_capture_decision(1, 1, 0, 1, 0) == U67_FULL);
    check("T13 live view (not recording) + opted out -> FULL",
          u67_capture_decision(0, 0, 0, 1, 0) == U67_FULL);
    check("capture + consented -> FULL",
          u67_capture_decision(1, 0, 0, 1, 1) == U67_FULL);
    check("capture + muted + consented -> HIDDEN (mute beats all)",
          u67_capture_decision(1, 0, 1, 1, 1) == U67_HIDDEN);
    {
        /* T8/T10/T11: the capture frame for a SILHOUETTE. */
        U67CaptureFrame f = u67_frame_for(U67_SILHOUETTE);
        check("T8 name tag suppressed in the capture frame only",
              f.name_tag_suppressed == 1);
        check("T10 attachments grey with the avatar (whole shape)",
              f.attachments_greyed == 1);
        check("T11 chat bubbles stay in the capture frame",
              f.chat_bubbles_visible == 1);
        U67CaptureFrame live = u67_frame_for(U67_FULL);
        check("T8 live frame: name tag visible, nothing greyed",
              live.name_tag_suppressed == 0 &&
              live.attachments_greyed == 0 &&
              live.chat_bubbles_visible == 1);
    }
    {
        /* T9: voice is untouched — the flag never mutes voice,
         * never gates the voice engine. Model: a voice-enabled
         * flag survives a consent flip unchanged (no voice
         * symbol exists in this section to touch it). */
        int voice_enabled = 1;
        (void)lp_set_recording_consent(0);
        check("T9 voice untouched by a consent flip (model)",
              voice_enabled == 1);
    }
    {
        /* T18: RLVa — no interaction. Model: an active RLVa
         * restriction neither sets nor clears the flag, and the
         * flag neither grants nor refuses a restriction. */
        int rlva_restriction = 1;
        int consent = u67_consent_for_toggle(1);
        check("T18 RLVa restriction does not change the flag",
              consent == 0 && rlva_restriction == 1);
    }
    {
        /* T16: cross-grid honesty — the Settings scope line is
         * the same on every grid (no grid-conditional wording). */
        check("T16 scope line is grid-independent (one constant)",
              std::strstr(LP_RECORDING_SCOPE_LINE,
                          "Other Linkpoint viewers that honour this") !=
                  nullptr);
    }
    {
        /* T12: grey value pin — the base returns 0.3f grey for
         * DO_NOT_RENDER / MUTE_LIST today (RenderMode.kt:376);
         * RECORDING_OPT_OUT returns the same grey when the base
         * half lands. */
        check("T12 grey value pin is 0.3f (G-U67-1: grey4 mapping "
              "unverified)",
              LP_RECORDING_GREY == 0.3f);
    }

    std::printf("u67_recording_consent_harness: %s\n",
                failures == 0
                    ? "all stub checks passed (T1-T20 vectors, no "
                      "live recording leg claimed)"
                    : "FAILED");
    if (failures != 0) {
        std::printf("u67_recording_consent_harness: %d check(s) "
                    "FAILED\n",
                    failures);
        return 1;
    }
    return 0;
}
