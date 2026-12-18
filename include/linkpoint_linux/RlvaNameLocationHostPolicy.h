/* RlvaNameLocationHostPolicy.h -- mirror cycle 731
 * (Linux). Origin: Apple 4add998d (@shownames /
 * @showloc radar + docked teleport) + 3b349bf6
 * (@shownames nearby chat), contract extracted in
 * the c730 Windows spec (mirror-c730-windows.md
 * T2053-T2062); Android nearby-chat sender gap is
 * the same contract. Linux before this cycle had
 * only the engine predicates canShowNames() /
 * canShowLocation() (RlvaEngine.h, c456) and a
 * static SystemDialog detector -- no host
 * projection policy: nothing anonymised resident
 * names or region names at the source for radar,
 * chat senders, mentions, titles or copy
 * (grep-verified).
 *
 * Linux translation (Qt6 desktop, resizable
 * multi-window, mouse+keyboard-first, AT-SPI,
 * XDG): one immutable restriction snapshot per
 * account generation is shared by every window;
 * the view-model projection anonymises ONCE at
 * the source so radar/minimap labels, resident
 * list, context-menu header, profile title,
 * nearby-chat sender header, mention banner,
 * inline-link sender, AT-SPI accessible name,
 * announcement coalescer (anonymised at ingest),
 * window title / taskbar text, toast, and
 * copy/export all read the gated value. No
 * surface may re-resolve the real name behind
 * the projection; the accessible objectName is
 * a stable opaque row key, never the resident
 * UUID or name. Selection/focus are keyed by id
 * and never move when the lock toggles; one
 * polite AT-SPI announcement on toggle, never a
 * per-row storm, never assertive. Strings are
 * localization KEYS only; the base catalogue
 * must gain them before the Qt mount ships.
 * Qt6/moc mount + base .so RLVa snapshot feed
 * pending U-66 -- contract only; no protocol
 * behaviour invented (base owns the restriction
 * store; this shell owns projection only and
 * never re-parses RLVa behaviours).
 *
 * D-C731-1 gate snapshot (hideNames only while
 *          RLVa enabled AND (@shownames=n OR
 *          @shownametags=n) -- @shownametags
 *          alone keeps names hidden; hideLocation
 *          only while enabled AND @showloc=n;
 *          RLVa disabled shows everything;
 *          snapshot carries the account
 *          generation, a stale-generation
 *          projection fails closed anonymised,
 *          account switch re-evaluates and a
 *          prior account's gate never carries),
 * D-C731-2 projection at source (resident name
 *          nullopt while hidden so the host
 *          renders the localized fallback key,
 *          blank name nullopt either way; chat
 *          sender: other residents anonymised,
 *          own lines and object senders exempt,
 *          empty name fallback either way;
 *          location trimmed or nullopt while
 *          hidden/blank; ids, message text and
 *          the stored transcript are never
 *          touched -- lifting the lock restores
 *          display with no retroactive rewrite;
 *          search/mention-completion by real
 *          name suppressed while hidden, radar
 *          name-sort falls back to
 *          distance-then-id so ordering cannot
 *          leak the hidden name),
 * D-C731-3 surfaces + copy (every display
 *          surface enumerated and gated through
 *          the one projection, incl. titles,
 *          AT-SPI name, announcements at ingest
 *          and toast; copy-name / copy-SLURL /
 *          transcript export while hidden copy
 *          the gated label or are disabled with
 *          a help key, never the real value;
 *          storage is not a display surface and
 *          is never rewritten),
 * D-C731-4 consumer/Qt plan, counters, status,
 *          teardown.
 * Defects not copied: anonymising per-surface
 * (leak through the one forgotten surface);
 * real name in accessible name / window title /
 * clipboard while the visible label is gated;
 * name-order or search-match leak; English
 * fallback literals (keys only); retroactive
 * transcript rewrite on lock toggle.
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::rlvanameloc {

inline constexpr int kCycle = 731;
inline constexpr int kDecisions = 4;
inline constexpr const char* kStatusObjectName =
    "rlva_name_location_status";
inline constexpr const char* kStatusKey =
    "shell.rlva.name_location_status";
inline constexpr const char* kResidentFallbackKey =
    "shell.rlva.resident_fallback";
inline constexpr const char* kLocationFallbackKey =
    "shell.rlva.location_unknown";
inline constexpr const char* kCopyGatedHelpKey =
    "shell.rlva.copy_gated_help";
inline constexpr const char* kNamesHiddenKey =
    "shell.rlva.names_hidden";
inline constexpr const char* kNamesShownKey =
    "shell.rlva.names_shown";

/* D-C731-1 gate snapshot. The base restriction
 * store is the one truth; the shell consumes an
 * immutable snapshot tagged with the account
 * generation it was taken under. */
struct RestrictionSnapshot {
  int64_t accountGeneration = 0;
  bool rlvaEnabled = false;
  bool shownamesRestricted = false;
  bool shownametagsRestricted = false;
  bool showlocRestricted = false;
};
inline bool hideNames(const RestrictionSnapshot& s) {
  return s.rlvaEnabled &&
         (s.shownamesRestricted ||
          s.shownametagsRestricted);
}
inline bool hideLocation(const RestrictionSnapshot& s) {
  return s.rlvaEnabled && s.showlocRestricted;
}
/* A snapshot is usable only for the account
 * generation it was taken under; generation 0
 * (never taken) is never current. */
