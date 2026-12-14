/* Mirror cycle 562 harness: PR #508 give consolidation.
 * Behavioural, no sockets. */
#include "linkpoint_linux/InventoryGiveConsolidation.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <string>
#include <vector>
using namespace linkpoint::giveconsolidation;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
int main() {
  ck("pr 508", kPr == 508);
  ck("cycle 562", kCycle == 562);
  ck("files 21", kFiles == 21);
  ck("additions 163", kAdditions == 163);
  ck("deletions 122", kDeletions == 122);
  ck("commits 11", kCommits == 11);
  ck("dialog offered 4", kDialogInventoryOffered == 4);
  ck("perm copy", kPermCopy == 0x8000u);
  ck("perm transfer", kPermTransfer == 0x2000u);
  /* D1 one canonical path */
  ck("share canonical", route(Entry::ShareCanonical) ==
     Entry::ShareCanonical);
  ck("give delegates", route(Entry::GiveDelegate) ==
     Entry::ShareCanonical);
  ck("giveInventory removed", route(Entry::GiveRemoved) ==
     Entry::GiveRemoved);
  ck("only share sends", sendsDirectly(Entry::ShareCanonical) &&
     !sendsDirectly(Entry::GiveDelegate) &&
     !sendsDirectly(Entry::GiveRemoved));
  /* D2 guard order */
  GiveInput in;
  ck("ok baseline", check(in) == Guard::Ok);
  in.connected = false; in.isLink = true;
  ck("connected first", check(in) == Guard::NotConnected);
  in = GiveInput{}; in.recipientNull = true; in.isLink = true;
  ck("null recipient", check(in) == Guard::BadRecipient);
  in = GiveInput{}; in.recipientSelf = true;
  ck("self recipient", check(in) == Guard::BadRecipient);
  in = GiveInput{}; in.itemFound = false; in.isLink = true;
  ck("item missing", check(in) == Guard::ItemMissing);
  in = GiveInput{}; in.isLink = true;
  in.ownerMask = 0; in.inTrash = true;
  ck("link before transfer/trash", check(in) == Guard::IsLink);
  in = GiveInput{}; in.ownerMask = kPermCopy; in.inTrash = true;
  ck("transfer before trash",
     check(in) == Guard::NotTransferable);
  in = GiveInput{}; in.inTrash = true; in.circuitPresent = false;
  ck("trash before circuit", check(in) == Guard::InTrash);
  in = GiveInput{}; in.circuitPresent = false;
  ck("circuit last", check(in) == Guard::NoCircuit);
  ck("link msg", std::string(guardMessage(Guard::IsLink)) ==
     "Inventory links cannot be shared directly.");
  ck("transfer msg",
     std::string(guardMessage(Guard::NotTransferable)) ==
     "This item is not transferable.");
  ck("trash msg", std::string(guardMessage(Guard::InTrash)) ==
     "Move this item out of Trash before sharing it.");
  ck("circuit msg",
     std::string(guardMessage(Guard::NoCircuit)) ==
     "Not connected to a simulator.");
  ck("ok no msg", std::string(guardMessage(Guard::Ok)).empty());
  /* owner-mask semantics */
  ck("owner copy", canOwnerCopy(kPermCopy));
  ck("owner no copy", !canOwnerCopy(kPermTransfer));
  ck("owner transfer", canOwnerTransfer(kPermTransfer));
  ck("owner no transfer", !canOwnerTransfer(kPermCopy));
  /* D3 fresh txn UUID */
  const std::string item = "11111111-aaaa-4aaa-8aaa-111111111111";
  const std::string recip = "22222222-bbbb-4bbb-8bbb-222222222222";
  ck("txn ok", txnUuidOk("33333333-cccc-4ccc-8ccc-333333333333",
     item, recip));
  ck("txn != item", !txnUuidOk(item, item, recip));
  ck("txn != recipient", !txnUuidOk(recip, item, recip));
  ck("txn != null", !txnUuidOk(
     "00000000-0000-0000-0000-000000000000", item, recip));
  ck("txn != empty", !txnUuidOk("", item, recip));
  ck("distinct txns", distinctTxns({"a", "b", "c"}));
  ck("dup txn rejected", !distinctTxns({"a", "b", "a"}));
  ck("single txn distinct", distinctTxns({"a"}));
  /* D4 offer fields */
  Offer o = makeOffer(item, "Welcome Hub", 3, recip,
      "33333333-cccc-4ccc-8ccc-333333333333",
      "Tester Resident", "Self Name");
  ck("offer dialog", o.dialog == 4);
  ck("offer to", o.toId == recip);
  ck("offer text name", o.text == "Welcome Hub");
  ck("offer session txn", o.sessionId != item &&
     o.sessionId == "33333333-cccc-4ccc-8ccc-333333333333");
  ck("offer bucket type", o.bucketAssetType == 3);
  ck("offer bucket object", o.bucketObjectId == item);
  ck("from login", o.fromName == "Tester Resident");
  ck("from self fallback", fromName("", "Self Name") ==
     "Self Name");
  ck("from empty last", fromName("", "").empty());
  /* D5 no-copy removal */
  ck("no-copy removes", removeLocallyAfterSend(kPermTransfer,
     true));
  ck("copy stays", !removeLocallyAfterSend(
     kPermCopy | kPermTransfer, true));
  ck("send fail keeps", !removeLocallyAfterSend(kPermTransfer,
     false));
  bool removed = false;
  auto flat = removeFromAll({{item, "x"}, {"y", item}}, item,
                            removed);
  ck("removed all folders", removed && flat.size() == 2 &&
     flat[0] == "x" && flat[1] == "y");
  flat = removeFromAll({{"x"}}, item, removed);
  ck("absent not removed", !removed && flat.size() == 1);
  /* D6 tag ownership */
  ck("sheet attach slot", tagAllowed(Surface::InventorySheet,
     "inventory_sheet_attach_slot"));
  ck("sheet add attachment", tagAllowed(Surface::InventorySheet,
     "inventory_sheet_add_attachment"));
  ck("sheet wear attachment", tagAllowed(Surface::InventorySheet,
     "inventory_sheet_wear_attachment"));
  ck("sheet no mode_add", !tagAllowed(Surface::InventorySheet,
     "attach_picker_mode_add"));
  ck("sheet no mode_wear", !tagAllowed(Surface::InventorySheet,
     "attach_picker_mode_wear"));
  ck("picker mode_add", tagAllowed(Surface::AttachPicker,
     "attach_picker_mode_add"));
  ck("picker mode_replace", tagAllowed(Surface::AttachPicker,
     "attach_picker_mode_replace"));
  ck("picker no sheet tag", !tagAllowed(Surface::AttachPicker,
     "inventory_sheet_attach_slot"));
  /* D7 localized notice */
  ck("copied key", std::string(kCopiedUuidKey) ==
     "inventory_properties_copied_uuid");
  ck("copied en", std::string(kCopiedUuidEn) ==
     "Copied %1$s to clipboard.");
  ck("copied locales 9", kCopiedUuidLocales == 9);
  ck("notice item", copiedNotice(kCopiedUuidEn, "Item UUID") ==
     "Copied Item UUID to clipboard.");
  ck("notice asset", copiedNotice(kCopiedUuidEn, "Asset UUID") ==
     "Copied Asset UUID to clipboard.");
  ck("notice label with %s safe",
     copiedNotice(kCopiedUuidEn, "%s") ==
     "Copied %s to clipboard.");
  ck("notice no placeholder", copiedNotice("Copied.", "X") ==
     "Copied.");
  /* plan gate */
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1));
  ck("plan needs one path", !planOk(0,1,1,1,1,1,1,1,1,1));
  ck("plan needs fresh txn", !planOk(1,1,0,1,1,1,1,1,1,1));
  ck("plan needs qt label", !planOk(1,1,1,1,1,1,1,1,1,0));
  /* ABI */
  { int64_t v = 0; const char* s = nullptr; int32_t out = 0;
    ck("abi constant", lp_c562_give_constant(0, &v) == LP_OK &&
       v == 508);
    ck("abi string", lp_c562_give_string(1, &s) == LP_OK && s &&
       std::string(s) == "inventory_give_consolidation_harness");
    ck("abi decision", lp_c562_give_decision(0, &out) == LP_OK &&
       out == 1);
    ck("abi plan", lp_c562_give_plan(1,1,1,1,1,1,1,1,1,1,&out) ==
       LP_OK && out == 1);
    ck("abi null guard",
       lp_c562_give_constant(0, nullptr) == LP_INVALID_ARGUMENT); }
  printf("inventory_give_consolidation: %s\n",
         fails ? "FAILURES" : "all ok");
  return fails ? 1 : 0;
}
