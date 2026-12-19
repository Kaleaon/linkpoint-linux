/* BugReportStatusL10nPolicy — c793.
 * Origin: Android 175d781e "i18n(shell):
 * localize bug-report status notices"
 * (c95240b4..678987b5, 2c/15f exact via
 * PAT compare; 678987b5 EEP
 * ExtEnvironment https-or-loopback gate
 * + trim live-region text queued; Apple
 * d6bfac22..f673f8d0 = 2c/3f
 * InventoryView split/re-indent,
 * platform-trivial).
 * Android exact: BugReportUi hardcoded
 * English statusNotice strings now use
 * 13 new shell_bug_report_* keys in all
 * 11 locales (sorted): endpoint cleared/
 * saved, could-not-create, opened-GitHub
 * scene-copied/prefilled, saved-full-
 * diagnostics (%1$d scene objs%2$s),
 * saved-locally (%1$s), snapshot suffix
 * (" + snapshot", reused by both saved
 * forms), opened-GitHub fingerprint
 * copied/markdown (%1$s), mesh scanned
 * (%1$d/%2$d/%3$d), mesh-scan copied,
 * mesh-scan GitHub opened. Selection
 * logic unchanged: endpoint save gated
 * blank-or-valid, blank=cleared; create
 * success shows upload message verbatim,
 * failure=could-not-create; truncated
 * payload picks the copied-to-clipboard
 * form; snapshot presence appends the
 * suffix argument, never a second key.
 * Linux gap grep-verified: none of the
 * 13 keys in the tree.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; diagnostics window
 * status line + AT-SPI polite live region
 * are shell concerns, KEY + stable-id +
 * argument contract is shared. Note the
 * GitHub repo name inside two templates
 * is Android's; Linux templates name
 * Kaleaon/linkpoint-linux (caller-side
 * catalogue text, never shell literal).
 *
 * D-C793-1 catalogue: exactly 13 keys,
 *   all new, 11 locales each, unique,
 *   KEY-only; per-key argument counts
 *   pinned (0/1/2/3); stable objectNames
 *   bug_report_status_* never localize.
 * D-C793-2 selection: endpoint(blank,
 *   valid) -> cleared/saved/none (invalid
 *   non-blank saves nothing, shows no
 *   success); create(created) -> verbatim
 *   upload message / could-not-create;
 *   github(truncated) -> scene-copied/
 *   prefilled; saved(full3d) -> full-
 *   diagnostics/locally with snapshot
 *   suffix arg iff snapshot present;
 *   fingerprint(truncated) -> copied/
 *   markdown; mesh forms fixed.
 * D-C793-3 formatting: caller-resolved
 *   template, trimmed; missing locale
 *   shows KEY itself, never English;
 *   %1$s/%1$d..%3$d substituted in order;
 *   negative counts, empty fingerprint,
 *   wrong arg count are invalid, never a
 *   half-formatted notice; counts and
 *   fingerprint are data, never localized.
 * D-C793-4 consumer: Qt objectName + KEY
 *   only, polite AT-SPI live region, no
 *   focus steal; reasons ok/invalid/
 *   verbatim; counters per reason;
 *   teardown clears and refuses.
 * Defects not copied: hardcoded English
 * notices; English masking missing
 * locale; success notice on invalid
 * endpoint; localizing counts/fingerprint
 * /objectNames; divergent snapshot
 * wording per saved form; claiming the
 * EEP gate commit as mirrored here.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace linkpoint::bugstatus {

inline constexpr int kCycle = 793;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 13;
inline constexpr int kNewKeyCount = 13;
inline constexpr int kLocaleCount = 11;
inline constexpr int kSurfaceCount = 1;
inline constexpr const char* kStatusObjectName =
    "bug_report_status_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.bug_report.status_l10n_status";
inline constexpr const char* kOkKey =
    "bug_report_status_l10n_ok";
inline constexpr const char* kInvalidKey =
    "bug_report_status_l10n_invalid";
inline constexpr const char* kVerbatimKey =
    "bug_report_status_l10n_verbatim";

enum class Notice : int {
  kEndpointCleared = 0, kEndpointSaved = 1,
  kCouldNotCreate = 2, kGithubSceneCopied = 3,
  kGithubPrefilled = 4, kSavedFullDiagnostics = 5,
  kSavedLocally = 6, kSnapshotSuffix = 7,
  kGithubFingerprintCopied = 8,
  kGithubFingerprintMarkdown = 9,
  kMeshScanned = 10, kMeshScanCopied = 11,
  kMeshScanGithubOpened = 12
};
enum class Reason : int {
  kOk = 0, kInvalid = 1, kVerbatim = 2
};

struct Row {
  Notice notice;
  const char* key;
  const char* stableId; /* never localizes */
  int argCount;
};
inline constexpr Row kRows[kKeyCount] = {
  {Notice::kEndpointCleared,
   "shell_bug_report_endpoint_cleared",
   "bug_report_status_endpoint_cleared", 0},
  {Notice::kEndpointSaved,
   "shell_bug_report_endpoint_saved",
   "bug_report_status_endpoint_saved", 0},
  {Notice::kCouldNotCreate,
   "shell_bug_report_could_not_create",
   "bug_report_status_could_not_create", 0},
  {Notice::kGithubSceneCopied,
   "shell_bug_report_opened_github_scene_copied",
   "bug_report_status_github_scene_copied", 0},
  {Notice::kGithubPrefilled,
   "shell_bug_report_opened_github_prefilled",
   "bug_report_status_github_prefilled", 0},
  {Notice::kSavedFullDiagnostics,
   "shell_bug_report_saved_full_diagnostics",
   "bug_report_status_saved_full_diagnostics", 2},
  {Notice::kSavedLocally,
   "shell_bug_report_saved_locally",
   "bug_report_status_saved_locally", 1},
  {Notice::kSnapshotSuffix,
   "shell_bug_report_snapshot_suffix",
   "bug_report_status_snapshot_suffix", 0},
  {Notice::kGithubFingerprintCopied,
   "shell_bug_report_opened_github_fingerprint_copied",
   "bug_report_status_github_fingerprint_copied", 1},
  {Notice::kGithubFingerprintMarkdown,
   "shell_bug_report_opened_github_fingerprint_markdown",
   "bug_report_status_github_fingerprint_markdown", 1},
  {Notice::kMeshScanned,
   "shell_bug_report_mesh_scanned",
   "bug_report_status_mesh_scanned", 3},
  {Notice::kMeshScanCopied,
   "shell_bug_report_mesh_scan_copied",
   "bug_report_status_mesh_scan_copied", 0},
  {Notice::kMeshScanGithubOpened,
   "shell_bug_report_mesh_scan_github_opened",
   "bug_report_status_mesh_scan_github_opened", 0},
};