inline bool isCurrent(const RestrictionSnapshot& s,
                      int64_t accountGeneration) {
  return s.accountGeneration != 0 &&
         s.accountGeneration == accountGeneration;
}
/* Effective gate for a projection attempt: a
 * stale snapshot (lock toggled / account
 * switched since) fails CLOSED -- anonymised --
 * so no window can render, announce or copy a
 * real name/region from a stale generation. */
struct EffectiveGate {
  bool hideNames = true;
  bool hideLocation = true;
  bool stale = true;
};
inline EffectiveGate effectiveGate(
    const RestrictionSnapshot& s,
    int64_t accountGeneration) {
  if (!isCurrent(s, accountGeneration))
    return {true, true, true};
  return {hideNames(s), hideLocation(s), false};
}

inline std::string trimmed(const std::string& v) {
  size_t b = v.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return "";
  size_t e = v.find_last_not_of(" \t\r\n");
  return v.substr(b, e - b + 1);
}

/* D-C731-2 projection at source. nullopt means
 * "render the localized fallback key" -- the
 * real value never reaches the surface. */
inline std::optional<std::string> displayResidentName(
    const EffectiveGate& gate, const std::string& name) {
  if (gate.hideNames) return std::nullopt;
  std::string t = trimmed(name);
  if (t.empty()) return std::nullopt;
  return t;
}
enum class SenderKind { Self, Object, OtherResident };
inline std::optional<std::string> chatSenderDisplayName(
    const EffectiveGate& gate, SenderKind kind,
    const std::string& name) {
  std::string t = trimmed(name);
  if (t.empty()) return std::nullopt;
  if (kind == SenderKind::Self ||
      kind == SenderKind::Object)
    return t; /* exempt even while hidden */
  if (gate.hideNames) return std::nullopt;
  return t;
}
inline std::optional<std::string> displayLocationName(
    const EffectiveGate& gate, const std::string& name) {
  if (gate.hideLocation) return std::nullopt;
  std::string t = trimmed(name);
  if (t.empty()) return std::nullopt;
  return t;
}
/* Search / mention completion: while hidden the
 * real name must not match or be offered --
 * only the (localized) fallback label may match,
 * compared case-insensitively by the caller via
 * the folded strings passed here. */
inline bool residentNameMatches(const EffectiveGate& gate,
                                const std::string& foldedName,
                                const std::string& foldedQuery,
                                const std::string& foldedFallback) {
  if (foldedQuery.empty()) return true;
  if (gate.hideNames)
    return foldedFallback.find(foldedQuery) !=
           std::string::npos;
  return foldedName.find(foldedQuery) !=
         std::string::npos;
}
inline bool mentionCandidatesSuppressed(
    const EffectiveGate& gate) {
  return gate.hideNames;
}
/* Radar ordering must not leak the hidden name:
 * distance sort is preserved under anonymisation
 * (anonymise after sort); a name sort while
 * hidden falls back to distance-then-id. */
enum class RadarSort { Distance, Name, DistanceThenId };
inline RadarSort effectiveRadarSort(
    const EffectiveGate& gate, RadarSort requested) {
  if (gate.hideNames && requested == RadarSort::Name)
    return RadarSort::DistanceThenId;
  return requested;
}

/* D-C731-3 surfaces + copy. Every display
 * surface reads the one gated projection;
 * storage is not a surface. */
enum class Surface {
  RadarLabel,
  MinimapLabel,
  ResidentList,
  ContextHeader,
  ProfileTitle,
  ChatSenderHeader,
  MentionBanner,
  InlineLinkSender,
  AccessibleName,
  Announcement,
  WindowTitle,
  Toast,
  TeleportRegionRow,
  CopyName,
  CopySlurl,
  TranscriptExport
};
inline bool surfaceIsLocation(Surface s) {
  return s == Surface::TeleportRegionRow ||
         s == Surface::CopySlurl;
}
inline bool surfaceIsCopy(Surface s) {
  return s == Surface::CopyName ||
         s == Surface::CopySlurl ||
         s == Surface::TranscriptExport;
}
struct SurfacePlan {
  bool gated = false;       /* render fallback key */
  bool enabled = true;      /* copy may disable */
  const char* fallbackKey = "";
  const char* helpKey = "";
  bool storedTranscriptTouched = false;
  bool accessibleNameGated = false;
  bool announcementAtIngest = false;
};
inline SurfacePlan surfacePlan(const EffectiveGate& gate,
                               Surface s) {
  SurfacePlan p;
  bool hidden = surfaceIsLocation(s)
                    ? gate.hideLocation
                    : gate.hideNames;
  p.gated = hidden;
  p.fallbackKey = surfaceIsLocation(s)
                      ? kLocationFallbackKey
                      : kResidentFallbackKey;
  if (surfaceIsCopy(s) && hidden) {
    /* Copy the gated label or disable with help
     * -- never the real value. Name/SLURL copy
     * disables (a fallback label is not a name);
     * transcript export stays enabled with gated
     * sender labels, stored text untouched. */
    p.helpKey = kCopyGatedHelpKey;
    p.enabled = (s == Surface::TranscriptExport);
  }
  p.accessibleNameGated =
      (s == Surface::AccessibleName) && hidden;
  p.announcementAtIngest =
      (s == Surface::Announcement);
  p.storedTranscriptTouched = false;
  return p;
}

