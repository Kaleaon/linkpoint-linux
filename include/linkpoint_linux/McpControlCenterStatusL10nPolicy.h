/* McpControlCenterStatusL10nPolicy - c836.
 * Origin: Android b279c998..e3a9e266
 * (110c/245f, mostly Stitch merges)
 * contains 0b0b7d10 localize MCP
 * control center status and preset
 * notice: 6 new settings_mcp_
 * control_center_* keys x11 locales,
 * replacing hardcoded English status
 * summary + applied-preset notice.
 * Apple 266bba2f..32506d3c s1664
 * wires openImageError at picker
 * read sites + baseline - no Linux
 * facet (c832 covered decode errors).
 * Linux gap grep-verified: none of
 * the 6 keys in this tree. Queued
 * MCP l10n facet, now landed.
 * Translated to Linux parameters:
 * Qt6 desktop MCP control center
 * (mouse+keyboard, multi-window),
 * AT-SPI polite live region, stable
 * unlocalized objectName, Filament
 * Vulkan over base linuxX64/
 * linuxArm64 C ABI. No Compose
 * stringResource surface copied.
 *
 * D-C836-1 catalogue: 6 keys x11
 *   KEY-only sorted (applied_preset,
 *   status_failed, status_running,
 *   status_running_relay,
 *   status_starting, status_stopped,
 *   all settings_mcp_control_center_
 *   prefixed). Conversions exactly:
 *   applied/failed/running %1$s
 *   once; running_relay %1$s + %2$s
 *   each once; starting/stopped no
 *   conversion. Malformed template
 *   invalid, never half-formatted.
 *   No English production default.
 * D-C836-2 status selection mirrors
 *   Android exactly: Running with
 *   INTERNET_RELAY scope selects
 *   status_running_relay, any other
 *   Running scope status_running;
 *   Starting, Failed, Stopped select
 *   their own keys. Applied-preset
 *   notice is its own key, set only
 *   after applying a preset.
 * D-C836-3 arguments verbatim
 *   single-pass: scope label, relay
 *   status text, failure detail and
 *   preset label substituted once,
 *   so an argument containing "%1$s"
 *   stays verbatim. Scope, relay and
 *   preset labels must be non-blank
 *   (blank invalid, never rendered
 *   as an empty name); failure
 *   detail travels verbatim as given.
 * D-C836-4 consumer: missing/blank
 *   template or unknown locale shows
 *   the KEY itself, never English;
 *   stable objectName
 *   mcp_control_center_status; polite
 *   AT-SPI announcement, counters
 *   renders/refusals/key-shown;
 *   teardown refuses further renders.
 * Defects not copied: hardcoded
 * English status/preset text,
 * English default labels in
 * production, blank scope/preset
 * rendered, localized objectNames.
 */
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>

namespace linkpoint::mcpccstatus {

inline constexpr int kCycle = 836;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 6;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kObjectName =
    "mcp_control_center_status";

inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
inline constexpr std::array<const char*, 6> kKeys = {
    "settings_mcp_control_center_applied_preset",
    "settings_mcp_control_center_status_failed",
    "settings_mcp_control_center_status_running",
    "settings_mcp_control_center_status_running_relay",
    "settings_mcp_control_center_status_starting",
    "settings_mcp_control_center_status_stopped"};

enum class Kind {
  AppliedPreset,
  Failed,
  Running,
  RunningRelay,
  Starting,
  Stopped
};
enum class Status { Running, Starting, Failed, Stopped };
enum class Scope { Local, InternetRelay, Other };

inline bool blank(const std::string& s) {
  return s.find_first_not_of(" \t\r\n\f\v") ==
         std::string::npos;
}
inline bool knownLocale(const std::string& locale) {
  for (const char* l : kLocales)
    if (locale == l) return true;
  return false;
}
inline Kind statusKind(Status st, Scope scope) {
  switch (st) {
    case Status::Running:
      return scope == Scope::InternetRelay
                 ? Kind::RunningRelay
                 : Kind::Running;
    case Status::Starting: return Kind::Starting;
    case Status::Failed: return Kind::Failed;
    case Status::Stopped: return Kind::Stopped;
  }
  return Kind::Stopped;
}
inline int argCount(Kind k) {
  switch (k) {
    case Kind::AppliedPreset:
    case Kind::Failed:
    case Kind::Running: return 1;
    case Kind::RunningRelay: return 2;
    case Kind::Starting:
    case Kind::Stopped: return 0;
  }
  return 0;
}
// Template must carry %1$s..%<n>$s, each exactly once.
inline bool validTemplate(const std::string& t, int n) {
  if (blank(t)) return false;
  int seen[3] = {0, 0, 0};
  for (std::size_t i = 0; i < t.size(); ++i) {
    if (t[i] != '%') continue;
    if (i + 3 >= t.size() || t[i + 2] != '$' ||
        t[i + 3] != 's')
      return false;
    const int idx = t[i + 1] - '0';
    if (idx < 1 || idx > n) return false;
    if (++seen[idx] > 1) return false;
    i += 3;
  }
  for (int i = 1; i <= n; ++i)
    if (seen[i] != 1) return false;
  return true;
}
inline std::string substitute(
    const std::string& t,
    const std::array<std::string, 2>& args) {
  std::string out;
  for (std::size_t i = 0; i < t.size();) {
    if (t[i] == '%' && i + 3 < t.size() &&
        t[i + 2] == '$' && t[i + 3] == 's' &&
        t[i + 1] >= '1' && t[i + 1] <= '2') {
      out += args[t[i + 1] - '1'];
      i += 4;
    } else {
      out += t[i++];
    }
  }
  return out;
}

class Policy {
 public:
  // arg1: preset label / failure detail / scope label;
  // arg2: relay status text (RunningRelay only).
  std::optional<std::string> render(
      const std::string& locale, Kind kind,
      const std::string& arg1, const std::string& arg2,
      const std::string& tmpl) {
    const bool needArg1 = kind == Kind::AppliedPreset ||
                          kind == Kind::Running ||
                          kind == Kind::RunningRelay;
    if (tornDown_ || (needArg1 && blank(arg1)) ||
        (kind == Kind::RunningRelay && blank(arg2))) {
      ++refusals_;
      return std::nullopt;
    }
    const char* key = kKeys[static_cast<int>(kind)];
    if (!knownLocale(locale) || blank(tmpl)) {
      ++renders_;
      ++keyShown_;
      return std::string(key);
    }
    if (!validTemplate(tmpl, argCount(kind))) {
      ++refusals_;
      return std::nullopt;
    }
    ++renders_;
    return substitute(tmpl, {arg1, arg2});
  }
  std::optional<std::string> status(
      const std::string& locale, Status st, Scope scope,
      const std::string& arg1, const std::string& arg2,
      const std::string& tmpl) {
    return render(locale, statusKind(st, scope), arg1,
                  arg2, tmpl);
  }

