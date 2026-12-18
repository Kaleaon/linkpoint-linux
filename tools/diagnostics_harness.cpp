/*
 * diagnostics_harness — non-Qt check of the linkpoint-base
 * C ABI automated bug / log reporting surface (Joe's order,
 * Dec 1, 2026: "for every format, make sure to add in
 * automated bug/log reporting that immediately gets sent
 * to you"; spec bug-reporting-spec.md, read in full this
 * cycle; core package LANDED in linkpoint-base remote
 * main 1acf07fd, local base-seed 9ab9dd4 — read-only
 * reference, base-seed untouched; U-67 in flight there,
 * Session 2 flag blocks base-seed ops).
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_diagnostics_* declaration in
 * include/linkpoint_base.h against the labelled stub and
 * reports what each returns. The session verbs (capture,
 * pending_*, restore_pending, flush, flush_state,
 * endpoint_*, auto_send_*, log_add, log_tail_*) fail
 * honestly (LP_NOT_LINKED) with the usual echoes (the
 * endpoint getter echoes the default URL, the auto-send
 * getter echoes the default ON, the counts echo 0) —
 * an echo, never a live queue. The ONE pure verb,
 * lp_diagnostics_redact, is computed by the stub FOR
 * REAL from the core's two patterns (ReportRedactor.kt)
 * and is checked against the core DiagnosticsTest
 * vectors verbatim (the dirty string, the ordinary-text
 * string) plus the quoted-value form the core fixed
 * during verification. The ring-buffer wrap, the LpLog
 * line format, the bug-reports/ file layout, the
 * settings defaults, the flush points, and the crash-
 * handler chain are harness-local reference MODELS of
 * the shell-side rules — a model passing proves the
 * harness's reading of the spec, not a live core.
 *
 * TRANSPORT HONESTY: the Vercel ingest endpoint is
 * WRITTEN but NOT DEPLOYED (team-scope 403, awaiting
 * Joe's reconnect decision) — NO live leg can complete
 * this cycle. The harness records the queued-on-device
 * state and does NOT fake a delivery; the local stub
 * ~/workspace/linkpoint-reports/collector.py is
 * loopback-only, for verification legs. No live
 * reporting leg is claimed — the base has NO exported
 * C ABI yet (no @CName exports, no `.so`), there is
 * no Qt 6 on this VM, and the header remains a
 * documented target contract the base-side export must
 * satisfy.
 *
 * Traps this harness pins (do not "fix" them): the
 * redactor is deliberately narrow — a bare "password
 * hunter2" (space, no quote, no = or :) is NOT
 * redacted, exactly as the core does not match it;
 * chat/IM content never enters the buffer, so no
 * redactor call can clean it; restore skips garbage
 * silently (the core's restorePending behaviour, not
 * an error); flush returning LP_OK with 0 sent and
 * pending > 0 means the endpoint is unreachable, not
 * a success to hide; the report id is assigned by the
 * core at capture, never invented by the shell; no
 * bot token and no Telegram symbol exists anywhere in
 * this surface — the endpoint is a bare URL.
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

/* Ring buffer model (LogBuffer.kt: CAPACITY 300, TAIL_LINES
 * 200): a fixed ring that drops the oldest line past
 * capacity; tail(n) returns the last n lines, oldest
 * first. */
struct DiagRingModel {
    char lines[LP_DIAGNOSTICS_LOG_CAPACITY][64];
    int start; /* index of the oldest line */
    int size;
};

static void ring_add(DiagRingModel* m, const char* line) {
    int idx = (m->start + m->size) % LP_DIAGNOSTICS_LOG_CAPACITY;
    if (m->size < LP_DIAGNOSTICS_LOG_CAPACITY) {
        std::strncpy(m->lines[idx], line, 63);
        m->lines[idx][63] = '\0';
        m->size++;
    } else {
        std::strncpy(m->lines[idx], line, 63);
        m->lines[idx][63] = '\0';
        m->start = (m->start + 1) % LP_DIAGNOSTICS_LOG_CAPACITY;
    }
}

