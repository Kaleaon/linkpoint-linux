/* DisplayVersionRollPolicy — c785.
 * Origin: Android 2e47cf01 "ci: display
 * version rolls 2.0.999 -> 2.1.0" (newest
 * genuine in fc7667de..709373c2 6c/22f;
 * MCP clipboard l10n bb13eebb queued,
 * soak/benchmark/style/fr-apostrophe
 * trivial; Apple 668eb445..a45d5341
 * Swift-layer/teleport-poll, no Linux
 * contract). Android exact: n = run-102,
 * versionName 2.(n/1000).(n%1000) in both
 * publish.yml stamp sites, so run 1101
 * stamps 2.0.999 and run 1102 rolls to
 * 2.1.0, never 2.0.1000; versionCode stays
 * 1000+run, release tag stays v2.0.0.<run>
 * (updater parses run from tag), artifact
 * Linkpoint-<display>.apk; three-part
 * display carries no run, installedRun
 * falls back to versionCode (1101/2101,
 * 1102/2102 boundary vectors). Linux gap
 * grep-verified: lp_update_installed_run
 * (U76) exists, no display-roll derivation
 * or parse. Translated to Linux parameters:
 * Qt6 desktop, mouse+keyboard, Filament
 * Vulkan over base linuxX64/linuxArm64
 * C ABI (lp_c785_verroll_*); shell version
 * still stamped from CMake PROJECT_VERSION
 * (c452, Version.h) — this policy derives/
 * audits the publish display form, it does
 * not become a second version literal.
 * Qt6/moc About/update mount + base .so
 * release feed U-66 pending; arm64 CI
 * pending; #776 untouched.
 *
 * D-C785-1 formula: valid iff run >= 102
 *   (n >= 0) and 1000+run fits int32;
 *   display = 2.(n/1000).(n%1000), patch
 *   always 0..999, never 2.0.1000.
 * D-C785-2 invariants: tag v2.0.0.<run>
 *   and code 1000+run never roll; artifact
 *   stem Linkpoint-<display> (extension is
 *   shell-owned); parse accepts only the
 *   exact stamped shape (major 2, patch
 *   <= 999, no leading zeros/signs/extra
 *   parts) and recovers n/run; installed
 *   run recovery is Android-exact via code
 *   fallback, while validateInstalled
 *   audits display/code agreement instead
 *   of silently trusting a mismatch.
 * D-C785-3 ordering: compare by run/n,
 *   never lexicographically (2.0.999 <
 *   2.1.0); update newer iff releaseRun >
 *   installedRun (asset/skipped-tag stay
 *   U76 lp_update_is_available, not duped).
 * D-C785-4 consumer: Qt objectName + KEY
 *   only, reason ok/invalid-run/invalid-
 *   display/code-mismatch; polite AT-SPI,
 *   no focus steal, no English literals;
 *   counters per reason; teardown clears
 *   counters and refuses until re-created.
 * Defects not copied: 2.0.1000; tag rolling
 * with display; code resetting at roll;
 * string-order compare; leading-zero or
 * 4-part display parsed as rolled form;
 * negative-n stamp; int32 code overflow;
 * mismatch silently trusted; English.
 */
#pragma once
#include <cstdint>
#include <limits>
#include <string>

