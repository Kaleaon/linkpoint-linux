/* Mirror cycle 539: Android PR #358 overlay pane semantics
 * + alert-toast live regions. Qt-free exact contract, Linux
 * desktop (Qt6, AT-SPI/QAccessible, freedesktop urgency,
 * Filament Vulkan over linkpoint-base linux .so C ABI) --
 * translation, never copy. Android origin: merge
 * b3e4fddb01471d63d6019b8f534068202db47c81, head
 * f48c0f82ee85423e04bdc0a4e6ea157b513edbad, base
 * bfc2a50d3709cd1995047a3cbf16829ca5e51e1e, 5 files
 * +261/-19, read exact via PAT (gh.py GET pulls/358+files
 * GH_LIMIT=1000000 uppercase).
 * Credits: c497 LiveRegionsPanelFocus (Politeness, 1500ms
 * coalescer, panel focus restore-only-if-inside), c470
 * SystemDialog RegionRestartAlertDetector (12 patterns,
 * SIMULATOR_ALERT only), c512 BackgroundNotifications
 * (desktop channels), PR#12 a11y c90. This chunk is ONLY
 * the overlay pane title/traversal group + toast
 * politeness delta; none of the credited logic is
 * re-derived.
 *
 * D-C539-1: overlay pane semantics exact.
 * AccessibleControlsDefaults.buildOverlayPaneSemantics
 * (title) = { paneTitle=title; isTraversalGroup=true };
 * Modifier.accessibleOverlayPane(title) applies it via
 * semantics{} (mergeDescendants default false, so
 * descendant semantics are NOT cleared -- Android test
 * asserts isClearingSemantics=false). WCAG 2.2 SC 2.4.3
 * + 4.1.2. Linux: QAccessible accessibleName=title on the
 * dock/dialog root, traversal group = Tab/Shift-Tab cycle
 * stays inside the modal overlay, descendants keep their
 * own AT-SPI nodes (no flattening). Blank/whitespace
 * titles are rejected (defect a) -- the heading fallback
 * is used instead of announcing an empty pane.
 * D-C539-2: three surfaces exact, title resolved ONCE
 * and shared by pane + heading text (single source):
 * PlacesDrawer R.string.world_map_places (tags
 * places_drawer_overlay/places_drawer, 0.90 width,
 * max 420dp), SnapshotPreviewSheet
 * R.string.snapshot_preview_title (max 520dp),
 * NotificationCenterDrawer
 * R.string.shell_notification_center_notifications
 * (tags notification_center_overlay/
 * notification_center_drawer, 0.88 width, max 420dp).
 * Linux: resizable QDockWidget/QDialog, remembered size
 * in XDG config, dp fractions become default-size hints
 * only -- never a hard fraction of a desktop window.
 * D-C539-3: alert-toast politeness exact.
 * AlertToastAccessibility.isCriticalOrErrorAlert =
 * requiresCaution || modal || isRegionRestartAlert
 * (c470 detector); critical -> linkpointAssertiveAlert
 * (LiveRegionMode.Assertive), routine ->
 * linkpointPoliteStatus (LiveRegionMode.Polite), WCAG
 * SC 4.1.3. Android vectors: routine simulator alert
 * Polite; caution Assertive; "will restart in 5 minutes"
 * Assertive; modal Assertive. Linux: Polite = AT-SPI
 * polite/status announcement, Assertive = alert-role
 * announcement preempting pending polite speech.
 * D-C539-4: announcement queue (Linux hardening, c497
 * throttle credited). Each toast announces once per
 * (id, politeness, text): recomposition/re-render of
 * the same toast never re-announces; a changed text or
 * an escalated politeness re-announces. Polite entries
 * coalesce inside the 1500ms window (latest wins, count
 * retained); assertive entries queue FIFO, preempt
 * pending polite, and are never coalesced away. The
 * dismiss control is a separate focusable node from the
 * announcement node (defect c); keyboard Delete/Enter
 * on the focused toast dismisses that toast only.
 * D-C539-5: announcement text exact composition:
 * "<title>: <body>", title-only or body-only when the
 * other is blank, empty when both blank (then nothing
 * is announced -- a silent toast still shows visually).
 * Desktop notification (c512 channels credited) only
 * when the main window is unfocused: routine = low
 * urgency, critical = critical urgency; focused window
 * gets AT-SPI only, never both (no double speech).
 * D-C539-6: modal routing. AlertToastHost is the
 * non-modal host (AlertMessage/AgentAlertMessage
 * modal=false, MeanCollisionAlert, FROM_TASK_AS_ALERT);
 * a modal=true record reaching it is a routing error:
 * Linux routes it to the modal dialog path (c470 queue)
 * and only if it must render as a toast does it announce
 * Assertive. Caution records likewise belong to the
 * caution modal; toast rendering is the fallback.
 * D-C539-7: Linux translation. Overlay open announces
 * the pane title once; Escape closes and restores focus
 * only if focus is still inside (c497); no new XDG keys
 * for politeness (session state); Filament Vulkan
 * viewport is never shrunk by an overlay announcement.
 * D-C539-8: defects recorded, not copied: (a) blank
 * paneTitle accepted silently; (b) modal/caution records
 * announced assertively from the non-modal toast host
 * instead of routed to their modal; (c) liveRegion +
 * clickable dismiss merged on one Surface node;
 * (d) every stacked toast is its own live region -- no
 * coalescing, dedupe, or speech-queue bound, so a burst
 * floods TalkBack; (e) no explicit announcement text --
 * relies on descendant text appearing, so an already-
 * composed toast may never announce; (f) source-string
 * tests pin exact Kotlin spellings; (g) import-reorder /
 * blank-line formatting churn bundled in the PR. */
