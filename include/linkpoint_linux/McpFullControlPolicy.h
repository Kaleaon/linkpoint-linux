/* McpFullControlPolicy - c850.
 * Origin: Android PR #2433 merged
 * d609245e (MCP full control/
 * interface, Joe-ordered; contract
 * A in MIRROR-C848-ANDROID-SPEC.md),
 * queued MCP full-control Linux
 * parity (Joe msg 3990). Server
 * 1.2.0, protocol 2025-03-26, nine
 * catalog tools added. Linux gap
 * grep-verified: no FULL_CONTROL,
 * capture_ui, get_ui_tree or
 * relay_peer anywhere in include/
 * or docs; existing Mcp* policies
 * cover connection block, relay
 * endpoint/validation/status and
 * HUD announce only, untouched.
 * Translated to Linux parameters:
 * Qt6 desktop (mouse+keyboard,
 * multi-window), AT-SPI/QAccessible
 * tree instead of Compose
 * semantics, native window capture
 * instead of PixelCopy, objectName
 * selectors instead of testTag;
 * base linuxX64/linuxArm64 C ABI.
 * No Compose code copied; layout/
 * capture mount is the Qt shell's
 * (U-66). Full Control label/
 * description EN source pinned
 * (Android x11 owed upstream);
 * 2 keys, KEY-only until x11.
 *
 * D-C850-1 nine-tool catalog:
 *   get_ui_tree/get_mcp_status/
 *   get_social_summary READ_ONLY/
 *   ALLOW; ui_interact APP_CONTROL/
 *   ASK; capture_ui TESTING/ASK;
 *   get_diagnostics_bundle TESTING/
 *   ALLOW; trigger_bug_report
 *   TESTING/ASK; voice_media_
 *   control SOCIAL/ASK;
 *   edit_object WORLD_BUILD/OFF
 *   with confirmation floor.
 *   Unknown tool = OFF, always.
 * D-C850-2 FULL_CONTROL profile:
 *   only explicit user selection
 *   arms it (never the agent, never
 *   persisted/exported ALLOWs on
 *   reload); while active every
 *   catalog tool reads ALLOW incl.
 *   floor tools, unknown still OFF;
 *   bearer auth, Emergency Kill
 *   Switch and audit still apply —
 *   kill switch blocks even under
 *   Full Control and re-arming does
 *   not restore it. Ends on any
 *   manual setPermission, any other
 *   profile, persisted-permission
 *   reload, or session reset; on
 *   end floor tools clamp
 *   ALLOW->ASK.
 * D-C850-3 interaction/capture
 *   gates: ui_interact REFUSED
 *   while the MCP Agent control
 *   screen shows (permission/
 *   profile/approval controls
 *   cannot be self-driven);
 *   captureAfter needs capture_ui
 *   ALLOW and treeAfter needs
 *   get_ui_tree ALLOW, else omitted
 *   with an explicit note, never
 *   silently dropped, never
 *   escalates; capture maxWidthPx
 *   clamped 160..4096, wait_for
 *   timeoutMs clamped 0..30000,
 *   bug detail truncated 4000;
 *   sensitive keywords + password
 *   fields masked by default, chat
 *   masked only if redactChat.
 * D-C850-4 relay frames/labels:
 *   a JSON object with non-blank
 *   type != ping and no jsonrpc/
 *   method/payload/bearerToken
 *   (e.g. relay_peer) is consumed
 *   silently, never dispatched;
 *   ping still answered by core;
 *   bearer/direct JSON-RPC
 *   unaffected. Label blank/%-
 *   bearing or unknown locale
 *   shows the KEY, never English;
 *   counters armed/ended/refusals/
 *   omissions/key-shown; teardown
 *   refuses further work.
 * Defects not copied: agent self-
 * granting Full Control, persisted
 * ALLOWs restoring it, kill switch
 * bypassed by profile, silent
 * capture/tree omission, relay
 * peer notice answered -32600.
 */
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>