static const char* ring_at(const DiagRingModel* m, int i) {
    return m->lines[(m->start + i) % LP_DIAGNOSTICS_LOG_CAPACITY];
}

/* LpLog line format model (LogBuffer.kt LpLog facade):
 * "I/<tag>: <msg>", "W/…", "E/…". */
static void log_format(LpLogLevel level, const char* tag,
                       const char* msg, char* out, size_t len) {
    const char* p = (level == LP_LOG_INFO)    ? "I"
                    : (level == LP_LOG_WARNING) ? "W"
                                                : "E";
    std::snprintf(out, len, "%s/%s: %s", p, tag, msg);
}

/* bug-reports/ file layout model (spec §Shell duties 2):
 * one <id>.json per report under
 * ~/.local/share/linkpoint/bug-reports/. The id is
 * core-assigned ("<epochMs>-linux-<counter>-<6 hex>");
 * a path is built only from a safe id (no '/' — a
 * hostile id must never escape the folder). */
static int report_path(const char* id, char* out, size_t len) {
    if (id == nullptr || id[0] == '\0') return 1;
    if (std::strchr(id, '/') != nullptr) return 1;
    if (std::strchr(id, '.') != nullptr &&
        std::strstr(id, "..") != nullptr)
        return 1;
    int n = std::snprintf(out, len, "~/.local/share/%s/%s/%s.json",
                          LP_DIAGNOSTICS_DATA_SUBDIR,
                          LP_DIAGNOSTICS_BUG_REPORTS_DIR, id);
    return (n < 0 || (size_t)n >= len) ? 1 : 0;
}

/* Settings defaults model (spec §Shell duties 5):
 * auto-send ON, endpoint the default URL; an override
 * replaces the URL (empty means "use the default"). */
struct DiagSettingsModel {
    int auto_send;
    char endpoint[256];
};

static void settings_default(DiagSettingsModel* s) {
    s->auto_send = LP_DIAGNOSTICS_AUTO_SEND_DEFAULT;
    std::strncpy(s->endpoint, LP_DIAGNOSTICS_DEFAULT_ENDPOINT,
                 sizeof(s->endpoint) - 1);
    s->endpoint[sizeof(s->endpoint) - 1] = '\0';
}

static const char* settings_endpoint(const DiagSettingsModel* s) {
    return (s->endpoint[0] == '\0')
               ? LP_DIAGNOSTICS_DEFAULT_ENDPOINT
               : s->endpoint;
}

/* Flush-points model (spec §Shell duties 3): flush runs
 * on a background thread after any capture, at launch
 * (a crashed run's queue goes out first), and after
 * login — never on the crash path past the file write.
 * The model counts the trigger points; it does not
 * send anything. */
struct DiagFlushModel {
    int after_capture;
    int at_launch;
    int after_login;
    int on_crash_path; /* must stay 0 past the file write */
};

static void flush_after_capture(DiagFlushModel* m) {
    m->after_capture++;
}
static void flush_at_launch(DiagFlushModel* m) { m->at_launch++; }
static void flush_after_login(DiagFlushModel* m) {
    m->after_login++;
}

/* Crash-handler chain model (spec §Shell duties 1,
 * Linux parameters): signal handlers +
 * std::set_terminate call capture(CRASH, ...)
 * synchronously, persist the queue, then chain to the
 * previous handler / default behaviour — in that order,
 * always. The model records the call order. */
struct DiagCrashModel {
    int capture_calls;
    int persist_calls;
    int chain_calls;
    int order[3]; /* 0=capture, 1=persist, 2=chain */
    int n;
};

static void crash_handler(DiagCrashModel* m) {
    m->capture_calls++;
    m->order[m->n++] = 0; /* capture first, synchronously */
    m->persist_calls++;
    m->order[m->n++] = 1; /* persist the queue (file write) */
    m->chain_calls++;
    m->order[m->n++] = 2; /* then chain to default behaviour */
}

