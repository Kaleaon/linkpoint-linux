/* McpHudAnnounceL10nPolicy - c837.
 * Origin: Android e3a9e266..97b913b3
 * = 2 commits: 980f368a "localize
 * MCP HUD announcements and
 * kill-switch chip" (11 new
 * settings_mcp_hud_announce_* /
 * settings_mcp_hud_chip_* keys x11
 * locales, sorted, replacing
 * hardcoded English in
 * McpHudOverlays) + 97b913b3 typed
 * MCP relay status (6
 * mcp_bridge_relay_status_* keys,
 * queued as the next facet, not
 * this chunk). Apple
 * 32506d3c..5f0f458c: s1665 MCP
 * control-center status (= c836
 * already landed Linux), s1666 MCP
 * HUD announcements/kill-switch
 * chip (= 980f368a). Linux gap
 * grep-verified: none of the 11 HUD
 * keys in this tree; queued MCP
 * modal facet advancing.
 * Translated to Linux parameters:
 * Qt6 desktop MCP HUD chip + approval
 * overlay (mouse+keyboard,
 * multi-window), AT-SPI assertive
 * live region for kill-switch /
 * expiry, polite for pending count,
 * stable unlocalized objectNames,
 * Filament Vulkan over base
 * linuxX64/linuxArm64 C ABI. No
 * Compose stringResource surface
 * copied.
 *
 * D-C837-1 catalogue: 11 keys x11
 *   KEY-only sorted (announce_
 *   approval_extended,
 *   approval_request, expiry_warning,
 *   kill_switch, pending_many,
 *   pending_none, pending_one;
 *   chip_halted, chip_kill,
 *   chip_kill_count,
 *   chip_kill_description; all
 *   settings_mcp_hud_ prefixed).
 *   Conversions exactly:
 *   approval_extended %1$s+%2$d,
 *   approval_request
 *   %1$s+%2$s+%3$s+%4$d,
 *   expiry_warning %1$d+%2$s,
 *   pending_many/chip_kill_count
 *   %1$d, the rest none. Each
 *   conversion exactly once;
 *   malformed template invalid,
 *   never half-formatted; no English
 *   production default label.
 * D-C837-2 announcement selection
 *   mirrors Android: approval
 *   request seconds coerce >=0;
 *   expiry warning / approval
 *   extended seconds coerce >=1;
 *   pending count 0 -> pending_none,
 *   1 -> pending_one, >1 ->
 *   pending_many (negative refused,
 *   not formatted); kill-switch
 *   alert is its own key, announced
 *   only while engaged. Expiry
 *   tracker: at most one warning per
 *   deadline window, only when
 *   0 < remaining <= 20s; a deadline
 *   change re-arms it.
 * D-C837-3 chip selection mirrors
 *   Android: engaged -> chip_halted
 *   label AND content description;
 *   else pending>0 ->
 *   chip_kill_count, else chip_kill,
 *   description chip_kill_
 *   description. Arguments (client,
 *   tool, category) verbatim
 *   single-pass, so an argument
 *   containing "%1$s" stays verbatim;
 *   client/tool/category must be
 *   non-blank.
 * D-C837-4 consumer: missing/blank
 *   template or unknown locale shows
 *   the KEY itself, never English;
 *   stable objectNames
 *   mcp_hud_kill_switch_chip /
 *   mcp_hud_announce_live_region;
 *   counters renders/refusals/
 *   key-shown; teardown refuses
 *   further renders.
 * Defects not copied: hardcoded
 * English HUD text, English default
 * labels in production, negative
 * pending count formatted as many,
 * localized objectNames.
 */
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>

namespace linkpoint::mcphudannounce {

inline constexpr int kCycle = 837;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 11;
inline constexpr int kLocaleCount = 11;
inline constexpr int64_t kExpiryWarningThresholdSec = 20;
inline constexpr const char* kChipObjectName =
    "mcp_hud_kill_switch_chip";
inline constexpr const char* kLiveRegionObjectName =
    "mcp_hud_announce_live_region";

inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};
inline constexpr std::array<const char*, 11> kKeys = {
    "settings_mcp_hud_announce_approval_extended",
    "settings_mcp_hud_announce_approval_request",
    "settings_mcp_hud_announce_expiry_warning",
    "settings_mcp_hud_announce_kill_switch",
    "settings_mcp_hud_announce_pending_many",
    "settings_mcp_hud_announce_pending_none",
    "settings_mcp_hud_announce_pending_one",
    "settings_mcp_hud_chip_halted",
    "settings_mcp_hud_chip_kill",
    "settings_mcp_hud_chip_kill_count",
    "settings_mcp_hud_chip_kill_description"};