namespace linkpoint::mcpfullcontrol {

inline constexpr int kCycle = 850;
inline constexpr int kDecisions = 4;
inline constexpr int kToolCount = 9;
inline constexpr int kKeyCount = 2;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kServerVersion = "1.2.0";
inline constexpr const char* kProtocolVersion = "2025-03-26";
inline constexpr const char* kLabelKey =
    "enum_mcp_permission_profile_full_control";
inline constexpr const char* kLabelEn = "Full Control";
inline constexpr std::array<const char*, 11> kLocales = {
    "en", "ar", "de", "es", "fr", "it",
    "ja", "ko", "pt-rBR", "ru", "zh-rCN"};

enum class Perm { Off, Ask, Allow };
enum class Category {
  ReadOnly, AppControl, Testing, Social, WorldBuild
};
struct Tool {
  const char* name;
  Category category;
  Perm defaultPerm;
  bool floor;
};
inline constexpr std::array<Tool, 9> kTools = {{
    {"get_ui_tree", Category::ReadOnly, Perm::Allow, false},
    {"get_mcp_status", Category::ReadOnly, Perm::Allow, false},
    {"get_social_summary", Category::ReadOnly, Perm::Allow, false},
    {"ui_interact", Category::AppControl, Perm::Ask, false},
    {"capture_ui", Category::Testing, Perm::Ask, false},
    {"get_diagnostics_bundle", Category::Testing, Perm::Allow, false},
    {"trigger_bug_report", Category::Testing, Perm::Ask, false},
    {"voice_media_control", Category::Social, Perm::Ask, false},
    {"edit_object", Category::WorldBuild, Perm::Off, true},
}};
inline constexpr std::array<const char*, 7> kSensitive = {
    "password", "passwd", "token", "secret",
    "api key", "apikey", "credential"};

inline bool blank(const std::string& s) {
  return s.find_first_not_of(" \t\r\n\f\v") ==
         std::string::npos;
}
inline bool knownLocale(const std::string& locale) {
  for (const char* l : kLocales)
    if (locale == l) return true;
  return false;
}
inline const Tool* findTool(const std::string& name) {
  for (const Tool& t : kTools)
    if (name == t.name) return &t;
  return nullptr;
}

class Policy {
 public:
  // D-C850-2: only explicit user selection arms.
  std::optional<bool> armFullControl(bool byUser) {
    if (tornDown_ || !byUser) {
      ++refusals_;
      return std::nullopt;
    }
    fullControl_ = true;
    ++armed_;
    return true;
  }
  // D-C850-2: manual permission / other profile /
  // persisted reload / session reset all end it.
  std::optional<bool> endFullControl() {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    if (fullControl_) ++ended_;
    fullControl_ = false;
    return true;
  }
  // D-C850-2: persisted ALLOWs never restore it.
  std::optional<bool> reloadPersisted() {
    return endFullControl();
  }
  void setKillSwitch(bool on) { killSwitch_ = on; }
  bool fullControlActive() const { return fullControl_; }

  // D-C850-1/2: effective permission. Unknown=OFF;
  // kill switch blocks even under Full Control;
  // floor tools clamp ALLOW->ASK once it ends.
  std::optional<Perm> effectivePerm(
      const std::string& tool, Perm configured) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    const Tool* t = findTool(tool);
    if (!t) return Perm::Off;
    if (killSwitch_) return Perm::Off;
    if (fullControl_) return Perm::Allow;
    if (t->floor && configured == Perm::Allow)
      return Perm::Ask;
    return configured;
  }
  std::optional<Perm> defaultPerm(const std::string& tool) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    const Tool* t = findTool(tool);
    if (!t) return Perm::Off;
    return t->defaultPerm;
  }

  // D-C850-3: never self-drive the control screen.
  std::optional<bool> uiInteractAllowed(
      bool controlScreenShowing) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    if (controlScreenShowing) {
      ++refusals_;
      return false;
    }
    return true;
  }
  // D-C850-3: captureAfter/treeAfter omission note.
  std::optional<std::string> afterNote(
      const std::string& what, Perm perm) {
    if (tornDown_ || (what != "captureAfter" &&
                       what != "treeAfter")) {
      ++refusals_;
      return std::nullopt;
    }
    if (perm == Perm::Allow) return std::string();
    ++omissions_;
    const char* p = perm == Perm::Ask ? "ASK" : "OFF";
    const char* need = what == "captureAfter"
        ? "capture_ui" : "get_ui_tree";
    return what + " omitted: " + need +
           " permission is " + p + " (not ALLOW)";
  }
  std::optional<int> clampCaptureWidth(int px) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    if (px < 160) return 160;
    if (px > 4096) return 4096;
    return px;
  }
  std::optional<int> clampWaitMs(int ms) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    if (ms < 0) return 0;
    if (ms > 30000) return 30000;
    return ms;
  }
  std::optional<std::string> truncateDetail(
      const std::string& detail) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    return detail.substr(0, 4000);
  }
  // D-C850-3: sensitive masked by default; chat only
  // when redactChat. Caller passes lowercased text.
  std::optional<bool> maskText(
      const std::string& lowerText, bool isPasswordField,
      bool isChatLike, bool redactChat) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    if (isPasswordField) return true;
    for (const char* k : kSensitive)
      if (lowerText.find(k) != std::string::npos)
        return true;
    return isChatLike && redactChat;
  }

  // D-C850-4: relay control-frame classifier.
  std::optional<bool> consumeSilently(
      const std::string& type, bool hasJsonRpc,
      bool hasMethod, bool hasPayload, bool hasBearer) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    return !blank(type) && type != "ping" && !hasJsonRpc &&
           !hasMethod && !hasPayload && !hasBearer;
  }

  // D-C850-4: label KEY on invalid, never English.
  std::optional<std::string> label(
      const std::string& locale,
      const std::string& resolved) {
    if (tornDown_) {
      ++refusals_;
      return std::nullopt;
    }
    if (!knownLocale(locale) || blank(resolved) ||
        resolved.find('%') != std::string::npos) {
      ++keyShown_;
      return std::string(kLabelKey);
    }
    return resolved;
  }

  void teardown() { tornDown_ = true; }
  int armed() const { return armed_; }
  int ended() const { return ended_; }
  int refusals() const { return refusals_; }
  int omissions() const { return omissions_; }
  int keyShown() const { return keyShown_; }

 private:
  bool tornDown_ = false;
  bool fullControl_ = false;
  bool killSwitch_ = false;
  int armed_ = 0, ended_ = 0, refusals_ = 0;
  int omissions_ = 0, keyShown_ = 0;
};