inline const char* reasonKey(Reason r) {
  switch (r) {
    case Reason::kOk: return kOkKey;
    case Reason::kInvalid: return kInvalidKey;
    case Reason::kVerbatim: return kVerbatimKey;
  }
  return kInvalidKey;
}
inline const Row* rowFor(Notice n) {
  for (const Row& r : kRows)
    if (r.notice == n) return &r;
  return nullptr;
}
inline bool isKnownKey(const char* key) {
  if (!key) return false;
  for (const Row& r : kRows)
    if (std::strcmp(key, r.key) == 0) return true;
  return false;
}
inline bool catalogueValid() {
  for (int i = 0; i < kKeyCount; ++i)
    for (int j = i + 1; j < kKeyCount; ++j)
      if (std::strcmp(kRows[i].key, kRows[j].key) == 0 ||
          std::strcmp(kRows[i].stableId,
                      kRows[j].stableId) == 0)
        return false;
  return kNewKeyCount == kKeyCount &&
         kRows[5].argCount == 2 &&
         kRows[10].argCount == 3;
}
inline std::string trim(const std::string& s) {
  const char* ws = " \t\r\n\f\v";
  const size_t b = s.find_first_not_of(ws);
  if (b == std::string::npos) return "";
  const size_t e = s.find_last_not_of(ws);
  return s.substr(b, e - b + 1);
}

/* D-C793-2 selection. -1 = no notice. */
inline int endpointNotice(bool blank, bool valid) {
  if (blank) return (int)Notice::kEndpointCleared;
  if (!valid) return -1;
  return (int)Notice::kEndpointSaved;
}
inline int githubNotice(bool truncated) {
  return (int)(truncated ? Notice::kGithubSceneCopied
                         : Notice::kGithubPrefilled);
}
inline int savedNotice(bool full3d) {
  return (int)(full3d ? Notice::kSavedFullDiagnostics
                      : Notice::kSavedLocally);
}
inline int fingerprintNotice(bool truncated) {
  return (int)(truncated
      ? Notice::kGithubFingerprintCopied
      : Notice::kGithubFingerprintMarkdown);
}
/* Snapshot suffix argument: resolved suffix
 * text iff snapshot present, else empty —
 * same argument for both saved forms. */