enum class Kind {
  ApprovalExtended,
  ApprovalRequest,
  ExpiryWarning,
  KillSwitch,
  PendingMany,
  PendingNone,
  PendingOne,
  ChipHalted,
  ChipKill,
  ChipKillCount,
  ChipKillDescription
};

// Expected conversion kind per position: 's' or 'd',
// 0 = no conversion at that position.
inline std::array<char, 4> conversions(Kind k) {
  switch (k) {
    case Kind::ApprovalExtended: return {'s', 'd', 0, 0};
    case Kind::ApprovalRequest:
      return {'s', 's', 's', 'd'};
    case Kind::ExpiryWarning: return {'d', 's', 0, 0};
    case Kind::PendingMany:
    case Kind::ChipKillCount: return {'d', 0, 0, 0};
    default: return {0, 0, 0, 0};
  }
}
inline bool blank(const std::string& s) {
  return s.find_first_not_of(" \t\r\n\f\v") ==
         std::string::npos;
}
inline bool knownLocale(const std::string& locale) {
  for (const char* l : kLocales)
    if (locale == l) return true;
  return false;
}
inline Kind pendingKind(int64_t count) {
  if (count == 0) return Kind::PendingNone;
  if (count == 1) return Kind::PendingOne;
  return Kind::PendingMany;
}
inline Kind chipKind(bool engaged, int64_t pending) {
  if (engaged) return Kind::ChipHalted;
  if (pending > 0) return Kind::ChipKillCount;
  return Kind::ChipKill;
}
inline Kind chipDescriptionKind(bool engaged) {
  return engaged ? Kind::ChipHalted
                 : Kind::ChipKillDescription;
}
// Template must carry each expected %<n>$<kind> once.
inline bool validTemplate(const std::string& t, Kind k) {
  if (blank(t)) return false;
  const auto conv = conversions(k);
  int seen[5] = {0, 0, 0, 0, 0};
  for (std::size_t i = 0; i < t.size(); ++i) {
    if (t[i] != '%') continue;
    if (i + 3 >= t.size() || t[i + 2] != '$')
      return false;
    const int idx = t[i + 1] - '0';
    if (idx < 1 || idx > 4 || conv[idx - 1] == 0 ||
        t[i + 3] != conv[idx - 1])
      return false;
    if (++seen[idx] > 1) return false;
    i += 3;
  }
  for (int i = 1; i <= 4; ++i)
    if ((conv[i - 1] != 0) != (seen[i] == 1))
      return false;
  return true;
}
inline std::string substitute(
    const std::string& t,
    const std::array<std::string, 4>& args) {
  std::string out;
  for (std::size_t i = 0; i < t.size();) {
    if (t[i] == '%' && i + 3 < t.size() &&
        t[i + 2] == '$' && t[i + 1] >= '1' &&
        t[i + 1] <= '4' &&
        (t[i + 3] == 's' || t[i + 3] == 'd')) {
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
  std::optional<std::string> render(
      const std::string& locale, Kind kind,
      const std::array<std::string, 4>& args,
      const std::string& tmpl) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    const char* key = kKeys[static_cast<int>(kind)];
    if (!knownLocale(locale) || blank(tmpl)) {
      ++renders_;
      ++keyShown_;
      return std::string(key);
    }
    if (!validTemplate(tmpl, kind)) {
      ++refusals_;
      return std::nullopt;
    }
    ++renders_;
    return substitute(tmpl, args);
  }
  std::optional<std::string> approvalRequest(
      const std::string& locale,
      const std::string& client, const std::string& tool,
      const std::string& category, int64_t remainingSec,
      const std::string& tmpl) {
    if (blank(client) || blank(tool) || blank(category)) {
      ++refusals_;
      return std::nullopt;
    }
    const int64_t sec = remainingSec < 0 ? 0 : remainingSec;
    return render(locale, Kind::ApprovalRequest,
                  {client, tool, category,
                   std::to_string(sec)},
                  tmpl);
  }
  std::optional<std::string> expiryWarning(
      const std::string& locale, const std::string& tool,
      int64_t remainingSec, const std::string& tmpl) {
    if (blank(tool)) {
      ++refusals_;
      return std::nullopt;
    }
    const int64_t sec = remainingSec < 1 ? 1 : remainingSec;
    return render(locale, Kind::ExpiryWarning,
                  {std::to_string(sec), tool, "", ""}, tmpl);
  }
  std::optional<std::string> approvalExtended(
      const std::string& locale, const std::string& tool,
      int64_t remainingSec, const std::string& tmpl) {
    if (blank(tool)) {
      ++refusals_;
      return std::nullopt;
    }
    const int64_t sec = remainingSec < 1 ? 1 : remainingSec;
    return render(locale, Kind::ApprovalExtended,
                  {tool, std::to_string(sec), "", ""}, tmpl);
  }
  std::optional<std::string> pending(
      const std::string& locale, int64_t count,
      const std::string& tmpl) {
    if (count < 0) {
      ++refusals_;
      return std::nullopt;
    }
    return render(locale, pendingKind(count),
                  {std::to_string(count), "", "", ""}, tmpl);
  }
  std::optional<std::string> chip(
      const std::string& locale, bool engaged,
      int64_t pendingCount, const std::string& tmpl) {
    if (pendingCount < 0) {
      ++refusals_;
      return std::nullopt;
    }
    return render(locale, chipKind(engaged, pendingCount),
                  {std::to_string(pendingCount), "", "", ""},
                  tmpl);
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

// At most one expiry warning per deadline window.
class ExpiryTracker {
 public:
  bool onDeadlineChanged(int64_t deadlineMs) {
    if (deadlineMs == deadlineMs_) return false;
    deadlineMs_ = deadlineMs;
    warned_ = false;
    return true;
  }
  bool shouldWarn(int64_t remainingSec) {
    if (warned_ || remainingSec <= 0 ||
        remainingSec > kExpiryWarningThresholdSec)
      return false;
    warned_ = true;
    return true;
  }

 private:
  int64_t deadlineMs_ = -1;
  bool warned_ = false;
};

inline bool mcpHudAnnounceOk837() {
  Policy p;
  auto req = p.approvalRequest(
      "en", "Agent %1$s", "teleport", "World", -5,
      "Agent action request: %1$s wants to run %2$s "
      "(%3$s). Expires in %4$d seconds.");
  auto exp = p.expiryWarning(
      "de", "teleport", 0,
      "%1$d seconds remaining to approve or deny %2$s.");
  auto ext = p.approvalExtended(
      "en", "teleport", 45,
      "Extended timer for %1$s. %2$d seconds remaining.");
  auto kill = p.render("en", Kind::KillSwitch,
                       {"", "", "", ""},
                       "MCP emergency kill switch engaged. "
                       "All agent actions halted.");
  auto none = p.pending("en", 0, "No pending MCP approvals.");
  auto one = p.pending("en", 1, "1 pending MCP approval.");
  auto many = p.pending("en", 3, "%1$d pending MCP approvals.");
  auto neg = p.pending("en", -2, "%1$d pending MCP approvals.");
  auto halted = p.chip("en", true, 3, "MCP Halted");
  auto chipCount = p.chip("en", false, 2, "Kill MCP (%1$d)");
  auto chipPlain = p.chip("en", false, 0, "Kill MCP");
  auto desc = p.render("en", chipDescriptionKind(false),
                       {"", "", "", ""},
                       "MCP Emergency Kill Switch");
  auto blankTool = p.expiryWarning("en", " ", 5, "%1$d %2$s");
  auto missing = p.pending("ja", 0, " ");
  auto unknown = p.chip("xx", false, 0, "Kill MCP");
  auto malformed = p.pending("en", 3, "%1$s pending");
  ExpiryTracker tr;
  const bool tracker =
      !tr.shouldWarn(21) && tr.shouldWarn(20) &&
      !tr.shouldWarn(10) && tr.onDeadlineChanged(1000) &&
      tr.shouldWarn(5) && !tr.onDeadlineChanged(1000);
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(kKeys[i - 1], kKeys[i]) < 0;
  const int r = p.renders(), f = p.refusals(),
            ks = p.keyShown();
  p.teardown();
  auto after = p.pending("en", 0, "No pending MCP approvals.");
  return kCycle == 837 && kDecisions == 4 &&
         kKeyCount == 11 && kLocaleCount == 11 && ordered &&
         tracker && req &&
         *req == "Agent action request: Agent %1$s wants "
                 "to run teleport (World). Expires in 0 "
                 "seconds." &&
         exp &&
         *exp == "1 seconds remaining to approve or deny "
                 "teleport." &&
         ext &&
         *ext == "Extended timer for teleport. 45 "
                 "seconds remaining." &&
         kill && none && one && many &&
         *many == "3 pending MCP approvals." && !neg &&
         halted && *halted == "MCP Halted" && chipCount &&
         *chipCount == "Kill MCP (2)" && chipPlain && desc &&
         !blankTool && missing && *missing == kKeys[5] &&
         unknown && *unknown == kKeys[8] && !malformed &&
         r == 13 && f == 3 && ks == 2 && !after;
}

}  // namespace linkpoint::mcphudannounce