inline bool mcpFullControlOk850() {
  Policy p;
  auto defEdit = p.defaultPerm("edit_object");
  auto defTree = p.defaultPerm("get_ui_tree");
  auto defUnknown = p.defaultPerm("nope");
  auto agentArm = p.armFullControl(false);
  auto userArm = p.armFullControl(true);
  auto fcEdit = p.effectivePerm("edit_object", Perm::Off);
  auto fcUnknown = p.effectivePerm("nope", Perm::Allow);
  p.setKillSwitch(true);
  auto killed = p.effectivePerm("get_ui_tree", Perm::Allow);
  auto rearm = p.armFullControl(true);
  auto stillKilled =
      p.effectivePerm("get_ui_tree", Perm::Allow);
  p.setKillSwitch(false);
  auto reload = p.reloadPersisted();
  auto clamped = p.effectivePerm("edit_object", Perm::Allow);
  auto interact = p.uiInteractAllowed(true);
  auto interactOk = p.uiInteractAllowed(false);
  auto note = p.afterNote("captureAfter", Perm::Ask);
  auto noNote = p.afterNote("treeAfter", Perm::Allow);
  auto width = p.clampCaptureWidth(99999);
  auto wait = p.clampWaitMs(-5);
  auto detail = p.truncateDetail(std::string(5000, 'x'));
  auto maskPw = p.maskText("hello", true, false, false);
  auto maskTok = p.maskText("api token here", false, false, false);
  auto maskChat = p.maskText("hi", false, true, false);
  auto maskChatR = p.maskText("hi", false, true, true);
  auto peer = p.consumeSilently("relay_peer", false, false, false, false);
  auto ping = p.consumeSilently("ping", false, false, false, false);
  auto rpc = p.consumeSilently("relay_peer", true, false, false, false);
  auto lbl = p.label("de", "Volle Kontrolle");
  auto badLbl = p.label("xx", "x");
  const int ar = p.armed(), en = p.ended(),
            rf = p.refusals(), om = p.omissions(),
            ks = p.keyShown();
  p.teardown();
  auto after = p.armFullControl(true);
  return kCycle == 850 && kDecisions == 4 &&
         kToolCount == 9 && kKeyCount == 2 &&
         std::strcmp(kServerVersion, "1.2.0") == 0 &&
         defEdit && *defEdit == Perm::Off && defTree &&
         *defTree == Perm::Allow && defUnknown &&
         *defUnknown == Perm::Off && !agentArm && userArm &&
         *userArm && fcEdit && *fcEdit == Perm::Allow &&
         fcUnknown && *fcUnknown == Perm::Off && killed &&
         *killed == Perm::Off && rearm && stillKilled &&
         *stillKilled == Perm::Off && reload &&
         !p.fullControlActive() && clamped &&
         *clamped == Perm::Ask && interact && !*interact &&
         interactOk && *interactOk && note &&
         note->find("captureAfter omitted: capture_ui "
                    "permission is ASK (not ALLOW)") == 0 &&
         noNote && noNote->empty() && width && *width == 4096 &&
         wait && *wait == 0 && detail && detail->size() == 4000 &&
         maskPw && *maskPw && maskTok && *maskTok && maskChat &&
         !*maskChat && maskChatR && *maskChatR && peer && *peer &&
         ping && !*ping && rpc && !*rpc && lbl &&
         *lbl == "Volle Kontrolle" && badLbl &&
         *badLbl == kLabelKey && ar == 2 && en == 1 &&
         rf == 2 && om == 1 && ks == 1 && !after;
}

}  // namespace linkpoint::mcpfullcontrol
