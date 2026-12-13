/* Mirror cycle 506: Android PR #376 login HTTP reply
 * size limit. Qt-free exact contract, Linux desktop
 * (mouse/keyboard, multi-window, Filament Vulkan over
 * linkpoint-base linuxX64/linuxArm64 .so C ABI) --
 * translation, never copy.
 * Android origin: PR #376 merge
 * 3b4a2710b35d61ae411377778a2ab1db1a2e4e68, head
 * 7ccdf21ecce693a9d8294434ca257495488ca3cf, base
 * 28352ca33f9d7920df752dbf8eb8920a63d156ed, 4 commits,
 * 7 files +384/-60, read exact via PAT (gh.py GET
 * pulls/376 + pulls/376/files + contents Http.kt/Caps.kt
 * at merge/main b90f15c1, GH_LIMIT=1000000, uppercase).
 * Credits cycle-455 HttpResponseCap.h (bounded readers
 * -- typed in place below, not duplicated) and
 * cycle-503 LoginSeedCaps.h (cap values). Camera-
 * bookmark Linux leg still owed; not claimed here.
 *
 * D-C506-1: cap values are ALREADY c503 values; the PR
 * body is stale and must not regress them. At PR base
 * LoginClient.MAX_XMLRPC_RESPONSE_BYTES was already
 * internal 16 MiB (ce10de8b), Caps seed/EventQueue
 * already 8 MiB each, small capability + grid-info
 * 1 MiB. PR #376 only widens MAX_XMLRPC internal ->
 * public const and re-documents it (new-user
 * inventory-skeleton/inventory-skel-lib Library tree,
 * starter outfits, buddy-list, gestures,
 * global-textures routinely exceed 1 MiB). It does NOT
 * set any 4 MiB capability cap despite its body text;
 * Caps.kt at merge/main still reads seed 8 / event 8 /
 * small 1 MiB. Linux keeps 16/8/8/1/1 exactly.
 * D-C506-2: typed oversize failure. New
 * HttpResponseTooLargeException : IOException carries
 * maxBytes (Int) + declaredLength (Long, default -1)
 * and message: declared > max -> "HTTP response body
 * length <declared> exceeds limit of <max> bytes",
 * else "HTTP response body exceeded limit of <max>
 * bytes"; a caller-supplied message overrides. Generic
 * IOException catchers keep working. Linux:
 * httpcap::HttpResponseTooLarge : std::runtime_error
 * with the same fields/messages, thrown in place by
 * readBoundedBytes (declared + streamed),
 * readBoundedFixedLength, readChunkedBody (custom
 * "Chunked HTTP response exceeded limit of <max>
 * bytes", declared -1), CachingHttp cache-hit guard
 * (declared = cached size, custom "Cached HTTP
 * response body (<n> bytes) exceeds limit of <max>
 * bytes") and the c455 declared-length check.
 * D-C506-3: login cap is a parameter with structured
 * failure. LoginClient.login(..., maxResponseBytes =
 * MAX_XMLRPC_RESPONSE_BYTES = 16 MiB) requires
 * maxResponseBytes >= 0 ("maxResponseBytes must be
 * non-negative: <n>") before URL validation, passes it
 * to every indeterminate-redirect hop's http.post, and
 * catches ONLY that post's HttpResponseTooLargeException
 * -> LoginFailure(reason="response_too_large",
 * code="response_too_large", mfaRequired=false,
 * message="The login server's response exceeded the
 * maximum supported size (<formatByteLimit(maxBytes)>).")
 * No retry, no crash, credentials never in the message.
 * D-C506-4: formatByteLimit exact. Exact MiB multiple
 * -> "<n> MiB"; other >= 1 MiB -> one decimal
 * Locale.US "<x.x> MiB"; exact KiB multiple below
 * 1 MiB -> "<n> KiB"; everything else "<n> bytes"
 * (so 1536 -> "1536 bytes", 0 -> "0 bytes").
 * D-C506-5: seed/event caps are parameters too.
 * Caps.fetchWithFeatures + Caps.fetch gain
 * maxResponseBytes = MAX_SEED_RESPONSE_BYTES (8 MiB),
 * fetch delegates it; EventQueue gains a constructor
 * maxResponseBytes = MAX_EVENT_QUEUE_RESPONSE_BYTES
 * (8 MiB) used on every long-poll POST. Oversize there
 * propagates as the typed exception -- no structured
 * mapping, no retry change. Linux validates every cap
 * parameter non-negative at the seam (see defects).
 * D-C506-6: Linux desktop translation. Qt login dialog
 * (mouse/keyboard, Esc cancels, focus returns to the
 * form, AT-SPI status) surfaces response_too_large as
 * a deterministic, non-retryable failure naming the
 * formatted cap; the streaming reader aborts on
 * crossing (c503 plan), declared Content-Length is
 * judged before reading, exact-cap accepts, cap+1
 * rejects, error-status bodies stay 64 KiB effective.
 * No user setting exposes these caps. Qt wiring is
 * pending -- contract-only, labelled; no Qt surface in
 * src/ consumes this yet, so none is faked.
 *
 * Defects/gaps recorded, NOT copied (9):
 * 1. PR body claims 1->16 MiB and a 4 MiB capability
 *    cap; the diff does neither (already 16/8/8/1).
 *    Mirroring the body would regress seed/event.
 * 2. Caps/EventQueue parameters have no require():
 *    a negative cap reaches the transport. Linux
 *    requires non-negative on all three parameters.
 * 3. Login catches only http.post; a TooLarge from any
 *    other step escapes unmapped, and an error-status
 *    body reports the 64 KiB effective cap as the
 *    "maximum supported size". Recorded, not hidden.
 * 4. formatByteLimit is coarse (1536 -> bytes, one
 *    decimal MiB) and hardcoded English, unlocalized.
 * 5. Streamed/chunked failures lose declaredLength
 *    (-1), indistinguishable from unknown length.
 * 6. CachingHttp types only the cache-hit path and
 *    does not evict the oversize entry; a miss relies
 *    on the delegate transport typing its own failure.
 * 7. Android tests use ephemeral socket servers, never
 *    probe exact-cap/cap+1, negative seed/event caps,
 *    or the format table; large payloads are >1 MiB,
 *    nowhere near the 16 MiB boundary. Not copied:
 *    this harness is socket-free and boundary-exact.
 * 8. maxResponseBytes = 0 is allowed (empty body only)
 *    with no warning; still a hard fail above cap with
 *    no fallback or telemetry beyond the code string.
 * 9. MAX_XMLRPC widened to public for tests/callers;
 *    Linux keeps values in the policy headers only.
 */
