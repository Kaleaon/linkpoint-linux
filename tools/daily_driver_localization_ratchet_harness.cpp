/* Mirror cycle 608 harness: DailyDriverLocalizationRatchet. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_linux/DailyDriverLocalizationRatchet.h"
#include "linkpoint_base.h"
using namespace linkpoint::dailyratchet;
static int ok=0, fail=0;
static void ck(const char* n,long long got,long long want){ if(got==want){ok++;std::printf("  [ok] %s\n",n);} else {fail++;std::printf("  [FAIL] %s got=%lld want=%lld\n",n,got,want);} }
int main(){
  ck("cycle", kCycle, 608);
  ck("origin files", kOriginFiles, 17);
  ck("origin +9747", kOriginAdditions, 9747);
  ck("origin -1478", kOriginDeletions, 1478);
  ck("origin sha len", (long long)std::string(kOriginSha).size(), 40);
  ck("head sha len", (long long)std::string(kHeadSha).size(), 40);
  ck("base sha len", (long long)std::string(kBaseSha).size(), 40);
  ck("surfaces 16", (long long)surfaces().size(), 16);
  ck("claimed 16", claimedCount(), 16);
  ck("guarded 14", guardedCount(), 14);
  ck("claimed const", kClaimedSurfaces, 16);
  ck("guarded const", kGuardedSurfaces, 14);
  ck("new keys 263", kNewKeys, 263);
  ck("typed keys 393", kTypedKeys, 393);
  { auto g = claimedNotGuarded();
    ck("claim gap 2", (long long)g.size(), 2);
    ck("gap local-chat", g.size()>0 && g[0]=="local-chat", 1);
    ck("gap friends", g.size()>1 && g[1]=="friends", 1); }
  ck("claim inconsistent flagged", claimConsistent(), 0);
  ck("messages guarded", surfaceById("messages")->guarded, 1);
  ck("local-chat unguarded", surfaceById("local-chat")->guarded, 0);
  ck("friends claimed", surfaceById("friends")->claimedMigrated, 1);
  ck("unknown surface null", surfaceById("nope")==nullptr, 1);
  ck("inventory context world",
     std::string(surfaceById("inventory")->context)=="world", 1);
  ck("app-shell file main",
     std::string(surfaceById("app-shell")->qtFile)=="src/main.cpp", 1);
  for (auto& s : surfaces()) {
    ck("baseline zero", s.baselineHardcoded, 0);
    ck("qt file cpp", std::string(s.qtFile).size()>4, 1);
  }
  ck("plural keys 5", (long long)pluralKeys().size(), 5);
  for (auto& k : pluralKeys()) ck("plural key known", isPluralKey(k), 1);
  ck("non-plural key", isPluralKey("common.cancel"), 0);
  ck("localized calls 7", (long long)localizedCalls().size(), 7);

  /* Masking: markers in literals/comments never credit. */
  { auto r = scanSurface("messages",
      "auto s = \"lpTr(\\\"x\\\")\";\n"
      "// lpTr(\"y\")\n/* lpTr(\"z\") */\n");
    ck("marker in literal no credit", r.localized, 0);
    ck("comment literals no offenders", r.hardcoded, 0); }
  { auto r = scanSurface("messages",
      "label->setText(lpTr(\"social\", \"Hello\"));\n"
      "b->setText(lpTrPlural(\"social\", \"%n notes\", n));\n");
    ck("lpTr counted", r.localized, 2);
    ck("wrapped literal no offender", r.hardcoded, 0);
    ck("coverage full", r.coveragePermille(), 1000); }
  { auto r = scanSurface("inventory",
      "auto a = QCoreApplication::translate(\"world\", \"Bag\");\n"
      "auto b = QT_TR_NOOP(\"Bag\");\n"
      "auto c = QObject::tr(\"Bag\");\n"
      "auto d = tr(\"Bag\");\n");
    ck("translate/noop/tr counted", r.localized, 4); }
  { auto r = scanSurface("inventory",
      "auto x = mytr(\"Bag\"); auto y = QStringLiteral(\"Bag\");\n");
    ck("mytr not credited", r.localized, 0); }
  { auto r = scanSurface("world-map",
      "auto s = R\"(lpTr(\"x\") setText(\"Raw\"))\";\n");
    ck("raw string masked", r.localized, 0);
    ck("raw string no offender", r.hardcoded, 0); }
  { auto r = scanSurface("world-map",
      "char q = '\"'; label->setText(\"Visible\");\n");
    ck("char quote no break", r.hardcoded, 1); }

  /* Offenders: direct, wrapped, ternary, concat, a11y. */
  { auto r = scanSurface("inventory",
      "label->setText(\"Inventory\");\n"
      "btn->setToolTip(busy ? \"Working\" : \"Ready\");\n"
      "title->setWindowTitle(\n    \"World Map\");\n"
      "x->setAccessibleName(\"Close \" \"window\");\n"
      "list->addItem(\"Friends\", \"data-value\");\n"
      "y->setText(\"FPS\");\n"
      "z->setText(name);\n");
    ck("offenders exact", r.hardcoded, 7);
    ck("offender line 1", r.offenders[0].line, 1);
    ck("offender sink", r.offenders[0].sink=="setText(", 1);
    ck("offender literal", r.offenders[0].literal=="Inventory", 1);
    ck("ternary both flagged",
       r.offenders[1].literal=="Working" &&
       r.offenders[2].literal=="Ready", 1);
    ck("wrapped flagged", r.offenders[3].literal=="World Map", 1);
    ck("concat both flagged",
       r.offenders[4].literal=="Close " &&
       r.offenders[5].literal=="window", 1);
    ck("addItem label offender, data/exempt/var not",
       r.offenders[6].literal=="Friends", 1); }
  { auto r = scanSurface("friends",
      "list->addItem(\"Friends\", \"data-value\");\n");
    ck("addItem label only", r.hardcoded, 1);
    ck("addItem data not judged",
       r.offenders[0].literal=="Friends", 1); }
  { auto r = scanSurface("friends",
      "auto* b = new QPushButton(\"Send\", this);\n"
      "auto* l = new QLabel(lpTr(\"social\", \"Hi\"), this);\n");
    ck("ctor literal offender", r.hardcoded, 1);
    ck("ctor localized counted", r.localized, 1);
    ck("coverage half", r.coveragePermille(), 500); }
  { auto r = scanSurface("messages", "");
    ck("empty coverage full", r.coveragePermille(), 1000);
    ck("empty ratchet pass", r.passesRatchet(0), 1); }
  { SurfaceReport r; r.hardcoded = 3;
    ck("ratchet regression fails", r.passesRatchet(2), 0);
    ck("ratchet equal passes", r.passesRatchet(3), 1);
    ck("ratchet next lowers", r.nextBaseline(5), 3);
    ck("ratchet next never raises", r.nextBaseline(1), 1); }

  /* Parity en/fr/ja + plurals. */
  { std::vector<CatalogEntry> cat = {
      {"common.cancel", "Cancel", "Annuler", "x", false},
      {"inventory.bulk.selected_count", "%n selected",
       "%n selectionnes", "%n", true},
      {"common.back", "Back", "", "x", false},
    };
    auto p = parity(cat, {"common.cancel",
                          "inventory.bulk.selected_count"});
    ck("parity referenced", p.referenced, 2);
    ck("parity ok", p.ok(), 1);
    auto q = parity(cat, {"common.back", "missing.key",
                          "common.back"});
    ck("parity dedup", q.referenced, 2);
    ck("parity missing", q.missing, 1);
    ck("parity empty fr", q.empty, 1);
    ck("parity not ok", q.ok(), 0); }
  { std::vector<CatalogEntry> cat = {
      {"search.group.members_count", "members", "%n membres",
       "%n", true},
      {"common.cancel", "%n cancel", "%n", "%n", true},
    };
    auto p = parity(cat, {"search.group.members_count",
                          "common.cancel"});
    ck("plural missing %n + misregistered", p.pluralBad, 2); }
  /* C609 verification repairs: mixed localized+hardcoded
   * literals, sink identifier boundary, placeholder parity. */
  { auto r = scanSurface("messages",
      "b->setText(tr(\"Hello\") + \" hardcoded\");\n");
    ck("mixed concat offender", r.hardcoded, 1);
    ck("mixed concat literal",
       r.offenders[0].literal==" hardcoded", 1);
    ck("mixed concat localized", r.localized, 1); }
  { auto r = scanSurface("messages",
      "b->setText(ok ? tr(\"Ready\") : \"Working\");\n");
    ck("mixed ternary offender", r.hardcoded, 1);
    ck("mixed ternary literal",
       r.offenders[0].literal=="Working", 1); }
  { auto r = scanSurface("messages",
      "b->setText(lpTr(\"social\", \"Hello\") + \" tail\");\n");
    ck("mixed lpTr offender", r.hardcoded, 1); }
  { auto r = scanSurface("messages",
      "x->resetText(\"Visible\"); y->mysetText(\"Also\");\n"
      "z->setText(\"Real\");\n");
    ck("sink substring not sink", r.hardcoded, 1);
    ck("sink substring real literal",
       r.offenders[0].literal=="Real", 1); }
  { auto r = scanSurface("messages",
      "b->setText(tr(\"Hello %1\").arg(\"World\"));\n");
    ck("arg literal offender", r.hardcoded, 1); }
  { std::vector<CatalogEntry> cat = {
      {"common.cancel", "Cancel %1", "Annuler", "x %1", false}};
    auto p = parity(cat, {"common.cancel"});
    ck("placeholder dropped fr", p.placeholderBad, 1);
    ck("placeholder parity not ok", p.ok(), 0); }
  { std::vector<CatalogEntry> cat = {
      {"inventory.bulk.selected_count", "%%n selected",
       "%%n x", "%%n y", true}};
    auto p = parity(cat, {"inventory.bulk.selected_count"});
    ck("escaped percent not numerus", p.pluralBad, 1); }
  { std::vector<CatalogEntry> cat = {
      {"inventory.bulk.selected_count", "%%%n selected",
       "%%%n x", "%%%n y", true}};
    auto p = parity(cat, {"inventory.bulk.selected_count"});
    ck("escaped plus numerus ok", p.ok(), 1); }
  ck("defects not copied", defectsNotCopied(), 1);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1), 1);
  ck("plan gap fails", planOk(1,0,1,1,1,1,1,1,1,1), 0);

  /* ABI stub surface. */
  { int64_t v=0; const char* s=nullptr; int32_t d=0;
    ck("abi const cycle", lp_c608_dailyratchet_constant(1,&v)==LP_OK && v==608, 1);
    ck("abi const surfaces", lp_c608_dailyratchet_constant(4,&v)==LP_OK && v==16, 1);
    ck("abi const guarded", lp_c608_dailyratchet_constant(5,&v)==LP_OK && v==14, 1);
    ck("abi const bad", lp_c608_dailyratchet_constant(99,&v)==LP_INVALID_ARGUMENT, 1);
    ck("abi const null", lp_c608_dailyratchet_constant(0,nullptr)==LP_INVALID_ARGUMENT, 1);
    ck("abi string harness", lp_c608_dailyratchet_string(1,&s)==LP_OK &&
       std::string(s)=="daily_driver_localization_ratchet_harness", 1);
    ck("abi string bad", lp_c608_dailyratchet_string(9,&s)==LP_INVALID_ARGUMENT, 1);
    for (int k=0;k<4;k++)
      ck("abi decision", lp_c608_dailyratchet_decision(k,&d)==LP_OK && d==1, 1);
    ck("abi decision bad", lp_c608_dailyratchet_decision(9,&d)==LP_INVALID_ARGUMENT, 1);
    ck("abi plan", lp_c608_dailyratchet_plan(1,1,1,1,1,1,1,1,1,1,&d)==LP_OK && d==1, 1);
    ck("abi plan gap", lp_c608_dailyratchet_plan(1,1,1,1,1,1,1,1,1,0,&d)==LP_OK && d==0, 1);
  }

  /* C611 live wiring: picker dialog + preference-resolved
   * translator in main; new surfaces ratchet-clean. */
  { auto slurp=[](const char* path){ std::ifstream in(path);
      std::stringstream ss; ss<<in.rdbuf(); return ss.str(); };
    auto has=[](const std::string& t,const char* n){
      return t.find(n)!=std::string::npos?1:0; };
    std::string dlg=slurp("src/LanguageSettingsDialog.cpp");
    std::string panel=slurp("src/WorldToolsPanel.cpp");
    std::string main_cpp=slurp("src/main.cpp");
    std::string cm=slurp("CMakeLists.txt");
    ck("c611 dialog readable", dlg.empty()?0:1, 1);
    for(const char* m:{"sheetObjectName()","filterLanguages(",
        "selectedUsesNormalized(","rowObjectName(",
        "desktopRowMinHeight()","QEvent::LanguageChange",
        "searchObjectName()","pickerMaxWidth()"})
      ck(m, has(dlg,m), 1);
    for(const char* m:{"prefKey()","legacyPrefKey()",
        "initialTag(","resolveActive(","translatorFile(",
        "isRtlLanguage(","setLayoutDirection",
        "removeTranslator","installTranslator",
        "LanguageSettingsDialog","changeObjectName()",
        "linkpoint::lpTr("})
      ck(m, has(main_cpp,m), 1);
    ck("c611 main writes both keys",
       has(main_cpp,"settings.setValue("), 1);
    ck("c611 cmake dialog cpp",
       has(cm,"src/LanguageSettingsDialog.cpp"), 1);
    ck("c611 cmake dialog hdr",
       has(cm,"include/linkpoint_linux/LanguageSettingsDialog.h"), 1);
    for(const auto& src:{dlg,panel,main_cpp}){
      auto r=scanSurface("c611",src);
      ck("c611 surface hardcoded 0", r.hardcoded, 0);
      ck("c611 surface localized >0", r.localized>0?1:0, 1);
    }
  }
  std::printf("daily_driver_localization_ratchet: %d ok, %d fail\n", ok, fail);
  return fail ? 1 : 0;
}
