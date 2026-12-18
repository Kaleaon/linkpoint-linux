/*
 * diagnostics_autoupload_harness — non-Qt check of the
 * diagnostics auto-upload CONTEXT GATE (mirror cycle 176,
 * Dec 5, 2026): Android 98b61e9e133a240715a8881b61c0d8a8f6f0
 * af47 "fix(diagnostics): never auto-upload bug reports
 * without an Android context" (parent 76a562ab, CI +
 * Publish SUCCESS, release v2.0.0.94).
 *
 * SPDX-License-Identifier: MIT
 *
 * THE BUG (trunk, verified from the source at 98b61e9e,
 * not from the brief alone). JVM unit tests construct
 * AutoBugReporter with `context = null` while the default
 * prefs leave auto-upload ON (Prefs.bugAutoUploadEnabled
 * defaults true) against the production endpoint
 * https://bug-report-endpoint.kalaeon.workers.dev/report
 * (BugReportFormatter.DEFAULT_ENDPOINT, core BugReport-
 * Models.kt:260) with a real CI key (BuildConfig.BUG_
 * REPORT_KEY, GitHub secret BUG_REPORT_KEY). Every test /
 * publish run therefore POSTed every synthetic crash a
 * test captured to the production bug-report endpoint as
 * if a user had hit it.
 *
 * THE FIX (trunk). Automatic flushes now require a real
 * Android context via shouldAutoUpload():
 *   context != null && autoUploadEnabled &&
 *   isValidEndpoint(uploadEndpoint) && appKey.isNotBlank()
 * applied at all FOUR automatic sites: the init launch
 * flush ("launch"), the historical-exit tail flush
 * (inspectPreviousProcessExitReasons), and BOTH
 * persistAndPublish capture flushes (the async
 * flushPendingInternal(isManual = false) branch and the
 * non-sync uploadPendingReportsAsync("capture") branch).
 * Explicit flushes are untouched: uploadPendingReportsNow
 * (manual), onLoginCompleted ("login"), onConnectivity-
 * Restored ("connectivity") — and the two settings-driven
 * flushes (setAutoUploadEnabled "settings", setUpload-
 * Endpoint "endpoint_updated") were never gated by it.
 * The three leaking tests set bugAutoUploadEnabled =
 * false ("Keep synthetic test crashes local: default prefs
 * auto-upload to the production endpoint."). The
 * regression test noAndroidContextNeverAutoUploads pins:
 * context-less + auto-upload at its default true + a
 * loopback endpoint + a test key -> 0 automatic uploads
 * (500 ms settle window), then an explicit flush still
 * sends exactly 1.
 *
 * WHAT THIS HARNESS CHECKS. The two new pure helpers are
 * computed by the stub FOR REAL (like lp_diagnostics_
 * redact): lp_diagnostics_should_auto_upload is the
 * trunk's conjunction over four int inputs, and
 * lp_diagnostics_flush_site_is_automatic classifies the
 * nine flush sites. The reporter behaviour itself is a
 * harness-local reference MODEL (the trunk's reporter is
 * Kotlin; there is no live .so, no Qt 6, no network here)
 * — a model passing proves the harness's reading of the
 * trunk, not a live core. The model replays the
 * regression test's assertions: a context-less reporter
 * with default prefs fires ZERO automatic flushes across
 * all four sites, while its explicit flush still sends.
 *
 * TRAPS this harness pins (do not "fix" them):
 * - The gate is about CONTEXT, not silencing real
 *   reports: a real crash with a real context still
 *   auto-uploads (gate == 1 when all four inputs hold).
 * - Explicit flushes NEVER consult the context: a
 *   context-less reporter still sends on manual /
 *   login / connectivity flushes — that is the trunk's
 *   stated behaviour, not a leak.
 * - The fatal-capture path (syncToDisk == true, the
 *   dying thread) NEVER flushes over the network, gate
 *   or no gate — it is not one of the four sites.
 * - lp_diagnostics_endpoint_valid (cycle 73) is a PREFIX
 *   approximation of the trunk's isValidEndpoint: it
 *   does NOT enforce the host-dot / no-userinfo /
 *   no-whitespace rules. The divergence is pinned by a
 *   check below, not papered over — and should_auto_
 *   upload takes endpoint_valid as an input so the
 *   predicate itself stays exact.
 * - The trunk production endpoint is pinned ONLY as
 *   LP_DIAGNOSTICS_ANDROID_PRODUCTION_ENDPOINT. The
 *   Linux default stays LP_DIAGNOSTICS_DEFAULT_ENDPOINT
 *   (the undeployed Vercel URL) — never confuse the two.
 *
 * TRANSPORT HONESTY: the base has NO exported C ABI yet,
 * so every session verb still fails honestly LP_NOT_
 * LINKED vs the stub and no live upload leg is claimed.
 * The gate changes nothing about transport — it only
 * decides whether an automatic flush may ATTEMPT one.
 */
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

