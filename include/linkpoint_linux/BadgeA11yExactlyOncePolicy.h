/* BadgeA11yExactlyOncePolicy.h -- mirror cycle
 * 713 (Linux). Newest Android 010a7838..36038b74
 * is two commits / four files (exact via PAT
 * compare): 9c698e40 fixes export_sync_branches
 * CI breakage (internal, no shell contract) and
 * 36038b74 fixes Spotless/Phototools test pins
 * plus one genuine contract -- the teleport
 * history health badge switches from
 * semantics{contentDescription=healthLabel} to
 * clearAndSetSemantics{contentDescription=
 * healthLabel} (testTag
 * "teleport_region_health_badge") so TalkBack
 * announces the badge exactly once instead of
 * the badge node plus its child Text. Linux
 * c711 landed the badge itself (guide/history
 * rows, held-map verdict) but left the history
 * badge hidden from AT-SPI and had no
 * exactly-once node plan (grep-verified); this
 * cycle mirrors the announcement contract and
 * supersedes that hiding: a shown badge is one
 * AT node, never zero and never two.
 *
 * Linux translation (Qt6 desktop, mouse+
 * keyboard, resizable multi-window, AT-SPI):
 * the badge container is the single accessible
 * node (QAccessible StaticText, accessibleName
 * = the health label, not focusable, skipped
 * by keyboard traversal); the icon child is
 * decorative and the text child is cleared
 * from the AT tree -- the Qt equivalent of
 * clearAndSetSemantics. The row button keeps
 * its existing accessible label unchanged: the
 * health label is NOT appended to it, or the
 * badge would be announced twice (once in the
 * row, once as its own node). A verdict change
 * updates the same node's name in place; an
 * unchanged label never re-announces. Qt6/moc
 * mount + base .so map-block feed pending
 * U-66 -- contract only, not claimed; no
 * protocol behaviour invented (c711 owns the
 * verdict, this cycle owns only how it is
 * announced).
 *
 * D-C713-1 exactly-once node plan (shown badge
 *          = one AT node, children suppressed,
 *          blank label / unknown = no node),
 * D-C713-2 announcement audit (legacy container
 *          + child = two announcements defect;
 *          cleared children = exactly one),
 * D-C713-3 row composition (guide/history one
 *          node, landmark/unknown none, row
 *          button label unchanged, badge never
 *          focusable),
 * D-C713-4 consumer (stable node identity,
 *          label-change updates in place,
 *          unchanged never re-announces,
 *          counters/status/teardown).
 */
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "linkpoint_linux/DestinationHealthBadgePolicy.h"

