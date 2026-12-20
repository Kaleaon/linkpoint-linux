/* GridSplashWebPreviewErrorL10nPolicy — c797.
 * Origin: Android 5769905c "i18n(shell):
 * localize grid splash and web preview
 * errors" (76a68c84..3c8dba0b = 63c/124f
 * exact via PAT compare).
 * Android exact: GridSplashPanel surfaced
 * seven hardcoded English messages (live
 * grid status load failure, browser launch
 * failures, SLurl web preview unavailable /
 * load / HTTP / renderer-closed) and
 * NotificationCenterUi repeated the two
 * browser launch failures. Six new
 * shell_grid_splash_ and shell_slurl_webview_
 * keys x11 locales, reusing existing
 * world_shared_media_error_no_browser for
 * the identical no-browser message;
 * exception messages still preferred where
 * they were before; HTTP status rides %1$d.
 * Linux gap grep-verified: none of the
 * 7 keys in the tree.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window
 * grid-splash window + embedded web-preview
 * pane (QWebEngine-class), Filament Vulkan
 * over base linuxX64/linuxArm64 C ABI;
 * KEY + stable-id + selection contract is
 * shared, rendering is shell. External
 * browser launch is QDesktopServices-class;
 * renderer-closed is the web pane's
 * render-process-gone signal.
 *
 * D-C797-1 catalogue: exactly 7 keys
 *   (6 new + 1 reused no-browser), 11
 *   locales each, unique, KEY-only; only
 *   the HTTP key takes one %1$d argument,
 *   all others zero; stable objectNames
 *   grid_splash_error_* never localize.
 * D-C797-2 selection: each surface maps
 *   to exactly its own key; browser launch
 *   splits no-browser (reused key, both
 *   splash + notification surfaces) from
 *   generic open-link failure; unknown
 *   surface invalid, never a borrowed key.
 * D-C797-3 formatting: non-blank exception
 *   / crash / description text is preferred
 *   verbatim (outer-trimmed) exactly where
 *   Android preferred it (live-status,
 *   open-link, preview-unavailable,
 *   preview-load) and ignored elsewhere
 *   (never leaks into no-browser / HTTP /
 *   renderer-closed); caller-resolved text
 *   trimmed; missing locale shows KEY
 *   itself, never English; HTTP template
 *   must carry %1$d exactly once and the
 *   status must be 400..599 (Android's
 *   ?:0 placeholder is not copied).
 * D-C797-4 consumer: Qt objectName + KEY
 *   only, polite AT-SPI announcement, no
 *   focus steal, URL never in the error
 *   text; reasons ok/invalid; counters
 *   per reason; teardown clears/refuses.
 * Defects not copied: hardcoded English;
 * English masking missing locale; generic
 * browser-failure key for no-browser (or
 * vice versa); exception text leaking
 * into surfaces that never showed it;
 * HTTP 0 / sub-400 placeholder; status
 * dropped or duplicated by a template
 * without/with repeated %1$d; localized
 * objectNames; URL in announcement.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>

namespace linkpoint::splasherr {

inline constexpr int kCycle = 797;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 7;
inline constexpr int kNewKeyCount = 6;
inline constexpr int kReusedKeyCount = 1;
inline constexpr int kLocaleCount = 11;
inline constexpr int kSurfaceCount = 7;
inline constexpr const char* kStatusObjectName =
    "grid_splash_error_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.grid_splash.error_l10n_status";
inline constexpr const char* kOkKey =
    "grid_splash_error_l10n_ok";
inline constexpr const char* kInvalidKey =
    "grid_splash_error_l10n_invalid";

enum class Surface : int {
  kLiveStatusLoadFailed = 0,
  kNoBrowser = 1,
  kOpenLinkFailed = 2,
  kPreviewUnavailable = 3,
  kPreviewLoadFailed = 4,
  kHttpError = 5,
  kRendererClosed = 6
};
enum class Reason : int { kOk = 0, kInvalid = 1 };

struct Row {
  Surface surface;
  const char* key;
  const char* stableId; /* never localizes */
  int argCount;
  bool isNew;
  bool preferredText; /* exception/crash/desc wins */
};
inline constexpr Row kRows[kKeyCount] = {
  {Surface::kLiveStatusLoadFailed,
   "shell_grid_splash_live_status_load_failed",
   "grid_splash_error_live_status", 0, true, true},
  {Surface::kNoBrowser,
   "world_shared_media_error_no_browser",
   "grid_splash_error_no_browser", 0, false, false},
  {Surface::kOpenLinkFailed,
   "shell_grid_splash_open_link_failed",
   "grid_splash_error_open_link", 0, true, true},
  {Surface::kPreviewUnavailable,
   "shell_slurl_webview_preview_unavailable",
   "grid_splash_error_preview_unavailable",
   0, true, true},
  {Surface::kPreviewLoadFailed,
   "shell_slurl_webview_preview_load_failed",
   "grid_splash_error_preview_load", 0, true, true},
  {Surface::kHttpError,
   "shell_slurl_webview_http_error",
   "grid_splash_error_http", 1, true, false},
  {Surface::kRendererClosed,
   "shell_slurl_webview_renderer_closed",
   "grid_splash_error_renderer_closed",
   0, true, false},
};