  void teardown() { tornDown_ = true; }
  bool tornDown() const { return tornDown_; }
  int renders() const { return renders_; }
  int refusals() const { return refusals_; }
  int keyShown() const { return keyShown_; }

 private:
  bool tornDown_ = false;
  int renders_ = 0;
  int refusals_ = 0;
  int keyShown_ = 0;
};

inline bool mcpCcStatusOk836() {
  Policy p;
  auto relay = p.status(
      "en", Status::Running, Scope::InternetRelay,
      "Internet relay", "connected %1$s",
      "Running \xc2\xb7 %1$s (%2$s)");
  auto local = p.status("de", Status::Running,
                        Scope::Local, "Local", "",
                        "Running \xc2\xb7 %1$s");
  auto failed = p.status("en", Status::Failed,
                         Scope::Local, "boom %2$s", "",
                         "Failed: %1$s");
  auto starting = p.status("en", Status::Starting,
                           Scope::Local, "", "",
                           "Starting MCP server...");
  auto stopped = p.status(
      "en", Status::Stopped, Scope::Local, "", "",
      "Stopped \xc2\xb7 Toggle on");
  auto preset = p.render("fr", Kind::AppliedPreset,
                         "Read-only", "",
                         "Applied preset: %1$s");
  auto blankScope = p.status("en", Status::Running,
                             Scope::Local, " ", "",
                             "Running \xc2\xb7 %1$s");
  auto blankRelay = p.status(
      "en", Status::Running, Scope::InternetRelay,
      "Relay", " ", "Running \xc2\xb7 %1$s (%2$s)");
  auto missing = p.status("ja", Status::Stopped,
                          Scope::Local, "", "", " ");
  auto unknown = p.render("xx", Kind::AppliedPreset,
                          "P", "", "Applied preset: %1$s");
  auto malformed = p.status("en", Status::Starting,
                            Scope::Local, "", "",
                            "Starting %1$s");
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(kKeys[i - 1], kKeys[i]) < 0;
  const int r = p.renders(), f = p.refusals(),
            ks = p.keyShown();
  p.teardown();
  auto after = p.status("en", Status::Stopped,
                        Scope::Local, "", "", "Stopped");
  return kCycle == 836 && kDecisions == 4 &&
         kKeyCount == 6 && kLocaleCount == 11 &&
         ordered &&
         statusKind(Status::Running,
                    Scope::InternetRelay) ==
             Kind::RunningRelay &&
         statusKind(Status::Running, Scope::Other) ==
             Kind::Running &&
         relay &&
         *relay == "Running \xc2\xb7 Internet relay "
                   "(connected %1$s)" &&
         local && *local == "Running \xc2\xb7 Local" &&
         failed && *failed == "Failed: boom %2$s" &&
         starting && *starting == "Starting MCP server..." &&
         stopped && preset &&
         *preset == "Applied preset: Read-only" &&
         !blankScope && !blankRelay && missing &&
         *missing == kKeys[5] && unknown &&
         *unknown == kKeys[0] && !malformed && r == 8 &&
         f == 3 && ks == 2 && !after;
}

}  // namespace linkpoint::mcpccstatus
