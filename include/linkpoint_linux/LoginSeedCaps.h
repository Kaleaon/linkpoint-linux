/* Mirror cycle 503: Android ce10de8b login/seed caps.
 * Qt-free exact contract, Linux desktop (mouse/keyboard,
 * multi-window, Filament Vulkan over linkpoint-base
 * linuxX64/linuxArm64 .so C ABI) -- translation, never copy.
 * Android origin: ce10de8b0f92966eebae48862e3580ef50c76f40
 * "fix(login): raise login/seed response caps so large
 * accounts can connect", parent bca61a0a, in delta
 * bca61a0a..8707335d (8 commits, 15 files; this slice is
 * Login.kt +7/-1, Caps.kt +11/-2, LoginResponseCapTest.kt
 * +132), read exact via PAT (gh.py GET compare + commits/
 * ce10de8b + contents Http.kt/Caps.kt at 8707335d,
 * GH_LIMIT=1000000, uppercase). Other delta slices (LSL
 * editor, shared texture cache, CI) are NOT this chunk.
 * Credits cycle-455 HttpResponseCap.h (bounded readers,
 * effective error cap, domain table -- updated in place
 * below, not duplicated). Camera-bookmark Linux leg still
 * owed separately; not expanded here.
 *
 * D-C503-1: XML-RPC login cap 1 MiB -> 16 MiB exact.
 * LoginClient.MAX_XMLRPC_RESPONSE_BYTES was private
 * 1*1024*1024, now internal 16*1024*1024, matching
 * Http.DEFAULT_MAX_RESPONSE_BYTES. Rationale exact: the
 * login_to_simulator reply carries account-scaled payloads
 * (inventory skeleton, buddy list, gestures); a large Agni
 * account legitimately exceeds 1 MiB and was blocked
 * outright ("HTTP response body exceed limit of 1048576
 * bytes", Erin on 2.0.247). Still bounded, not unlimited.
 * Linux: Domain::LoginXmlRpc now returns 16 MiB; the Qt
 * login flow passes it explicitly per request, never by
 * raising a global default for every reply.
 * D-C503-2: seed + EventQueueGet caps 8 MiB exact.
 * New Caps.MAX_SEED_RESPONSE_BYTES = 8*1024*1024 wired
 * into Caps.fetchWithFeatures (30_000 ms timeout, LLSD
 * POST, fetch() delegates), and
 * Caps.MAX_EVENT_QUEUE_RESPONSE_BYTES = 8*1024*1024 wired
 * into EventQueue's long-poll POST (pollTimeoutMs default
 * 45_000). Seed embeds the full capability map plus inline
 * SimulatorFeatures; an event batch scales with queued
 * activity. Linux: new Domain::Seed (appended value 13,
 * existing domain values unchanged) and Domain::EventQueue
 * both return 8 MiB.
 * D-C503-3: small fixed-shape replies stay 1 MiB exact.
 * Caps.MAX_CAPABILITY_RESPONSE_BYTES stays 1*1024*1024
 * (SetDisplayName, SimulatorFeatures, GetDisplayNames,
 * legacy material per the Android comment; code search at
 * 8707335d confirms remaining users Caps.kt,
 * LegacyMaterial.kt, DisplayNameCache.kt) and
 * LoginClient.MAX_GRID_INFO_RESPONSE_BYTES stays private
 * 1*1024*1024 for /get_grid_info. The raise is per-domain,
 * never a blanket capability raise: Domain::Capability,
 * GridInfo, GridMetadata, VoiceSignaling, MaterialWriter
 * keep 1 MiB.
 * D-C503-4: boundary + enforcement semantics exact.
 * readBoundedBytes rejects declaredLength > maxBytes
 * before reading, streams 8 KiB chunks, throws the moment
 * the streamed total exceeds maxBytes; exactly-at-cap
 * succeeds, cap+1 fails, a spoofed small declared length
 * does not weaken the streamed check, and no untrusted
 * declared length is pre-allocated (initial capacity
 * min(declared,65536) / min(max,8192)). effectiveResponseCap
 * still caps status>=400 bodies at min(caller,64 KiB), so
 * a 16/8 MiB domain cap never admits a 16/8 MiB error body.
 * Linux Qt wiring (pending, contract-only): QNetworkReply
 * readyRead streaming with abort() on crossing, declared
 * Content-Length checked first, readBufferSize bounded,
 * never readAll() unbounded.
 * D-C503-5: regression vectors exact + strengthened.
 * Android test: 6000-folder skeleton >1 MiB logs in and
 * records lastMaxResponseBytes == MAX_XMLRPC (16 MiB);
 * seed body with 1200*1024 padding >1 MiB fetches and
 * records MAX_SEED, MAX_EVENT_QUEUE > 1 MiB asserted;
 * 1 MiB+1 against MAX_CAPABILITY throws IOException.
 * Linux harness reproduces the >1 MiB crossings and adds
 * the exact-cap / cap+1 boundaries Android omitted.
 * D-C503-6: Linux desktop translation. Login progress is a
 * cancellable QDialog/QProgressDialog (Esc cancels, focus
 * returns to the login form, AT-SPI status text names the
 * phase, never the password); a cap rejection is a
 * deterministic failure -- no automatic retry loop, the
 * error names reply kind + cap + declared size when known
 * so a still-too-large account is diagnosable; seed/event
 * caps apply in the base .so session layer, the shell only
 * surfaces status. No setting exposes these caps as user
 * tunables (Android has none).
 *
 * Defects/gaps recorded, NOT copied (8):
 * 1. Android tests never probe exact 16/8 MiB or cap+1;
 *    EventQueue is asserted only as a constant, no poll.
 * 2. /get_grid_info 1 MiB retention is untested upstream.
 * 3. Small-cap test calls readBoundedBytes directly, not
 *    the SetDisplayName/GetDisplayNames/material call sites.
 * 4. Fake transport bypasses effectiveResponseCap, so the
 *    64 KiB error-body rule is untested on these paths.
 * 5. Seed fixture pads an unknown "Padding" key -- parser
 *    tolerance, not a realistic large seed shape.
 * 6. MAX_XMLRPC widened private->internal for the test;
 *    Linux keeps the constant in the policy header only.
 * 7. Still a hard fail above 16/8 MiB with no fallback,
 *    telemetry, or distinct user-facing diagnosis upstream.
 * 8. Body + parsed-tree copies coexist (memory multiplies);
 *    other account-scaled 1 MiB cap RPCs were not audited
 *    in this slice. Linux records both, invents neither a
 *    streaming parser nor new caps here.
 */
