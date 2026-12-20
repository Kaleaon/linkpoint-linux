/* BugReportNoticeL10nPolicy - c811.
 * Origin: Android ddcfded6 "i18n(shell):
 * localize remaining BugReportUi notices"
 * (8c29a9f7..2e6d1d6b 2c/14f; 2e6d1d6b is
 * test consolidation, Apple f93ff111..
 * 124abe1e SoundRadar queued). Remaining
 * BugReportUi notices were hardcoded
 * English; fix adds 8 shell_bug_report_*
 * keys x11 locales, reusing pre-existing
 * compiled_ok_state. Linux gap grep-
 * verified: none of the 8 new keys existed.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; diagnostics panel is a
 * Qt widget, KEY contract shared, no Compose
 * parameter copied, missing locale = KEY.
 *
 * D-C811-1 catalogue: 9 keys sorted,
 *   KEY-only, 8 new x11 + compiled_ok_state
 *   pre-existing; crash_announcement and
 *   shader_error_detail take %1$s exactly
 *   once, cleared_filamat_cache takes %1$d
 *   exactly once, the other six take no
 *   conversion; a template missing,
 *   duplicating, or adding a conversion is
 *   invalid.
 * D-C811-2 surfaces: crash announcement
 *   carries the report title verbatim
 *   (blank title invalid); diagnostic test
 *   title and message are distinct keys,
 *   never swapped; cleared-cache count is
 *   the removed-file count (>=0, negative
 *   invalid); detail titles stack-trace vs
 *   3d-scene-report are distinct, unknown
 *   detail kind invalid; mesh-scan clipboard
 *   label is its own key (label only, the
 *   markdown body is never localized).
 * D-C811-3 shader state: error present ->
 *   shader_error_detail with the error
 *   verbatim (Android passes rec.error ?: "",
 *   so a blank error string stays valid and
 *   is not relabelled compiled-ok); no error
 *   -> compiled_ok_state, error text ignored.
 * D-C811-4 consumer: missing locale shows
 *   the KEY itself, never English; stable Qt
 *   objectNames never localized; polite
 *   AT-SPI announcement is the notice alone
 *   (crash announcement assertive, as on
 *   Android); counters per surface plus
 *   unknown-key; teardown clears and refuses.
 * Defects not copied: hardcoded English,
 * English masking, title/message swap,
 * stack/scene title swap, blank-error
 * relabelled compiled-ok, arg drop/dup,
 * localized objectNames/markdown.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::bugreportnotice {

inline constexpr int kCycle = 811;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 9;
inline constexpr int kNewKeyCount = 8;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kClearedCacheKey =
    "shell_bug_report_cleared_filamat_cache";
inline constexpr const char* kCompiledOkKey =
    "shell_bug_report_compiled_ok_state";
inline constexpr const char* kCrashAnnouncementKey =
    "shell_bug_report_crash_announcement";
inline constexpr const char* kDetailSceneKey =
    "shell_bug_report_detail_3d_scene_report";
inline constexpr const char* kDetailStackKey =
    "shell_bug_report_detail_stack_trace";
inline constexpr const char* kDiagnosticMessageKey =
    "shell_bug_report_diagnostic_test_message";
inline constexpr const char* kDiagnosticTitleKey =
    "shell_bug_report_diagnostic_test_title";
inline constexpr const char* kMeshLabelKey =
    "shell_bug_report_mesh_scan_clipboard_label";
inline constexpr const char* kShaderErrorKey =
    "shell_bug_report_shader_error_detail";
inline constexpr const char* kStatusObjectName =
    "bug_report_notice_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.bug_report_notice.l10n_status";
inline constexpr const char* kUnknownKey =
    "bug_report_notice_l10n_unknown_key";

inline const char* const* catalogue() {
  static const char* keys[] = {
      kClearedCacheKey,     kCompiledOkKey,
      kCrashAnnouncementKey, kDetailSceneKey,
      kDetailStackKey,      kDiagnosticMessageKey,
      kDiagnosticTitleKey,  kMeshLabelKey,
      kShaderErrorKey};
  return keys;
}
inline bool isKnownKey(const char* key) {
  if (!key) return false;
  for (int i = 0; i < kKeyCount; ++i)
    if (std::strcmp(key, catalogue()[i]) == 0)
      return true;
  return false;
}
inline bool blank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\r' &&
        c != '\n' && c != '\f' && c != '\v')
      return false;
  return true;
}

struct Message {
  std::string text;
  const char* key = kUnknownKey;
  const char* objectName = kStatusObjectName;
  bool valid = false;
  bool keyShown = false;
  bool assertive = false;
  std::string announcement() const { return text; }
};

inline bool substitute(
    const std::string& tmpl,
    const std::vector<std::pair<std::string, std::string>>&
        args,
    std::string* out) {
  std::string probe = tmpl;
  for (const auto& [token, value] : args) {
    (void)value;
    std::size_t pos = probe.find(token);
    if (pos == std::string::npos) return false;
    if (probe.find(token, pos + token.size()) !=
        std::string::npos)
      return false;
    probe.erase(pos, token.size());
  }
  if (probe.find('%') != std::string::npos)
    return false;
  std::string result = tmpl;
  for (const auto& [token, value] : args)
    result.replace(result.find(token), token.size(),
                   value);
  *out = result;
  return true;
}

inline Message finish(
    const char* key, const char* objectName,
    const std::string& resolvedTemplate,
    const std::vector<std::pair<std::string, std::string>>&
        args,
    bool assertive = false) {
  Message out;
  out.key = key;
  out.objectName = objectName;
  out.assertive = assertive;
  if (blank(resolvedTemplate)) {
    out.text = key;
    out.keyShown = true;
    out.valid = true;
    return out;
  }
  out.valid = substitute(resolvedTemplate, args, &out.text);
  if (!out.valid) out.text.clear();
  return out;
}

inline Message crashAnnouncement(
    const std::string& title,
    const std::string& resolvedTemplate) {
  if (blank(title)) {
    Message out;
    out.objectName = "bug_report_crash_announcement";
    out.assertive = true;
    return out;
  }
  return finish(kCrashAnnouncementKey,
                "bug_report_crash_announcement",
                resolvedTemplate, {{"%1$s", title}},
                true);
}
inline Message diagnosticTestTitle(
    const std::string& resolvedTemplate) {
  return finish(kDiagnosticTitleKey,
                "bug_report_diagnostic_test_title",
                resolvedTemplate, {});
}
inline Message diagnosticTestMessage(
    const std::string& resolvedTemplate) {
  return finish(kDiagnosticMessageKey,
                "bug_report_diagnostic_test_message",
                resolvedTemplate, {});
}
inline Message clearedCache(
    int removed, const std::string& resolvedTemplate) {
  if (removed < 0) {
    Message out;
    out.objectName = "bug_report_cleared_filamat_cache";
    return out;
  }
  return finish(kClearedCacheKey,
                "bug_report_cleared_filamat_cache",
                resolvedTemplate,
                {{"%1$d", std::to_string(removed)}});
}
inline Message shaderState(
    bool hasError, const std::string& error,
    const std::string& resolvedTemplate) {
  if (hasError)
    return finish(kShaderErrorKey,
                  "bug_report_shader_state",
                  resolvedTemplate, {{"%1$s", error}});
  return finish(kCompiledOkKey, "bug_report_shader_state",
                resolvedTemplate, {});
}
enum class DetailKind : int {
  StackTrace = 0,
  SceneReport = 1
};
inline Message detailTitle(
    DetailKind kind, const std::string& resolvedTemplate) {
  if (kind == DetailKind::StackTrace)
    return finish(kDetailStackKey,
                  "bug_report_detail_title",
                  resolvedTemplate, {});
  if (kind == DetailKind::SceneReport)
    return finish(kDetailSceneKey,
                  "bug_report_detail_title",
                  resolvedTemplate, {});
  Message out;
  out.objectName = "bug_report_detail_title";
  return out;
}
inline Message detailTitleCode(
    int code, const std::string& resolvedTemplate) {
  if (code < 0 || code > 1) {
    Message out;
    out.objectName = "bug_report_detail_title";
    return out;
  }
  return detailTitle(static_cast<DetailKind>(code),
                     resolvedTemplate);
}
inline Message meshClipboardLabel(
    const std::string& resolvedTemplate) {
  return finish(kMeshLabelKey,
                "bug_report_mesh_scan_clipboard_label",
                resolvedTemplate, {});
}

class Policy {
 public:
  Message crash(const std::string& title,
                const std::string& resolvedTemplate) {
    if (tornDown_) return refused();
    ++crash_;
    return crashAnnouncement(title, resolvedTemplate);
  }
  Message notice(const char* key,
                 const std::string& resolvedTemplate) {
    if (tornDown_) return refused();
    if (!isKnownKey(key)) {
      ++unknown_;
      Message out;
      out.text = key ? key : kUnknownKey;
      out.keyShown = true;
      return out;
    }
    ++notice_;
    if (std::strcmp(key, kDiagnosticTitleKey) == 0)
      return diagnosticTestTitle(resolvedTemplate);
    if (std::strcmp(key, kDiagnosticMessageKey) == 0)
      return diagnosticTestMessage(resolvedTemplate);
    if (std::strcmp(key, kMeshLabelKey) == 0)
      return meshClipboardLabel(resolvedTemplate);
    Message out;
    out.key = key;
    return out;
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t crashCount() const { return crash_; }
  int64_t noticeCount() const { return notice_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    crash_ = notice_ = unknown_ = 0;
    tornDown_ = true;
  }

 private:
  Message refused() {
    Message out;
    out.text = kUnknownKey;
    out.keyShown = true;
    return out;
  }
  bool tornDown_ = false;
  int64_t crash_ = 0, notice_ = 0, unknown_ = 0;
};

inline bool bugReportNoticeOk811() {
  Policy p;
  auto crash = p.crash("SIGSEGV in renderer",
                       "Crash: %1$s");
  auto blankTitle = crashAnnouncement(" ", "Crash: %1$s");
  auto title = diagnosticTestTitle("TITLE-x");
  auto message = diagnosticTestMessage("MSG-x");
  auto cleared = clearedCache(3, "Cleared %1$d file(s).");
  auto clearedZero = clearedCache(0, "Cleared %1$d.");
  auto clearedNeg = clearedCache(-1, "Cleared %1$d.");
  auto shaderErr = shaderState(true, "link failed",
                               "Error: %1$s");
  auto shaderBlank = shaderState(true, "", "Error: %1$s");
  auto shaderOk = shaderState(false, "stale", "OK-x");
  auto stack = detailTitle(DetailKind::StackTrace, "ST-x");
  auto scene = detailTitle(DetailKind::SceneReport, "SC-x");
  auto detailBad = detailTitleCode(9, "x");
  auto mesh = meshClipboardLabel("MESH-x");
  auto dup = clearedCache(1, "%1$d %1$d");
  auto stray = diagnosticTestTitle("T %1$s");
  auto missing = meshClipboardLabel(" ");
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(catalogue()[i - 1],
                          catalogue()[i]) < 0 &&
              isKnownKey(catalogue()[i]);
  return kCycle == 811 && kDecisions == 4 &&
         kKeyCount == 9 && kNewKeyCount == 8 &&
         kLocaleCount == 11 && ordered &&
         !isKnownKey("shell_bug_report_unknown") &&
         crash.valid && crash.assertive &&
         crash.key == kCrashAnnouncementKey &&
         crash.text == "Crash: SIGSEGV in renderer" &&
         !blankTitle.valid &&
         title.key == kDiagnosticTitleKey &&
         title.text == "TITLE-x" &&
         message.key == kDiagnosticMessageKey &&
         message.text == "MSG-x" &&
         cleared.text == "Cleared 3 file(s)." &&
         cleared.key == kClearedCacheKey &&
         clearedZero.valid && !clearedNeg.valid &&
         shaderErr.text == "Error: link failed" &&
         shaderErr.key == kShaderErrorKey &&
         shaderBlank.valid &&
         shaderBlank.key == kShaderErrorKey &&
         shaderBlank.text == "Error: " &&
         shaderOk.key == kCompiledOkKey &&
         shaderOk.text == "OK-x" &&
         stack.key == kDetailStackKey &&
         scene.key == kDetailSceneKey &&
         !detailBad.valid &&
         mesh.key == kMeshLabelKey &&
         mesh.text == "MESH-x" && !dup.valid &&
         !stray.valid && missing.keyShown &&
         missing.text == kMeshLabelKey &&
         p.crashCount() == 1 && p.unknown() == 0;
}

}  // namespace linkpoint::bugreportnotice
