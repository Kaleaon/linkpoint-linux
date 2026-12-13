/* Mirror cycle 539 harness: PR #358 overlay/alert live
 * regions. Behavioural, no source-string checks. */
#include "linkpoint_linux/OverlayAlertLiveRegions.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::overlayalert;
using linkpoint::sysdialog::NotifKind;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static AlertRecord rec(const char* id, const char* title,
                       const char* body, bool caution = false,
                       bool modal = false) {
  AlertRecord r;
  r.id = id; r.title = title; r.body = body;
  r.requiresCaution = caution; r.modal = modal;
  return r;
}
int main() {
  ck("pr shape", kPrFiles == 5 && kPrAdd == 261 && kPrDel == 19);
  ck("merge sha", std::strcmp(kMergeSha,
      "b3e4fddb01471d63d6019b8f534068202db47c81") == 0);
  ck("head sha", std::strcmp(kHeadSha,
      "f48c0f82ee85423e04bdc0a4e6ea157b513edbad") == 0);
  ck("base sha", std::strcmp(kBaseSha,
      "bfc2a50d3709cd1995047a3cbf16829ca5e51e1e") == 0);
  ck("defects 7", kDefectCount == 7);
  ck("coalesce 1500 credited", kPoliteCoalesceMs == 1500);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1) &&
                !planOk(1,1,1,1,1,1,1,1,1,0));

  /* D1 pane semantics: Android vectors Places/Snapshot/Notif */
  for (const char* t : {"Places", "Snapshot Preview",
                        "Notifications"}) {
    auto p = buildOverlayPaneSemantics(t);
    ck("pane valid+title", p.valid && p.paneTitle == t);
    ck("pane traversal group", p.traversalGroup);
    ck("pane keeps descendants", !p.clearsDescendants);
    ck("pane announce on open", p.announceOnOpen);
  }
  ck("pane trims", buildOverlayPaneSemantics(" Places ")
                       .paneTitle == "Places");
  ck("pane blank invalid", !buildOverlayPaneSemantics("").valid);
  ck("pane ws invalid", !buildOverlayPaneSemantics("  \t").valid);
  ck("pane fallback", buildOverlayPaneSemantics("", "Places")
                          .paneTitle == "Places");
  ck("pane fallback blank invalid",
     !buildOverlayPaneSemantics("", " ").valid);

  /* D2 catalogue exact */
  ck("surfaces 3", surfaces().size() == 3);
  auto* places = surfaceById("places");
  ck("places key", places && std::strcmp(places->titleKey,
      "world_map_places") == 0);
  ck("places tags", places &&
      std::strcmp(places->overlayTag, "places_drawer_overlay") == 0 &&
      std::strcmp(places->rootTag, "places_drawer") == 0);
  ck("places geometry", places && places->widthPermille == 900 &&
      places->maxWidthDp == 420);
  auto* snap = surfaceById("snapshot_preview");
  ck("snapshot key", snap && std::strcmp(snap->titleKey,
      "snapshot_preview_title") == 0);
  ck("snapshot max 520", snap && snap->maxWidthDp == 520);
  auto* notif = surfaceById("notification_center");
  ck("notif key", notif && std::strcmp(notif->titleKey,
      "shell_notification_center_notifications") == 0);
  ck("notif tags", notif &&
      std::strcmp(notif->overlayTag,
                  "notification_center_overlay") == 0 &&
      std::strcmp(notif->rootTag,
                  "notification_center_drawer") == 0);
  ck("notif geometry", notif && notif->widthPermille == 880 &&
      notif->maxWidthDp == 420);
  ck("unknown surface null", surfaceById("nope") == nullptr);

  /* D3 politeness: Android test vectors exact */
  auto routine = rec("routine-1", "Simulator Alert",
                     "Parcel music stream updated.");
  ck("routine not critical", !isCriticalOrErrorAlert(routine));
  ck("routine polite",
     toastPoliteness(routine) == Politeness::Polite);
  auto caution = rec("caution-1", "Security Warning",
                     "Script requested debit permission.", true);
  ck("caution critical", isCriticalOrErrorAlert(caution));
  ck("caution assertive",
     toastPoliteness(caution) == Politeness::Assertive);
  auto restart = rec("restart-1", "Simulator Alert",
                     "This region will restart in 5 minutes.");
  ck("restart critical", isCriticalOrErrorAlert(restart));
  ck("restart assertive",
     toastPoliteness(restart) == Politeness::Assertive);
  auto modal = rec("modal-1", "Estate Alert",
                   "Urgent estate notice.", false, true);
  ck("modal critical", isCriticalOrErrorAlert(modal));
  ck("modal assertive",
     toastPoliteness(modal) == Politeness::Assertive);
  /* restart detector is SIMULATOR_ALERT only (c470) */
  auto other = restart;
  other.kind = NotifKind::Other;
  ck("restart other-kind polite",
     toastPoliteness(other) == Politeness::Polite);
  auto dlg = restart;
  dlg.kind = NotifKind::ScriptDialog;
  ck("restart dialog-kind polite",
     toastPoliteness(dlg) == Politeness::Polite);
  ck("restart case-insensitive",
     isCriticalOrErrorAlert(rec("r2", "REGION RESTART", "")));
  ck("caution+modal critical",
     isCriticalOrErrorAlert(rec("cm", "t", "b", true, true)));

  /* D6 routing */
  ck("route toast", routeOf(routine) == Route::Toast);
  ck("route restart toast", routeOf(restart) == Route::Toast);
  ck("route modal", routeOf(modal) == Route::ModalDialog);
  ck("route caution", routeOf(caution) == Route::CautionModal);
  ck("route modal beats caution",
     routeOf(rec("x", "t", "b", true, true)) ==
         Route::ModalDialog);

  /* D5 text + urgency */
  ck("text title: body", announcementText(routine) ==
      "Simulator Alert: Parcel music stream updated.");
  ck("text title only",
     announcementText(rec("a", "Title", "")) == "Title");
  ck("text body only",
     announcementText(rec("a", "", "Body")) == "Body");
  ck("text both blank empty",
     announcementText(rec("a", " ", "")).empty());
  ck("text trims",
     announcementText(rec("a", " T ", " B ")) == "T: B");
  ck("urgency focused none",
     desktopUrgency(caution, true) == Urgency::None);
  ck("urgency routine low",
     desktopUrgency(routine, false) == Urgency::Low);
  ck("urgency critical",
     desktopUrgency(restart, false) == Urgency::Critical);

  /* D4 announcer */
  {
    Announcer a;
    ck("post routine", a.post(routine, 0));
    ck("dupe re-render dropped", !a.post(routine, 100));
    ck("polite held in window", !a.next(100).has_value());
    auto n = a.next(1500);
    ck("polite flush at 1500", n && n->id == "routine-1" &&
       n->politeness == Politeness::Polite && n->coalesced == 1);
    ck("queue drained", !a.hasPending());
  }
  {
    Announcer a;
    a.post(rec("p1", "A", "one"), 0);
    a.post(rec("p2", "B", "two"), 500);
    a.post(rec("p3", "C", "three"), 900);
    auto n = a.next(1600);
    ck("polite coalesce latest", n && n->id == "p3" &&
       n->text == "C: three");
    ck("polite coalesce count", n && n->coalesced == 3);
  }
  {
    Announcer a;
    a.post(rec("p1", "A", "one"), 0);
    a.post(rec("p2", "B", "two"), 2000);  // window elapsed
    auto n1 = a.next(2000, true);
    ck("elapsed polite ready first", n1 && n1->id == "p1");
    auto n2 = a.next(2000, true);
    ck("then latest polite", n2 && n2->id == "p2");
  }
  {
    Announcer a;
    a.post(rec("p1", "A", "one"), 0);
    a.post(caution, 100);  // assertive preempts polite
    auto n = a.next(100);
    ck("assertive preempts", n && n->id == "caution-1" &&
       n->politeness == Politeness::Assertive);
    ck("preempted polite dropped", !a.next(5000, true).has_value());
  }
  {
    Announcer a;
    a.post(caution, 0);
    a.post(restart, 10);
    ck("assertive count 2", a.assertiveCount() == 2);
    auto n1 = a.next(10);
    auto n2 = a.next(10);
    ck("assertive FIFO", n1 && n2 && n1->id == "caution-1" &&
       n2->id == "restart-1");
    ck("assertive never coalesced", n1 && n1->coalesced == 1 &&
       n2 && n2->coalesced == 1);
  }
  {
    Announcer a;
    ck("blank text not announced",
       !a.post(rec("blank", "", ""), 0));
    ck("blank leaves no pending", !a.hasPending());
    // escalation: same id, polite then critical re-announces
    a.post(rec("esc", "Alert", "hi"), 0);
    ck("escalation re-announces",
       a.post(rec("esc", "Alert", "hi", true), 100));
    auto n = a.next(100);
    ck("escalated assertive spoken", n &&
       n->politeness == Politeness::Assertive);
    // changed text re-announces
    Announcer b;
    b.post(rec("chg", "Alert", "v1"), 0);
    ck("changed text re-announces",
       b.post(rec("chg", "Alert", "v2"), 2000));
  }
  {
    Announcer a;
    a.post(caution, 0);
    a.post(restart, 0);
    a.dismiss("caution-1");
    auto n = a.next(0);
    ck("dismiss drops queued", n && n->id == "restart-1");
    Announcer b;
    b.post(rec("p1", "A", "one"), 0);
    b.dismiss("p1");
    ck("dismiss pending polite", !b.hasPending());
  }

  /* ABI */
  {
    int64_t v = 0;
    ck("abi constant pr", lp_c539_overlay_constant(0, &v) == LP_OK &&
       v == 358);
    ck("abi constant files",
       lp_c539_overlay_constant(1, &v) == LP_OK && v == 5);
    ck("abi constant add",
       lp_c539_overlay_constant(2, &v) == LP_OK && v == 261);
    ck("abi constant del",
       lp_c539_overlay_constant(3, &v) == LP_OK && v == 19);
    ck("abi constant defects",
       lp_c539_overlay_constant(4, &v) == LP_OK && v == 7);
    ck("abi constant cycle",
       lp_c539_overlay_constant(5, &v) == LP_OK && v == 539);
    ck("abi constant oob",
       lp_c539_overlay_constant(6, &v) == LP_INVALID_ARGUMENT);
    ck("abi constant null",
       lp_c539_overlay_constant(0, nullptr) ==
           LP_INVALID_ARGUMENT);
    const char* s = nullptr;
    ck("abi string header",
       lp_c539_overlay_string(0, &s) == LP_OK && s &&
       std::strstr(s, "OverlayAlertLiveRegions.h") != nullptr);
    ck("abi string harness",
       lp_c539_overlay_string(1, &s) == LP_OK && s &&
       std::strcmp(s, "overlay_alert_live_regions_harness") == 0);
    ck("abi string docs",
       lp_c539_overlay_string(2, &s) == LP_OK && s &&
       std::strstr(s, "C539") != nullptr);
    ck("abi string symbol",
       lp_c539_overlay_string(3, &s) == LP_OK && s &&
       std::strcmp(s, "accessibleOverlayPane") == 0);
    ck("abi string oob",
       lp_c539_overlay_string(4, &s) == LP_INVALID_ARGUMENT);
    int32_t out = -1;
    // decision: 0 routine polite, 1 caution, 2 restart, 3 modal
    ck("abi decision routine",
       lp_c539_overlay_decision(0, &out) == LP_OK && out == 0);
    ck("abi decision caution",
       lp_c539_overlay_decision(1, &out) == LP_OK && out == 1);
    ck("abi decision restart",
       lp_c539_overlay_decision(2, &out) == LP_OK && out == 1);
    ck("abi decision modal",
       lp_c539_overlay_decision(3, &out) == LP_OK && out == 1);
    ck("abi decision oob",
       lp_c539_overlay_decision(4, &out) == LP_INVALID_ARGUMENT);
    ck("abi plan", lp_c539_overlay_plan(1,1,1,1,1,1,1,1,1,1,
                                        &out) == LP_OK && out == 1);
    ck("abi plan false", lp_c539_overlay_plan(0,1,1,1,1,1,1,1,1,1,
                                              &out) == LP_OK &&
       out == 0);
  }
  printf("%s %d failures\n", fails ? "FAIL" : "PASS", fails);
  return fails ? 1 : 0;
}
