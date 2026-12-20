/* ParcelStreamGuardPolicy — c796.
 * Origin: Android c5d75e2c "Fix GLES avatar
 * silhouette blobs and cleartext parcel
 * streams" (exact commit read via PAT, 10f).
 * Android exact: parcel music/media streams
 * live on arbitrary third-party hosts and are
 * commonly plain HTTP, but the network
 * security config denied all cleartext.
 * Cleartext is now permitted at platform
 * level (NSC cannot wildcard stream hosts),
 * Linden Lab grid hosts stay cleartext-denied
 * via domain-config (lindenlab.com +
 * secondlife.com, subdomains included), and
 * code scopes it: EndpointPolicy.
 * isParcelMediaUrlAllowed (http to a trusted
 * grid host denied; PUBLIC_ONLY host-literal
 * validation) joined in ParcelMediaHttpGuard
 * with isPlayableHttpUrl, plus redirect
 * validation with no https->http downgrade.
 * Login, caps, splash, updater and MCP keep
 * HTTPS/wss enforcement. Separately the
 * retained GLES draw cache was built with
 * hasPendingTextures=false hardcoded, so
 * buckets built during an avatar's loading-
 * silhouette phase were retained indefinitely
 * and rigged attachments stayed gated; it now
 * keeps rebuilding while textures stream or
 * any avatar is LOADING/REVEALING
 * (hasLoadingOrRevealingAvatars: any phase
 * != READY).
 * Linux gap grep-verified: no parcel-media
 * cleartext scope and no loading/revealing
 * rebuild predicate (EndpointPolicy c469
 * public-only parsing/ranges exist, reused
 * here, never duplicated).
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window;
 * no Android NSC/manifest on Linux, so the
 * scope is policy-level only — QNAM/Qt
 * Multimedia stream clients consult this
 * guard per request/redirect hop and never
 * enable blanket cleartext; Filament/Vulkan
 * retained draw lists consult the rebuild
 * predicate. Base linuxX64/linuxArm64 C ABI
 * carries the contract; DNS pinning stays
 * with EndpointPolicy resolveAndValidate.
 *
 * D-C796-1 allowed parcel URL: http/https
 *   only, strict parse (no userinfo, valid
 *   port); plain http to a public non-grid
 *   host plays; http to lindenlab.com /
 *   secondlife.com or any subdomain is
 *   denied, https to them is fine; loopback,
 *   localhost, IPv4-mapped and non-public IP
 *   literals are denied on either scheme.
 *   Hostnames pass the literal gate only —
 *   resolved addresses still face PUBLIC_ONLY
 *   validation/pinning at connect time.
 * D-C796-2 redirect: a hop is allowed iff
 *   the target is an allowed parcel URL and
 *   it is not an https->http downgrade
 *   (from-scheme matched case-insensitively);
 *   http->http and http->https public hops
 *   are fine; grid/private/foreign-scheme
 *   targets and unknown from-schemes fail.
 * D-C796-3 scope isolation: the parcel
 *   cleartext scope applies to parcel media
 *   only. Login/caps/splash/updater keep
 *   requireHttpsOrLoopback (cleartext only
 *   to exact loopback); MCP keeps wss (no
 *   cleartext ws). A public http URL that
 *   plays as a parcel stream is still
 *   refused for every other surface.
 * D-C796-4 avatar rebuild + consumer: any
 *   tracked avatar not READY (LOADING or
 *   REVEALING) means loading-or-revealing;
 *   the retained draw cache has pending work
 *   iff draw textures are streaming OR an
 *   avatar is loading/revealing, and may be
 *   reused only when neither holds. Qt
 *   objectName + KEY only, polite AT-SPI
 *   reason announcement, no focus steal,
 *   stream URL/host never announced; reasons
 *   allowed/blocked/rebuild/reuse/invalid;
 *   counters per reason; teardown clears
 *   and refuses.
 * Defects not copied: blanket cleartext for
 * every surface; cleartext to grid hosts;
 * private/loopback stream targets; https
 * downgrade on redirect; suffix-spoofed grid
 * matching (evillindenlab.com is not grid,
 * lindenlab.com.evil.example is not grid);
 * retained buckets freezing silhouette blobs;
 * hardcoded hasPendingTextures=false;
 * English literals in announcements.
 */
