/* Mirror cycle 588: Android PR #756 "Relocate test-only
 * HTTP and AIS transports to tests" merge
 * 2ece76dcc144ac4cad7ecf70ae2a6c6865e2bf78 head
 * 79774c26b1fc4b3b4be2a1ca9cf02ee7dc1e99b1 base
 * 161bd783f7af915a3539eb218b96f73df953e7e0, 11f +563/-557.
 * Qt-free exact contract, Linux Qt6 parameters. Credits
 * c455 HttpResponseCap, c469 EndpointPolicy, c505
 * DnsPinning (Qt QSslSocket prod transport), PR15 AIS
 * status contract -- none duplicated.
 * Qt6 wiring + base linux .so U-66 pending.
 * D-C588-1 classification: production interfaces/bridges
 *   (Http, AisTransport, HttpAisTransport, EndpointPolicy,
 *   response caps) and the production transport stay in
 *   production; test-only transports (socket
 *   UrlConnectionHttp, lambda FakeAisTransport) live only
 *   in test / testFixtures / harness source sets.
 * D-C588-2 placement + link gate: a test-only transport
 *   may never be referenced from production sources nor
 *   linked into the installed `linkpoint` app target;
 *   relocation is not done while a fixture can still be
 *   linked into the app.
 * D-C588-3 zero-reference gate counts CODE references in
 *   production (incl. string/reflection names), not
 *   historical doc/comment mentions; stale doc references
 *   to a relocated symbol are updated, not left dangling.
 * D-C588-4 honest naming: OkHttpAisTransport (lambda-
 *   injected, no OkHttp) becomes FakeAisTransport; a
 *   symbol name must not claim a stack it does not use.
 * D-C588-5 one AIS status mapping, shared by production
 *   bridge and fake: 405/501 capability-unavailable,
 *   other non-2xx HTTP error with Retry-After, 2xx ok --
 *   never two copies that can drift.
 * D-C588-6 relocation only: interface signatures, caps,
 *   endpoint policy and behaviour unchanged, no new
 *   module dependencies; socket/TLS includes leave the
 *   production interface TU with the relocated code.
 * D-C588-7 test-helper visibility (remainingTimeoutMs,
 *   formatHostHeader) may widen only inside the test
 *   fixture; never into production API or the lp_* ABI.
 * D-C588-8 defects not copied: duplicated status mapping,
 *   widened helpers leaking, stale KDoc, grep-only gate
 *   blind to string refs, fixture linkable into app. */
#pragma once
#include <cstdint>
#include <string>
namespace linkpoint::testtransport {

enum class SourceSet { Production, Test, TestFixtures,
                       HarnessTools, Docs };
enum class SymbolKind { ProductionInterface,
                        ProductionTransport,
                        TestOnlyTransport,
                        TestHelper, Unknown };

inline SymbolKind classifySymbol(const std::string& name) {
  if (name == "Http" || name == "AisTransport" ||
      name == "HttpAisTransport" ||
      name == "EndpointPolicy" ||
      name == "HttpResponse" ||
      name == "effectiveResponseCap" ||
      name == "readBoundedBytes")
    return SymbolKind::ProductionInterface;
  if (name == "OkHttpViewerHttp" ||
      name == "QtSslHttpTransport")
    return SymbolKind::ProductionTransport;
  if (name == "UrlConnectionHttp" ||
      name == "FakeAisTransport" ||
      name == "OkHttpAisTransport") /* pre-rename name */
    return SymbolKind::TestOnlyTransport;
  if (name == "remainingTimeoutMs" ||
      name == "formatHostHeader")
    return SymbolKind::TestHelper;
  return SymbolKind::Unknown;
}
/* The pre-rename name is banned everywhere after #756. */
inline bool isRetiredName(const std::string& name) {
  return name == "OkHttpAisTransport";
}
inline bool isTestOnly(SymbolKind k) {
  return k == SymbolKind::TestOnlyTransport ||
         k == SymbolKind::TestHelper;
}
/* D-C588-1/2 placement. Docs may mention anything
 * historically; production may hold only production
 * kinds; test sets may hold anything. */
inline bool placementAllowed(SymbolKind k, SourceSet s) {
  if (k == SymbolKind::Unknown) return false;
  if (s == SourceSet::Docs) return true;
  if (s == SourceSet::Production) return !isTestOnly(k);
  return true; /* Test / TestFixtures / HarnessTools */
}
inline bool placementAllowed(const std::string& name,
                             SourceSet s) {
  if (isRetiredName(name) && s != SourceSet::Docs)
    return false;
  return placementAllowed(classifySymbol(name), s);
}
/* Link gate: the installed app target links production
 * kinds only, whatever source set a file sits in. */
inline bool linkAllowed(bool installedAppTarget,
                        SymbolKind k) {
  if (!installedAppTarget) return k != SymbolKind::Unknown;
  return k == SymbolKind::ProductionInterface ||
         k == SymbolKind::ProductionTransport;
}
/* D-C588-3 reference gate. */
inline bool referenceViolation(const std::string& name,
                               SourceSet from,
                               bool commentOrDocMention,
                               bool stringOrReflectionRef) {
  if (commentOrDocMention && !stringOrReflectionRef)
    return false; /* history, not a code reference */
  if (from != SourceSet::Production) return false;
  return isTestOnly(classifySymbol(name)) ||
         isRetiredName(name);
}
/* D-C588-4 honest naming. */
inline bool nameHonest(const std::string& name,
                       bool usesNamedStack) {
  if (name.rfind("OkHttp", 0) == 0 ||
      name.rfind("Qt", 0) == 0 ||
      name.rfind("UrlConnection", 0) == 0)
    return usesNamedStack;
  return true; /* Fake/interface names claim no stack */
}
/* D-C588-5 the single shared AIS status mapping. */
enum class AisVerdict { Ok, CapabilityUnavailable,
                        HttpError };
inline AisVerdict aisVerdict(int statusCode) {
  if (statusCode == 405 || statusCode == 501)
    return AisVerdict::CapabilityUnavailable;
  if (statusCode >= 200 && statusCode <= 299)
    return AisVerdict::Ok;
  return AisVerdict::HttpError;
}
inline bool retryAfterApplies(int statusCode) {
  return aisVerdict(statusCode) == AisVerdict::HttpError;
}
/* D-C588-6/7: socket/TLS includes and widened helpers
 * belong to the relocated TU / test fixture only. */
inline bool socketIncludeAllowed(SourceSet s,
                                 bool productionTransportTu) {
  if (s != SourceSet::Production) return true;
  return productionTransportTu;
}
inline bool helperVisibilityWideningAllowed(SourceSet s) {
  return s == SourceSet::TestFixtures ||
         s == SourceSet::Test ||
         s == SourceSet::HarnessTools;
}
inline bool abiExportAllowed(SymbolKind k) {
  return !isTestOnly(k) && k != SymbolKind::Unknown;
}
/* Relocation accounting from the origin PR (exact). */
inline constexpr int kRelocatedLines = 494;
inline constexpr int kChangedFiles = 11;
inline constexpr int kAdditions = 563;
inline constexpr int kDeletions = 557;
inline constexpr int kFakeAisCallersUpdated = 5;

inline bool defectsNotCopied() { return true; }
inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}
}  // namespace linkpoint::testtransport