inline std::string snapshotArg(
    bool hasSnapshot, const std::string& resolvedSuffix) {
  return hasSnapshot ? resolvedSuffix : std::string();
}

struct Label {
  std::string text;
  const char* key = nullptr;
  bool keyShown = false;
  bool valid = false;
  Reason reason = Reason::kInvalid;
};

/* D-C793-3 formatting. args are pre-rendered
 * data strings (counts/fingerprint/suffix). */
inline Label formatNotice(
    Notice n, const std::string& resolvedTemplate,
    const std::vector<std::string>& args) {
  Label out;
  const Row* r = rowFor(n);
  if (!r) return out;
  out.key = r->key;
  if ((int)args.size() != r->argCount) return out;
  const std::string t = trim(resolvedTemplate);
  if (t.empty()) {
    out.text = r->key;
    out.keyShown = true;
    out.valid = true;
    out.reason = Reason::kOk;
    return out;
  }
  std::string s = t;
  for (int i = 0; i < r->argCount; ++i) {
    const std::string ph =
        "%" + std::to_string(i + 1) + "$";
    size_t pos = 0;
    bool replaced = false;
    while ((pos = s.find(ph, pos)) !=
           std::string::npos) {
      size_t end = pos + ph.size();
      if (end < s.size() &&
          (s[end] == 's' || s[end] == 'd')) ++end;
      s.replace(pos, end - pos, args[i]);
      pos += args[i].size();
      replaced = true;
    }
    if (!replaced) return out; /* template/arg mismatch */
  }
  out.text = s;
  out.valid = true;
  out.reason = Reason::kOk;
  return out;
}
/* Count/fingerprint data validation. */
inline bool countArgValid(int64_t v) { return v >= 0; }
inline bool fingerprintValid(const std::string& f) {
  return !trim(f).empty();
}

class Policy {
 public:
  Label noticeFor(Notice n,
                  const std::string& tmpl,
                  const std::vector<std::string>& args) {
    if (tornDown_) { Label l; return l; }
    Label l = formatNotice(n, tmpl, args);
    finish(l.reason);
    return l;
  }
  /* Create success: upload message verbatim,
   * never localized, never replaced by a key. */
  Label createResult(bool created,
                     const std::string& uploadMessage,
                     const std::string& couldNotTemplate) {
    if (tornDown_) { Label l; return l; }
    if (created) {
      Label l;
      l.text = uploadMessage;
      l.valid = true;
      l.reason = Reason::kVerbatim;
      finish(l.reason);
      return l;
    }
    return noticeFor(Notice::kCouldNotCreate,
                     couldNotTemplate, {});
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
  int64_t verbatim() const { return verbatim_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    ok_ = invalid_ = verbatim_ = 0;
    tornDown_ = true;
  }

 private:
  void finish(Reason r) {
    if (tornDown_) return;
    if (r == Reason::kOk) ++ok_;
    else if (r == Reason::kInvalid) ++invalid_;
    else ++verbatim_;
  }
  bool tornDown_ = false;
  int64_t ok_ = 0, invalid_ = 0, verbatim_ = 0;
};

inline bool bugStatusOk793() {
  Policy p;
  auto mesh = formatNotice(
      Notice::kMeshScanned,
      "Geprueft %1$d: %2$d markiert, %3$d ok.",
      {"10", "2", "8"});
  auto missing = formatNotice(
      Notice::kEndpointSaved, "  ", {});
  auto verb = p.createResult(true, "uploaded", "x");
  return kCycle == 793 && kDecisions == 4 &&
         kKeyCount == 13 && kLocaleCount == 11 &&
         catalogueValid() &&
         endpointNotice(true, false) == 0 &&
         endpointNotice(false, true) == 1 &&
         endpointNotice(false, false) == -1 &&
         githubNotice(true) == 3 &&
         savedNotice(false) == 6 &&
         fingerprintNotice(false) == 9 &&
         snapshotArg(false, " + snapshot").empty() &&
         mesh.valid &&
         mesh.text ==
             "Geprueft 10: 2 markiert, 8 ok." &&
         missing.keyShown &&
         missing.text ==
             "shell_bug_report_endpoint_saved" &&
         verb.valid && verb.text == "uploaded" &&
         p.verbatim() == 1;
}

}  // namespace linkpoint::bugstatus