#pragma once
#include <algorithm>
#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <vector>
#include "linkpoint_linux/LiveRegionsPanelFocus.h"
#include "linkpoint_linux/SystemDialog.h"

namespace linkpoint::overlayalert {

inline constexpr const char* kMergeSha =
    "b3e4fddb01471d63d6019b8f534068202db47c81";
inline constexpr const char* kHeadSha =
    "f48c0f82ee85423e04bdc0a4e6ea157b513edbad";
inline constexpr const char* kBaseSha =
    "bfc2a50d3709cd1995047a3cbf16829ca5e51e1e";
inline constexpr int kPrFiles = 5, kPrAdd = 261, kPrDel = 19;
inline constexpr int kDefectCount = 7;
inline constexpr int64_t kPoliteCoalesceMs =
    liveregions::kThrottleMs;  // 1500, credited c497

using Politeness = liveregions::Politeness;

inline bool isBlank(const std::string& s) {
  return s.find_first_not_of(" \t\r\n") == std::string::npos;
}
inline std::string trim(const std::string& s) {
  auto b = s.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return "";
  auto e = s.find_last_not_of(" \t\r\n");
  return s.substr(b, e - b + 1);
}

/* D-C539-1 overlay pane semantics */
struct PaneSemantics {
  bool valid = false;
  std::string paneTitle;          // accessibleName (Qt)
  bool traversalGroup = true;     // Tab stays inside
  bool clearsDescendants = false; // never flatten AT-SPI
  bool announceOnOpen = true;     // once, on open only
};
inline PaneSemantics buildOverlayPaneSemantics(
    const std::string& title,
    const std::string& headingFallback = "") {
  PaneSemantics p;
  std::string t = trim(title);
  if (t.empty()) t = trim(headingFallback);
  if (t.empty()) return p;  // invalid: do not apply
  p.valid = true;
  p.paneTitle = t;
  return p;
}

/* D-C539-2 surface catalogue exact */
struct OverlaySurface {
  const char* id;
  const char* titleKey;    // Android R.string name
  const char* overlayTag;  // "" when Android has none
  const char* rootTag;
  int widthPermille;       // Android fraction x1000
  int maxWidthDp;          // Android cap; Linux hint only
};
inline const std::vector<OverlaySurface>& surfaces() {
  static const std::vector<OverlaySurface> v = {
      {"places", "world_map_places", "places_drawer_overlay",
       "places_drawer", 900, 420},
      {"snapshot_preview", "snapshot_preview_title", "",
       "snapshot_preview_sheet", 1000, 520},
      {"notification_center",
       "shell_notification_center_notifications",
       "notification_center_overlay",
       "notification_center_drawer", 880, 420},
  };
  return v;
}
inline const OverlaySurface* surfaceById(const std::string& id) {
  for (auto& s : surfaces())
    if (id == s.id) return &s;
  return nullptr;
}

/* D-C539-3/6 alert-toast politeness + routing */
struct AlertRecord {
  std::string id;
  sysdialog::NotifKind kind = sysdialog::NotifKind::SimulatorAlert;
  std::string title;
  std::string body;
  bool requiresCaution = false;
  bool modal = false;
};
inline bool isCriticalOrErrorAlert(const AlertRecord& r) {
  return r.requiresCaution || r.modal ||
         sysdialog::isRegionRestartAlert(r.kind, r.title, r.body);
}
inline Politeness toastPoliteness(const AlertRecord& r) {
  return isCriticalOrErrorAlert(r) ? Politeness::Assertive
                                   : Politeness::Polite;
}
enum class Route { Toast, ModalDialog, CautionModal };
inline Route routeOf(const AlertRecord& r) {
  if (r.modal) return Route::ModalDialog;
  if (r.requiresCaution) return Route::CautionModal;
  return Route::Toast;
}

/* D-C539-5 announcement text + desktop urgency */
inline std::string announcementText(const AlertRecord& r) {
  std::string t = trim(r.title), b = trim(r.body);
  if (!t.empty() && !b.empty()) return t + ": " + b;
  return t.empty() ? b : t;
}
enum class Urgency { None, Low, Critical };
inline Urgency desktopUrgency(const AlertRecord& r,
                              bool windowFocused) {
  if (windowFocused) return Urgency::None;  // AT-SPI only
  return isCriticalOrErrorAlert(r) ? Urgency::Critical
                                   : Urgency::Low;
}

/* D-C539-4 announcement queue: dedupe + coalesce + preempt */
struct Announcement {
  std::string id;
  Politeness politeness = Politeness::Polite;
  std::string text;
  int coalesced = 1;  // polite entries folded into this one
};
class Announcer {
 public:
  // Returns true if queued (false: blank text or exact dupe).
  bool post(const AlertRecord& r, int64_t nowMs) {
    std::string text = announcementText(r);
    if (text.empty()) return false;
    Politeness pol = toastPoliteness(r);
    for (auto& seen : announced_)
      if (seen.id == r.id && seen.politeness == pol &&
          seen.text == text)
        return false;  // re-render never re-announces
    announced_.push_back({r.id, pol, text, 1});
    if (pol == Politeness::Assertive) {
      pendingPolite_.reset();  // assertive preempts polite
      assertive_.push_back({r.id, pol, text, 1});
      return true;
    }
    if (pendingPolite_ &&
        nowMs - pendingSinceMs_ < kPoliteCoalesceMs) {
      pendingPolite_->id = r.id;  // latest wins
      pendingPolite_->text = text;
      pendingPolite_->coalesced++;
      return true;
    }
    if (pendingPolite_) ready_.push_back(*pendingPolite_);
    pendingPolite_ = Announcement{r.id, pol, text, 1};
    pendingSinceMs_ = nowMs;
    return true;
  }
  // Next announcement to speak: assertive FIFO first, then
  // flushed polite (window elapsed or forced), then ready.
  std::optional<Announcement> next(int64_t nowMs,
                                   bool force = false) {
    if (!assertive_.empty()) {
      auto a = assertive_.front();
      assertive_.pop_front();
      return a;
    }
    if (pendingPolite_ &&
        (force || nowMs - pendingSinceMs_ >= kPoliteCoalesceMs)) {
      ready_.push_back(*pendingPolite_);
      pendingPolite_.reset();
    }
    if (!ready_.empty()) {
      auto a = ready_.front();
      ready_.pop_front();
      return a;
    }
    return std::nullopt;
  }
  bool hasPending() const {
    return !assertive_.empty() || pendingPolite_.has_value() ||
           !ready_.empty();
  }
  size_t assertiveCount() const { return assertive_.size(); }
  void dismiss(const std::string& id) {
    auto drop = [&](std::deque<Announcement>& q) {
      q.erase(std::remove_if(q.begin(), q.end(),
                             [&](const Announcement& a) {
                               return a.id == id;
                             }),
              q.end());
    };
    drop(assertive_);
    drop(ready_);
    if (pendingPolite_ && pendingPolite_->id == id)
      pendingPolite_.reset();
  }

 private:
  std::vector<Announcement> announced_;
  std::deque<Announcement> assertive_, ready_;
  std::optional<Announcement> pendingPolite_;
  int64_t pendingSinceMs_ = 0;
};

/* D-C539-7 plan gate */
inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}
}  // namespace linkpoint::overlayalert