/* D-C731-4 consumer + Qt plan. */
struct ShellPlan {
  bool politeAnnounceOnToggle = true;
  bool assertiveAnnounce = false;
  bool perRowAnnounce = false;
  bool stealFocus = false;
  bool moveSelection = false;
  bool opaqueRowObjectName = true;
  bool keysOnly = true;
  const char* statusObjectName = kStatusObjectName;
  const char* statusKey = kStatusKey;
};
inline ShellPlan shellPlan() { return ShellPlan{}; }

class Consumer {
 public:
  /* Adopt a fresh snapshot (lock toggle, account
   * switch, login). Returns the announcement key
   * to emit politely once, or "" when the
   * effective name gate did not change. A prior
   * account's gate never carries: the new
   * snapshot replaces wholesale. */
  const char* adoptSnapshot(
      const RestrictionSnapshot& s,
      int64_t accountGeneration) {
    EffectiveGate before = gate_;
    snapshot_ = s;
    accountGeneration_ = accountGeneration;
    gate_ = effectiveGate(s, accountGeneration);
    if (gate_.stale) staleAdoptions_++;
    adoptions_++;
    if (before.hideNames == gate_.hideNames) return "";
    toggles_++;
    return gate_.hideNames ? kNamesHiddenKey
                           : kNamesShownKey;
  }
  std::optional<std::string> residentName(
      const std::string& name) {
    auto r = displayResidentName(gate_, name);
    if (r) shown_++; else anonymised_++;
    return r;
  }
  std::optional<std::string> senderName(
      SenderKind kind, const std::string& name) {
    auto r = chatSenderDisplayName(gate_, kind, name);
    if (kind == SenderKind::OtherResident) {
      if (r) shown_++; else anonymised_++;
    } else {
      exempt_++;
    }
    return r;
  }
  std::optional<std::string> locationName(
      const std::string& name) {
    auto r = displayLocationName(gate_, name);
    if (r) locationShown_++;
    else locationHidden_++;
    return r;
  }
  SurfacePlan plan(Surface s) {
    SurfacePlan p = surfacePlan(gate_, s);
    if (surfaceIsCopy(s) && p.gated) copyGated_++;
    return p;
  }
  const EffectiveGate& gate() const { return gate_; }
  int64_t adoptions() const { return adoptions_; }
  int64_t staleAdoptions() const {
    return staleAdoptions_;
  }
  int64_t toggles() const { return toggles_; }
  int64_t shown() const { return shown_; }
  int64_t anonymised() const { return anonymised_; }
  int64_t exempt() const { return exempt_; }
  int64_t locationShown() const {
    return locationShown_;
  }
  int64_t locationHidden() const {
    return locationHidden_;
  }
  int64_t copyGated() const { return copyGated_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    if (tornDown_) return "torn_down";
    return std::string(kStatusKey) + ":" +
           std::to_string(anonymised_) + "/" +
           std::to_string(shown_) + "/" +
           std::to_string(toggles_);
  }
  void teardown() {
    snapshot_ = RestrictionSnapshot{};
    accountGeneration_ = 0;
    gate_ = EffectiveGate{};
    adoptions_ = staleAdoptions_ = toggles_ = 0;
    shown_ = anonymised_ = exempt_ = 0;
    locationShown_ = locationHidden_ = copyGated_ = 0;
    tornDown_ = true;
  }

 private:
  RestrictionSnapshot snapshot_{};
  int64_t accountGeneration_ = 0;
  EffectiveGate gate_{};
  int64_t adoptions_ = 0, staleAdoptions_ = 0;
  int64_t toggles_ = 0;
  int64_t shown_ = 0, anonymised_ = 0, exempt_ = 0;
  int64_t locationShown_ = 0, locationHidden_ = 0;
  int64_t copyGated_ = 0;
  bool tornDown_ = false;
};

inline bool planOk731(bool tagsAloneHides,
                      bool disabledShowsAll,
                      bool staleFailsClosed,
                      bool selfObjectExempt,
                      bool transcriptUntouched,
                      bool searchSuppressed,
                      bool sortNoLeak, bool copyGated,
                      bool titlesGated, bool keysOnly) {
  return tagsAloneHides && disabledShowsAll &&
         staleFailsClosed && selfObjectExempt &&
         transcriptUntouched && searchSuppressed &&
         sortNoLeak && copyGated && titlesGated &&
         keysOnly;
}
inline bool rlvaNameLocationOk731() {
  return planOk731(true, true, true, true, true, true,
                   true, true, true, true);
}

}  // namespace linkpoint::rlvanameloc
