/* Mirror cycle 547 harness: PR #356 inventory multi-select +
 * bulk actions. Behavioural, no source-string checks, no
 * sockets. */
#include "linkpoint_linux/InventoryMultiSelect.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
#include <string>
using namespace linkpoint::invmultiselect;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static TargetCaps item(const char* id) {
  TargetCaps t; t.id = id; t.canMove = t.canMoveToTrash =
      t.canShare = true; return t;
}
int main() {
  ck("pr shape", kPrNumber == 356 && kPrFiles == 7 &&
                     kPrAdd == 2054 && kPrDel == 641 &&
                     kPrCommits == 1);
  ck("merge sha", std::strcmp(kMergeSha,
      "b281bbdf8a3e8e97492538e99d96fd8553b3b683") == 0);
  ck("head sha", std::strcmp(kHeadSha,
      "e39e199208d6de24855faf2944606e9fedce15a0") == 0);
  ck("base sha", std::strcmp(kBaseSha,
      "bfc2a50d3709cd1995047a3cbf16829ca5e51e1e") == 0);
  ck("defects 8", kDefectCount == 8);
  ck("constants exact", kFolderTypeTrash == 14 &&
      kFolderTypeLostAndFound == 16 && kUdpBulkThrottleMs == 50);
  ck("ais cap", std::string(kAisCap) == "InventoryAPIv3");
  ck("wear types", isWearAssetType(5) && isWearAssetType(13) &&
      !isWearAssetType(6) && !isWearAssetType(0));
  ck("attach types", isAttachAssetType(6) && isAttachAssetType(49) &&
      !isAttachAssetType(5));
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1) &&
                    !planOk(1,1,1,1,1,1,1,1,1,0));
  /* D2 selection */
  SelectionState s0;
  ck("initial off", !s0.multiSelectMode && !s0.hasSelection() &&
      s0.selectedCount() == 0);
  auto s1 = enterMultiSelect(s0, "a");
  ck("enter with initial", s1.multiSelectMode &&
      s1.selectedCount() == 1 && s1.anchorId == "a");
  ck("enter no initial", enterMultiSelect(s0).multiSelectMode &&
      !enterMultiSelect(s0).hasSelection());
  ck("enter dup initial", enterMultiSelect(s1, "a").selectedCount() == 1);
  auto s2 = toggle(s1, "b");
  ck("toggle adds", s2.selectedCount() == 2 && s2.anchorId == "b");
  auto s3 = toggle(s2, "a");
  ck("toggle removes keeps mode", s3.multiSelectMode &&
      s3.selectedCount() == 1 && s3.contains("b"));
  ck("toggle forces mode", toggle(s0, "x").multiSelectMode);
  ck("toggle empty id no-op", toggle(s1, "").selectedCount() == 1);
  auto all = selectAllVisible(s3, {"a", "b", "c", "c", ""});
  ck("select all visible exact", all.selectedCount() == 3 &&
      all.contains("a") && all.contains("c"));
  auto offscreen = selectAllVisible(
      enterMultiSelect(s0, "hidden"), {"a", "b"});
  ck("select all drops offscreen", !offscreen.contains("hidden") &&
      offscreen.selectedCount() == 2);
  std::vector<std::string> order = {"a", "b", "c", "d", "e"};
  auto anchored = enterMultiSelect(s0, "b");
  auto ranged = rangeSelect(anchored, order, "d", false);
  ck("shift range", ranged.selectedCount() == 3 &&
      ranged.contains("b") && ranged.contains("d") &&
      !ranged.contains("a"));
  auto rangedUp = rangeSelect(enterMultiSelect(s0, "d"), order,
                              "b", false);
  ck("shift range upward", rangedUp.selectedCount() == 3 &&
      rangedUp.contains("c"));
  auto additive = rangeSelect(toggle(anchored, "e"), order, "c", true);
  ck("ctrl shift additive", additive.contains("e") &&
      additive.contains("b") && additive.contains("c"));
  ck("range unknown target no-op",
     rangeSelect(anchored, order, "zz", false).selectedCount() == 1);
  auto cleared = clearSelection(all);
  ck("clear keeps mode", cleared.multiSelectMode &&
      !cleared.hasSelection());
  auto pruned = retainValid(all, {"a", "c"});
  ck("retain valid prunes", pruned.selectedCount() == 2 &&
      !pruned.contains("b"));
  ck("retain valid anchor cleared",
     retainValid(s2, {"a"}).anchorId.empty());
  auto exited = exitMultiSelect();
  ck("exit clears", !exited.multiSelectMode && !exited.hasSelection());
  /* D3 protected + resolve */
  FolderInfo user{"u", -1, false, false, false};
  ck("user folder unprotected", !isProtectedForBulkDelete(user));
  ck("root protected", isProtectedForBulkDelete(
      {"r", -1, true, false, false}));
  ck("system protected", isProtectedForBulkDelete(
      {"t", 0, false, true, false}));
  ck("trash type protected", isProtectedForBulkDelete(
      {"t", 14, false, false, false}));
  ck("lostfound type protected", isProtectedForBulkDelete(
      {"l", 16, false, false, false}));
  ck("trash root flag protected", isProtectedForBulkDelete(
      {"t", -1, false, false, true}));
  auto resolved = resolveSelectedTargets({"i1", "f1", "gone", "i1"},
      {"f1"}, {"i1"});
  ck("resolve order+stale+dup", resolved.size() == 2 &&
      resolved[0].id == "i1" && !resolved[0].isFolder &&
      resolved[1].isFolder);
  auto amb = resolveSelectedTargets({"x"}, {"x"}, {"x"});
  ck("resolve ambiguous flagged", amb.size() == 1 && amb[0].ambiguous);
  /* D4 capabilities */
  auto empty = bulkCapabilitiesFor({});
  ck("empty caps", empty.selectedCount == 0 && !empty.hasAnyAction());
  auto shirt = item("shirt"); shirt.wearableOrAttachable = true;
  auto visor = item("visor"); visor.wearableOrAttachable = true;
  visor.requiresNoCopyTransferConfirm = true;
  auto caps = bulkCapabilitiesFor({shirt, visor});
  ck("wear share caps", caps.selectedCount == 2 && caps.canMove &&
      caps.canMoveToTrash && caps.canWearOrAdd && caps.canShare &&
      !caps.canDetach && caps.hasAnyAction());
  ck("nocopy confirm", caps.requiresNoCopyTransferConfirm &&
      !caps.hasProtectedSelection);
  auto note = item("note");
  ck("notecard blocks wear",
     !bulkCapabilitiesFor({shirt, note}).canWearOrAdd);
  auto worn = shirt; worn.wornNonBodyPart = true;
  auto attached = visor; attached.attached = true;
  ck("detach worn+attached",
     bulkCapabilitiesFor({worn, attached}).canDetach);
  auto shape = item("shape"); shape.wearableOrAttachable = true;
  shape.canShare = false;  /* body part: worn but not detachable */
  auto shapeCaps = bulkCapabilitiesFor({worn, shape});
  ck("body part blocks detach+share", !shapeCaps.canDetach &&
      !shapeCaps.canShare && !shapeCaps.requiresNoCopyTransferConfirm);
  auto trashed = item("old"); trashed.inTrash = true;
  trashed.canMoveToTrash = false; trashed.canShare = false;
  trashed.wearableOrAttachable = true;
  auto trashCaps = bulkCapabilitiesFor({trashed});
  ck("trashed caps", !trashCaps.canMoveToTrash &&
      !trashCaps.canWearOrAdd && !trashCaps.canShare &&
      trashCaps.canMove);
  TargetCaps folder = item("fold"); folder.isFolder = true;
  auto folderCaps = bulkCapabilitiesFor({folder, note});
  ck("folder blocks wear detach", folderCaps.canMove &&
      folderCaps.canMoveToTrash && !folderCaps.canWearOrAdd &&
      !folderCaps.canDetach);
  TargetCaps prot = folder; prot.id = "sys";
  prot.protectedForBulkDelete = true;
  auto protCaps = bulkCapabilitiesFor({note, prot});
  ck("protected blocks move trash share", protCaps.hasProtectedSelection &&
      !protCaps.canMove && !protCaps.canMoveToTrash &&
      !protCaps.canShare);
  ck("dup targets counted once",
     bulkCapabilitiesFor({shirt, shirt}).selectedCount == 1);
  /* D5 destinations */
  auto dests = eligibleBulkMoveTargets({
      {"root", false, false, false},
      {"trash", true, false, false},
      {"self", false, true, false},
      {"child", false, true, false},
      {"parent", false, false, true}});
  ck("destinations filtered", dests.size() == 2 &&
      dests[0].id == "root" && !dests[0].noOp &&
      dests[1].id == "parent" && dests[1].noOp);
  /* D6 plan + guards */
  auto plan = planBulk(BulkOp::Move, {"f1", "f2"}, {"i1", "f1"},
                       false, false);
  ck("plan folders first dedup cross", plan.order.size() == 3 &&
      plan.order[0] == "f1" && plan.order[2] == "i1");
  ck("plan udp throttle delay", plan.throttle &&
      plan.totalDelayMs == 100);
  auto aisPlan = planBulk(BulkOp::Trash, {}, {"a", "b"}, true, false);
  ck("ais no throttle", !aisPlan.throttle && aisPlan.totalDelayMs == 0);
  ck("ais disabled throttles",
     planBulk(BulkOp::Move, {}, {"a", "b"}, true, true).throttle);
  ck("wear always throttles",
     planBulk(BulkOp::WearOrAdd, {}, {"a", "b"}, true, false).throttle);
  ck("share always throttles",
     planBulk(BulkOp::Share, {}, {"a"}, true, false).throttle &&
     planBulk(BulkOp::Share, {}, {"a"}, true, false).totalDelayMs == 0);
  ck("empty plan", planBulk(BulkOp::Move, {}, {}, false, false)
      .order.empty());
  ck("trash guard unknown", trashGuard(false, user) ==
      Guard::UnknownFolder);
  ck("trash guard protected", trashGuard(true,
      {"t", 14, false, false, false}) == Guard::ProtectedFolder);
  ck("trash guard allowed", trashGuard(true, user) == Guard::Allowed);
  ck("move guard protected", moveGuard(
      {"r", -1, true, false, false}, true, false) ==
      Guard::ProtectedFolder);
  ck("move guard subtree", moveGuard(user, true, true) ==
      Guard::DestinationInOwnSubtree);
  ck("move guard item allowed", moveGuard(user, false, true) ==
      Guard::Allowed);
  ck("share guard recipient", shareGuard(shirt, "") ==
      Guard::NoRecipient);
  ck("share guard protected", shareGuard(prot, "res") ==
      Guard::ProtectedFolder);
  ck("share guard transfer", shareGuard(shape, "res") ==
      Guard::NotTransferable);
  ck("share guard allowed", shareGuard(shirt, "res") ==
      Guard::Allowed);
  ck("wear action", wearActionFor(5) == WearAction::Wear &&
      wearActionFor(13) == WearAction::Wear &&
      wearActionFor(6) == WearAction::Attach &&
      wearActionFor(49) == WearAction::Attach &&
      wearActionFor(7) == WearAction::Unsupported);
  /* D7 result + summary */
  BulkResult ok{3, 0, {}};
  ck("result ok", ok.total() == 3 && ok.allSucceeded() &&
      !ok.hasFailures());
  BulkResult part{2, 1, {"b"}};
  ck("result partial", part.total() == 3 && !part.allSucceeded() &&
      part.hasFailures());
  ck("summary one", formatBulkActionSummary("Moved", 1, 0) ==
      "Moved 1 item.");
  ck("summary many", formatBulkActionSummary("Moved", 4, 0) ==
      "Moved 4 items.");
  ck("summary partial", formatBulkActionSummary("Moved to Trash", 3, 2) ==
      "Moved to Trash 3 items (2 failed).");
  ck("summary all failed one",
     formatBulkActionSummary("Moved", 0, 1) == "Failed for 1 item.");
  ck("summary all failed many",
     formatBulkActionSummary("Moved", 0, 5) == "Failed for 5 items.");
  ck("summary none", formatBulkActionSummary("Moved", 0, 0) ==
      "No items were changed.");
  ck("summary negative clamped",
     formatBulkActionSummary("Moved", -2, -1) ==
      "No items were changed.");
  auto afterOk = afterBulk(s2, ok);
  ck("after success exits", !afterOk.multiSelectMode);
  auto afterPart = afterBulk(s2, part);
  ck("after partial keeps failed", afterPart.multiSelectMode &&
      afterPart.selectedCount() == 1 && afterPart.contains("b"));
  /* D8 shell + keys */
  auto surf = shellSurface(s2, caps, false, "Moving", 0, 2, true);
  ck("bulk bar visible", surf.bulkBarVisible && surf.moveEnabled &&
      surf.trashEnabled && surf.wearEnabled && surf.shareEnabled &&
      !surf.detachEnabled && surf.confirmTrashOnce);
  ck("selectall clear enabled", surf.selectAllEnabled &&
      surf.clearEnabled && surf.announceSummaryOnce);
  auto busy = shellSurface(s2, caps, true, "Moving", 1, 2, false);
  ck("busy disables", !busy.moveEnabled && !busy.trashEnabled &&
      !busy.selectAllEnabled && !busy.announceSummaryOnce);
  ck("busy progress text", busy.progressText == "Moving 1 of 2…");
  ck("bar hidden no selection",
     !shellSurface(cleared, caps, false, "", 0, 0, true)
          .bulkBarVisible);
  ck("esc exits", keyAction("Escape", false, s2, caps, false) ==
      KeyAction::ExitMultiSelect);
  ck("ctrl a", keyAction("a", true, s2, caps, false) ==
      KeyAction::SelectAllVisible);
  ck("delete confirms", keyAction("Delete", false, s2, caps, false) ==
      KeyAction::ConfirmTrash);
  ck("delete blocked protected",
     keyAction("Delete", false, s2, protCaps, false) ==
      KeyAction::None);
  ck("ctrl space toggles", keyAction("space", true, s2, caps, false) ==
      KeyAction::ToggleCurrent);
  ck("keys inert busy", keyAction("Escape", false, s2, caps, true) ==
      KeyAction::None);
  /* ABI */
  int64_t v = 0; const char* str = nullptr; int32_t d = 0;
  ck("abi constant", lp_c547_multiselect_constant(0, &v) == LP_OK &&
      v == 356 && lp_c547_multiselect_constant(6, &v) == LP_OK &&
      v == 50 && lp_c547_multiselect_constant(99, &v) != LP_OK &&
      lp_c547_multiselect_constant(0, nullptr) != LP_OK);
  ck("abi string", lp_c547_multiselect_string(0, &str) == LP_OK &&
      std::string(str).find("InventoryMultiSelect") !=
          std::string::npos &&
      lp_c547_multiselect_string(9, &str) != LP_OK);
  ck("abi decision", lp_c547_multiselect_decision(0, &d) == LP_OK &&
      d == 1 && lp_c547_multiselect_decision(1, &d) == LP_OK &&
      d == 1 && lp_c547_multiselect_decision(9, &d) != LP_OK);
  ck("abi plan", lp_c547_multiselect_plan(1,1,1,1,1,1,1,1,1,1,&d) ==
      LP_OK && d == 1 &&
      lp_c547_multiselect_plan(1,1,1,1,1,1,1,1,1,0,&d) == LP_OK &&
      d == 0);
  printf(fails ? "FAILURES %d\n" : "ALL PASS\n", fails);
  return fails ? 1 : 0;
}