namespace linkpoint::badgea11y {

using Verdict = desthealthbadge::Verdict;
using RowKind = desthealthbadge::RowKind;
inline constexpr int kCycle = 713;
inline constexpr int kDecisions = 4;
inline constexpr const char* kStatusObjectName =
    "badge_a11y_exactly_once_status";
inline constexpr const char* kStatusKey =
    "shell.teleport.badge_a11y_exactly_once_status";
/* Android testTag verbatim; c711 Qt objectName
 * (hyphenated) is kept alongside it. */
inline constexpr const char* kBadgeTestTag =
    "teleport_region_health_badge";
inline constexpr const char* kBadgeObjectName =
    desthealthbadge::kBadgeObjectName;
inline constexpr const char* kRole = "static_text";
inline constexpr int kAnnouncementsWhenShown = 1;
inline constexpr int kAnnouncementsWhenHidden = 0;

inline std::string trim(const std::string& s) {
  return desthealthbadge::trim(s);
}
inline bool isBlank(const std::string& s) {
  return desthealthbadge::isBlank(s);
}

/* ---- D-C713-1: exactly-once node plan ---- */
struct A11yPlan {
  bool shown = false;
  Verdict verdict = Verdict::Unknown;
  int atNodeCount = 0;  // 0 hidden, 1 shown
  std::string accessibleName;  // health label
  std::string role = kRole;
  std::string objectName = kBadgeObjectName;
  std::string testTag = kBadgeTestTag;
  bool childrenSuppressed = false;
  bool iconDecorative = false;
  bool textChildCleared = false;
  bool focusable = false;  // chip, not a control
  bool keyboardTraversalSkips = true;
  bool rowButtonLabelUnchanged = true;
  bool healthAppendedToRowLabel = false;
};
/* A shown badge with a non-blank health label
 * is exactly one AT node carrying that label;
 * its children contribute nothing. Unknown
 * verdict (c711: no badge) or a blank label
 * produces no node at all -- an unnamed node
 * would announce as noise, never as health. */
inline A11yPlan planFor(Verdict verdict,
                        const std::string& healthLabel) {
  A11yPlan p;
  p.verdict = verdict;
  if (!desthealthbadge::showsDestinationBadge(verdict))
    return p;
  const std::string label = trim(healthLabel);
  if (label.empty()) return p;
  p.shown = true;
  p.atNodeCount = kAnnouncementsWhenShown;
  p.accessibleName = label;
  p.childrenSuppressed = true;
  p.iconDecorative = true;
  p.textChildCleared = true;
  return p;
}
inline bool announcesExactlyOnce(const A11yPlan& p) {
  return p.shown && p.atNodeCount == 1 &&
         !p.accessibleName.empty() &&
         p.childrenSuppressed && p.iconDecorative &&
         p.textChildCleared && !p.focusable &&
         p.rowButtonLabelUnchanged &&
         !p.healthAppendedToRowLabel;
}

/* ---- D-C713-2: announcement audit ---- */
/* Count what a screen reader would announce for
 * a badge subtree. Legacy semantics (container
 * name + child texts, clearChildren=false) is
 * the Android defect: the same label announced
 * twice. clearAndSetSemantics (true) clears
 * every child, leaving exactly the container.
 * Blank names announce nothing either way. */
inline int announcementCount(
    const std::string& containerName,
    const std::vector<std::string>& childNames,
    bool clearChildren) {
  int n = isBlank(containerName) ? 0 : 1;
  if (clearChildren) return n;
  for (const auto& child : childNames)
    if (!isBlank(child)) ++n;
  return n;
}
inline bool isExactlyOnce(int announcements) {
  return announcements == kAnnouncementsWhenShown;
}
inline bool isDuplicateAnnouncement(int n) {
  return n > kAnnouncementsWhenShown;
}

/* ---- D-C713-3: row composition ---- */
/* Guide and history rows both expose the shown
 * badge exactly once (superseding c711's
 * history-badge AT hiding); landmark rows hold
 * no badge data and unknown verdicts render no
 * badge, so both announce nothing. The row
 * button label is never rewritten with health
 * text -- that would double-announce. */
inline A11yPlan planForRow(
    RowKind kind, Verdict verdict,
    const std::string& healthLabel) {
  if (kind == RowKind::Landmark) {
    A11yPlan p;
    p.verdict = verdict;
    return p;
  }
  return planFor(verdict, healthLabel);
}
inline bool rowAnnouncesExactlyOnce(
    RowKind kind, Verdict verdict,
    const std::string& healthLabel) {
  return announcesExactlyOnce(
      planForRow(kind, verdict, healthLabel));
}

/* ---- D-C713-4: consumer ---- */
class Consumer {
 public:
  /* Apply the latest plan. The AT node keeps a
   * stable identity while the badge stays
   * shown; a changed label updates that node
   * in place (one update, one announcement),
   * an unchanged label re-announces nothing.
   * Hiding removes the node; re-showing mints
   * a fresh identity. */
  A11yPlan apply(const A11yPlan& plan) {
    if (tornDown_) return A11yPlan{};
    ++plans_;
    if (!plan.shown) {
      if (shown_) ++hidden_;
      shown_ = false;
      currentName_.clear();
      return plan;
    }
    if (!shown_) {
      shown_ = true;
      ++nodeIdentity_;
      ++announcements_;
      currentName_ = plan.accessibleName;
    } else if (plan.accessibleName != currentName_) {
      ++labelUpdates_;
      ++announcements_;
      currentName_ = plan.accessibleName;
    }
    if (plan.childrenSuppressed) ++suppressed_;
    return plan;
  }
  A11yPlan applyRow(RowKind kind, Verdict verdict,
                    const std::string& healthLabel) {
    return apply(planForRow(kind, verdict,
                            healthLabel));
  }
  bool shown() const { return shown_; }
  const std::string& currentName() const {
    return currentName_;
  }
  long long nodeIdentity() const {
    return nodeIdentity_;
  }
  long long plans() const { return plans_; }
  long long announcements() const {
    return announcements_;
  }
  long long labelUpdates() const {
    return labelUpdates_;
  }
  long long suppressed() const { return suppressed_; }
  long long hidden() const { return hidden_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return std::string(kStatusKey) +
           " shown=" + (shown_ ? "1" : "0") +
           " announcements=" +
           std::to_string(announcements_) +
           " updates=" +
           std::to_string(labelUpdates_);
  }
  void teardown() {
    shown_ = false;
    currentName_.clear();
    nodeIdentity_ = 0;
    plans_ = announcements_ = labelUpdates_ = 0;
    suppressed_ = hidden_ = 0;
    tornDown_ = true;
  }

 private:
  bool shown_ = false;
  std::string currentName_;
  long long nodeIdentity_ = 0;
  long long plans_ = 0, announcements_ = 0;
  long long labelUpdates_ = 0;
  long long suppressed_ = 0, hidden_ = 0;
  bool tornDown_ = false;
};

inline bool badgeA11yExactlyOnceOk713() {
  // Android 36038b74 vector: shown badge, label
  // on container + child Text -- legacy counts
  // two announcements, cleared counts one.
  if (announcementCount("Online", {"Online"},
                        false) != 2)
    return false;
  if (!isExactlyOnce(announcementCount(
          "Online", {"Online"}, true)))
    return false;
  const A11yPlan p = planFor(Verdict::Online,
                             "Online");
  if (!announcesExactlyOnce(p)) return false;
  if (planFor(Verdict::Unknown, "Online").shown)
    return false;
  if (planFor(Verdict::Online, "  ").shown)
    return false;
  if (!rowAnnouncesExactlyOnce(
          RowKind::History, Verdict::Offline,
          "Offline"))
    return false;
  if (planForRow(RowKind::Landmark,
                 Verdict::Online, "Online")
          .shown)
    return false;
  Consumer c;
  c.applyRow(RowKind::History, Verdict::Online,
             "Online");
  const long long id = c.nodeIdentity();
  c.applyRow(RowKind::History, Verdict::Online,
             "Online");
  if (c.announcements() != 1 ||
      c.nodeIdentity() != id)
    return false;
  c.applyRow(RowKind::History, Verdict::Offline,
             "Offline");
  return c.announcements() == 2 &&
         c.labelUpdates() == 1 &&
         c.nodeIdentity() == id;
}

}  // namespace linkpoint::badgea11y
