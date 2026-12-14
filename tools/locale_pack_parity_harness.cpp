#include "linkpoint_linux/LocalePackParity.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <string>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
 if(got==want){++ok;std::printf("[ok] %s\n",n);}
 else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,const std::string&want){
 ck(n,got==want?1:0,1);}
int main(){
 using namespace linkpoint::localepack;
 namespace lp=linkpoint::languagepicker;
 ck("pr",649,649); ck("cycle",586,586);
 ck("languages",kLanguageCount,11);
 ck("nonenglish",kNonEnglishCount,10);
 ck("strings",kStringCount,2747);
 ck("plurals",kPluralCount,60);
 ck("catalogs",kCatalogCount,6);
 ck("catalog names",(long long)catalogNames().size(),6);
 cks("cat0",catalogNames()[0],"strings");
 cks("cat5",catalogNames()[5],"strings_commerce");
 const char* tags[]={"en","es","fr","de","it","pt-BR","ru",
  "ja","ko","zh-CN","ar"};
 const char* codes[]={"EN","ES","FR","DE","IT","PT","RU",
  "JA","KO","ZH","AR"};
 for(int i=0;i<11;++i){
  cks("tag order",lp::catalog()[i].tag,tags[i]);
  cks("pill code",lp::catalog()[i].shortCode,codes[i]);
  ck("autonym",lp::catalog()[i].nativeName[0]!=0,1);}
 ck("rtl only ar",lp::catalog()[10].isRtl&&
    !lp::catalog()[4].isRtl&&!lp::catalog()[6].isRtl,1);
 cks("legacy pt",lp::normalizeTag("pt"),"pt-BR");
 cks("legacy pt_BR",lp::normalizeTag("pt_BR"),"pt-BR");
 cks("legacy zh-Hans",lp::normalizeTag("zh-Hans"),"zh-CN");
 cks("legacy zh-Hans-CN",lp::normalizeTag("zh-Hans-CN"),"zh-CN");
 cks("canon pt-BR case",lp::normalizeTag("PT-br"),"pt-BR");
 cks("canon zh-CN case",lp::normalizeTag("zh-cn"),"zh-CN");
 cks("it region",lp::normalizeTag("it-IT"),"it");
 cks("ru region",lp::normalizeTag("ru-RU"),"ru");
 cks("zh-Hant not collapsed",lp::normalizeTag("zh-Hant"),"");
 ck("zh-Hant flagged",lp::normalizeFlagged("zh-TW").unknown,1);
 cks("pt-PT not collapsed",lp::normalizeTag("pt-PT"),"");
 cks("unknown system",lp::normalizeTag("xx"),"");
 ck("unknown flagged",lp::normalizeFlagged("xx").unknown,1);
 cks("android it",androidDir("it"),"values-it");
 cks("android ru",androidDir("ru"),"values-ru");
 cks("android pt",androidDir("pt"),"values-pt-rBR");
 cks("android zh",androidDir("zh-Hans"),"values-zh-rCN");
 cks("android en",androidDir("en"),"values");
 cks("qt pt ts",qtFile("pt",".ts"),"linkpoint_pt_BR.ts");
 cks("qt zh qm",qtFile("zh-Hans",".qm"),"linkpoint_zh_CN.qm");
 cks("qt it",qtFile("it-IT",".qm"),"linkpoint_it.qm");
 cks("qt system",qtFile("",".qm"),"");
 ck("q it",(long long)quantities("it").size(),3);
 cks("q it many",quantities("it")[1],"many");
 ck("q ru",(long long)quantities("ru").size(),4);
 cks("q ru few",quantities("ru")[1],"few");
 ck("q ar",(long long)quantities("ar").size(),6);
 ck("q ja",(long long)quantities("ja").size(),1);
 ck("q ko",(long long)quantities("ko").size(),1);
 ck("q zh",(long long)quantities("zh-CN").size(),1);
 ck("q es",(long long)quantities("es").size(),3);
 ck("q fr",(long long)quantities("fr").size(),3);
 ck("q pt",(long long)quantities("pt-BR").size(),3);
 ck("q de",(long long)quantities("de").size(),2);
 ck("q en",(long long)quantities("en").size(),2);
 ck("q unknown",(long long)quantities("xx").size(),0);
 /* search it/ru native+English */
 {auto r=lp::filterLanguages("italian","System default","en");
  ck("search italian 1",(long long)r.languages.size(),1);
  cks("search italian it",r.languages[0]->tag,"it");}
 {auto r=lp::filterLanguages("Italiano","System default","en");
  ck("search Italiano 1",(long long)r.languages.size(),1);}
 {auto r=lp::filterLanguages("russian","System default","en");
  ck("search russian 1",(long long)r.languages.size(),1);
  cks("search russian ru",r.languages[0]->tag,"ru");}
 {auto r=lp::filterLanguages("Russkiy","System default","en");
  ck("search Russkiy 1",(long long)r.languages.size(),1);}
 {auto r=lp::filterLanguages("","System default","en");
  ck("filter all 11",(long long)r.languages.size(),11);}
 /* placeholders */
 ck("ph exact",placeholderParity("%1$s has %2$d","%2$d %1$s"),1);
 ck("ph qt index",placeholderParity("%1$s has %2$d","%2 %1"),1);
 ck("ph missing",placeholderParity("%1$s %2$d","%1$s"),0);
 ck("ph extra",placeholderParity("%1$s","%1$s %2$s"),0);
 ck("ph percent literal",placeholderParity("100%%","100%%"),1);
 ck("ph dup",placeholderParity("%1$s %1$s","%1$s"),0);
 ck("ph none",placeholderParity("Hello","Ciao"),1);
 ck("ph stray",placeholderParity("Hello","Ciao %"),0);
 /* allowlist */
 auto allow=parseAllowlist(
  "# audited\n[global]\nbrand_name\n[values-it]\ncognate\n"
  "[ru]\nitems:other\n");
 ck("allow errors",(long long)allow.errors.size(),0);
 ck("allow global",allowed(allow,"it","brand_name"),1);
 ck("allow per locale",allowed(allow,"it","cognate"),1);
 ck("allow not other locale",allowed(allow,"ru","cognate"),0);
 ck("allow plural item",allowed(allow,"ru","items:other"),1);
 auto badAllow=parseAllowlist("orphan\n[values-xx]\nx\n");
 ck("allow bad errors",(long long)badAllow.errors.size(),3);
 /* pack validation (small packs, exactCounts=false) */
 Pack en{"en",{{"hello","Hello %1$s"},{"brand_name","Linkpoint"},
   {"cognate","Hotel"}},
  {{"items",{{"one","%1$d item"},{"other","%1$d items"}}}}};
 Pack it{"it",{{"hello","Ciao %1$s"},{"brand_name","Linkpoint"},
   {"cognate","Hotel"}},
  {{"items",{{"one","%1$d articolo"},{"many","%1$d articoli"},
             {"other","%1$d articoli"}}}}};
 {auto r=validatePack(en,it,allow,false);
  ck("valid it pack",r.ok(),1);
  ck("valid violations",(long long)r.violations.size(),0);}
 Pack ru{"ru",{{"hello","Privet %1$s"},
   {"brand_name","Linkpoint"},{"cognate","Otel"}},
  {{"items",{{"one","%1$d a"},{"few","%1$d b"},
             {"many","%1$d c"},{"other","%1$d d"}}}}};
 ck("valid ru pack",validatePack(en,ru,allow,false).ok(),1);
 Pack copy=it; copy.strings[0].text="Hello %1$s";
 {auto r=validatePack(en,copy,allow,false);
  ck("passthrough fails",r.ok(),0);
  ck("passthrough kind",r.countKind("passthrough"),1);}
 Pack miss=it; miss.strings.erase(miss.strings.begin());
 ck("missing kind",
    validatePack(en,miss,allow,false).countKind("missing-key"),1);
 Pack extra=it; extra.strings.push_back({"nope","x"});
 ck("extra kind",
    validatePack(en,extra,allow,false).countKind("extra-key"),1);
 Pack dup=it; dup.strings.push_back({"hello","Ciao %1$s"});
 ck("duplicate kind",
    validatePack(en,dup,allow,false).countKind("duplicate"),1);
 Pack empty=it; empty.strings[0].text="  ";
 ck("empty kind",
    validatePack(en,empty,allow,false).countKind("empty"),1);
 Pack ph=it; ph.strings[0].text="Ciao";
 ck("placeholder kind",
    validatePack(en,ph,allow,false).countKind("placeholder"),1);
 Pack q=it; q.plurals[0].items.pop_back();
 ck("quantities kind",
    validatePack(en,q,allow,false).countKind("quantities"),1);
 Pack pp=it; pp.plurals[0].items[0].second="%1$d item";
 ck("plural passthrough kind",validatePack(en,pp,allow,false)
    .countKind("plural-passthrough"),1);
 Pack rot=it; auto rotAllow=parseAllowlist("[global]\nghost\n");
 ck("allowlist rot kind",validatePack(en,rot,rotAllow,false)
    .countKind("allowlist-rot"),1);
 /* exact counts gate */
 {auto r=validatePack(en,it,allow,true);
  ck("exact counts fail small",r.ok(),0);
  ck("string count kind",r.countKind("string-count"),1);
  ck("plural count kind",r.countKind("plural-count"),1);}
 ck("defects",defectsNotCopied(),1);
 ck("plan",planOk(1,1,1,1,1,1,1,1,1,1),1);
 ck("plan neg",planOk(1,1,1,1,1,1,1,1,1,0),0);
 /* ABI */
 {int64_t v=0;ck("abi const rc",lp_c586_localepack_constant(0,&v),LP_OK);
  ck("abi const pr",(long long)v,649);
  ck("abi const bad",lp_c586_localepack_constant(99,&v),LP_INVALID_ARGUMENT);
  ck("abi const null",lp_c586_localepack_constant(0,nullptr),LP_INVALID_ARGUMENT);}
 {const char*s=nullptr;ck("abi str rc",lp_c586_localepack_string(1,&s),LP_OK);
  cks("abi str harness",s,"locale_pack_parity_harness");
  ck("abi str bad",lp_c586_localepack_string(9,&s),LP_INVALID_ARGUMENT);}
 for(int k=0;k<4;++k){int32_t o=0;
  ck("abi decision rc",lp_c586_localepack_decision(k,&o),LP_OK);
  ck("abi decision true",o,1);}
 {int32_t o=0;ck("abi decision bad",lp_c586_localepack_decision(9,&o),LP_INVALID_ARGUMENT);
  ck("abi plan rc",lp_c586_localepack_plan(1,1,1,1,1,1,1,1,1,1,&o),LP_OK);
  ck("abi plan true",o,1);
  ck("abi plan neg rc",lp_c586_localepack_plan(1,1,1,1,1,1,1,1,1,0,&o),LP_OK);
  ck("abi plan false",o,0);}
 std::printf("%d checks, %d bad\n",ok,bad);
 return bad?1:0;
}
