/* BugReportTitleL10nPolicy - c812.
 * Origin: Android 9de9221b "i18n(shell):
 * localize BugReportUi report titles and
 * labels" (eaa93a58..0ef7e618 93c/118f,
 * mostly Stitch merges/CI/refactors; Apple
 * 6c71e3d5..50c28374 lands c811 notices,
 * already mirrored). Manual/scene/saved
 * report titles, telemetry/system-info
 * clipboard labels, Aditi/Agni profile
 * labels and mesh-scanner subtitle/summary
 * were hardcoded English; fix adds 12
 * shell_bug_report_* keys x11 locales.
 * Linux gap grep-verified: none existed.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; diagnostics panel is a
 * Qt widget, KEY contract shared, no Compose
 * parameter copied, missing locale = KEY.
 *
 * D-C812-1 catalogue: 12 keys sorted,
 *   KEY-only, all new x11; manual/saved
 *   notes titles take %1$s exactly once,
 *   manual-scene/scene-snapshot take %1$d
 *   exactly once, mesh-scanner summary
 *   takes %1$d..%5$d each exactly once, the
 *   other seven take no conversion; a
 *   template missing, duplicating, or
 *   adding a conversion is invalid.
 * D-C812-2 titles: a non-blank user title
 *   is verbatim (padding kept); blank +
 *   full-scene -> scene-count title (count
 *   >=0, negative invalid); blank + notes
 *   -> notes title with notes truncated to
 *   48 codepoints (manual) / 40 (saved),
 *   blank truncated notes substituting the
 *   resolved general/saved fallback (its
 *   missing locale shows that KEY as arg).
 * D-C812-3 labels: grid profile filter
 *   lowercased (no trim, as Android) maps
 *   aditi/agni to distinct keys, anything
 *   else has no profile label; telemetry
 *   and system-info clipboard labels are
 *   distinct own keys, label only, the
 *   clipboard body is never localized.
 * D-C812-4 mesh subtitle + consumer: no
 *   summary -> idle subtitle; summary ->
 *   five counts (total, flagged, normals,
 *   UVs, scale) in that order, each >=0;
 *   missing locale shows the KEY itself,
 *   never English; stable Qt objectNames
 *   never localized; polite AT-SPI
 *   announcement is the text alone;
 *   counters per surface plus unknown-key;
 *   teardown clears and refuses.
 * Defects not copied: hardcoded English,
 * English masking, aditi/agni swap,
 * telemetry/system-info label swap,
 * manual/saved truncation swap, arg
 * drop/dup/reorder, localized objectNames
 * or clipboard bodies.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::bugreporttitle {

inline constexpr int kCycle = 812;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 12;
inline constexpr int kNewKeyCount = 12;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kGridAditiKey =
    "shell_bug_report_grid_aditi_label";
inline constexpr const char* kGridAgniKey =
    "shell_bug_report_grid_agni_label";
inline constexpr const char* kManualGeneralKey =
    "shell_bug_report_manual_general";
inline constexpr const char* kManualNotesKey =
    "shell_bug_report_manual_notes_title";
inline constexpr const char* kManualSceneKey =
    "shell_bug_report_manual_scene_title";
inline constexpr const char* kMeshIdleKey =
    "shell_bug_report_mesh_scanner_idle_subtitle";
inline constexpr const char* kMeshSummaryKey =
    "shell_bug_report_mesh_scanner_summary";
inline constexpr const char* kSavedNotesKey =
    "shell_bug_report_saved_notes_title";
inline constexpr const char* kSavedFallbackKey =
    "shell_bug_report_saved_title_fallback";
inline constexpr const char* kSceneSnapshotKey =
    "shell_bug_report_scene_snapshot_title";
inline constexpr const char* kSystemInfoKey =
    "shell_bug_report_system_info_clipboard_label";
inline constexpr const char* kTelemetryKey =
    "shell_bug_report_telemetry_clipboard_label";
inline constexpr const char* kStatusObjectName =
    "bug_report_title_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.bug_report_title.l10n_status";
inline constexpr const char* kUnknownKey =
    "bug_report_title_l10n_unknown_key";

inline const char* const* catalogue() {
  static const char* keys[] = {
      kGridAditiKey,    kGridAgniKey,
      kManualGeneralKey, kManualNotesKey,
      kManualSceneKey,  kMeshIdleKey,
      kMeshSummaryKey,  kSavedNotesKey,
      kSavedFallbackKey, kSceneSnapshotKey,
      kSystemInfoKey,   kTelemetryKey};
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
inline std::string takeCodepoints(const std::string& s,
                                  std::size_t n) {
  std::size_t i = 0, taken = 0;
  while (i < s.size() && taken < n) {
    ++i;
    while (i < s.size() &&
           (static_cast<unsigned char>(s[i]) & 0xC0) ==
               0x80)
      ++i;
    ++taken;
  }
  return s.substr(0, i);
}

struct Message {
  std::string text;
  const char* key = kUnknownKey;
  const char* objectName = kStatusObjectName;
  bool valid = false;
  bool keyShown = false;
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
        args) {
  Message out;
  out.key = key;
  out.objectName = objectName;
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

inline Message manualTitle(
    const std::string& userTitle, bool includeFullScene,
    int sceneCount, const std::string& notes,
    const std::string& sceneTemplate,
    const std::string& notesTemplate,
    const std::string& generalTemplate) {
  if (!blank(userTitle)) {
    Message out;
    out.key = kManualNotesKey;
    out.objectName = "bug_report_manual_title";
    out.text = userTitle;
    out.valid = true;
    return out;
  }
  if (includeFullScene) {
    if (sceneCount < 0) {
      Message out;
      out.objectName = "bug_report_manual_title";
      return out;
    }
    return finish(kManualSceneKey,
                  "bug_report_manual_title", sceneTemplate,
                  {{"%1$d", std::to_string(sceneCount)}});
  }
  std::string arg = takeCodepoints(notes, 48);
  if (blank(arg))
    arg = blank(generalTemplate) ? kManualGeneralKey
                                 : generalTemplate;
  return finish(kManualNotesKey, "bug_report_manual_title",
                notesTemplate, {{"%1$s", arg}});
}
inline Message savedTitle(
    const std::string& userTitle, bool includeFullScene,
    int sceneCount, const std::string& notes,
    const std::string& sceneTemplate,
    const std::string& notesTemplate,
    const std::string& fallbackTemplate) {
  if (!blank(userTitle)) {
    Message out;
    out.key = kSavedNotesKey;
    out.objectName = "bug_report_saved_title";
    out.text = userTitle;
    out.valid = true;
    return out;
  }
  if (includeFullScene) {
    if (sceneCount < 0) {
      Message out;
      out.objectName = "bug_report_saved_title";
      return out;
    }
    return finish(kSceneSnapshotKey,
                  "bug_report_saved_title", sceneTemplate,
                  {{"%1$d", std::to_string(sceneCount)}});
  }
  std::string arg = takeCodepoints(notes, 40);
  if (blank(arg))
    arg = blank(fallbackTemplate) ? kSavedFallbackKey
                                  : fallbackTemplate;
  return finish(kSavedNotesKey, "bug_report_saved_title",
                notesTemplate, {{"%1$s", arg}});
}
inline Message gridProfileLabel(
    const std::string& filter,
    const std::string& resolvedTemplate) {
  std::string lower = filter;
  for (char& c : lower)
    if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
  if (lower == "aditi")
    return finish(kGridAditiKey,
                  "bug_report_grid_profile_label",
                  resolvedTemplate, {});
  if (lower == "agni")
    return finish(kGridAgniKey,
                  "bug_report_grid_profile_label",
                  resolvedTemplate, {});
  Message out;
  out.objectName = "bug_report_grid_profile_label";
  return out;
}
inline Message telemetryClipboardLabel(
    const std::string& resolvedTemplate) {
  return finish(kTelemetryKey,
                "bug_report_telemetry_clipboard_label",
                resolvedTemplate, {});
}
inline Message systemInfoClipboardLabel(
    const std::string& resolvedTemplate) {
  return finish(kSystemInfoKey,
                "bug_report_system_info_clipboard_label",
                resolvedTemplate, {});
}
inline Message meshScannerSubtitle(
    bool hasSummary, int total, int flagged, int normals,
    int uvs, int scale,
    const std::string& resolvedTemplate) {
  if (!hasSummary)
    return finish(kMeshIdleKey,
                  "bug_report_mesh_scanner_subtitle",
                  resolvedTemplate, {});
  if (total < 0 || flagged < 0 || normals < 0 || uvs < 0 ||
      scale < 0) {
    Message out;
    out.objectName = "bug_report_mesh_scanner_subtitle";
    return out;
  }
  return finish(kMeshSummaryKey,
                "bug_report_mesh_scanner_subtitle",
                resolvedTemplate,
                {{"%1$d", std::to_string(total)},
                 {"%2$d", std::to_string(flagged)},
                 {"%3$d", std::to_string(normals)},
                 {"%4$d", std::to_string(uvs)},
                 {"%5$d", std::to_string(scale)}});
}

class Policy {
 public:
  Message title(bool saved, const std::string& userTitle,
                bool includeFullScene, int sceneCount,
                const std::string& notes,
                const std::string& sceneTemplate,
                const std::string& notesTemplate,
                const std::string& fallbackTemplate) {
    if (tornDown_) return refused();
    ++title_;
    return saved
               ? savedTitle(userTitle, includeFullScene,
                            sceneCount, notes,
                            sceneTemplate, notesTemplate,
                            fallbackTemplate)
               : manualTitle(userTitle, includeFullScene,
                             sceneCount, notes,
                             sceneTemplate, notesTemplate,
                             fallbackTemplate);
  }
  Message label(const char* key,
                const std::string& resolvedTemplate) {
    if (tornDown_) return refused();
    if (!isKnownKey(key)) {
      ++unknown_;
      Message out;
      out.text = key ? key : kUnknownKey;
      out.keyShown = true;
      return out;
    }
    ++label_;
    if (std::strcmp(key, kTelemetryKey) == 0)
      return telemetryClipboardLabel(resolvedTemplate);
    if (std::strcmp(key, kSystemInfoKey) == 0)
      return systemInfoClipboardLabel(resolvedTemplate);
    if (std::strcmp(key, kMeshIdleKey) == 0)
      return meshScannerSubtitle(false, 0, 0, 0, 0, 0,
                                 resolvedTemplate);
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
  int64_t titleCount() const { return title_; }
  int64_t labelCount() const { return label_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    title_ = label_ = unknown_ = 0;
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
  int64_t title_ = 0, label_ = 0, unknown_ = 0;
};

inline bool bugReportTitleOk812() {
  Policy p;
  std::string longNotes(60, 'n');
  auto user = p.title(false, "  My title  ", true, 5, "",
                      "S %1$d", "N (%1$s)", "GEN-x");
  auto manualScene = manualTitle("", true, 7, "ignored",
                                 "Manual (%1$d objs)",
                                 "N (%1$s)", "GEN-x");
  auto manualNotes = manualTitle(" ", false, 0, longNotes,
                                 "S %1$d", "Manual (%1$s)",
                                 "GEN-x");
  auto manualBlank = manualTitle("", false, 0, "  ",
                                 "S %1$d", "Manual (%1$s)",
                                 "GEN-x");
  auto manualNoGeneral = manualTitle("", false, 0, "",
                                     "S %1$d",
                                     "Manual (%1$s)", " ");
  auto savedScene = savedTitle("", true, 3, "", "Snap %1$d",
                               "Bug (%1$s)", "SAVED-x");
  auto savedNotes = savedTitle("", false, 0, longNotes,
                               "Snap %1$d", "Bug (%1$s)",
                               "SAVED-x");
  auto savedBlank = savedTitle("", false, 0, "", "Snap %1$d",
                               "Bug (%1$s)", "SAVED-x");
  auto negScene = manualTitle("", true, -1, "", "S %1$d",
                              "N (%1$s)", "GEN-x");
  auto aditi = gridProfileLabel("Aditi", "ADITI-x");
  auto agni = gridProfileLabel("AGNI", "AGNI-x");
  auto padded = gridProfileLabel(" agni", "AGNI-x");
  auto other = gridProfileLabel("osgrid", "X-x");
  auto telemetry = telemetryClipboardLabel("TEL-x");
  auto system = systemInfoClipboardLabel("SYS-x");
  auto idle = meshScannerSubtitle(false, 0, 0, 0, 0, 0,
                                  "IDLE-x");
  auto summary = meshScannerSubtitle(
      true, 10, 2, 1, 3, 4,
      "%1$d scanned %2$d flagged N:%3$d U:%4$d S:%5$d");
  auto summaryNeg = meshScannerSubtitle(
      true, 10, -1, 0, 0, 0, "%1$d %2$d %3$d %4$d %5$d");
  auto dup = manualTitle("", true, 1, "", "%1$d %1$d",
                         "N (%1$s)", "GEN-x");
  auto stray = telemetryClipboardLabel("T %1$s");
  auto missing = systemInfoClipboardLabel(" ");
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(catalogue()[i - 1],
                          catalogue()[i]) < 0 &&
              isKnownKey(catalogue()[i]);
  return kCycle == 812 && kDecisions == 4 &&
         kKeyCount == 12 && kNewKeyCount == 12 &&
         kLocaleCount == 11 && ordered &&
         !isKnownKey("shell_bug_report_unknown") &&
         user.valid && user.text == "  My title  " &&
         manualScene.key == kManualSceneKey &&
         manualScene.text == "Manual (7 objs)" &&
         manualNotes.key == kManualNotesKey &&
         manualNotes.text ==
             "Manual (" + std::string(48, 'n') + ")" &&
         manualBlank.text == "Manual (GEN-x)" &&
         manualNoGeneral.text ==
             std::string("Manual (") + kManualGeneralKey +
                 ")" &&
         savedScene.key == kSceneSnapshotKey &&
         savedScene.text == "Snap 3" &&
         savedNotes.text ==
             "Bug (" + std::string(40, 'n') + ")" &&
         savedBlank.text == "Bug (SAVED-x)" &&
         !negScene.valid &&
         aditi.key == kGridAditiKey &&
         aditi.text == "ADITI-x" &&
         agni.key == kGridAgniKey &&
         agni.text == "AGNI-x" && !padded.valid &&
         !other.valid &&
         telemetry.key == kTelemetryKey &&
         telemetry.text == "TEL-x" &&
         system.key == kSystemInfoKey &&
         system.text == "SYS-x" &&
         idle.key == kMeshIdleKey &&
         idle.text == "IDLE-x" &&
         summary.key == kMeshSummaryKey &&
         summary.text ==
             "10 scanned 2 flagged N:1 U:3 S:4" &&
         !summaryNeg.valid && !dup.valid &&
         !stray.valid && missing.keyShown &&
         missing.text == kSystemInfoKey &&
         p.titleCount() == 1 && p.unknown() == 0;
}

}  // namespace linkpoint::bugreporttitle