#ifndef LINKPOINT_LINUX_LOGIN_SEED_CAPS_H
#define LINKPOINT_LINUX_LOGIN_SEED_CAPS_H

#include <cstdint>
#include <string>
#include "linkpoint_linux/HttpResponseCap.h"

namespace linkpoint {
namespace logincaps {

inline constexpr const char* kAndroidCommit =
    "ce10de8b0f92966eebae48862e3580ef50c76f40";
inline constexpr int32_t kSliceFiles = 3;
inline constexpr int32_t kOldCapBytes = 1 * 1024 * 1024;
inline constexpr int32_t kLoginCapBytes = 16 * 1024 * 1024;
inline constexpr int32_t kSeedCapBytes = 8 * 1024 * 1024;
inline constexpr int32_t kEventQueueCapBytes =
    8 * 1024 * 1024;
inline constexpr int32_t kSmallCapBytes = 1 * 1024 * 1024;
inline constexpr int32_t kGridInfoCapBytes = 1 * 1024 * 1024;
inline constexpr int32_t kSeedTimeoutMs = 30000;
inline constexpr int32_t kEventPollTimeoutMs = 45000;
inline constexpr int32_t kDefectCount = 8;

enum class ReplyKind : int32_t {
  LoginXmlRpc = 0,
  GridInfo = 1,
  Seed = 2,
  EventQueue = 3,
  SmallCapability = 4, /* SetDisplayName/SimulatorFeatures/
                          GetDisplayNames/legacy material */
};

inline int32_t capFor(ReplyKind kind) {
  switch (kind) {
    case ReplyKind::LoginXmlRpc: return kLoginCapBytes;
    case ReplyKind::Seed: return kSeedCapBytes;
    case ReplyKind::EventQueue:
      return kEventQueueCapBytes;
    case ReplyKind::GridInfo: return kGridInfoCapBytes;
    case ReplyKind::SmallCapability:
    default: return kSmallCapBytes;
  }
}

/* Account-scaled replies are exactly the three raised
 * domains; fixed-shape replies never scale with account. */
inline bool isAccountScaled(ReplyKind kind) {
  return kind == ReplyKind::LoginXmlRpc ||
         kind == ReplyKind::Seed ||
         kind == ReplyKind::EventQueue;
}

inline bool raisedAboveOldCap(ReplyKind kind) {
  return capFor(kind) > kOldCapBytes;
}

/* Domain table (cycle 455) must agree with this policy. */
inline httpcap::Domain domainFor(ReplyKind kind) {
  switch (kind) {
    case ReplyKind::LoginXmlRpc:
      return httpcap::Domain::LoginXmlRpc;
    case ReplyKind::Seed: return httpcap::Domain::Seed;
    case ReplyKind::EventQueue:
      return httpcap::Domain::EventQueue;
    case ReplyKind::GridInfo:
      return httpcap::Domain::GridInfo;
    case ReplyKind::SmallCapability:
    default: return httpcap::Domain::Capability;
  }
}
inline bool domainAgrees(ReplyKind kind) {
  return httpcap::domainCap(domainFor(kind)) ==
         capFor(kind);
}

/* Error bodies stay 64 KiB whatever the domain cap. */
inline int32_t effectiveCap(int32_t status, ReplyKind kind) {
  return httpcap::effectiveResponseCap(status,
                                       capFor(kind));
}

enum class Verdict : int32_t {
  Accept = 0,
  RejectDeclared = 1,  /* declared > effective cap */
  RejectStreamed = 2,  /* streamed total crossed cap */
};

/* Exact boundary: size == cap accepts, cap+1 rejects.
 * Declared is judged first (before any byte is read);
 * unknown declared (-1) falls to the streamed total. */
inline Verdict verdict(int32_t status, ReplyKind kind,
                       int64_t declaredLength,
                       int64_t streamedBytes) {
  int64_t cap = effectiveCap(status, kind);
  if (declaredLength > cap) return Verdict::RejectDeclared;
  if (streamedBytes > cap) return Verdict::RejectStreamed;
  return Verdict::Accept;
}
inline bool accepts(int32_t status, ReplyKind kind,
                    int64_t declaredLength,
                    int64_t streamedBytes) {
  return verdict(status, kind, declaredLength,
                 streamedBytes) == Verdict::Accept;
}

/* A cap rejection is deterministic: retrying the identical
 * request re-downloads the identical oversize body. */
inline bool autoRetryOnCapReject() { return false; }

inline const char* kindName(ReplyKind kind) {
  switch (kind) {
    case ReplyKind::LoginXmlRpc: return "login";
    case ReplyKind::GridInfo: return "grid-info";
    case ReplyKind::Seed: return "seed";
    case ReplyKind::EventQueue: return "event-queue";
    case ReplyKind::SmallCapability:
    default: return "capability";
  }
}

/* Diagnosable, secret-free rejection text (D-C503-6). */
inline std::string rejectMessage(ReplyKind kind,
                                 int64_t declaredLength) {
  std::string msg = "HTTP response body for ";
  msg += kindName(kind);
  msg += " exceeds limit of " +
         std::to_string(capFor(kind)) + " bytes";
  if (declaredLength >= 0)
    msg += " (declared " +
           std::to_string(declaredLength) + " bytes)";
  return msg;
}

inline bool planOk(bool login16, bool seed8, bool event8,
                   bool small1, bool gridInfo1,
                   bool boundaryExact, bool error64k,
                   bool declaredFirst, bool noAutoRetry,
                   bool qtStreamingAbort) {
  return login16 && seed8 && event8 && small1 && gridInfo1 &&
         boundaryExact && error64k && declaredFirst &&
         noAutoRetry && qtStreamingAbort;
}

}  // namespace logincaps
}  // namespace linkpoint
#endif