/* ---- Harness-local reporter model (NOT C-ABI symbols) ------- */

/* The trunk's AutoBugReporter, reduced to the gate: a
 * reporter holds a runtime context (or none), the
 * auto-upload preference, an endpoint validity verdict,
 * and a key presence flag. attempt_auto(site) fires only
 * when the site is automatic AND the gate is open.
 * flush_manual() is the explicit flush: it always sends
 * (the trunk's uploadPendingReportsNow, isManual = true).
 * capture_fatal() is the dying-thread path: it persists
 * and NEVER flushes, gate or no gate. */
struct DiagAutoUploadModel {
    int has_context; /* 1 = real runtime linked, 0 = harness */
    int auto_send;   /* the XDG-persisted preference */
    int endpoint_valid;
    int has_key;
    int auto_flushes;
    int manual_sent;
    int fatal_persisted;
};

static int model_gate(const DiagAutoUploadModel* m) {
    return lp_diagnostics_should_auto_upload(
        m->has_context, m->auto_send, m->endpoint_valid,
        m->has_key);
}

static void model_attempt_auto(DiagAutoUploadModel* m,
                               LpDiagnosticsFlushSite site) {
    if (lp_diagnostics_flush_site_is_automatic(site) != 0 &&
        model_gate(m) != 0) {
        m->auto_flushes++;
    }
}

static void model_flush_manual(DiagAutoUploadModel* m) {
    /* Explicit flush: never consults the context. */
    m->manual_sent++;
}

static void model_capture_fatal(DiagAutoUploadModel* m) {
    /* Dying-thread path: persist only, never flush. */
    m->fatal_persisted++;
}

/* Linux settings model: the auto-upload preference +
 * endpoint override persist in XDG config
 * ~/.config/linkpoint/ (docs/DIAGNOSTICS-PARAMETERS.md
 * §2); the toggle defaults ON (Joe's order), the
 * override defaults to empty (= the default URL). */
struct DiagLinuxSettingsModel {
    char config_dir[64];
    int auto_send;
    char endpoint_override[256];
};

static void linux_settings_default(DiagLinuxSettingsModel* s) {
    std::strncpy(s->config_dir, "~/.config/linkpoint",
                 sizeof(s->config_dir) - 1);
    s->config_dir[sizeof(s->config_dir) - 1] = '\0';
    s->auto_send = LP_DIAGNOSTICS_AUTO_SEND_DEFAULT;
    s->endpoint_override[0] = '\0';
}