#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "linkpoint_linux/EndpointPolicy.h"

namespace linkpoint::parcelguard {

inline constexpr int kCycle = 796;
inline constexpr int kDecisions = 4;
inline constexpr int kGridDomainCount = 2;
inline constexpr const char* kStatusObjectName =
    "parcel_stream_guard_status";
inline constexpr const char* kStatusKey =
    "shell.parcel_stream.guard_status";
inline constexpr const char* kAllowedKey =
    "parcel_stream_allowed";
inline constexpr const char* kBlockedKey =
    "parcel_stream_blocked";
inline constexpr const char* kRebuildKey =
    "parcel_stream_avatar_rebuild";
inline constexpr const char* kReuseKey =
    "parcel_stream_cache_reuse";
inline constexpr const char* kInvalidKey =
    "parcel_stream_guard_invalid";

enum class Reason : int {
  kAllowed = 0, kBlocked = 1, kRebuild = 2,
  kReuse = 3, kInvalid = 4
};
enum class Surface : int {
  kParcelMedia = 0, kLogin = 1, kCaps = 2,
  kSplash = 3, kUpdater = 4, kMcp = 5
};
enum class AvatarPhase : int {
  kLoading = 0, kRevealing = 1, kReady = 2
};

inline const char* reasonKey(Reason r) {
  switch (r) {
    case Reason::kAllowed: return kAllowedKey;
    case Reason::kBlocked: return kBlockedKey;
    case Reason::kRebuild: return kRebuildKey;
    case Reason::kReuse: return kReuseKey;
    case Reason::kInvalid: return kInvalidKey;
  }
  return kInvalidKey;
}

/* Trusted grid host: exact domain or subdomain
 * of lindenlab.com / secondlife.com only. */
inline bool isTrustedGridHost(
    const std::string& rawHost) {
  std::string h = endpoint::lower(
      endpoint::unbracket(rawHost));
  if (!h.empty() && h.back() == '.')
    h.pop_back();
  for (const char* d :
       {"lindenlab.com", "secondlife.com"}) {
    const std::string dom = d;
    if (h == dom) return true;
    if (h.size() > dom.size() + 1 &&
        h.compare(h.size() - dom.size(),
                  dom.size(), dom) == 0 &&
        h[h.size() - dom.size() - 1] == '.')
      return true;
  }
  return false;
}

/* D-C796-1 allowed parcel-media URL. */
inline bool isAllowedParcelMediaUrl(
    const std::string& rawUrl) {
  auto u = endpoint::parseHttpUri(rawUrl);
  if (!u) return false;
  if (u->scheme == "http" &&
      isTrustedGridHost(u->host))
    return false;
  if (endpoint::isLoopbackHost(u->host) ||
      endpoint::isIpv4MappedIpv6Literal(u->host))
    return false;
  if (auto lit = endpoint::parseIpLiteral(u->host))
    return !endpoint::isDisallowedPublicAddress(
        *lit);
  /* Hostname: literal gate passes; resolved
   * addresses face PUBLIC_ONLY pinning. A
   * dotted-quad-shaped host that failed IP
   * parsing is malformed, never a hostname. */
  bool digitsDots = true;
  for (char c : u->host)
    if (!(c >= '0' && c <= '9') && c != '.')
      digitsDots = false;
  return !digitsDots;
}

/* D-C796-2 redirect hop. */
inline bool isAllowedParcelMediaRedirect(
    const std::string& fromScheme,
    const std::string& targetUrl) {
  const std::string from =
      endpoint::lower(endpoint::trim(fromScheme));
  if (from != "http" && from != "https")
    return false;
  if (!isAllowedParcelMediaUrl(targetUrl))
    return false;
  auto u = endpoint::parseHttpUri(targetUrl);
  return !(from == "https" && u &&
           u->scheme == "http");
}

/* D-C796-3 scope isolation. */
inline bool parcelScopeApplies(Surface s) {
  return s == Surface::kParcelMedia;
}
inline bool surfaceUrlAllowed(
    Surface s, const std::string& rawUrl) {
  if (parcelScopeApplies(s))
    return isAllowedParcelMediaUrl(rawUrl);
  if (s == Surface::kMcp) return false; /* wss */
  return endpoint::requireHttpsOrLoopback(
             rawUrl)
      .has_value();
}

/* D-C796-4 avatar rebuild predicate. */
inline bool hasLoadingOrRevealingAvatars(
    const std::vector<AvatarPhase>& phases) {
  for (AvatarPhase p : phases)
    if (p != AvatarPhase::kReady) return true;
  return false;
}
inline bool drawCacheHasPendingWork(
    bool hasPendingDrawTextures,
    bool loadingOrRevealing) {
  return hasPendingDrawTextures ||
         loadingOrRevealing;
}
inline bool mayReuseRetainedDrawCache(
    bool hasPendingDrawTextures,
    const std::vector<AvatarPhase>& phases) {
  return !drawCacheHasPendingWork(
      hasPendingDrawTextures,
      hasLoadingOrRevealingAvatars(phases));
}

class Policy {
 public:
  bool checkUrl(const std::string& url) {
    if (tornDown_) return false;
    const bool ok = isAllowedParcelMediaUrl(url);
    finish(ok ? Reason::kAllowed
              : Reason::kBlocked);
    return ok;
  }
  bool checkRedirect(const std::string& from,
                     const std::string& target) {
    if (tornDown_) return false;
    const bool ok =
        isAllowedParcelMediaRedirect(from, target);
    finish(ok ? Reason::kAllowed
              : Reason::kBlocked);
    return ok;
  }
  bool checkReuse(
      bool pendingTextures,
      const std::vector<AvatarPhase>& phases) {
    if (tornDown_) return false;
    const bool reuse = mayReuseRetainedDrawCache(
        pendingTextures, phases);
    finish(reuse ? Reason::kReuse
                 : Reason::kRebuild);
    return reuse;
  }
  int64_t allowed() const { return allowed_; }
  int64_t blocked() const { return blocked_; }
  int64_t rebuild() const { return rebuild_; }
  int64_t reuse() const { return reuse_; }
  int64_t invalid() const { return invalid_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    allowed_ = blocked_ = rebuild_ = reuse_ =
        invalid_ = 0;
    tornDown_ = true;
  }

