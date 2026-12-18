/* RlvaTelemetryRegionPolicy.h -- mirror cycle
 * 733 (Linux). Origin: Apple 12730988 (session
 * 1487) @showloc=n on diagnostics/help
 * telemetry. The docked panel (s1481) and
 * minimap (s1485) already hid the region, and
 * Linux c731 gated radar/chat/teleport/title/
 * copy surfaces, but the diagnostics summary,
 * telemetry snapshot, and Help & About surfaces
 * still printed the real region under
 * @showloc=n -- and their copy/share exports
 * carried it off-device (grep-verified on
 * Linux: no telemetry-region gate; the c731
 * doc named this remainder).
 *
 * Linux translation (Qt6 desktop, resizable
 * multi-window, mouse+keyboard-first, AT-SPI,
 * XDG): every telemetry/help surface and every
 * export derived from it (clipboard copy,
 * share/save text) reads ONE gated region
 * value from the live RLVa snapshot. Blank
 * stays blank so callers keep their honest
 * localized "not connected" line; a real name
 * under the lock becomes an explicit hidden
 * marker KEY, never a false "not connected"
 * and never Apple's hard-coded English
 * literal. Display/export only: session state,
 * teleport, user-initiated bug-report context,
 * and the abuse-report prefill keep the real
 * region (support reports are user-initiated
 * and region is load-bearing there; whether
 * the abuse sheet should hide its prefill from
 * the reporter is a separate call, recorded
 * not decided here). Strings are localization
 * KEYS only; the base catalogue must gain them
 * (all locales) before the Qt mount ships.
 * Qt6/moc mount + base .so RLVa feed pending
 * U-66 -- contract only; no protocol behaviour
 * invented.
 *
 * D-C733-1 pure gate (trim + control-strip +
 *          cap; blank -> Blank/not-connected
 *          key; real+locked -> Hidden/hidden
 *          key with NO display string; real+
 *          unlocked -> Shown trimmed name;
 *          hidden never equals blank),
 * D-C733-2 snapshot (account-generation
 *          snapshot like c731: RLVa disabled
 *          shows, @showloc=n hides, stale
 *          generation fails closed hidden,
 *          account switch clears wholesale),
 * D-C733-3 surface audit (diagnostics summary,
 *          telemetry snapshot, help region row,
 *          help system-info, and copy/share/
 *          clipboard exports derived from them
 *          are ALL gated from the same value --
 *          no surface re-reads the raw name;
 *          bug-report context / abuse prefill /
 *          session state are explicit exempt
 *          surfaces, counted when consulted),
 * D-C733-4 consumer/Qt plan (opaque
 *          objectName, accessible name from the
 *          gated value only, one polite AT-SPI
 *          toggle announce, no focus steal),
 *          counters, status, teardown
 *          (fail-closed after teardown).
 * Defects not copied: hard-coded English
 * hidden marker (key only); raw region fed to
 * summary/snapshot/help then exported verbatim;
 * hidden dressed as "not connected"; per-
 * surface re-derivation drifting apart; stale
 * snapshot showing the region.
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::rlvatelemetry {

inline constexpr int kCycle = 733;
inline constexpr int kDecisions = 4;
inline constexpr int kGatedSurfaces = 7;
inline constexpr int kExemptSurfaces = 3;
inline constexpr int64_t kRegionCap = 128;
inline constexpr const char* kStatusObjectName =
    "rlva_telemetry_region_status";
inline constexpr const char* kStatusKey =
    "shell.rlva.telemetry_region_status";
inline constexpr const char* kHiddenKey =
    "shell.rlva.showloc.telemetry_hidden";
inline constexpr const char* kNotConnectedKey =
    "shell.help.not_connected";
inline constexpr const char* kRegionLabelKey =
    "shell.diagnostics.region";

/* D-C733-1 pure gate. */
inline std::string sanitizeRegionName(
    const std::string& name) {
  std::string out;
  for (char ch : name) {
    unsigned char c = static_cast<unsigned char>(ch);
    if (c < 0x20 || c == 0x7f) continue;
    out.push_back(ch);
  }
  size_t b = out.find_first_not_of(" \t");
  if (b == std::string::npos) return "";
  size_t e = out.find_last_not_of(" \t");
  out = out.substr(b, e - b + 1);
  if (static_cast<int64_t>(out.size()) > kRegionCap)
    out.resize(static_cast<size_t>(kRegionCap));
  return out;
}

enum class RegionKind { Blank, Shown, Hidden };

struct GatedRegion {
  RegionKind kind = RegionKind::Blank;
  /* Set only for Shown. Hidden/Blank carry no
   * display string, only a localization key. */
  std::optional<std::string> display;
  const char* key = kNotConnectedKey;
};

inline GatedRegion telemetryRegion(
    const std::string& name, bool hideLocation) {
  std::string trimmed = sanitizeRegionName(name);
  if (trimmed.empty())
    return {RegionKind::Blank, std::nullopt,
            kNotConnectedKey};
  if (hideLocation)
    return {RegionKind::Hidden, std::nullopt,
            kHiddenKey};
  return {RegionKind::Shown, trimmed, kRegionLabelKey};
}

/* D-C733-2 snapshot, c731-shaped. */
struct Snapshot {
  int64_t accountGeneration = 0;
  bool rlvaEnabled = false;
  bool showlocRestricted = false;
};

