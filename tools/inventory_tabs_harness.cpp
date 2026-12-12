/* Mirror cycle 473: PR #190 inventory tabs/filters/sharing/
 * properties/crawler. Qt-free contract checks only. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_base.h"
#include "linkpoint_linux/InventoryTabs.h"
using namespace linkpoint::invtabs;
static int ok = 0, fail = 0;
static void ck(const std::string& n, bool c) {
  if (c) { ++ok; printf("[ok] %s\n", n.c_str()); }
  else { ++fail; printf("[FAIL] %s\n", n.c_str()); }
}
static std::string readf(const std::string& p) {
  std::ifstream f(p, std::ios::binary);
  std::stringstream s; s << f.rdbuf(); return s.str();
}
static bool has(const std::string& s, const std::string& n) {
  return s.find(n) != std::string::npos;
}
int main() {
  ck("files 13", kFiles == 13);
  ck("additions 3306", kAdditions == 3306);
  ck("deletions 411", kDeletions == 411);
  ck("merge sha", std::string(kMergeSha) ==
     "1878bf86046526e2c07fdd06578894fa37484ec4");
  ck("head sha", std::string(kHeadSha) ==
     "3fb5388a9a39c3d11a0ed7071205fdc9670a97ba");
  ck("base sha", std::string(kBaseSha) ==
     "4fba852fbf97b1c7f738f32adf3ff05a16d25a43");

  /* Permission bits exact */
  ck("PERM_TRANSFER 0x2000", kPermTransfer == 0x2000);
  ck("PERM_MODIFY 0x4000", kPermModify == 0x4000);
  ck("PERM_COPY 0x8000", kPermCopy == 0x8000);
  ck("PERM_MOVE 0x80000", kPermMove == 0x80000);
  ck("PERM_ALL 0x7fffffff", kPermAll == 0x7FFFFFFFLL);
  ck("PERM_CMT", kPermCmt == (kPermCopy|kPermModify|kPermTransfer));
  ck("sale types 0..3", kSaleNotForSale == 0 && kSaleOriginal == 1 &&
     kSaleCopy == 2 && kSaleContents == 3);
  ck("folder types 14/46/47/50", kFtTrash == 14 &&
     kFtCurrentOutfit == 46 && kFtOutfit == 47 && kFtInbox == 50);
  ck("AT category/link 8/24/25", kAtCategory == 8 && kAtLink == 24 &&
     kAtLinkFolder == 25);
  ck("UpdateInventoryItem Low 266", kMsgUpdateInventoryItem == 266);
  ck("name/desc max 63/127", kNameMax == 63 && kDescriptionMax == 127);

  Masks full; /* defaults all/all/0/0/all */
  ck("default owner CMT", canOwnerCopy(full) && canOwnerModify(full) &&
     canOwnerTransfer(full) && canModify(full));
  ck("default base CMT", canBaseCopy(full) && canBaseModify(full) &&
     canBaseTransfer(full));
  ck("default next CMT", canNextOwnerCopy(full) &&
     canNextOwnerModify(full) && canNextOwnerTransfer(full));
  ck("default group none", !canGroupCopy(full) && !canGroupModify(full) &&
     !canGroupTransfer(full));
  ck("default everyone none", !canEveryoneCopy(full) &&
     !canEveryoneModify(full) && !canEveryoneTransfer(full));
  ck("effective full = ALL", effectiveAllowedMask(full) == kPermAll);
  ck("summary full", permissionSummary(full) ==
     "Copy \xC2\xB7 Mod \xC2\xB7 Trans");
  Masks none; none.owner = 0; none.base = 0; none.nextOwner = 0;
  ck("summary none", permissionSummary(none) ==
     "No Copy \xC2\xB7 No Mod \xC2\xB7 No Trans");
  ck("effective none 0", effectiveAllowedMask(none) == 0);
  Masks mix; mix.owner = kPermCopy|kPermTransfer; mix.base = kPermCopy;
  ck("effective owner&base", effectiveAllowedMask(mix) == kPermCopy);
  ck("effective never widens",
     (effectiveAllowedMask(mix) & ~mix.owner) == 0 &&
     (effectiveAllowedMask(mix) & ~mix.base) == 0);
  Masks grp; grp.group = kPermCopy; grp.everyone = kPermCopy|kPermModify;
  ck("group/everyone helpers", canGroupCopy(grp) && !canGroupTransfer(grp) &&
     canEveryoneCopy(grp) && canEveryoneModify(grp) &&
     !canEveryoneTransfer(grp));

  /* Clamp: CMT narrows, non-CMT preserved */
  ck("clamp widen blocked",
     clampMask(kPermAll, 0, kPermCopy) == kPermCopy);
  ck("clamp narrow ok", clampMask(0, kPermCmt, kPermAll) == 0);
  ck("clamp non-CMT preserved",
     clampMask(0, kPermMove|kPermCopy, kPermAll) == kPermMove);
  ck("clamp requested non-CMT dropped",
     clampMask(kPermMove, 0, kPermCopy) == 0);
  ck("clamp exact allowed",
     clampMask(kPermCmt, kPermMove, kPermCopy|kPermModify) ==
     (kPermCopy|kPermModify|kPermMove));

  /* Tabs + filters */
  ck("tab names", std::string(kTabNames[0]) == "All" &&
     std::string(kTabNames[1]) == "Recent" &&
     std::string(kTabNames[2]) == "Worn" &&
     std::string(kTabNames[3]) == "Inbox");
  ck("asset labels", std::string(kAssetFilterLabels[1]) == "Clothing" &&
     std::string(kAssetFilterLabels[6]) == "Animations");
  ck("clothing types 5,13", assetTypes(AssetFilter::Clothing) ==
     std::vector<int>({5,13}));
  ck("objects types 6,49", assetTypes(AssetFilter::Objects) ==
     std::vector<int>({6,49}));
  ck("landmarks 3", assetTypes(AssetFilter::Landmarks) ==
     std::vector<int>({3}));
  ck("notecards 7", assetTypes(AssetFilter::Notecards) ==
     std::vector<int>({7}));
  ck("textures 0", assetTypes(AssetFilter::Textures) ==
     std::vector<int>({0}));
  ck("animations 20,21", assetTypes(AssetFilter::Animations) ==
     std::vector<int>({20,21}));
  ck("all filter empty types", assetTypes(AssetFilter::All).empty());
  ck("asset match all", assetTypeMatches(AssetFilter::All, 99));
  ck("asset match clothing bodypart",
     assetTypeMatches(AssetFilter::Clothing, 13) &&
     !assetTypeMatches(AssetFilter::Clothing, 6));
  FilterState fs;
  ck("default filter inactive", !fs.hasActiveItemFilter() &&
     fs.tab == Tab::All && !fs.includeTrash);
  fs.asset = AssetFilter::Objects;
  ck("asset filter active", fs.hasActiveItemFilter());
  fs = FilterState{}; fs.perms = {PermFilter::Copyable};
  ck("perm filter active", fs.hasActiveItemFilter());

  ItemView it; it.name = "Red Dress"; it.description = "Silk gown";
  it.resolvedName = it.name; it.resolvedDescription = it.description;
  it.effType = 5; it.masks = full;
  ck("match blank", matchesFilters(it, "  ", FilterState{}));
  ck("match name ci", matchesFilters(it, "red", FilterState{}));
  ck("match desc ci", matchesFilters(it, "SILK", FilterState{}));
  ck("match miss", !matchesFilters(it, "hat", FilterState{}));
  { FilterState f; f.asset = AssetFilter::Clothing;
    ck("match clothing chip", matchesFilters(it, "", f));
    f.asset = AssetFilter::Objects;
    ck("miss objects chip", !matchesFilters(it, "", f)); }
  { FilterState f; f.perms = {PermFilter::Transferable,
                              PermFilter::Copyable,
                              PermFilter::Modifiable};
    ck("match all perm chips", matchesFilters(it, "", f));
    it.masks.owner = kPermCopy;
    ck("perm chips AND", !matchesFilters(it, "", f));
    f.perms = {PermFilter::Copyable};
    ck("copy chip only", matchesFilters(it, "", f)); }
  it.masks = full;
  ck("link detection", []{ ItemView l; l.assetType = 24;
       ItemView lf; lf.assetType = 25; ItemView o;
       return l.isLink() && lf.isLink() && !o.isLink(); }());

  /* Resolve plans */
  { auto p = resolvePlan(FilterState{}, "");
    ck("All browse", !p.global && p.folders && p.sort == 0); }
  { auto p = resolvePlan(FilterState{}, "dress");
    ck("All search global+folders", p.global && p.folders && p.sort == 1); }
  { FilterState f; f.asset = AssetFilter::Clothing;
    auto p = resolvePlan(f, "dress");
    ck("All filtered no folders", p.global && !p.folders);
    p = resolvePlan(f, "");
    ck("All chip-only global", p.global && !p.folders && p.sort == 1); }
  { FilterState f; f.tab = Tab::Recent; auto p = resolvePlan(f, "");
    ck("Recent global no folders no links",
       p.global && !p.folders && p.excludeLinks && p.sort == 2); }
  { FilterState f; f.tab = Tab::Worn; auto p = resolvePlan(f, "");
    ck("Worn global no folders", p.global && !p.folders && p.sort == 3); }
  { FilterState f; f.tab = Tab::Inbox; auto p = resolvePlan(f, "");
    ck("Inbox local folders", !p.global && p.folders && p.sort == 2);
    f.asset = AssetFilter::Objects; p = resolvePlan(f, "");
    ck("Inbox filtered no folders", !p.global && !p.folders);
    p = resolvePlan(f, "", false);
    ck("Inbox absent empty", !p.global && !p.folders && p.sort == 0); }
  { ItemView a, b; a.name = "banana"; b.name = "Apple";
    ck("name sort ci", nameLess(b, a) && !nameLess(a, b));
    a.creationDate = 200; b.creationDate = 100;
    ck("recent date desc", recentLess(a, b) && !recentLess(b, a));
    b.creationDate = 200;
    ck("recent tie name", recentLess(b, a)); }
  ck("distinct count dedupe",
     distinctCount({{"a","b"},{"b","c"},{}}) == 3);
  ck("distinct count empty", distinctCount({}) == 0);

  /* Sharing guards */
  ck("protected default", isProtectedDefault(50) &&
     isProtectedDefault(14) && !isProtectedDefault(-1) &&
     !isProtectedDefault(47));
  ck("protected root", isProtectedFolder(true, true, -1));
  ck("protected missing not", !isProtectedFolder(false, false, 50));
  ck("protected outfit exempt", !isProtectedFolder(false, true, 47));
  ck("share item ok", shareItemBlock(true,false,true,false,full) ==
     ShareBlock::None);
  ck("share disconnected", shareItemBlock(false,false,true,false,full) ==
     ShareBlock::Disconnected);
  ck("share null recipient", shareItemBlock(true,true,true,false,full) ==
     ShareBlock::NullRecipient);
  ck("share not found", shareItemBlock(true,false,false,false,full) ==
     ShareBlock::NotFound);
  ck("share link blocked", shareItemBlock(true,false,true,true,full) ==
     ShareBlock::IsLink);
  { Masks nt; nt.owner = kPermCopy|kPermModify;
    ck("share non-transferable blocked",
       shareItemBlock(true,false,true,false,nt) ==
       ShareBlock::NotTransferable);
    auto c = itemShareCaps(false, false, nt);
    ck("caps non-transferable", !c.canShare && !c.noCopyConfirm &&
       c.canViewProperties); }
  ck("share folder ok", shareFolderBlock(true,false,true,false,-1) ==
     ShareBlock::None);
  ck("share folder outfit ok",
     shareFolderBlock(true,false,true,false,47) == ShareBlock::None);
  ck("share system folder blocked",
     shareFolderBlock(true,false,true,false,50) ==
     ShareBlock::ProtectedFolder);
  ck("share root blocked",
     shareFolderBlock(true,false,true,true,-1) ==
     ShareBlock::ProtectedFolder);
  { Masks nc; nc.owner = kPermTransfer;
    auto c = itemShareCaps(false, false, nc);
    ck("no-copy confirm", c.canShare && c.noCopyConfirm);
    c = itemShareCaps(true, false, full);
    ck("trash item no share", !c.canShare && c.canViewProperties);
    c = itemShareCaps(false, true, full);
    ck("link item no share", !c.canShare); }
  { auto c = folderShareCaps(false, false, false);
    ck("folder caps share", c.canShare && !c.canViewProperties &&
       !c.noCopyConfirm);
    ck("folder caps protected", !folderShareCaps(true,false,false).canShare);
    ck("folder caps trash", !folderShareCaps(false,true,false).canShare);
    ck("folder caps trash root",
       !folderShareCaps(false,false,true).canShare); }

  /* Properties intent */
  { PropertiesUpdate u; u.name = "  New Name  ";
    auto s = sanitiseUpdate(u, full);
    ck("sanitise name trim", s.valid && s.update.name &&
       *s.update.name == "New Name"); }
  { PropertiesUpdate u; u.name = "   ";
    auto s = sanitiseUpdate(u, full);
    ck("sanitise empty name null", s.valid && !s.update.name); }
  { PropertiesUpdate u; u.name = std::string(100, 'x');
    u.description = std::string(200, 'y');
    auto s = sanitiseUpdate(u, full);
    ck("sanitise trunc 63/127", s.valid &&
       s.update.name->size() == 63 &&
       s.update.description->size() == 127); }
  { PropertiesUpdate u; u.nextOwnerMask = kPermAll;
    Masks cur; cur.owner = kPermCopy; cur.base = kPermCopy|kPermModify;
    cur.nextOwner = kPermMove;
    auto s = sanitiseUpdate(u, cur);
    ck("sanitise next clamped", s.valid && s.update.nextOwnerMask &&
       *s.update.nextOwnerMask == (kPermCopy|kPermMove)); }
  { PropertiesUpdate u; u.groupMask = kPermAll; u.everyoneMask = kPermAll;
    Masks cur; cur.owner = kPermModify; cur.base = kPermAll;
    auto s = sanitiseUpdate(u, cur);
    ck("sanitise group/everyone clamped", s.valid &&
       *s.update.groupMask == kPermModify &&
       *s.update.everyoneMask == kPermModify); }
  { PropertiesUpdate u; u.saleType = 4;
    ck("sale type reject", !sanitiseUpdate(u, full).valid);
    u.saleType = -1;
    ck("sale type negative reject", !sanitiseUpdate(u, full).valid);
    u.saleType = 2; u.salePrice = -5;
    ck("sale price reject", !sanitiseUpdate(u, full).valid);
    u.salePrice = 0;
    ck("sale ok", sanitiseUpdate(u, full).valid); }
  ck("transport AIS then UDP", kTransportOrder[0] == 0 &&
     kTransportOrder[1] == 1);

  /* Crawler bounds */
  ck("crawl defaults 8/2/50", kCrawlBatchDefault == 8 &&
     kCrawlConcurrencyDefault == 2 && kCrawlDelayMsDefault == 50);
  ck("clamp batch", clampBatch(0) == 1 && clampBatch(8) == 8 &&
     clampBatch(100) == 8);
  ck("clamp concurrency", clampConcurrency(0) == 1 &&
     clampConcurrency(2) == 2 && clampConcurrency(9) == 2);
  ck("wave cap 16", waveFolderCap(8, 2) == 16 &&
     waveFolderCap(100, 100) == 16 && waveFolderCap(1, 1) == 1);
  ck("crawl start guards", crawlCanStart(true,true,false) &&
     !crawlCanStart(false,true,false) &&
     !crawlCanStart(true,false,false) &&
     !crawlCanStart(true,true,true));
  ck("crawl priority inbox/cof/other/trash",
     crawlPriority(50,false) == 0 && crawlPriority(46,false) == 1 &&
     crawlPriority(-1,false) == 2 && crawlPriority(14,false) == 3 &&
     crawlPriority(-1,true) == 3);
  { auto p = stoppedProgress(10, 20, 123);
    ck("stopped progress", !p.isCrawling && p.loadedFolders == 10 &&
       p.totalFolders == 20 && p.indexedItems == 123); }
  ck("plan ok", planOk(1,1,1,1,1,1,1,1) && !planOk(1,1,1,1,1,1,1,0));

  /* C ABI */
  { int64_t v = 0;
    ck("abi constant files", lp_c473_invtabs_constant(0, &v) == LP_OK && v == 13);
    ck("abi constant batch", lp_c473_invtabs_constant(3, &v) == LP_OK && v == 8);
    ck("abi constant bad", lp_c473_invtabs_constant(99, &v) != LP_OK);
    const char* s = nullptr;
    ck("abi string header", lp_c473_invtabs_string(0, &s) == LP_OK &&
       std::string(s).find("InventoryTabs.h") != std::string::npos);
    int32_t o = 0;
    ck("abi plan", lp_c473_invtabs_plan(1,1,1,1,1,1,1,1,&o) == LP_OK && o == 1);
    int64_t m = 0;
    ck("abi effective", lp_c473_invtabs_effective(kPermCopy|kPermTransfer,
       kPermCopy, &m) == LP_OK && m == kPermCopy);
    ck("abi clamp", lp_c473_invtabs_clamp(kPermAll, kPermMove,
       kPermCopy, &m) == LP_OK && m == (kPermCopy|kPermMove));
    ck("abi share item blocked", lp_c473_invtabs_share(0, -2, &o) == LP_OK && o != 0);
    ck("abi share item ok", lp_c473_invtabs_share(1, -2, &o) == LP_OK && o == 0);
    ck("abi share folder protected",
       lp_c473_invtabs_share(1, 50, &o) == LP_OK && o != 0);
    ck("abi crawl wave", lp_c473_invtabs_crawl(100, 100, &o) == LP_OK && o == 16); }

  /* Desktop translation recorded, no Compose copied */
  std::string hdr = readf("include/linkpoint_linux/InventoryTabs.h");
  std::string doc = readf("docs/C473-INVENTORY-TABS-PARAMETERS.md");
  ck("header D-C473", has(hdr, "D-C473-1") && has(hdr, "D-C473-6"));
  ck("header Qt translation", has(hdr, "QTabBar") && has(hdr, "QThreadPool") &&
     has(hdr, "AT-SPI"));
  ck("header credits c461", has(hdr, "cycle-461"));
  ck("doc present", has(doc, "C473") && has(doc, "1878bf86"));
  ck("doc Qt pending honest", has(doc, "PENDING"));

  printf("[ok] inventory_tabs_harness %d/%d\n", ok, ok + fail);
  return fail ? 1 : 0;
}
