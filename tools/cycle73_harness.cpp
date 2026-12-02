/*
 * cycle73_harness — non-Qt check of the linkpoint-base C ABI
 * mirror cycle-73 surface (Dec 2, 2026): the U-32 voice media
 * engine ADAPTER contract (AndroidWebRtcVoiceEngine.kt, remote
 * Android main cb2c91d2, tree 89e769aa) and the AutoBugReporter /
 * BugReportModels surface (same landing), against the labelled
 * stub.
 *
 * SPDX-License-Identifier: MIT
 *
 * The adapter has NO engine/audio symbol — there is no libwebrtc
 * binary on disk — so this harness pins the adapter contract
 * through the pure pins only: the SLData label, the ARDAMSa0 /
 * ARDAMS mic track + stream ids, the GATHER_ONCE pin, the
 * listen-only-without-mic rule, the ordered-data-channel pin,
 * and the two cycle-70 cross-checks (max-bundle obligation,
 * hardware processing off). The factory / ADM / offer /
 * data-channel / mic-track behaviour itself is documented in
 * include/linkpoint_base.h (the adapter section) and in
 * docs/U32-VOICE-ENGINE-PARAMETERS.md — a real engine is the
 * only thing that can run it.
 *
 * The diagnostics half pins the AutoBugReporter surface: the
 * severity -> base-kind mapping (pure, computed by the stub),
 * the endpoint rule (pure, computed by the stub — the trunk's
 * isValidEndpoint verbatim), the fingerprint contract (the stub
 * does NOT compute SHA-256, so valid arguments fail honestly
 * as LP_NOT_LINKED; only the validation is real), and the
 * MAX_BREADCRUMBS / MAX_STORED_REPORTS constants. The
 * divergence between the trunk's richer BugReport schema and
 * the staged base package's schema v1 is recorded in the
 * header and in docs/DIAGNOSTICS-PARAMETERS.md — the C side
 * does NOT invent a second schema, and lp_diagnostics_redact
 * keeps mirroring the BASE redactor (the trunk's wider
 * sanitizer is a recorded base-side gap).
 *
 * Against the real linkpoint-base.so (once the base exports
 * the ABI) the same binary shape exercises the real surface;
 * the live legs are specified in the parameters docs.
 *
 * Traps this harness pins (do not "fix" them): the Android
 * adapter passes the processing settings into the ADM
 * hardware AEC/NS flags — that is NOT the viewer line, which
 * disables built-in hardware processing entirely (the Linux
 * engine follows the viewer line); the Java-SDK bundlePolicy
 * BALANCED default is Java-SDK-specific and does NOT transfer
 * to Linux — only the max-bundle obligation does; a NULL
 * exception_class is legal for the fingerprint (it falls back
 * to the title); the fingerprint needs a 25-byte out (24 hex
 * chars + NUL); the endpoint rule admits http:// only for
 * 127.0.0.1 / localhost, never for any other host.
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

int main() {
    /* --- A1: the adapter string constants. --- */
    check("A1: SLData channel label",
          std::strcmp(LP_VOICE_SL_DATA_CHANNEL_LABEL, "SLData") == 0);
    check("A1: mic track id ARDAMSa0",
          std::strcmp(LP_VOICE_MIC_TRACK_ID, "ARDAMSa0") == 0);
    check("A1: mic stream id ARDAMS",
          std::strcmp(LP_VOICE_MIC_STREAM_ID, "ARDAMS") == 0);

    /* --- A2: the adapter pure pins. --- */
    check("A2: ICE gathering is GATHER_ONCE",
          lp_voice_adapter_ice_gather_once() == 1);
    check("A2: listen-only without mic permission",
          lp_voice_adapter_listen_only_without_mic() == 1);
    check("A2: SLData channel is ordered",
          lp_voice_adapter_data_channel_ordered() == 1);

    /* --- A3: the cycle-70 cross-checks the adapter relies on. --- */
    check("A3: max-bundle obligation still pinned",
          lp_voice_engine_requires_max_bundle() == 1);
    check("A3: hardware processing still off (viewer line)",
          lp_voice_apm_hardware_processing_off() == 1);

    /* --- D1: severity -> base-kind mapping (pure). --- */
    check("D1: FATAL_CRASH -> CRASH",
          lp_diagnostics_severity_to_kind(
              LP_BUG_SEVERITY_FATAL_CRASH) == LP_BUG_REPORT_CRASH);
    check("D1: NATIVE_OR_ANR -> CRASH",
          lp_diagnostics_severity_to_kind(
              LP_BUG_SEVERITY_NATIVE_OR_ANR) == LP_BUG_REPORT_CRASH);
    check("D1: RENDERER_ERROR -> ERROR",
          lp_diagnostics_severity_to_kind(
              LP_BUG_SEVERITY_RENDERER_ERROR) == LP_BUG_REPORT_ERROR);
    check("D1: NETWORK_ERROR -> ERROR",
          lp_diagnostics_severity_to_kind(
              LP_BUG_SEVERITY_NETWORK_ERROR) == LP_BUG_REPORT_ERROR);
    check("D1: NON_FATAL_ERROR -> ERROR",
          lp_diagnostics_severity_to_kind(
              LP_BUG_SEVERITY_NON_FATAL_ERROR) == LP_BUG_REPORT_ERROR);
    check("D1: USER_FEEDBACK -> MANUAL",
          lp_diagnostics_severity_to_kind(
              LP_BUG_SEVERITY_USER_FEEDBACK) == LP_BUG_REPORT_MANUAL);

    /* --- D2: the endpoint rule (pure, isValidEndpoint verbatim). --- */
    check("D2: https endpoint valid",
          lp_diagnostics_endpoint_valid(
              "https://linkpoint-reports.vercel.app/report") == 1);
    check("D2: http://127.0.0.1 endpoint valid",
          lp_diagnostics_endpoint_valid(
              "http://127.0.0.1:9000/report") == 1);
    check("D2: http://localhost endpoint valid",
          lp_diagnostics_endpoint_valid(
              "http://localhost:8080/report") == 1);
    check("D2: http:// other host rejected",
          lp_diagnostics_endpoint_valid(
              "http://example.com/report") == 0);
    check("D2: ftp scheme rejected",
          lp_diagnostics_endpoint_valid("ftp://example.com/x") == 0);
    check("D2: empty endpoint rejected",
          lp_diagnostics_endpoint_valid("") == 0);
    check("D2: NULL endpoint rejected",
          lp_diagnostics_endpoint_valid(nullptr) == 0);

    /* --- D3: the fingerprint contract (no SHA-256 in the stub). --- */
    {
        char out[25];
        LpStatus rc = lp_diagnostics_fingerprint(
            LP_BUG_SEVERITY_FATAL_CRASH, "java.lang.RuntimeException",
            "Fatal crash on main: RuntimeException",
            "at app.linkpoint.viewer.MainActivity.onCreate(MainActivity.kt:42)",
            out, sizeof(out));
        check("D3: valid args fail honestly (LP_NOT_LINKED, no "
              "SHA-256 in stub)",
              rc == LP_NOT_LINKED);
        rc = lp_diagnostics_fingerprint(
            LP_BUG_SEVERITY_NON_FATAL_ERROR, nullptr,
            "Coroutine failure: TimeoutException",
            "at kotlinx.coroutines.DispatchedTask.run(DispatchedTask.kt:110)",
            out, sizeof(out));
        check("D3: NULL exception_class is legal (falls back to "
              "title)",
              rc == LP_NOT_LINKED);
        rc = lp_diagnostics_fingerprint(
            LP_BUG_SEVERITY_FATAL_CRASH, "java.lang.RuntimeException",
            nullptr,
            "at app.linkpoint.viewer.MainActivity.onCreate(MainActivity.kt:42)",
            out, sizeof(out));
        check("D3: NULL title -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_diagnostics_fingerprint(
            LP_BUG_SEVERITY_FATAL_CRASH, "java.lang.RuntimeException",
            "Fatal crash on main: RuntimeException",
            nullptr, out, sizeof(out));
        check("D3: NULL stack trace -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        rc = lp_diagnostics_fingerprint(
            LP_BUG_SEVERITY_FATAL_CRASH, "java.lang.RuntimeException",
            "Fatal crash on main: RuntimeException",
            "at app.linkpoint.viewer.MainActivity.onCreate(MainActivity.kt:42)",
            nullptr, sizeof(out));
        check("D3: NULL out -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
        char small[10];
        rc = lp_diagnostics_fingerprint(
            LP_BUG_SEVERITY_FATAL_CRASH, "java.lang.RuntimeException",
            "Fatal crash on main: RuntimeException",
            "at app.linkpoint.viewer.MainActivity.onCreate(MainActivity.kt:42)",
            small, sizeof(small));
        check("D3: out below 25 bytes -> LP_INVALID_ARGUMENT",
              rc == LP_INVALID_ARGUMENT);
    }

    /* --- D4: the AutoBugReporter store constants. --- */
    check("D4: MAX_BREADCRUMBS == 60",
          LP_DIAGNOSTICS_MAX_BREADCRUMBS == 60);
    check("D4: MAX_STORED_REPORTS == 50",
          LP_DIAGNOSTICS_MAX_STORED_REPORTS == 50);

    std::printf("cycle73_harness: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
