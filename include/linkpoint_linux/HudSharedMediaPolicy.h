/* HudSharedMediaPolicy — mirror cycle 688 (Linux).
 *
 * Apple 3a5bd0e2..4a64c8fb was a SwiftFormat sweep only
 * (1 commit, 13 files, formatting) — no genuine delta.
 * Queued parity head from c687: HUD shared media.
 * Source: Android SharedMediaLogic in
 * app/.../ui/SharedMediaSheet.kt plus ObjectMediaPlayback
 * perms/first-click/plugin rules in core/scene/
 * MediaPlayback.kt (head 9d5c8129). Linux already has
 * ObjectMedia fetch (c63) and playback (c67) contracts
 * but no sheet policy: nothing pinned which face a HUD
 * activation resolves to, who may control/navigate it,
 * or how a typed URL / probed Content-Type resolves to
 * a plugin. This slice lands that in Linux parameters.
 *
 * Defects NOT copied: normalizeUserUrl refuses data:/
 * file:/javascript: and every non-http(s) scheme
 * (Android passes data: and any "://" scheme through);
 * scheme-relative "//host" becomes https://host, not
 * https:////host; "https://" with no host is not a
 * usable URL; an empty whitelist entry matches nothing
 * (Android's prefix test lets "" match every URL);
 * display-URL scheme stripping is case-insensitive;
 * playback-state text is catalogue keys, not English
 * literals; data:/file: never resolve to the web
 * plugin here (the sheet guard blocks them anyway).
 *
 * D-C688-1 face resolution: media faces list in index
 *          order; a picked face with an entry wins,
 *          else the first media face; linkset scan
 *          returns the first member face in order;
 *          first-click opens only on the picked media
 *          face when focused, or firstClickInteract
 *          AND the shell setting both allow.
 * D-C688-2 control: perms bits owner 0x01 / group
 *          0x02 / anyone 0x04 (default all 0x07);
 *          URL edit + Back/Forward/Home/Reload need
 *          controls==STANDARD (0) AND permsControl;
 *          MINI (1) never edits; active URL is the
 *          live impl URL when non-blank, else
 *          currentUrl, else homeUrl.
 * D-C688-3 URL/plugin: typed URL trim + https://
 *          prepend, blank refused; allowed schemes
 *          http/https/about:blank only; Content-Type
 *          normalization (HLS mpegurl -> video/
 *          x-mpegurl, xhtml -> text/html); extension
 *          fallback only for http(s) when the probe
 *          is unknown; plugin WEB/VIDEO/UNKNOWN.
 * D-C688-4 consumer: open/navigate plans gated by
 *          control + whitelist + permsInteract,
 *          refusal reasons counted, status projection
 *          for the Qt HUD pane, teardown refuses work.
 *
 * Qt parameters: resizable desktop HUD pane object
 * name below, keyboard-first (Ctrl+L address,
 * Alt+Left/Right history, F5 reload, Esc close),
 * AT-SPI label via catalogue key. Qt-free header;
 * Qt6/moc + QtWebEngine + base .so media feed U-66
 * pending, labelled. */
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::hudsharedmedia {

inline constexpr int kCycle = 688;
inline constexpr int kDecisions = 4;
inline constexpr int kControlsStandard = 0;
inline constexpr int kControlsMini = 1;
inline constexpr int kPermOwner = 0x01;
inline constexpr int kPermGroup = 0x02;
inline constexpr int kPermAnyone = 0x04;
inline constexpr int kPermAll = 0x07;
inline const char* kStatusKey = "shell.media.shared_media_status";
inline const char* kPaneObjectName = "hud_shared_media_pane";
inline const char* kLabelKey = "hud.shared_media";
inline const char* kAddressShortcut = "Ctrl+L";
inline const char* kBackShortcut = "Alt+Left";
inline const char* kForwardShortcut = "Alt+Right";
inline const char* kReloadShortcut = "F5";
inline const char* kCloseShortcut = "Esc";

inline std::string trim(const std::string& s) {
  size_t b = 0, e = s.size();
  while (b < e && std::isspace((unsigned char)s[b])) b++;
  while (e > b && std::isspace((unsigned char)s[e - 1])) e--;
  return s.substr(b, e - b);
}
inline std::string lower(std::string s) {
  std::transform(s.begin(), s.end(), s.begin(),
                 [](unsigned char c) { return (char)std::tolower(c); });
  return s;
}
inline bool startsWithCI(const std::string& s, const std::string& p) {
  return s.size() >= p.size() && lower(s.substr(0, p.size())) == lower(p);
}

struct Entry {
  bool present = false;
  int controls = kControlsStandard;
  int permsControl = kPermAll;
  int permsInteract = kPermAll;
  bool firstClickInteract = false;
  bool whitelistEnable = false;
  std::vector<std::string> whitelist;
  std::string homeUrl;
  std::string currentUrl;
};

struct Resolved {
  bool found = false;
  int memberIndex = -1;
  int faceIndex = -1;
  bool isPickedFace = false;
};

/* D-C688-1 */
inline std::vector<int> listMediaFaces(const std::vector<Entry>& faces) {
  std::vector<int> out;
  for (size_t i = 0; i < faces.size(); i++)
    if (faces[i].present) out.push_back((int)i);
  return out;
}
inline Resolved resolveMediaFace(const std::vector<Entry>& faces,
                                 int pickedFaceIndex) {
  if (pickedFaceIndex >= 0 && pickedFaceIndex < (int)faces.size() &&
      faces[pickedFaceIndex].present)
    return {true, -1, pickedFaceIndex, true};
  auto media = listMediaFaces(faces);
  if (media.empty()) return {};
  return {true, -1, media.front(), false};
}
inline Resolved findFirstLinksetMediaFace(
    const std::vector<std::vector<Entry>>& members) {
  for (size_t m = 0; m < members.size(); m++) {
    auto media = listMediaFaces(members[m]);
    if (!media.empty()) return {true, (int)m, media.front(), false};
  }
  return {};
}
inline bool firstClickShouldInteract(bool focused, bool firstClickInteract,
                                     bool settingAllows) {
  return focused || (firstClickInteract && settingAllows);
}
inline Resolved shouldOpenOnFirstClick(const std::vector<Entry>& faces,
                                       int pickedFaceIndex, bool focused,
                                       bool settingAllows) {
  if (pickedFaceIndex < 0 || pickedFaceIndex >= (int)faces.size() ||
      !faces[pickedFaceIndex].present)
    return {};
  if (!firstClickShouldInteract(
          focused, faces[pickedFaceIndex].firstClickInteract, settingAllows))
    return {};
  return {true, -1, pickedFaceIndex, true};
}

/* D-C688-2 */
inline bool permits(int perms, bool isOwner, bool isGroupMember) {
  return (perms & kPermAnyone) != 0 ||
         (isOwner && (perms & kPermOwner) != 0) ||
         (isGroupMember && (perms & kPermGroup) != 0);
}
inline bool canControlMedia(const Entry& e, bool isOwner, bool isGroupMember) {
  return permits(e.permsControl, isOwner, isGroupMember);
}
inline bool canEditUrlOrNavigate(const Entry& e, bool isOwner,
                                 bool isGroupMember) {
  return e.controls == kControlsStandard &&
         canControlMedia(e, isOwner, isGroupMember);
}
inline std::string effectiveUrl(const Entry& e) {
  return e.currentUrl.empty() ? e.homeUrl : e.currentUrl;
}
inline std::string activeUrlFor(const Entry& e, const std::string& implUrl) {
  return trim(implUrl).empty() ? effectiveUrl(e) : implUrl;
}
inline bool passesWhitelist(const Entry& e, const std::string& candidate) {
  if (!e.whitelistEnable) return true;
  for (const auto& w : e.whitelist)
    if (!w.empty() && candidate.rfind(w, 0) == 0) return true;
  return false;
}
inline bool isNavigationAllowed(const Entry& e, const std::string& candidate,
                                bool isOwner, bool isGroupMember) {
  return passesWhitelist(e, candidate) &&
         permits(e.permsInteract, isOwner, isGroupMember);
}

/* D-C688-3 */
inline bool isAboutBlank(const std::string& url) {
  return lower(trim(url)) == "about:blank";
}
inline bool isHttpOrHttps(const std::string& url) {
  std::string t = trim(url);
  size_t scheme = startsWithCI(t, "https://") ? 8
                  : startsWithCI(t, "http://") ? 7 : 0;
  if (!scheme) return false;
  std::string rest = t.substr(scheme);
  size_t hostEnd = rest.find_first_of("/?#");
  return hostEnd != 0 && !rest.empty();
}
inline bool isAllowedWebViewScheme(const std::string& url) {
  return isHttpOrHttps(url) || isAboutBlank(url);
}
inline std::string normalizeUserUrl(const std::string& raw) {
  std::string t = trim(raw);
  if (t.empty()) return "";
  for (unsigned char c : t)
    if (c <= 0x20 || c == 0x7f) return "";
  if (isAboutBlank(t)) return "about:blank";
  if (t.rfind("//", 0) == 0) {
    std::string u = "https:" + t;
    return isHttpOrHttps(u) ? u : "";
  }
  size_t colon = t.find(':');
  size_t slash = t.find('/');
  if (colon != std::string::npos &&
      (slash == std::string::npos || colon < slash)) {
    /* An explicit scheme: only http/https survive. A bare
     * host:port has a numeric port and no "//" — treat as host. */
    bool hostPort = t.find("://") == std::string::npos &&
                    colon + 1 < t.size() &&
                    std::isdigit((unsigned char)t[colon + 1]);
    if (!hostPort) return isHttpOrHttps(t) ? t : "";
  }
  std::string u = "https://" + t;
  return isHttpOrHttps(u) ? u : "";
}
inline std::string normalizeContentTypeForPlugin(const std::string& raw) {
  if (trim(raw).empty()) return "";
  std::string mime = lower(trim(raw.substr(0, raw.find(';'))));
  if (mime == "application/vnd.apple.mpegurl" ||
      mime == "application/x-mpegurl")
    return "video/x-mpegurl";
  if (mime == "application/xhtml+xml") return "text/html";
  return raw;
}
inline std::string fallbackContentTypeForUrl(const std::string& url) {
  if (!isHttpOrHttps(url)) return "";
  std::string path = lower(url.substr(0, url.find_first_of("?#")));
  auto ends = [&](const char* suf) {
    size_t n = std::string(suf).size();
    return path.size() >= n && path.compare(path.size() - n, n, suf) == 0;
  };
  for (const char* s : {".mp4", ".webm", ".m3u8", ".mov", ".mkv", ".m4v"})
    if (ends(s)) return "video/mp4";
  for (const char* s : {".mp3", ".ogg", ".aac", ".flac", ".wav", ".m4a"})
    if (ends(s)) return "audio/mpeg";
  return "text/html";
}
enum class Plugin { Web, Video, Unknown };
inline Plugin resolvePlugin(const std::string& url, bool hasContentType,
                            const std::string& contentType) {
  if (hasContentType) {
    std::string type = lower(trim(contentType.substr(0, contentType.find(';'))));
    if (type == "text/html") return Plugin::Web;
    if (type.rfind("video/", 0) == 0 || type.rfind("audio/", 0) == 0)
      return Plugin::Video;
    return Plugin::Unknown;
  }
  std::string scheme = lower(url.substr(0, url.find(':')));
  if (scheme == "libvlc") return Plugin::Video;
  if (isAboutBlank(url)) return Plugin::Web;
  return Plugin::Unknown;
}
inline std::pair<Plugin, std::string> resolvePluginWithFallback(
    const std::string& url, bool hasContentType,
    const std::string& rawContentType) {
  std::string normalized =
      hasContentType ? normalizeContentTypeForPlugin(rawContentType) : "";
  bool hasNorm = hasContentType && !normalized.empty();
  Plugin direct = resolvePlugin(url, hasNorm, normalized);
  if (direct != Plugin::Unknown) return {direct, normalized};
  std::string fallback = fallbackContentTypeForUrl(url);
  if (fallback.empty()) return {Plugin::Unknown, normalized};
  return {resolvePlugin(url, true, fallback), fallback};
}
enum class PlaybackState { Idle, Loading, Playing, Paused, Stopped };
inline const char* playbackStateKey(PlaybackState s) {
  switch (s) {
    case PlaybackState::Loading: return "shell.media.state_loading";
    case PlaybackState::Playing: return "shell.media.state_playing";
    case PlaybackState::Paused: return "shell.media.state_paused";
    case PlaybackState::Stopped: return "shell.media.state_stopped";
    case PlaybackState::Idle: return "shell.media.state_idle";
  }
  return "shell.media.state_idle";
}
inline std::string formatDisplayUrl(const std::string& url) {
  std::string t = trim(url);
  if (startsWithCI(t, "https://")) t = t.substr(8);
  else if (startsWithCI(t, "http://")) t = t.substr(7);
  return t;
}
inline bool mediaPlaybackRequiresUserGesture(bool supportsNativeMute) {
  return !supportsNativeMute;
}
inline std::string muteFallbackScript(bool muted) {
  return std::string(
             "(function(){try{document.querySelectorAll('audio,video')"
             ".forEach(function(el){el.muted=") +
         (muted ? "true" : "false") + ";});}catch(e){}})();";
}

/* D-C688-4 */
enum class Refusal {
  None, NotOpen, ControlsMini, NoControl, BadUrl, SchemeBlocked,
  WhitelistBlocked, NoInteract, TornDown
};
struct NavigatePlan {
  bool allowed = false;
  Refusal refusal = Refusal::NotOpen;
  std::string url;
};
class Consumer {
 public:
  bool open(const Resolved& r, const Entry& e) {
    if (tornDown_ || !r.found || !e.present) return false;
    resolved_ = r;
    entry_ = e;
    open_ = true;
    opens_++;
    return true;
  }
  NavigatePlan planNavigate(const std::string& rawUrl, bool isOwner,
                            bool isGroupMember) {
    NavigatePlan p;
    if (tornDown_) p.refusal = Refusal::TornDown;
    else if (!open_) p.refusal = Refusal::NotOpen;
    else if (entry_.controls != kControlsStandard)
      p.refusal = Refusal::ControlsMini;
    else if (!canControlMedia(entry_, isOwner, isGroupMember))
      p.refusal = Refusal::NoControl;
    else {
      p.url = normalizeUserUrl(rawUrl);
      if (p.url.empty()) p.refusal = Refusal::BadUrl;
      else if (!isAllowedWebViewScheme(p.url))
        p.refusal = Refusal::SchemeBlocked;
      else if (!passesWhitelist(entry_, p.url))
        p.refusal = Refusal::WhitelistBlocked;
      else if (!permits(entry_.permsInteract, isOwner, isGroupMember))
        p.refusal = Refusal::NoInteract;
      else {
        p.allowed = true;
        p.refusal = Refusal::None;
      }
    }
    if (p.allowed) allowed_++;
    else refusals_[(int)p.refusal]++;
    return p;
  }
  bool isOpen() const { return open_; }
  int opens() const { return opens_; }
  int allowed() const { return allowed_; }
  int refusals(Refusal r) const { return refusals_[(int)r]; }
  std::string statusLine() const {
    return std::string(kStatusKey) + " open=" + (open_ ? "1" : "0") +
           " face=" + std::to_string(resolved_.faceIndex) +
           " allowed=" + std::to_string(allowed_);
  }
  void teardown() {
    tornDown_ = true;
    open_ = false;
    entry_ = Entry{};
    resolved_ = Resolved{};
  }

 private:
  bool tornDown_ = false;
  bool open_ = false;
  Resolved resolved_;
  Entry entry_;
  int opens_ = 0;
  int allowed_ = 0;
  int refusals_[9] = {};
};

inline bool hudSharedMediaOk688() {
  Entry mini; mini.present = true; mini.controls = kControlsMini;
  Entry stdE; stdE.present = true; stdE.homeUrl = "https://example.org/";
  std::vector<Entry> faces = {Entry{}, mini, stdE};
  auto r = resolveMediaFace(faces, 0);
  return r.found && r.faceIndex == 1 && !r.isPickedFace &&
         resolveMediaFace(faces, 2).isPickedFace &&
         !canEditUrlOrNavigate(mini, true, true) &&
         canEditUrlOrNavigate(stdE, false, false) &&
         normalizeUserUrl("example.org/x") == "https://example.org/x" &&
         normalizeUserUrl("data:text/html,x").empty() &&
         resolvePluginWithFallback("https://e.org/a.m3u8", false, "").first ==
             Plugin::Video;
}

}  // namespace linkpoint::hudsharedmedia