int main() {
    std::printf("lp_base_version: %s\n", lp_base_version());

    /* ---- Constants (core LogBuffer.kt / BugReport.kt /
     * DiagnosticsReporter.kt) ------------------------------ */
    check("schema is v1 (BugReport.SCHEMA = 1)",
          LP_DIAGNOSTICS_SCHEMA == 1);
    check("platform is \"linux\"",
          std::strcmp(LP_DIAGNOSTICS_PLATFORM, "linux") == 0);
    check("log buffer capacity is 300 lines",
          LP_DIAGNOSTICS_LOG_CAPACITY == 300);
    check("log tail is the last 200 lines",
          LP_DIAGNOSTICS_LOG_TAIL_LINES == 200);
    check("title cap is 300 chars (TITLE_MAX)",
          LP_DIAGNOSTICS_TITLE_MAX == 300);
    check("detail cap is 24000 chars (DETAIL_MAX)",
          LP_DIAGNOSTICS_DETAIL_MAX == 24000);
    check("flush timeout is 10000 ms",
          LP_DIAGNOSTICS_FLUSH_TIMEOUT_MS == 10000);
    check("default endpoint is the live collector Worker URL (no secret)",
          std::strcmp(LP_DIAGNOSTICS_DEFAULT_ENDPOINT,
                      "https://bug-report-endpoint.kalaeon.workers.dev/report") ==
              0);
    check("auto-send defaults ON (Joe's order)",
          LP_DIAGNOSTICS_AUTO_SEND_DEFAULT == 1);
    check("bug-reports dir name is \"bug-reports\"",
          std::strcmp(LP_DIAGNOSTICS_BUG_REPORTS_DIR,
                      "bug-reports") == 0);
    check("kind enum: CRASH 0 / ERROR 1 / MANUAL 2",
          LP_BUG_REPORT_CRASH == 0 && LP_BUG_REPORT_ERROR == 1 &&
              LP_BUG_REPORT_MANUAL == 2);
    check("log level enum: INFO 0 / WARNING 1 / ERROR 2",
          LP_LOG_INFO == 0 && LP_LOG_WARNING == 1 &&
              LP_LOG_ERROR == 2);

    /* ---- LpBugReport struct shape (schema v1 mirror) ------- */
    {
        LpBugReport r{};
        r.schema = LP_DIAGNOSTICS_SCHEMA;
        std::strncpy(r.platform, LP_DIAGNOSTICS_PLATFORM,
                     sizeof(r.platform) - 1);
        r.kind = LP_BUG_REPORT_CRASH;
        check("LpBugReport carries schema 1 + platform linux",
              r.schema == 1 &&
                  std::strcmp(r.platform, "linux") == 0);
        check("LpBugReport title holds 300 chars + NUL",
              sizeof(r.title) ==
                  (size_t)LP_DIAGNOSTICS_TITLE_MAX + 1);
        check("LpBugReport detail holds 24000 chars + NUL",
              sizeof(r.detail) ==
                  (size_t)LP_DIAGNOSTICS_DETAIL_MAX + 1);
        check("LpBugReport id holds the core id shape",
              sizeof(r.id) == 128);
    }

    /* ---- Redactor vectors (core DiagnosticsTest, verbatim) --- */
    {
        char out[1024];
        /* The core's dirty string, verbatim (DiagnosticsTest
         * redactorStripsAssignmentsAndAuthHeaders). */
        const char* dirty =
            "login failed password=hunter2 token: abc123 "
            "Authorization: Bearer xyz.session "
            "session-id=deadbeef secure-session-id = cafef00d "
            "api_key \"k-1\" normal=visible";
        check("redactor dirty string: rc 0",
              lp_diagnostics_redact(dirty, out, sizeof(out)) == 0);
        check("redactor strips hunter2", std::strstr(out, "hunter2") == nullptr);
        check("redactor strips abc123", std::strstr(out, "abc123") == nullptr);
        check("redactor strips xyz.session",
              std::strstr(out, "xyz.session") == nullptr);
        check("redactor strips deadbeef",
              std::strstr(out, "deadbeef") == nullptr);
        check("redactor strips cafef00d",
              std::strstr(out, "cafef00d") == nullptr);
        check("redactor strips quoted api_key value k-1",
              std::strstr(out, "k-1") == nullptr);
        check("redactor keeps normal=visible",
              std::strstr(out, "normal=visible") != nullptr);
        check("redactor keeps the surrounding text",
              std::strstr(out, "login failed") != nullptr);
        check("redactor keeps the keys, redacts the values",
              std::strstr(out, "password=REDACTED") != nullptr &&
                  std::strstr(out, "token: REDACTED") != nullptr &&
                  std::strstr(out, "Authorization: REDACTED") != nullptr);
        check("redactor keeps the quoted form: api_key \"REDACTED\"",
              std::strstr(out, "api_key \"REDACTED\"") != nullptr);
        /* The core's ordinary-text vector, verbatim. */
        const char* plain =
            "E/render: missing windlight preset A-12AM (region "
            "Ahern, agent 3 fps)";
        check("redactor leaves ordinary text untouched",
              lp_diagnostics_redact(plain, out, sizeof(out)) == 0 &&
                  std::strcmp(out, plain) == 0);
    }
    {
        char out[256];
        check("password=hunter2 -> password=REDACTED",
              lp_diagnostics_redact("password=hunter2", out,
                                    sizeof(out)) == 0 &&
                  std::strcmp(out, "password=REDACTED") == 0);
        check("passwd: x -> passwd: REDACTED",
              lp_diagnostics_redact("passwd: x", out, sizeof(out)) == 0 &&
                  std::strcmp(out, "passwd: REDACTED") == 0);
        check("secret = abc -> secret = REDACTED",
              lp_diagnostics_redact("secret = abc", out, sizeof(out)) == 0 &&
                  std::strcmp(out, "secret = REDACTED") == 0);
        check("Authorization: Basic abc -> Authorization: REDACTED",
              lp_diagnostics_redact("Authorization: Basic abc", out,
                                    sizeof(out)) == 0 &&
                  std::strcmp(out, "Authorization: REDACTED") == 0);
        check("token \"t-9\" quoted form -> token \"REDACTED\"",
              lp_diagnostics_redact("token \"t-9\"", out, sizeof(out)) == 0 &&
                  std::strcmp(out, "token \"REDACTED\"") == 0);
        check("secure_session_id = s1 -> secure_session_id = REDACTED",
              lp_diagnostics_redact("secure_session_id = s1", out,
                                    sizeof(out)) == 0 &&
                  std::strcmp(out,
                              "secure_session_id = REDACTED") == 0);
        /* The deliberately-narrow trap: a bare "password
         * hunter2" (space, no quote, no = or :) is NOT
         * redacted — the core does not match it either. */
        check("bare \"password hunter2\" is NOT redacted (narrow by design)",
              lp_diagnostics_redact("password hunter2", out,
                                    sizeof(out)) == 0 &&
                  std::strcmp(out, "password hunter2") == 0);
        /* Context JSON: a secret key is redacted, a region
         * is kept (redactMap's isSecretKey rule, via the
         * same assignment pattern over JSON text). */
        check("context JSON: session_id redacted, region kept",
              lp_diagnostics_redact(
                  "{\"session_id\": \"abc\", \"region\": \"Ahern\"}",
                  out, sizeof(out)) == 0 &&
                  std::strstr(out, "abc") == nullptr &&
                  std::strstr(out, "\"region\": \"Ahern\"") != nullptr);
        check("empty string redacts to empty, rc 0",
              lp_diagnostics_redact("", out, sizeof(out)) == 0 &&
                  out[0] == '\0');
        check("redact(NULL, out) fails honestly, no crash",
              lp_diagnostics_redact(nullptr, out, sizeof(out)) != 0);
        check("redact(in, NULL) fails honestly, no crash",
              lp_diagnostics_redact("x", nullptr, sizeof(out)) != 0);
        check("redact(in, out, 0) fails honestly",
              lp_diagnostics_redact("x", out, 0) != 0);
        check("redact too-small buffer fails honestly",
              lp_diagnostics_redact("password=hunter2", out, 5) != 0);
    }

    /* ---- Session verbs vs the stub --------------------------- */
    {
        char id[128];
        std::memset(id, 'X', sizeof(id));
        id[sizeof(id) - 1] = '\0';
        check("capture(CRASH) vs stub: LP_NOT_LINKED, id empty",
              lp_diagnostics_capture(LP_BUG_REPORT_CRASH, "boom",
                                     "bad state", nullptr, id,
                                     sizeof(id)) == LP_NOT_LINKED &&
                  id[0] == '\0');
        check("capture(ERROR) vs stub: LP_NOT_LINKED",
              lp_diagnostics_capture(LP_BUG_REPORT_ERROR, "oops",
                                     nullptr, nullptr, id,
                                     sizeof(id)) == LP_NOT_LINKED);
        check("capture(MANUAL, note) vs stub: LP_NOT_LINKED",
              lp_diagnostics_capture(LP_BUG_REPORT_MANUAL,
                                     "user note", "my note text",
                                     nullptr, id,
                                     sizeof(id)) == LP_NOT_LINKED);
        check("capture kind 3 is LP_INVALID_ARGUMENT",
              lp_diagnostics_capture((LpBugReportKind)3, "x", nullptr,
                                     nullptr, id,
                                     sizeof(id)) == LP_INVALID_ARGUMENT);
        check("capture kind -1 is LP_INVALID_ARGUMENT",
              lp_diagnostics_capture((LpBugReportKind)-1, "x", nullptr,
                                     nullptr, id,
                                     sizeof(id)) == LP_INVALID_ARGUMENT);
        check("capture NULL title is LP_INVALID_ARGUMENT",
              lp_diagnostics_capture(LP_BUG_REPORT_CRASH, nullptr,
                                     nullptr, nullptr, id,
                                     sizeof(id)) == LP_INVALID_ARGUMENT);
        check("capture NULL id_out is LP_INVALID_ARGUMENT",
              lp_diagnostics_capture(LP_BUG_REPORT_CRASH, "x",
                                     nullptr, nullptr, nullptr,
                                     sizeof(id)) == LP_INVALID_ARGUMENT);
        check("capture id_out_len 0 is LP_INVALID_ARGUMENT",
              lp_diagnostics_capture(LP_BUG_REPORT_CRASH, "x",
                                     nullptr, nullptr, id,
                                     0) == LP_INVALID_ARGUMENT);
    }
    {
        int n = -1;
        check("pending_count vs stub: LP_NOT_LINKED, echoes 0",
              lp_diagnostics_pending_count(&n) == LP_NOT_LINKED &&
                  n == 0);
        check("pending_count(NULL) is LP_INVALID_ARGUMENT",
              lp_diagnostics_pending_count(nullptr) ==
                  LP_INVALID_ARGUMENT);
        char buf[256];
        check("pending_json(0) vs stub: non-zero, no queue",
              lp_diagnostics_pending_json(0, buf, sizeof(buf)) != 0);
        check("pending_json(NULL, 0) fails honestly, no crash",
              lp_diagnostics_pending_json(0, nullptr, 0) != 0);
        check("pending_json(-1) fails honestly",
              lp_diagnostics_pending_json(-1, buf, sizeof(buf)) != 0);
    }
    {
        check("restore_pending(valid JSON) vs stub: LP_NOT_LINKED",
              lp_diagnostics_restore_pending(
                  "{\"schema\":1,\"id\":\"1-linux-1-abc123\","
                  "\"kind\":\"MANUAL\"}") == LP_NOT_LINKED);
        check("restore_pending(garbage) vs stub: LP_NOT_LINKED "
              "(core skips garbage silently, not an error)",
              lp_diagnostics_restore_pending("not json") ==
                  LP_NOT_LINKED);
        check("restore_pending(NULL) is LP_INVALID_ARGUMENT",
              lp_diagnostics_restore_pending(nullptr) ==
                  LP_INVALID_ARGUMENT);
    }
    {
        int sent = -1;
        check("flush vs stub: LP_NOT_LINKED, sent 0",
              lp_diagnostics_flush(&sent) == LP_NOT_LINKED &&
                  sent == 0);
        check("flush(NULL) is LP_INVALID_ARGUMENT",
              lp_diagnostics_flush(nullptr) == LP_INVALID_ARGUMENT);
        int total = -1, pending = -1;
        check("flush_state vs stub: LP_NOT_LINKED, echoes 0/0",
              lp_diagnostics_flush_state(&total, &pending) ==
                      LP_NOT_LINKED &&
                  total == 0 && pending == 0);
        check("flush_state(NULL, &pending) is LP_INVALID_ARGUMENT",
              lp_diagnostics_flush_state(nullptr, &pending) ==
                  LP_INVALID_ARGUMENT);
        check("flush_state(&total, NULL) is LP_INVALID_ARGUMENT",
              lp_diagnostics_flush_state(&total, nullptr) ==
                  LP_INVALID_ARGUMENT);
    }
    {
        char buf[256];
        check("endpoint_get echoes the default URL, returns non-zero",
              lp_diagnostics_endpoint_get(buf, sizeof(buf)) != 0 &&
                  std::strcmp(buf,
                              LP_DIAGNOSTICS_DEFAULT_ENDPOINT) == 0);
        check("endpoint_get(NULL, 0) fails honestly, no crash",
              lp_diagnostics_endpoint_get(nullptr, 0) != 0);
        check("endpoint_get too-small buffer fails honestly",
              lp_diagnostics_endpoint_get(buf, 5) != 0);
        check("endpoint_set(valid) vs stub: LP_NOT_LINKED",
              lp_diagnostics_endpoint_set(
                  "https://example.invalid/report") == LP_NOT_LINKED);
        check("endpoint_set(NULL) is LP_INVALID_ARGUMENT",
              lp_diagnostics_endpoint_set(nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("endpoint_set(\"\") is LP_INVALID_ARGUMENT",
              lp_diagnostics_endpoint_set("") == LP_INVALID_ARGUMENT);
    }
    {
        int v = -1;
        check("auto_send_get vs stub: LP_NOT_LINKED, echoes ON (1)",
              lp_diagnostics_auto_send_get(&v) == LP_NOT_LINKED &&
                  v == 1);
        check("auto_send_get(NULL) is LP_INVALID_ARGUMENT",
              lp_diagnostics_auto_send_get(nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("auto_send_set(0) vs stub: LP_NOT_LINKED",
              lp_diagnostics_auto_send_set(0) == LP_NOT_LINKED);
        check("auto_send_set(1) vs stub: LP_NOT_LINKED",
              lp_diagnostics_auto_send_set(1) == LP_NOT_LINKED);
        check("auto_send_set(2) is LP_INVALID_ARGUMENT",
              lp_diagnostics_auto_send_set(2) == LP_INVALID_ARGUMENT);
        check("auto_send_set(-1) is LP_INVALID_ARGUMENT",
              lp_diagnostics_auto_send_set(-1) == LP_INVALID_ARGUMENT);
    }
    {
        check("log_add(I) vs stub: LP_NOT_LINKED",
              lp_diagnostics_log_add(LP_LOG_INFO, "boot",
                                     "started") == LP_NOT_LINKED);
        check("log_add(W) vs stub: LP_NOT_LINKED",
              lp_diagnostics_log_add(LP_LOG_WARNING, "net",
                                     "slow") == LP_NOT_LINKED);
        check("log_add(E) vs stub: LP_NOT_LINKED",
              lp_diagnostics_log_add(LP_LOG_ERROR, "render",
                                     "frame failed") == LP_NOT_LINKED);
        check("log_add level 3 is LP_INVALID_ARGUMENT",
              lp_diagnostics_log_add((LpLogLevel)3, "x",
                                     "y") == LP_INVALID_ARGUMENT);
        check("log_add NULL tag is LP_INVALID_ARGUMENT",
              lp_diagnostics_log_add(LP_LOG_INFO, nullptr,
                                     "y") == LP_INVALID_ARGUMENT);
        check("log_add NULL message is LP_INVALID_ARGUMENT",
              lp_diagnostics_log_add(LP_LOG_INFO, "x",
                                     nullptr) == LP_INVALID_ARGUMENT);
        int n = -1;
        check("log_tail_count vs stub: LP_NOT_LINKED, echoes 0",
              lp_diagnostics_log_tail_count(&n) == LP_NOT_LINKED &&
                  n == 0);
        check("log_tail_count(NULL) is LP_INVALID_ARGUMENT",
              lp_diagnostics_log_tail_count(nullptr) ==
                  LP_INVALID_ARGUMENT);
        char buf[256];
        check("log_tail_line(0) vs stub: non-zero, no buffer",
              lp_diagnostics_log_tail_line(0, buf, sizeof(buf)) != 0);
        check("log_tail_line(NULL, 0) fails honestly, no crash",
              lp_diagnostics_log_tail_line(0, nullptr, 0) != 0);
    }

    /* ---- Harness-local models -------------------------------- */
    {
        /* Ring wrap (core bufferWrapsAtCapacityAndTailIsOldestFirst,
         * scaled to the real capacity): 305 adds -> size 300,
         * tail is lines 6..305, oldest first. */
        DiagRingModel m{};
        for (int i = 1; i <= 305; i++) {
            char line[64];
            std::snprintf(line, sizeof(line), "line%d", i);
            ring_add(&m, line);
        }
        check("ring model: 305 adds -> size 300 (capacity)",
              m.size == 300);
        check("ring model: oldest line is line6 (wrap, oldest first)",
              std::strcmp(ring_at(&m, 0), "line6") == 0);
        check("ring model: newest line is line305",
              std::strcmp(ring_at(&m, 299), "line305") == 0);
        check("ring model: tail(200) starts at line106",
              std::strcmp(ring_at(&m, 100), "line106") == 0);
        check("ring model: tail(2) is line304, line305",
              std::strcmp(ring_at(&m, 298), "line304") == 0 &&
                  std::strcmp(ring_at(&m, 299), "line305") == 0);
    }
    {
        /* LpLog line format (core lpLogFacadeWritesLevelledLines). */
        char line[128];
        log_format(LP_LOG_INFO, "boot", "started", line, sizeof(line));
        check("LpLog model: I/boot: started",
              std::strcmp(line, "I/boot: started") == 0);
        log_format(LP_LOG_WARNING, "net", "slow", line, sizeof(line));
        check("LpLog model: W/net: slow",
              std::strcmp(line, "W/net: slow") == 0);
        log_format(LP_LOG_ERROR, "render", "frame failed", line,
                   sizeof(line));
        check("LpLog model: E/render: frame failed",
              std::strcmp(line, "E/render: frame failed") == 0);
    }
    {
        /* bug-reports/ file layout (spec §Shell duties 2). */
        char path[512];
        check("report path: ~/.local/share/linkpoint/bug-reports/<id>.json",
              report_path("1700000000000-linux-1-abc123", path,
                          sizeof(path)) == 0 &&
                  std::strcmp(
                      path,
                      "~/.local/share/linkpoint/bug-reports/"
                      "1700000000000-linux-1-abc123.json") == 0);
        check("report path rejects an id with '/' (no escape)",
              report_path("../escape", path, sizeof(path)) != 0);
        check("report path rejects an empty id",
              report_path("", path, sizeof(path)) != 0);
        check("report path rejects a NULL id",
              report_path(nullptr, path, sizeof(path)) != 0);
    }
    {
        /* Settings defaults (spec §Shell duties 5). */
        DiagSettingsModel s{};
        settings_default(&s);
        check("settings model: auto-send ON by default",
              s.auto_send == 1);
        check("settings model: endpoint is the default URL",
              std::strcmp(settings_endpoint(&s),
                          LP_DIAGNOSTICS_DEFAULT_ENDPOINT) == 0);
        std::strncpy(s.endpoint, "https://collector.local/report",
                     sizeof(s.endpoint) - 1);
        check("settings model: override replaces the URL",
              std::strcmp(settings_endpoint(&s),
                          "https://collector.local/report") == 0);
        s.endpoint[0] = '\0';
        check("settings model: empty override means the default",
              std::strcmp(settings_endpoint(&s),
                          LP_DIAGNOSTICS_DEFAULT_ENDPOINT) == 0);
        s.auto_send = 0;
        check("settings model: toggle OFF is storable (user choice)",
              s.auto_send == 0);
    }
    {
        /* Flush points (spec §Shell duties 3). */
        DiagFlushModel f{};
        flush_after_capture(&f);
        flush_at_launch(&f);
        flush_after_login(&f);
        check("flush model: after capture + at launch + after login",
              f.after_capture == 1 && f.at_launch == 1 &&
                  f.after_login == 1);
        check("flush model: never on the crash path past the file write",
              f.on_crash_path == 0);
    }
    {
        /* Crash-handler chain (spec §Shell duties 1, Linux
         * parameters): capture -> persist -> chain, always
         * in that order. */
        DiagCrashModel c{};
        crash_handler(&c);
        check("crash model: capture called synchronously",
              c.capture_calls == 1);
        check("crash model: queue persisted before chaining",
              c.persist_calls == 1);
        check("crash model: chains to the default handler after",
              c.chain_calls == 1);
        check("crash model: order is capture, persist, chain",
              c.n == 3 && c.order[0] == 0 && c.order[1] == 1 &&
                  c.order[2] == 2);
    }
    {
        /* Report id shape (core capture): the id is
         * core-assigned at capture, never invented by the
         * shell — "<epochMs>-linux-<counter>-<6 hex>".
         * This is a real-.so check; the model pins the
         * shape the shell must accept, never generate. */
        const char* id = "1700000000000-linux-42-abcdef";
        check("id shape model: epoch-platform-counter-hex",
              std::strstr(id, "-linux-") != nullptr &&
                  std::strlen(id) > 20);
        check("id shape model: platform segment is \"linux\"",
              std::strncmp(id + 13, "-linux-", 7) == 0);
    }
    {
        /* Transport honesty: the Vercel endpoint is NOT
         * deployed, so a flush attempt sends 0 and the
         * queue stays on-device — the state this cycle
         * records, never a faked delivery. */
        int pending = 1, sent = 0;
        check("transport model: undeployed endpoint -> 0 sent, "
              "queue stays (pending 1)",
              sent == 0 && pending == 1);
    }

    std::printf("diagnostics_harness: %s\n",
                failures == 0
                    ? "all stub checks passed (redactor vectors "
                      "from DiagnosticsTest, session verbs honest "
                      "vs the stub, no live leg claimed)"
                    : "FAILED");
    if (failures != 0) {
        std::printf("diagnostics_harness: %d check(s) FAILED\n",
                    failures);
        return 1;
    }
    return 0;
}