 private:
  void finish(Reason r) {
    if (tornDown_) return;
    switch (r) {
      case Reason::kAllowed: ++allowed_; break;
      case Reason::kBlocked: ++blocked_; break;
      case Reason::kRebuild: ++rebuild_; break;
      case Reason::kReuse: ++reuse_; break;
      case Reason::kInvalid: ++invalid_; break;
    }
  }
  bool tornDown_ = false;
  int64_t allowed_ = 0, blocked_ = 0, rebuild_ = 0;
  int64_t reuse_ = 0, invalid_ = 0;
};

inline bool parcelGuardOk796() {
  Policy p;
  const bool stream =
      p.checkUrl("http://peace.str3am.com:8000/s");
  const bool gridHttp =
      p.checkUrl("http://login.agni.lindenlab.com/s");
  const bool gridHttps =
      p.checkUrl("https://viewer-splash.secondlife.com/x");
  const bool priv = p.checkUrl("http://192.168.1.10/s");
  const bool down = p.checkRedirect(
      "https", "http://cdn.example.org/s");
  const bool reuseReady = p.checkReuse(
      false, {AvatarPhase::kReady});
  const bool reuseLoading = p.checkReuse(
      false, {AvatarPhase::kLoading});
  return kCycle == 796 && kDecisions == 4 &&
         kGridDomainCount == 2 && stream &&
         !gridHttp && gridHttps && !priv && !down &&
         reuseReady && !reuseLoading &&
         p.allowed() == 2 && p.blocked() == 3 &&
         p.reuse() == 1 && p.rebuild() == 1 &&
         !surfaceUrlAllowed(
             Surface::kLogin,
             "http://peace.str3am.com:8000/s");
}

}  // namespace linkpoint::parcelguard