namespace linkpoint::verroll {

inline constexpr int kCycle = 785;
inline constexpr int kDecisions = 4;
inline constexpr int64_t kRunOffset = 102;
inline constexpr int64_t kRollBase = 1000;
inline constexpr int64_t kCodeOffset = 1000;
inline constexpr int64_t kMajor = 2;
inline constexpr int64_t kBoundaryRun = 1102;
inline constexpr const char* kStatusObjectName =
    "display_version_roll_status";
inline constexpr const char* kStatusKey =
    "shell.update.display_version_roll_status";
inline constexpr const char* kOkKey =
    "display_version_roll_ok";
inline constexpr const char* kInvalidRunKey =
    "display_version_roll_invalid_run";
inline constexpr const char* kInvalidDisplayKey =
    "display_version_roll_invalid_display";
inline constexpr const char* kCodeMismatchKey =
    "display_version_roll_code_mismatch";

enum class Reason : int {
  kOk = 0, kInvalidRun = 1,
  kInvalidDisplay = 2, kCodeMismatch = 3
};

inline const char* keyFor(Reason r) {
  switch (r) {
    case Reason::kOk: return kOkKey;
    case Reason::kInvalidRun: return kInvalidRunKey;
    case Reason::kInvalidDisplay:
      return kInvalidDisplayKey;
    case Reason::kCodeMismatch:
      return kCodeMismatchKey;
  }
  return kInvalidDisplayKey;
}

struct Plan {
  bool valid = false;
  Reason reason = Reason::kInvalidRun;
  const char* key = kInvalidRunKey;
  int64_t run = 0;
  int64_t n = 0;
  int64_t minor = 0;
  int64_t patch = 0;
  int64_t versionCode = 0;
  std::string display;
  std::string tag;
  std::string artifactStem;
};

/* D-C785-1/2: derive every stamped form. */
inline Plan planForRun(int64_t run) {
  Plan p;
  p.run = run;
  const int64_t maxRun =
      static_cast<int64_t>(
          std::numeric_limits<int32_t>::max()) -
      kCodeOffset;
  if (run < kRunOffset || run > maxRun) return p;
  p.valid = true;
  p.reason = Reason::kOk;
  p.key = kOkKey;
  p.n = run - kRunOffset;
  p.minor = p.n / kRollBase;
  p.patch = p.n % kRollBase;
  p.versionCode = kCodeOffset + run;
  p.display = "2." + std::to_string(p.minor) +
              "." + std::to_string(p.patch);
  p.tag = "v2.0.0." + std::to_string(run);
  p.artifactStem = "Linkpoint-" + p.display;
  return p;
}

namespace detail {
inline bool parsePart(const std::string& s,
                      size_t begin, size_t end,
                      int64_t& out) {
  if (begin >= end || end - begin > 18) return false;
  if (end - begin > 1 && s[begin] == '0') return false;
  int64_t v = 0;
  for (size_t i = begin; i < end; ++i) {
    if (s[i] < '0' || s[i] > '9') return false;
    v = v * 10 + (s[i] - '0');
  }
  out = v;
  return true;
}
}  // namespace detail

/* D-C785-2: exact stamped shape only. */
inline Plan parseDisplay(const std::string& s) {
  Plan p;
  p.reason = Reason::kInvalidDisplay;
  p.key = kInvalidDisplayKey;
  const size_t d1 = s.find('.');
  if (d1 == std::string::npos) return p;
  const size_t d2 = s.find('.', d1 + 1);
  if (d2 == std::string::npos) return p;
  if (s.find('.', d2 + 1) != std::string::npos)
    return p;
  int64_t major = 0, minor = 0, patch = 0;
  if (!detail::parsePart(s, 0, d1, major) ||
      !detail::parsePart(s, d1 + 1, d2, minor) ||
      !detail::parsePart(s, d2 + 1, s.size(), patch))
    return p;
  if (major != kMajor || patch >= kRollBase) return p;
  if (minor > (std::numeric_limits<int64_t>::max() -
               kRunOffset) / kRollBase)
    return p;
  const int64_t run = minor * kRollBase + patch +
                      kRunOffset;
  Plan q = planForRun(run);
  if (!q.valid || q.display != s) return p;
  return q;
}

/* Android-exact: 3-part display carries no
 * run; installed run comes from the code. */
inline int64_t installedRun(
    const std::string& /*display*/,
    int64_t versionCode) {
  return versionCode >= kCodeOffset
             ? versionCode - kCodeOffset
             : 0;
}

/* Audit form: mismatch is named, not hidden. */
inline Plan validateInstalled(
    const std::string& display,
    int64_t versionCode) {
  Plan p = parseDisplay(display);
  if (!p.valid) return p;
  if (versionCode != p.versionCode) {
    p.valid = false;
    p.reason = Reason::kCodeMismatch;
    p.key = kCodeMismatchKey;
  }
  return p;
}

/* D-C785-3: numeric ordering only. */
inline int compareRuns(int64_t a, int64_t b) {
  return a < b ? -1 : (a > b ? 1 : 0);
}
inline bool isNewer(int64_t releaseRun,
                    int64_t installed) {
  return releaseRun > installed;
}
inline bool displayVersionRollOk785() {
  const Plan a = planForRun(1101);
  const Plan b = planForRun(1102);
  return a.valid && a.display == "2.0.999" &&
         a.versionCode == 2101 &&
         a.tag == "v2.0.0.1101" && b.valid &&
         b.display == "2.1.0" &&
         b.versionCode == 2102 &&
         b.tag == "v2.0.0.1102" &&
         parseDisplay("2.0.1000").valid == false &&
         installedRun("2.1.0", 2102) == 1102 &&
         isNewer(1102, 1101) && !isNewer(1102, 1102);
}

/* D-C785-4 consumer counters/teardown. */
class Policy {
 public:
  Plan resolveRun(int64_t run) {
    if (tornDown_) {
      Plan p;
      p.run = run;
      ++invalidRun_;
      return p;
    }
    Plan p = planForRun(run);
    count(p.reason);
    return p;
  }
  Plan resolveInstalled(const std::string& display,
                        int64_t versionCode) {
    if (tornDown_) {
      Plan p;
      p.reason = Reason::kInvalidDisplay;
      p.key = kInvalidDisplayKey;
      ++invalidDisplay_;
      return p;
    }
    Plan p = validateInstalled(display, versionCode);
    count(p.reason);
    return p;
  }
  const char* status() const { return kStatusKey; }
  int64_t ok() const { return ok_; }
  int64_t invalidRun() const { return invalidRun_; }
  int64_t invalidDisplay() const {
    return invalidDisplay_;
  }
  int64_t codeMismatch() const {
    return codeMismatch_;
  }
  bool tornDown() const { return tornDown_; }
  void teardown() {
    tornDown_ = true;
    ok_ = invalidRun_ = invalidDisplay_ =
        codeMismatch_ = 0;
  }

 private:
  void count(Reason r) {
    switch (r) {
      case Reason::kOk: ++ok_; break;
      case Reason::kInvalidRun: ++invalidRun_; break;
      case Reason::kInvalidDisplay:
        ++invalidDisplay_; break;
      case Reason::kCodeMismatch:
        ++codeMismatch_; break;
    }
  }
  int64_t ok_ = 0, invalidRun_ = 0;
  int64_t invalidDisplay_ = 0, codeMismatch_ = 0;
  bool tornDown_ = false;
};

}  // namespace linkpoint::verroll
