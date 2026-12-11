/* Mirror cycle 457A: PR #115 localization catalog+guardrail.
 * Qt-free; reads i18n/ + Strings.h from repo root. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_base.h"
#include "linkpoint_linux/LocalizationCatalog.h"
using namespace linkpoint::l10n;
static int ok=0,fail=0;
static void ck(const std::string& n,bool c){ if(c){++ok;printf("[ok] %s\n",n.c_str());}else{++fail;printf("[FAIL] %s\n",n.c_str());} }
static std::string readf(const char* p){std::ifstream f(p);std::stringstream s;s<<f.rdbuf();return s.str();}
static bool has(const std::string&s,const std::string&n){return s.find(n)!=std::string::npos;}
int main(){
 int hs=0,hp=0,fs=0,fp=0;
 for(auto&d:domains()){hs+=d.headStrings;hp+=d.headPlurals;fs+=d.featureStrings;fp+=d.featurePlurals;
  ck(std::string("domain ")+d.context, d.headStrings>0);
  ck(std::string("file ")+d.file, has(d.file,"strings_"));}
 ck("domains 5",domains().size()==5);
 ck("head strings 738",hs==738&&kHeadStrings==738);
 ck("head plurals 8",hp==8&&kHeadPlurals==8);
 ck("feature strings 754",fs==754&&kFeatureStrings==754);
 ck("feature plurals 8",fp==8);
 ck("floors 400/5",kMinCatalogStrings==400&&kMinCatalogPlurals==5);
 ck("floors met head",catalogFloorsMet(hs,hp));
 ck("floors fail strings",!catalogFloorsMet(399,8));
 ck("floors fail plurals",!catalogFloorsMet(738,4));
 ck("min ui files 55",kMinUiFiles==55);
 ck("coverage floor 95",kMinCoverage==0.95);
 ck("coverage 95/5 pass",coverage(95,5).pass);
 ck("coverage 94/6 fail",!coverage(94,6).pass);
 ck("coverage 0 total fail",!coverage(0,0).pass);
 ck("coverage all localized",coverage(10,0).ratio==1.0);
 ck("coverage total",coverage(95,5).total==100);
 // plurals
 ck("plurals table 8",plurals().size()==8);
 for(auto&p:plurals()){
  ck(std::string("plural one ")+p.name, std::string(p.one).size()>0);
  ck(std::string("plural other ")+p.name, std::string(p.other).size()>0);
  ck(std::string("plural fmt ")+p.name, !hasUnnumberedFormat(p.one)&&!hasUnnumberedFormat(p.other));
  ck(std::string("plural arg ")+p.name, maxFormatPosition(p.other)==1);
  ck(std::string("plural n=1 ")+p.name, pluralText(p,1)==p.one);
  ck(std::string("plural n=0 ")+p.name, pluralText(p,0)==p.other);
  ck(std::string("plural n=2 ")+p.name, pluralText(p,2)==p.other);}
 ck("quantity one",std::string(quantityForm(1))=="one");
 ck("quantity other 0",std::string(quantityForm(0))=="other");
 ck("quantity other -1",std::string(quantityForm(-1))=="other");
 ck("pluralComplete ok",pluralComplete({"one","other"}));
 ck("pluralComplete extra ok",pluralComplete({"zero","one","few","other"}));
 ck("pluralComplete no one",!pluralComplete({"other"}));
 ck("pluralComplete no other",!pluralComplete({"one"}));
 ck("pluralComplete empty",!pluralComplete({}));
 // exempt tables: every token exempt, units exempt
 ck("exempt tokens 79",exemptExactTokens().size()==79);
 ck("exempt units 16",exemptUnits().size()==16);
 for(auto&t:exemptExactTokens()) ck("exempt "+t,isExemptToken(t)&&!isNonExemptEnglishLiteral(t));
 for(auto&u:exemptUnits()) ck("unit "+u,isExemptUnit(u));
 // literal extraction / non-exempt
 ck("plain english flagged",isNonExemptEnglishLiteral("Settings"));
 ck("two words flagged",isNonExemptEnglishLiteral("Open Map"));
 ck("empty not flagged",!isNonExemptEnglishLiteral(""));
 ck("symbols not flagged",!isNonExemptEnglishLiteral("· — 123"));
 ck("interp only not flagged",!isNonExemptEnglishLiteral("${name}"));
 ck("interp unit not flagged",!isNonExemptEnglishLiteral("$count m"));
 ck("interp english flagged",isNonExemptEnglishLiteral("$count items nearby"));
 ck("dollar name dropped",extractLiteralOnlyText("Hi $name !").first=="Hi  !");
 ck("interp flag set",extractLiteralOnlyText("${x}").second);
 ck("no interp flag",!extractLiteralOnlyText("Hello").second);
 ck("escape dropped",extractLiteralOnlyText("a\\nb").first=="ab");
 ck("nested interp",extractLiteralOnlyText("${f(\"}\")} ok").first=="ok");
 ck("trim",extractLiteralOnlyText("  hi  ").first=="hi");
 // format policy
 ck("unnumbered %s",hasUnnumberedFormat("Hi %s"));
 ck("unnumbered %d",hasUnnumberedFormat("%d items"));
 ck("numbered ok",!hasUnnumberedFormat("Hi %1$s %2$d"));
 ck("percent literal ok",!hasUnnumberedFormat("100%%"));
 ck("percent then numbered",!hasUnnumberedFormat("%% %1$s"));
 ck("no format ok",!hasUnnumberedFormat("Plain"));
 ck("formatted false exempt",!formatViolation("%s",false,true));
 ck("plural never exempt",formatViolation("%s",true,true));
 ck("args count",formatArgs("%1$s %2$d %1$s").size()==3);
 ck("args types",formatArgs("%1$s %2$d")[1].type=='d');
 ck("max pos 7",maxFormatPosition("%7$s")==7);
 ck("max pos none",maxFormatPosition("x")==0);
 ck("qt format",toQtFormat("Hi %1$s, %2$d%%")=="Hi %1, %2%");
 ck("qt reorder preserved",toQtFormat("%2$s %1$s")=="%2 %1");
 // duplicates
 ck("dup none",!duplicateKey({{"string","a"},{"plurals","a"},{"string","b"}}));
 ck("dup same tag",duplicateKey({{"string","a"},{"string","a"}}));
 ck("blank name invalid",duplicateKey({{"string",""}}));
 // model labels
 ck("backends 2",backendLabels().size()==2);
 for(auto&b:backendLabels()){
  ck(std::string("backend key ")+b.key,std::string(b.key).size()>0);
  ck(std::string("backend nameEn ")+b.key,std::string(b.nameEn).size()>0);
  ck(std::string("backend subtitle ")+b.key,std::string(b.subtitleEn).size()>10);}
 ck("filament key",std::string(backendLabels()[0].key)=="filament");
 ck("gles key",std::string(backendLabels()[1].key)=="opengl_es");
 ck("fallback gles key",std::string(fallbackKey(RenderFallbackKind::GlesVersionTooLow))=="render_fallback_gles_too_low");
 ck("fallback init key",std::string(fallbackKey(RenderFallbackKind::FilamentInitFailed))=="render_fallback_filament_init_failed");
 ck("fallback none empty",std::string(fallbackKey(RenderFallbackKind::None)).empty());
 ck("fallback gles args",maxFormatPosition(fallbackEnglish(RenderFallbackKind::GlesVersionTooLow))==2);
 ck("fallback init arg",maxFormatPosition(fallbackEnglish(RenderFallbackKind::FilamentInitFailed))==1);
 ck("banner key",std::string(kFallbackBannerKey)=="render_fallback_running_gles");
 // fallback / pseudo
 ck("resolve translation",resolve("Hello","Bonjour",true)=="Bonjour");
 ck("resolve missing catalog",resolve("Hello","Bonjour",false)=="Hello");
 ck("resolve empty translation",resolve("Hello","",true)=="Hello");
 ck("pseudo debug only",pseudoLocaleAllowed(true)&&!pseudoLocaleAllowed(false));
 ck("pseudo locale",std::string(kPseudoLocale)=="en-XA");
 ck("u63 credited",kU63Keys==346&&kU63Languages==3);
 ck("plan ok",planOk(1,1,1,1,1,1,1,1,1));
 ck("plan needs deferral",!planOk(1,1,1,1,1,1,1,1,0));
 // existing Linux catalog credited on disk
 std::string en=readf("i18n/linkpoint_en.ts"),fr=readf("i18n/linkpoint_fr.ts"),ja=readf("i18n/linkpoint_ja.ts");
 ck("u63 en ts present",has(en,"<TS"));
 ck("u63 fr ts present",has(fr,"<TS"));
 ck("u63 ja ts present",has(ja,"<TS"));
 std::string strings=readf("include/linkpoint_linux/Strings.h");
 ck("lpTr fallback documented",has(strings,"lpTr")&&has(strings,"never blank"));
 // C ABI
 int64_t v=0; const char* s=nullptr; int32_t o=0; double r=0;
 ck("abi const head strings",lp_c457_l10n_constant(0,&v)==LP_OK&&v==738);
 ck("abi const plurals",lp_c457_l10n_constant(1,&v)==LP_OK&&v==8);
 ck("abi const feature",lp_c457_l10n_constant(2,&v)==LP_OK&&v==754);
 ck("abi const bad index",lp_c457_l10n_constant(99,&v)!=LP_OK);
 ck("abi string domain",lp_c457_l10n_string(0,&s)==LP_OK&&std::string(s)=="strings_shell.xml");
 ck("abi string pseudo",lp_c457_l10n_string(5,&s)==LP_OK&&std::string(s)=="en-XA");
 ck("abi coverage pass",lp_c457_coverage(95,5,&r,&o)==LP_OK&&o==1&&r>0.949);
 ck("abi coverage fail",lp_c457_coverage(1,1,&r,&o)==LP_OK&&o==0);
 ck("abi non-exempt",lp_c457_is_non_exempt("Settings",&o)==LP_OK&&o==1);
 ck("abi exempt",lp_c457_is_non_exempt("FPS",&o)==LP_OK&&o==0);
 ck("abi unnumbered",lp_c457_has_unnumbered("Hi %s",&o)==LP_OK&&o==1);
 ck("abi numbered",lp_c457_has_unnumbered("Hi %1$s",&o)==LP_OK&&o==0);
 ck("abi quantity",lp_c457_quantity_form(1,&s)==LP_OK&&std::string(s)=="one");
 ck("abi quantity other",lp_c457_quantity_form(0,&s)==LP_OK&&std::string(s)=="other");
 ck("abi plan",lp_c457_l10n_plan(1,1,1,1,1,1,1,1,1,&o)==LP_OK&&o==1);
 ck("abi plan incomplete",lp_c457_l10n_plan(1,1,1,1,1,1,1,1,0,&o)==LP_OK&&o==0);
 printf("localization_catalog_harness: %d [ok], %d [FAIL]\n",ok,fail);
 return fail?1:0;
}