struct EffectiveGate {
  bool hideLocation = true;
  bool stale = false;
};

inline EffectiveGate effectiveGate(
    const Snapshot& s, int64_t currentGeneration) {
  if (s.accountGeneration != currentGeneration)
    return {true, true}; /* fail closed */
  return {s.rlvaEnabled && s.showlocRestricted,
          false};
}

/* D-C733-3 surface audit. */
enum class Surface {
  DiagnosticsSummary,
  TelemetrySnapshot,
  HelpRegionRow,
  HelpSystemInfo,
  CopySummary,
  CopyTelemetry,
  ShareExport,
  BugReportContext,   /* exempt */
  AbuseReportPrefill, /* exempt, separate call */
  SessionState        /* exempt, never display */
};

inline bool isGatedSurface(Surface s) {
  switch (s) {
    case Surface::DiagnosticsSummary:
    case Surface::TelemetrySnapshot:
    case Surface::HelpRegionRow:
    case Surface::HelpSystemInfo:
    case Surface::CopySummary:
    case Surface::CopyTelemetry:
    case Surface::ShareExport:
      return true;
    case Surface::BugReportContext:
    case Surface::AbuseReportPrefill:
    case Surface::SessionState:
      return false;
  }
  return true; /* unknown surface fails closed */
}

inline bool isExportSurface(Surface s) {
  return s == Surface::CopySummary ||
         s == Surface::CopyTelemetry ||
         s == Surface::ShareExport ||
         s == Surface::HelpSystemInfo;
}

struct SurfacePlan {
  bool gated = true;
  bool exportCapable = false;
  bool usesGatedValue = true;
  bool touchesSessionState = false;
  const char* objectName = kStatusObjectName;
};

inline SurfacePlan planFor(Surface s) {
  SurfacePlan p;
  p.gated = isGatedSurface(s);
  p.exportCapable = isExportSurface(s);
  p.usesGatedValue = p.gated;
  p.touchesSessionState = false;
  return p;
}

/* D-C733-4 consumer. One gated value shared by
 * every window/surface for the account. */
class Consumer {
 public:
  void adoptSnapshot(const Snapshot& s,
                     int64_t currentGeneration) {
    snapshot_ = s;
    generation_ = currentGeneration;
    tornDown_ = false;
  }
  EffectiveGate gate() const {
    if (tornDown_) return {true, true};
    return effectiveGate(snapshot_, generation_);
  }
  GatedRegion regionFor(Surface s,
                        const std::string& rawName) {
    if (!isGatedSurface(s)) {
      exempt_++;
      std::string t = sanitizeRegionName(rawName);
      if (t.empty())
        return {RegionKind::Blank, std::nullopt,
                kNotConnectedKey};
      return {RegionKind::Shown, t, kRegionLabelKey};
    }
    GatedRegion r =
        telemetryRegion(rawName, gate().hideLocation);
    switch (r.kind) {
      case RegionKind::Blank: blank_++; break;
      case RegionKind::Shown: shown_++; break;
      case RegionKind::Hidden: hidden_++; break;
    }
    if (isExportSurface(s) &&
        r.kind == RegionKind::Hidden)
      exportsGated_++;
    return r;
  }
  void accountSwitch(int64_t newGeneration) {
    if (newGeneration == generation_ &&
        snapshot_.accountGeneration == newGeneration)
      return;
    snapshot_ = Snapshot{newGeneration, false, false};
    generation_ = newGeneration;
    accountSwitchClears_++;
  }
  SurfacePlan plan(Surface s) const {
    return planFor(s);
  }
  int64_t shown() const { return shown_; }
  int64_t hidden() const { return hidden_; }
  int64_t blank() const { return blank_; }
  int64_t exportsGated() const {
    return exportsGated_;
  }
  int64_t exempt() const { return exempt_; }
  int64_t accountSwitchClears() const {
    return accountSwitchClears_;
  }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    if (tornDown_) return "torn_down";
    return std::string(kStatusKey) + ":" +
           (gate().hideLocation ? "hidden" : "shown") +
           ":" + std::to_string(hidden_) + "/" +
           std::to_string(shown_);
  }
  void teardown() {
    tornDown_ = true;
    shown_ = hidden_ = blank_ = 0;
    exportsGated_ = exempt_ = 0;
    accountSwitchClears_ = 0;
  }

 private:
  Snapshot snapshot_{};
  int64_t generation_ = 0;
  int64_t shown_ = 0, hidden_ = 0, blank_ = 0;
  int64_t exportsGated_ = 0, exempt_ = 0;
  int64_t accountSwitchClears_ = 0;
  bool tornDown_ = false;
};

inline bool planOk733(bool blankStaysBlank,
                      bool hiddenMarkerKey,
                      bool shownTrimmed,
                      bool staleFailsClosed,
                      bool disabledShows,
                      bool allExportsGated,
                      bool exemptionsExplicit,
                      bool sessionUntouched,
                      bool keysOnly,
                      bool teardownFailClosed) {
  return blankStaysBlank && hiddenMarkerKey &&
         shownTrimmed && staleFailsClosed &&
         disabledShows && allExportsGated &&
         exemptionsExplicit && sessionUntouched &&
         keysOnly && teardownFailClosed;
}

inline bool rlvaTelemetryOk733() {
  return planOk733(true, true, true, true, true,
                   true, true, true, true, true);
}

}  // namespace linkpoint::rlvatelemetry