inline const char* reasonKey(Reason r) {
  return r == Reason::kOk ? kOkKey : kInvalidKey;
}
inline const Row* rowFor(Surface s) {
  for (const Row& r : kRows)
    if (r.surface == s) return &r;
  return nullptr;
}
inline bool isKnownKey(const char* key) {
  if (!key) return false;
  for (const Row& r : kRows)
    if (std::strcmp(key, r.key) == 0) return true;
  return false;
}
inline bool catalogueValid() {
  int fresh = 0, reused = 0, args = 0;
  for (int i = 0; i < kKeyCount; ++i) {
    if (kRows[i].isNew) ++fresh; else ++reused;
    args += kRows[i].argCount;
    for (int j = i + 1; j < kKeyCount; ++j)
      if (std::strcmp(kRows[i].key, kRows[j].key) == 0 ||
          std::strcmp(kRows[i].stableId,
                      kRows[j].stableId) == 0)
        return false;
  }
  return fresh == kNewKeyCount &&
         reused == kReusedKeyCount && args == 1;
}
inline std::string trim(const std::string& s) {
  const char* ws = " \t\r\n\f\v";
  const size_t b = s.find_first_not_of(ws);
  if (b == std::string::npos) return "";
  const size_t e = s.find_last_not_of(ws);
  return s.substr(b, e - b + 1);
}

struct Error {
  std::string text;
  const char* key = nullptr;
  const char* stableId = nullptr;
  int httpStatus = 0;
  bool keyShown = false;
  bool preferredUsed = false;
  bool shown = false;
  bool valid = false;
  Reason reason = Reason::kInvalid;
};

/* D-C797-2/3 selection + formatting. */
inline Error formatError(
    Surface s, const std::string& resolved,
    const std::string& preferred = "",
    int httpStatus = 0) {
  Error out;
  const Row* r = rowFor(s);
  if (!r) return out;
  out.key = r->key;
  out.stableId = r->stableId;
  if (r->preferredText) {
    const std::string p = trim(preferred);
    if (!p.empty()) {
      out.text = p;
      out.preferredUsed = true;
      out.shown = true;
      out.valid = true;
      out.reason = Reason::kOk;
      return out;
    }
  }
  const std::string t = trim(resolved);
  if (s == Surface::kHttpError) {
    if (httpStatus < 400 || httpStatus > 599)
      return out;
    out.httpStatus = httpStatus;
    if (t.empty()) {
      out.text = r->key;
      out.keyShown = true;
    } else {
      const std::string ph = "%1$d";
      const size_t at = t.find(ph);
      if (at == std::string::npos ||
          t.find(ph, at + ph.size()) !=
              std::string::npos)
        return out;
      out.text = t.substr(0, at) +
                 std::to_string(httpStatus) +
                 t.substr(at + ph.size());
    }
  } else if (t.empty()) {
    out.text = r->key;
    out.keyShown = true;
  } else {
    out.text = t;
  }
  out.shown = true;
  out.valid = true;
  out.reason = Reason::kOk;
  return out;
}

class Policy {
 public:
  Error errorFor(Surface s,
                 const std::string& resolved,
                 const std::string& preferred = "",
                 int httpStatus = 0) {
    if (tornDown_) return Error{};
    Error e = formatError(s, resolved, preferred,
                          httpStatus);
    finish(e.reason);
    return e;
  }
  /* Browser launch split, shared by the splash
   * pane and the notification web-link surface. */
  Error launchErrorFor(
      bool noBrowser, const std::string& exception,
      const std::string& resolvedNoBrowser,
      const std::string& resolvedOpenFailed) {
    if (noBrowser)
      return errorFor(Surface::kNoBrowser,
                      resolvedNoBrowser, exception);
    return errorFor(Surface::kOpenLinkFailed,
                    resolvedOpenFailed, exception);
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      finish(Reason::kInvalid);
      return key ? key : kInvalidKey;
    }
    finish(Reason::kOk);
    return key;
  }
  int64_t ok() const { return ok_; }
  int64_t invalid() const { return invalid_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    ok_ = invalid_ = 0;
    tornDown_ = true;
  }

 private:
  void finish(Reason r) {
    if (tornDown_) return;
    if (r == Reason::kOk) ++ok_;
    else ++invalid_;
  }
  bool tornDown_ = false;
  int64_t ok_ = 0, invalid_ = 0;
};

inline bool splashErrOk797() {
  Policy p;
  auto live = p.errorFor(
      Surface::kLiveStatusLoadFailed, " ",
      "  connection reset  ");
  auto nb = p.launchErrorFor(
      true, "no activity", "Kein Browser", "x");
  auto http = p.errorFor(
      Surface::kHttpError,
      "Seite lieferte HTTP %1$d", "leak", 404);
  auto bad = p.errorFor(
      Surface::kHttpError, "HTTP %1$d", "", 0);
  return kCycle == 797 && kDecisions == 4 &&
         kKeyCount == 7 && kNewKeyCount == 6 &&
         kLocaleCount == 11 && catalogueValid() &&
         live.preferredUsed &&
         live.text == "connection reset" &&
         !nb.preferredUsed &&
         nb.text == "Kein Browser" &&
         nb.key == kRows[1].key &&
         http.text == "Seite lieferte HTTP 404" &&
         http.httpStatus == 404 && !bad.valid &&
         p.ok() == 3 && p.invalid() == 1;
}

}  // namespace linkpoint::splasherr
