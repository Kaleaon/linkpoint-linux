/* Mirror cycle 458: PR #115 localization call sites (457B).
 * Qt-free; scans real src/ + reads i18n/IMPORT-MANIFEST.md. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_base.h"
#include "linkpoint_linux/LocalizationCallSites.h"
using namespace linkpoint::l10n;
static int ok=0,fail=0;
static void ck(const std::string& n,bool c){ if(c){++ok;printf("[ok] %s\n",n.c_str());}else{++fail;printf("[FAIL] %s\n",n.c_str());} }
static std::string readf(const char* p){std::ifstream f(p);std::stringstream s;s<<f.rdbuf();return s.str();}
static bool has(const std::string&s,const std::string&n){return s.find(n)!=std::string::npos;}
int main(){
 // manifest sums to 457A HEAD form
 ck("imports 5",tsImports().size()==5);
 int s=0,p=0;
 for(auto&t:tsImports()){s+=t.strings;p+=t.plurals;
  ck(std::string("import ctx ")+t.context,std::string(t.context).size()>0);
  ck(std::string("import ts ")+t.context,has(t.tsFile,"i18n/domains/linkpoint_"));
  ck(std::string("import qm ")+t.context,has(t.qmFile,".qm"));
  ck(std::string("import xml ")+t.context,has(t.androidFile,"strings_"));}
 ck("import strings 738",s==738);
 ck("import plurals 8",p==8);
 ck("manifest valid",tsManifestValid());
 ck("comment identity",importComment("string","login_title")=="string:login_title");
 ck("comment plurals",importComment("plurals","chat_group_notice_count")=="plurals:chat_group_notice_count");
 ck("en finished",!importTranslationUnfinished("en","Hello"));
 ck("fr unfinished empty",importTranslationUnfinished("fr",""));
 ck("fr invented rejected",!importTranslationUnfinished("fr","Bonjour"));
 ck("numerus ok",numerusSourceOk("%n notices"));
 ck("numerus needs %n",!numerusSourceOk("notices"));
 ck("numerus no printf",!numerusSourceOk("%n %s"));
 // XDG order
 ck("xdg order 3",qmSearchOrder().size()==3);
 ck("xdg data first",has(qmSearchOrder()[0],"XDG_DATA_HOME"));
 ck("xdg generic second",has(qmSearchOrder()[1],"GenericDataLocation"));
 ck("xdg appdir last",has(qmSearchOrder()[2],"applicationDirPath"));
 ck("locale pref key",std::string(kLocalePreferenceKey)=="ui/locale");
 ck("no catalogs in config",!catalogInConfigAllowed());
 // scan classification: localized markers
 ck("scan lpTr",scanLine("x->setText(lpTr(Strings::kShell, \"Home\"));").localized==1);
 ck("scan lpTr not hardcoded",scanLine("x->setText(lpTr(Strings::kShell, \"Home\"));").hardcoded==0);
 ck("scan tr",scanLine("auto* b=new QPushButton(tr(\"Login\"),this);").localized==1);
 ck("scan translate",scanLine("s=QCoreApplication::translate(\"shell\",\"Home\");").localized==1);
 ck("scan noop",scanLine("static const char* x=QT_TRANSLATE_NOOP(\"shell\",\"Home\");").localized==1);
 ck("scan tr noop",scanLine("static const char* x=QT_TR_NOOP(\"Home\");").localized==1);
 // scan classification: hardcoded sinks
 for(auto&sink:uiSinks()){
  std::string line="w->"+sink+"\"Settings\");";
  if(sink[0]=='Q') line="auto* w=new "+sink+"\"Settings\",this);";
  ck("hardcoded "+sink,scanLine(line).hardcoded==1);}
 ck("hardcoded addItem label only",scanLine("box->addItem(\"Last location\", \"last\");").hardcoded==1);
 ck("exempt literal not hardcoded",scanLine("l->setText(\"FPS\");").hardcoded==0);
 ck("symbols not hardcoded",scanLine("l->setText(\":\");").hardcoded==0);
 ck("variable sink neutral",scanLine("l->setText(message);").hardcoded==0);
 ck("variable addItem neutral",scanLine("box->addItem(g.label, g.key);").hardcoded==0);
 ck("comment literal ignored",scanLine("// l->setText(\"Settings\");").hardcoded==0);
 ck("non-sink literal neutral",scanLine("settings.value(\"login/grid\");").hardcoded==0);
 ck("nested settings key neutral",scanLine("e->setText(settings.value(\"login/username\").toString());").hardcoded==0);
 ck("ternary hardcoded",scanLine("b->setText(busy ? \"Logging in\" : x);").hardcoded==1);
 ck("escaped quote literal",stringLiterals("x(\"a \\\"b\\\" c\")").size()==1);
 // coverage over synthetic source
 auto good=scanSource("a->setText(lpTr(\"shell\",\"Home\"));\nb->setText(lpTr(\"shell\",\"Grid:\"));\n");
 ck("synthetic localized 2",good.localized==2&&good.hardcoded==0);
 ck("synthetic coverage pass",good.coverage.pass);
 auto bad=scanSource("a->setText(\"Home\");\nb->setText(lpTr(\"shell\",\"Grid:\"));\n");
 ck("synthetic hardcoded 1",bad.hardcoded==1);
 ck("synthetic coverage fail",!bad.coverage.pass);
 // migrated sites enumerated, all shell context
 ck("migrated 10",migratedSites().size()==10);
 for(auto&m:migratedSites()){
  ck(std::string("migrated ctx ")+m.source,std::string(m.context)=="shell");
  ck(std::string("migrated file ")+m.source,has(m.file,"src/"));
  ck(std::string("migrated no shortcut ")+m.source,!shortcutEmbeddedInSource(m.source));}
 // mnemonics / shortcuts
 ck("mnemonic f",mnemonicOf("&File")=='f');
 ck("mnemonic none",mnemonicOf("File")==0);
 ck("mnemonic literal amp",mnemonicOf("Fish && Chips")==0);
 ck("mnemonic after literal",mnemonicOf("Fish && &Chips")=='c');
 ck("mnemonic valid",mnemonicValid("&File"));
 ck("mnemonic valid plain",mnemonicValid("File"));
 ck("mnemonic trailing invalid",!mnemonicValid("File &"));
 ck("mnemonic double invalid",!mnemonicValid("&File &Edit"));
 ck("collisions 1",mnemonicCollisions({"&File","&Format","&Edit"})==1);
 ck("collisions 0",mnemonicCollisions({"&File","&Edit","&View"})==0);
 ck("collisions plain ignored",mnemonicCollisions({"File","Format"})==0);
 ck("shortcut ctrl",shortcutEmbeddedInSource("Quit Ctrl+Q"));
 ck("shortcut alt",shortcutEmbeddedInSource("Alt+F4"));
 ck("no shortcut plain",!shortcutEmbeddedInSource("Open Map"));
 // real sources: migration complete, zero hardcoded
 std::string main_cpp=readf("src/main.cpp"),login=readf("src/LoginDialog.cpp");
 auto sm=scanSource(main_cpp),sl=scanSource(login);
 ck("main hardcoded 0",sm.hardcoded==0);
 ck("login hardcoded 0",sl.hardcoded==0);
 ck("main localized >=2",sm.localized>=2);
 ck("login localized >=10",sl.localized>=10);
 ck("real coverage pass",coverage(sm.localized+sl.localized,sm.hardcoded+sl.hardcoded).pass);
 ck("main uses kShell",has(main_cpp,"Strings::kShell"));
 ck("login uses kShell",has(login,"Strings::kShell"));
 ck("main arg form",has(main_cpp,"Linkpoint Viewer")&&has(main_cpp,"session.displayName()")&&has(main_cpp,".arg(name)"));
 std::string strings=readf("include/linkpoint_linux/Strings.h");
 for(const char*c:{"kShell","kWorld","kSettings","kSocial","kCommerce"})
  ck(std::string("context const ")+c,has(strings,c));
 ck("numerus overload",has(strings,"disambiguation, int n"));
 // manifest document on disk
 std::string man=readf("i18n/IMPORT-MANIFEST.md");
 for(auto&t:tsImports()){
  ck(std::string("manifest doc ts ")+t.context,has(man,t.tsFile));
  ck(std::string("manifest doc xml ")+t.context,has(man,t.androidFile));}
 ck("manifest doc total",has(man,"738")&&has(man,"unfinished"));
 ck("manifest doc xdg",has(man,"XDG_DATA_HOME"));
 ck("plan ok",callSitePlanOk(1,1,1,1,1,1,1,1));
 ck("plan needs pending honesty",!callSitePlanOk(1,1,1,1,1,1,1,0));
 // C ABI
 int64_t v=0; const char* str=nullptr; int32_t o=0,o2=0;
 ck("abi const migrated",lp_c458_callsite_constant(0,&v)==LP_OK&&v==10);
 ck("abi const imports",lp_c458_callsite_constant(1,&v)==LP_OK&&v==5);
 ck("abi const strings",lp_c458_callsite_constant(2,&v)==LP_OK&&v==738);
 ck("abi const bad",lp_c458_callsite_constant(99,&v)!=LP_OK);
 ck("abi string manifest",lp_c458_callsite_string(0,&str)==LP_OK&&std::string(str)=="i18n/IMPORT-MANIFEST.md");
 ck("abi string locale key",lp_c458_callsite_string(1,&str)==LP_OK&&std::string(str)=="ui/locale");
 ck("abi scan localized",lp_c458_scan_line("l->setText(lpTr(\"shell\",\"Home\"));",&o,&o2)==LP_OK&&o==1&&o2==0);
 ck("abi scan hardcoded",lp_c458_scan_line("l->setText(\"Settings\");",&o,&o2)==LP_OK&&o==0&&o2==1);
 ck("abi mnemonic",lp_c458_mnemonic("&File",&o)==LP_OK&&o=='f');
 ck("abi mnemonic none",lp_c458_mnemonic("File",&o)==LP_OK&&o==0);
 ck("abi manifest valid",lp_c458_manifest_valid(&o)==LP_OK&&o==1);
 ck("abi plan",lp_c458_callsite_plan(1,1,1,1,1,1,1,1,&o)==LP_OK&&o==1);
 ck("abi plan incomplete",lp_c458_callsite_plan(1,1,1,1,1,1,1,0,&o)==LP_OK&&o==0);
 printf("localization_call_sites_harness: %d [ok], %d [FAIL]\n",ok,fail);
 return fail?1:0;
}