static const char* linux_settings_endpoint(
        const DiagLinuxSettingsModel* s) {
    return (s->endpoint_override[0] == '\0')
               ? LP_DIAGNOSTICS_DEFAULT_ENDPOINT
               : s->endpoint_override;
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* ---- Constants (trunk 98b61e9e) --------------------------- */
    check("flush site count is 9 (4 automatic + 5 explicit)",
          LP_DIAG_FLUSH_COUNT == 9);
    check("automatic flush site count is 4",
          LP_DIAG_FLUSH_AUTOMATIC_COUNT == 4);
    check("site enum: LAUNCH 0 / HISTORICAL_EXIT 1 / "
          "CAPTURE_ASYNC 2 / CAPTURE_SYNC 3",
          LP_DIAG_FLUSH_LAUNCH == 0 &&
              LP_DIAG_FLUSH_HISTORICAL_EXIT == 1 &&
              LP_DIAG_FLUSH_CAPTURE_ASYNC == 2 &&
              LP_DIAG_FLUSH_CAPTURE_SYNC == 3);
    check("site enum: MANUAL_NOW 4 / LOGIN 5 / CONNECTIVITY 6 "
          "/ SETTINGS 7 / ENDPOINT 8",
          LP_DIAG_FLUSH_MANUAL_NOW == 4 &&
              LP_DIAG_FLUSH_LOGIN == 5 &&
              LP_DIAG_FLUSH_CONNECTIVITY == 6 &&
              LP_DIAG_FLUSH_SETTINGS == 7 &&
              LP_DIAG_FLUSH_ENDPOINT == 8);
    check("trunk production endpoint is the workers.dev URL",
          std::strcmp(LP_DIAGNOSTICS_ANDROID_PRODUCTION_ENDPOINT,
                      "https://bug-report-endpoint.kalaeon.workers.dev"
                      "/report") == 0);
    /* c739 sync: a89994af pointed the Linux default at the
     * same live collector Worker, so the two now match. */
    check("Linux default is the live collector Worker (c739 sync)",
          std::strcmp(LP_DIAGNOSTICS_ANDROID_PRODUCTION_ENDPOINT,
                      LP_DIAGNOSTICS_DEFAULT_ENDPOINT) == 0);

    /* ---- should_auto_upload: the full truth table ------------- */
    /* shouldAutoUpload() = context && auto && endpoint &&
     * key. All 16 combinations, each checked exactly. */
    {
        static const int kInputs[16][4] = {
            {0, 0, 0, 0}, {0, 0, 0, 1}, {0, 0, 1, 0},
            {0, 0, 1, 1}, {0, 1, 0, 0}, {0, 1, 0, 1},
            {0, 1, 1, 0}, {0, 1, 1, 1}, {1, 0, 0, 0},
            {1, 0, 0, 1}, {1, 0, 1, 0}, {1, 0, 1, 1},
            {1, 1, 0, 0}, {1, 1, 0, 1}, {1, 1, 1, 0},
            {1, 1, 1, 1},
        };
        for (int i = 0; i < 16; i++) {
            const int* v = kInputs[i];
            int want = (v[0] != 0 && v[1] != 0 && v[2] != 0 &&
                        v[3] != 0)
                           ? 1
                           : 0;
            char name[128];
            std::snprintf(name, sizeof(name),
                          "gate truth table: ctx=%d auto=%d ep=%d "
                          "key=%d -> %d",
                          v[0], v[1], v[2], v[3], want);
            check(name, lp_diagnostics_should_auto_upload(
                            v[0], v[1], v[2], v[3]) == want);
        }
    }
    {
        /* C truthiness: nonzero-but-not-1 inputs count as
         * true, as the trunk's Booleans are. */
        check("gate: ctx=2 counts as true (all others 1) -> 1",
              lp_diagnostics_should_auto_upload(2, 1, 1, 1) == 1);
        check("gate: auto=3 counts as true (all others 1) -> 1",
              lp_diagnostics_should_auto_upload(1, 3, 1, 1) == 1);
        check("gate: ctx=-1 counts as true (all others 1) -> 1",
              lp_diagnostics_should_auto_upload(-1, 1, 1, 1) == 1);
        check("gate: key=0 blocks even with ctx/auto/ep on",
              lp_diagnostics_should_auto_upload(1, 1, 1, 0) == 0);
    }

    /* ---- Site classification ---------------------------------- */
    check("site LAUNCH is automatic",
          lp_diagnostics_flush_site_is_automatic(
              LP_DIAG_FLUSH_LAUNCH) == 1);
    check("site HISTORICAL_EXIT is automatic",
          lp_diagnostics_flush_site_is_automatic(
              LP_DIAG_FLUSH_HISTORICAL_EXIT) == 1);
    check("site CAPTURE_ASYNC is automatic",
          lp_diagnostics_flush_site_is_automatic(
              LP_DIAG_FLUSH_CAPTURE_ASYNC) == 1);
    check("site CAPTURE_SYNC is automatic",
          lp_diagnostics_flush_site_is_automatic(
              LP_DIAG_FLUSH_CAPTURE_SYNC) == 1);
    check("site MANUAL_NOW is explicit (not automatic)",
          lp_diagnostics_flush_site_is_automatic(
              LP_DIAG_FLUSH_MANUAL_NOW) == 0);
    check("site LOGIN is explicit (not automatic)",
          lp_diagnostics_flush_site_is_automatic(
              LP_DIAG_FLUSH_LOGIN) == 0);
    check("site CONNECTIVITY is explicit (not automatic)",
          lp_diagnostics_flush_site_is_automatic(
              LP_DIAG_FLUSH_CONNECTIVITY) == 0);
    check("site SETTINGS is explicit (not automatic)",
          lp_diagnostics_flush_site_is_automatic(
              LP_DIAG_FLUSH_SETTINGS) == 0);
    check("site ENDPOINT is explicit (not automatic)",
          lp_diagnostics_flush_site_is_automatic(
              LP_DIAG_FLUSH_ENDPOINT) == 0);
    check("site -1 (out of range) is not automatic",
          lp_diagnostics_flush_site_is_automatic(
              (LpDiagnosticsFlushSite)-1) == 0);
    check("site 9 (out of range) is not automatic",
          lp_diagnostics_flush_site_is_automatic(
              (LpDiagnosticsFlushSite)9) == 0);

    /* ---- Endpoint validity pins (cycle-73 helper) ------------- */
    check("endpoint_valid: trunk production endpoint is valid",
          lp_diagnostics_endpoint_valid(
              LP_DIAGNOSTICS_ANDROID_PRODUCTION_ENDPOINT) == 1);
    check("endpoint_valid: loopback test endpoint is valid "
          "(the regression test's 127.0.0.1:0 server)",
          lp_diagnostics_endpoint_valid(
              "http://127.0.0.1:54321/report") == 1);
    check("endpoint_valid: http://localhost is valid",
          lp_diagnostics_endpoint_valid(
              "http://localhost/report") == 1);
    check("endpoint_valid: Linux default (Vercel) is valid",
          lp_diagnostics_endpoint_valid(
              LP_DIAGNOSTICS_DEFAULT_ENDPOINT) == 1);
    check("endpoint_valid: empty string is invalid",
          lp_diagnostics_endpoint_valid("") == 0);
    check("endpoint_valid: NULL is invalid",
          lp_diagnostics_endpoint_valid(nullptr) == 0);
    check("endpoint_valid: ftp:// is invalid",
          lp_diagnostics_endpoint_valid("ftp://x/report") == 0);
    check("endpoint_valid is a PREFIX approximation: "
          "https://nodot returns 1 here, trunk "
          "isValidEndpoint returns 0 (recorded divergence)",
          lp_diagnostics_endpoint_valid("https://nodot") == 1);

    /* ---- Regression model: noAndroidContextNeverAutoUploads --- */
    {
        /* The regression test's exact setup, translated:
         * context = null, auto-upload left at its default
         * (true), endpoint a valid loopback URL, a test key
         * present. All four automatic sites are attempted
         * after a capture; the 500 ms settle window is the
         * trunk's, not the model's — the model counts
         * attempts, and the gate blocks every one. */
        DiagAutoUploadModel m{};
        m.has_context = 0; /* context = null */
        m.auto_send = LP_DIAGNOSTICS_AUTO_SEND_DEFAULT; /* true */
        m.endpoint_valid = lp_diagnostics_endpoint_valid(
            "http://127.0.0.1:54321/report");
        m.has_key = 1; /* "test-bug-report-key" */
        check("regression: gate is CLOSED with no context "
              "(default prefs, valid endpoint, real key)",
              model_gate(&m) == 0);
        model_attempt_auto(&m, LP_DIAG_FLUSH_LAUNCH);
        check("regression: launch flush does not fire "
              "without a context",
              m.auto_flushes == 0);
        model_attempt_auto(&m, LP_DIAG_FLUSH_HISTORICAL_EXIT);
        check("regression: historical-exit flush does not "
              "fire without a context",
              m.auto_flushes == 0);
        model_attempt_auto(&m, LP_DIAG_FLUSH_CAPTURE_ASYNC);
        check("regression: capture async flush does not fire "
              "without a context",
              m.auto_flushes == 0);
        model_attempt_auto(&m, LP_DIAG_FLUSH_CAPTURE_SYNC);
        check("regression: capture sync flush does not fire "
              "without a context",
              m.auto_flushes == 0);
        check("regression: 0 automatic uploads across all 4 "
              "sites (the trunk asserts requestCount == 0)",
              m.auto_flushes == 0);
        /* Explicit flush still works — the guard gates
         * automatic uploads only. */
        model_flush_manual(&m);
        check("regression: explicit flush still sends "
              "exactly 1 (batch.sent == 1)",
              m.manual_sent == 1);
    }
    {
        /* The other half of the regression: WITH a real
         * context and default prefs, the gate is open and
         * all four automatic sites fire. Real crashes stay
         * genuine bugs — the gate is about context, not
         * silencing reports. */
        DiagAutoUploadModel m{};
        m.has_context = 1; /* real runtime linked */
        m.auto_send = LP_DIAGNOSTICS_AUTO_SEND_DEFAULT;
        m.endpoint_valid = lp_diagnostics_endpoint_valid(
            LP_DIAGNOSTICS_ANDROID_PRODUCTION_ENDPOINT);
        m.has_key = 1;
        check("real context: gate is OPEN (all four inputs "
              "hold)",
              model_gate(&m) == 1);
        model_attempt_auto(&m, LP_DIAG_FLUSH_LAUNCH);
        model_attempt_auto(&m, LP_DIAG_FLUSH_HISTORICAL_EXIT);
        model_attempt_auto(&m, LP_DIAG_FLUSH_CAPTURE_ASYNC);
        model_attempt_auto(&m, LP_DIAG_FLUSH_CAPTURE_SYNC);
        check("real context: all 4 automatic sites fire",
              m.auto_flushes == 4);
    }
    {
        /* The three leaking tests' fix: a harness that
         * constructs without a context MUST set
         * bugAutoUploadEnabled = false. With auto-send off
         * the gate stays closed even WITH a context, a
         * valid endpoint and a key — no synthetic crash
         * can leak. */
        DiagAutoUploadModel m{};
        m.has_context = 1;
        m.auto_send = 0; /* the three tests' fix */
        m.endpoint_valid = lp_diagnostics_endpoint_valid(
            LP_DIAGNOSTICS_ANDROID_PRODUCTION_ENDPOINT);
        m.has_key = 1;
        check("leaking-tests fix: auto-send OFF closes the "
              "gate even with a context",
              model_gate(&m) == 0);
        model_attempt_auto(&m, LP_DIAG_FLUSH_LAUNCH);
        model_attempt_auto(&m, LP_DIAG_FLUSH_HISTORICAL_EXIT);
        model_attempt_auto(&m, LP_DIAG_FLUSH_CAPTURE_ASYNC);
        model_attempt_auto(&m, LP_DIAG_FLUSH_CAPTURE_SYNC);
        check("leaking-tests fix: 0 automatic flushes with "
              "auto-send OFF",
              m.auto_flushes == 0);
    }
    {
        /* The fatal-capture path: syncToDisk == true, the
         * dying thread. It NEVER flushes over the network
         * — gate open or closed, it is not one of the four
         * sites. */
        DiagAutoUploadModel m{};
        m.has_context = 1;
        m.auto_send = LP_DIAGNOSTICS_AUTO_SEND_DEFAULT;
        m.endpoint_valid = 1;
        m.has_key = 1;
        check("fatal path: gate is open but the dying thread "
              "still never flushes",
              model_gate(&m) == 1);
        model_capture_fatal(&m);
        check("fatal path: report persisted, 0 flushes",
              m.fatal_persisted == 1 && m.auto_flushes == 0 &&
                  m.manual_sent == 0);
    }
    {
        /* Settings-driven flushes are NOT context-gated:
         * the user toggling auto-send ON (or updating the
         * endpoint) fires a flush with no context term —
         * the trunk's setAutoUploadEnabled / setUpload-
         * Endpoint call uploadPendingReportsAsync directly.
         * The model pins the rule: settings flush allowed
         * = auto_send && endpoint_valid, context-free. */
        DiagAutoUploadModel m{};
        m.has_context = 0; /* no context — still allowed */
        m.auto_send = 1;
        m.endpoint_valid = 1;
        m.has_key = 1;
        int settings_flush_allowed =
            (m.auto_send != 0 && m.endpoint_valid != 0);
        check("settings flush: NOT context-gated (user "
              "toggling auto-send ON fires without a "
              "context)",
              settings_flush_allowed == 1);
        m.auto_send = 0; /* user toggles auto-send OFF */
        settings_flush_allowed =
            (m.auto_send != 0 && m.endpoint_valid != 0);
        check("settings flush: blocked when auto-send is OFF",
              settings_flush_allowed == 0);
    }

    /* ---- Linux parameters model (XDG settings) ---------------- */
    {
        DiagLinuxSettingsModel s{};
        linux_settings_default(&s);
        check("linux settings: config dir is "
              "~/.config/linkpoint",
              std::strcmp(s.config_dir, "~/.config/linkpoint") ==
                  0);
        check("linux settings: auto-send defaults ON "
              "(Joe's order)",
              s.auto_send == LP_DIAGNOSTICS_AUTO_SEND_DEFAULT &&
                  s.auto_send == 1);
        check("linux settings: empty override means the "
              "default endpoint",
              std::strcmp(linux_settings_endpoint(&s),
                          LP_DIAGNOSTICS_DEFAULT_ENDPOINT) == 0);
        std::strncpy(s.endpoint_override,
                     "https://collector.local/report",
                     sizeof(s.endpoint_override) - 1);
        check("linux settings: override replaces the URL",
              std::strcmp(linux_settings_endpoint(&s),
                          "https://collector.local/report") == 0);
    }

    /* ---- Transport honesty: the gate changes nothing about
     * transport — the base still has no exported C ABI, so
     * flush still fails honestly LP_NOT_LINKED. */
    {
        int sent = -1;
        check("transport: flush vs stub still LP_NOT_LINKED, "
              "sent 0 (gate is a decision, not a delivery)",
              lp_diagnostics_flush(&sent) == LP_NOT_LINKED &&
                  sent == 0);
    }

    std::printf("diagnostics_autoupload_harness: %s\n",
                failures == 0
                    ? "all stub checks passed (context-gate "
                      "truth table, site classification, "
                      "regression model from "
                      "noAndroidContextNeverAutoUploads)"
                    : "FAILED");
    if (failures != 0) {
        std::printf("diagnostics_autoupload_harness: %d check(s) "
                    "FAILED\n",
                    failures);
        return 1;
    }
    return 0;
}