#ifndef LINKPOINT_LINUX_LOGIN_REPLY_LIMIT_H
#define LINKPOINT_LINUX_LOGIN_REPLY_LIMIT_H

#include <cstdint>
#include <string>
#include "linkpoint_linux/HttpResponseCap.h"
#include "linkpoint_linux/LoginSeedCaps.h"

namespace linkpoint {
namespace loginreply {

inline constexpr const char* kMergeSha =
    "3b4a2710b35d61ae411377778a2ab1db1a2e4e68";
inline constexpr const char* kHeadSha =
    "7ccdf21ecce693a9d8294434ca257495488ca3cf";
inline constexpr int32_t kPrNumber = 376;
inline constexpr int32_t kSliceFiles = 7;
inline constexpr int32_t kAdditions = 384;
inline constexpr int32_t kDeletions = 60;
inline constexpr int32_t kCommits = 4;
inline constexpr int32_t kDefectCount = 9;

/* D-C506-1: values unchanged from c503. */
inline constexpr int32_t kLoginCapBytes =
    logincaps::kLoginCapBytes; /* 16 MiB */
inline constexpr int32_t kSeedCapBytes =
    logincaps::kSeedCapBytes; /* 8 MiB, not 4 */
inline constexpr int32_t kEventQueueCapBytes =
    logincaps::kEventQueueCapBytes; /* 8 MiB */
inline constexpr int32_t kSmallCapBytes =
    logincaps::kSmallCapBytes; /* 1 MiB */
inline constexpr int32_t kGridInfoCapBytes =
    logincaps::kGridInfoCapBytes; /* 1 MiB */

/* D-C506-5: parameter defaults, exact. */
struct CapParams {
  int32_t login = kLoginCapBytes;
  int32_t seed = kSeedCapBytes;
  int32_t eventQueue = kEventQueueCapBytes;
};

/* D-C506-3/5: login requires non-negative upstream;
 * Linux applies the same guard to seed/event (defect
 * 2). Message exact. */
inline void requireCapParam(int32_t maxResponseBytes) {
  httpcap::requireNonNegativeCap(maxResponseBytes);
}
inline CapParams validated(CapParams p) {
  requireCapParam(p.login);
  requireCapParam(p.seed);
  requireCapParam(p.eventQueue);
  return p;
}

/* D-C506-4: formatByteLimit, exact incl. coarseness.
 * One-decimal MiB rounds half-up (Java Formatter). */
inline std::string formatByteLimit(int32_t bytes) {
  const int32_t kMiB = 1024 * 1024;
  if (bytes >= kMiB && bytes % kMiB == 0)
    return std::to_string(bytes / kMiB) + " MiB";
  if (bytes >= kMiB) {
    int64_t tenths =
        ((int64_t)bytes * 10 + kMiB / 2) / kMiB;
    return std::to_string(tenths / 10) + "." +
           std::to_string(tenths % 10) + " MiB";
  }
  if (bytes >= 1024 && bytes % 1024 == 0)
    return std::to_string(bytes / 1024) + " KiB";
  return std::to_string(bytes) + " bytes";
}

/* D-C506-3: structured login failure, exact fields. */
struct LoginFailure {
  std::string reason;
  std::string code;
  bool mfaRequired;
  std::string message;
};
inline LoginFailure loginFailureForTooLarge(
    const httpcap::HttpResponseTooLarge& e) {
  return {"response_too_large", "response_too_large",
          false,
          "The login server's response exceeded the "
          "maximum supported size (" +
              formatByteLimit(e.maxBytes) + ")."};
}

/* Post verdict under a caller cap + status: declared
 * judged first, streamed second, exact cap accepts;
 * error statuses use the 64 KiB effective cap (c455),
 * which is also the maxBytes a failure then reports
 * (defect 3, recorded). */
enum class Verdict : int32_t {
  Accept = 0,
  RejectDeclared = 1,
  RejectStreamed = 2,
};
inline Verdict verdict(int32_t status, int32_t cap,
                       int64_t declaredLength,
                       int64_t streamedBytes) {
  requireCapParam(cap);
  int64_t eff = httpcap::effectiveResponseCap(status, cap);
  if (declaredLength > eff) return Verdict::RejectDeclared;
  if (streamedBytes > eff) return Verdict::RejectStreamed;
  return Verdict::Accept;
}
inline bool accepts(int32_t status, int32_t cap,
                    int64_t declaredLength,
                    int64_t streamedBytes) {
  return verdict(status, cap, declaredLength,
                 streamedBytes) == Verdict::Accept;
}

/* Deterministic failure: identical retry re-downloads
 * the identical oversize body. */
inline bool autoRetryOnTooLarge() { return false; }
inline bool mfaRequiredOnTooLarge() { return false; }

inline bool planOk(bool capsUnchanged, bool typedFailure,
                   bool loginParam, bool structuredFailure,
                   bool formatExact, bool seedEventParams,
                   bool boundaryExact, bool error64k,
                   bool noAutoRetry, bool qtStreamingAbort) {
  return capsUnchanged && typedFailure && loginParam &&
         structuredFailure && formatExact &&
         seedEventParams && boundaryExact && error64k &&
         noAutoRetry && qtStreamingAbort;
}

}  // namespace loginreply
}  // namespace linkpoint
#endif
