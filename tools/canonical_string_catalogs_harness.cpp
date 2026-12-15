#include "linkpoint_linux/CanonicalStringCatalogs.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <string>
#include <vector>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
 if(got==want){++ok;std::printf("[ok] %s\n",n);}
 else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,
    const std::string&want){ck(n,got==want?1:0,1);}
int main(){
 using namespace linkpoint::canonicalcatalogs;
 ck("pr",kPr,773);ck("cycle",kCycle,599);
 ck("files",kChangedFiles,115);ck("additions",kAdditions,38776);
 ck("deletions",kDeletions,37012);ck("decisions",kDecisions,8);
 ck("surfaces",kSurfaces,4);ck("origin catalogs",kOriginCatalogs,66);
 ck("origin locales",kOriginLocales,11);
 ck("linux catalogs",kLinuxCatalogs,3);
 ck("linux messages",kLinuxMessagesEach,346);
 /* D1 canonical order: origin test vectors translated */
 std::vector<Entry> v={{"","z_last"},{"","m_items",Kind::Plurals},
   {"","a_brand"},{"","b_raw"}};
 ck("unsorted detected",isCanonicallyOrdered(v),0);
 ck("inversions 2",(long long)inversions(v).size(),2);
 auto s=canonicalOrder(v);
 cks("sorted 0",s[0].key,"a_brand");cks("sorted 1",s[1].key,"b_raw");
 cks("sorted 2",s[2].key,"m_items");cks("sorted 3",s[3].key,"z_last");
 ck("sorted plurals kind",s[2].kind==Kind::Plurals,1);
 ck("sorted is canonical",isCanonicallyOrdered(s),1);
 ck("fix idempotent",fixIdempotent(v),1);
 ck("empty canonical",isCanonicallyOrdered({}),1);
 ck("single canonical",isCanonicallyOrdered({{"","a"}}),1);
 /* byte order: uppercase < '_' < lowercase, prefix first */
 ck("byte A<_",byteCompare("A","_")<0,1);
 ck("byte _<a",byteCompare("_","a")<0,1);
 ck("byte prefix",byteCompare("ab","abc")<0,1);
 ck("byte equal",byteCompare("abc","abc"),0);
 ck("byte utf8",byteCompare("\xC3\xA9","z")>0,1);
 /* context primary, then key, then kind plurals-first */
 std::vector<Entry> ctx={{"world","a"},{"shell","z"},
   {"world","a",Kind::Plurals}};
 auto cs=canonicalOrder(ctx);
 cks("ctx first context",cs[0].context,"shell");
 ck("ctx plurals before string",cs[1].kind==Kind::Plurals,1);
 ck("ctx string last",cs[2].kind==Kind::String,1);
 /* stability: equal entries keep input order (translatable
  * flag distinguishes them here) */
 std::vector<Entry> stab={{"","a",Kind::String,false},
   {"","b"},{"","a",Kind::String,true}};
 auto ss=canonicalOrder(stab);
 ck("stable first a kept",ss[0].translatable,0);
 ck("stable second a kept",ss[1].translatable,1);
 /* D2 discovery */
 const char* good[]={"linkpoint_en.ts","linkpoint_fr.ts",
   "linkpoint_ja.ts","linkpoint_ar.ts","linkpoint_pt_BR.ts",
   "linkpoint_zh_CN.ts","linkpoint_zh_Hans_CN.ts",
   "linkpoint_es_419.ts","linkpoint_fil.ts"};
 for(auto g:good) ck("catalog name ok",isCatalogFilename(g),1);
 const char* badn[]={"linkpoint_night.ts","linkpoint_v21.ts",
   "linkpoint_en.ts.bak","linkpoint_en.qm","linkpoint_.ts",
   "linkpoint_EN.ts","linkpoint_e.ts","linkpoint_english.ts",
   ".linkpoint_en.ts","strings_en.ts","linkpoint_en.ts~",
   "linkpoint_en_US_POSIX.ts"};
 for(auto b:badn) ck("catalog name rejected",isCatalogFilename(b),0);
 auto disc=discover({"linkpoint_ja.ts","README.md",
   "linkpoint_en.ts","linkpoint_fr.ts","linkpoint_en.ts",
   "linkpoint_night.ts"});
 ck("discover count",(long long)disc.size(),3);
 cks("discover order 0",disc[0],"linkpoint_en.ts");
 cks("discover order 1",disc[1],"linkpoint_fr.ts");
 cks("discover order 2",disc[2],"linkpoint_ja.ts");
 /* newly added catalog discovered, no code change */
 ck("discover new locale",
    (long long)discover({"linkpoint_ko.ts"}).size(),1);
 ck("locale tag en",isLocaleTag("en"),1);
 ck("locale tag pt_BR",isLocaleTag("pt_BR"),1);
 ck("locale tag night rejected",isLocaleTag("night"),0);
 /* D3 completeness */
 std::vector<Entry> base={{"","a"},{"","b"},{"","brand",
   Kind::String,false},{"world","world_planet_leave"}};
 std::vector<Entry> it={{"","a"},{"","b"}};
 auto miss=missingKeys(base,it);
 ck("missing count",(long long)miss.size(),1);
 cks("missing is planet leave",miss[0],"world_planet_leave");
 ck("translatable false exempt",
    (long long)missingKeys(base,{{"","a"},{"","b"},
      {"world","world_planet_leave"}}).size(),0);
 ck("extra keys reported",
    (long long)extraKeys(base,{{"","a"},{"","zz"}}).size(),1);
 ck("complete locale no missing",
    (long long)missingKeys(base,base).size(),0);
 /* D4 preservation incl comments */
 ck("blocks preserved reorder",
    blocksPreserved({"<!-- hdr -->","<s a/>","<s b/>"},
                    {"<s b/>","<!-- hdr -->","<s a/>"}),1);
 ck("comment deletion detected",
    blocksPreserved({"<!-- hdr -->","<s a/>"},{"<s a/>"}),0);
 ck("text change detected",
    blocksPreserved({"<s a>x</s>"},{"<s a>y</s>"}),0);
 /* D5 duplicates */
 ck("duplicate detected",
    (long long)duplicateKeys({{"","a"},{"","b"},{"","a"}}).size(),1);
 ck("string+plurals not duplicate",
    (long long)duplicateKeys({{"","m"},{"","m",Kind::Plurals}}).size(),0);
 ck("no duplicates clean",
    (long long)duplicateKeys(s).size(),0);
 /* D6 check/fix agreement + all-or-nothing */
 CatalogState good2,unsorted,fmt,badc;
 unsorted.ordered=false; fmt.canonicalFormat=false;
 badc.hasDuplicates=true;
 ck("good check passes",checkPasses(good2),1);
 ck("good needs no fix",needsFix(good2),0);
 ck("unsorted check fails",checkPasses(unsorted),0);
 ck("fmt-only check fails (agreement)",checkPasses(fmt),0);
 ck("fmt-only needs fix",needsFix(fmt),1);
 ck("duplicate invalid",catalogValid(badc),0);
 auto p1=planRun({good2,good2},false);
 ck("check clean exit 0",p1.exitCode,0);
 ck("check writes nothing",p1.writeAny,0);
 auto p2=planRun({good2,unsorted},false);
 ck("check dirty exit 1",p2.exitCode,1);
 ck("check dirty toFix 1",p2.toFix,1);
 auto p3=planRun({good2,unsorted,fmt},true);
 ck("fix exit 0",p3.exitCode,0);
 ck("fix toFix 2",p3.toFix,2);
 ck("fix writes",p3.writeAny,1);
 auto p4=planRun({unsorted,badc},true);
 ck("invalid blocks fix exit 1",p4.exitCode,1);
 ck("invalid blocks all writes",p4.writeAny,0);
 auto p5=planRun({},false);
 ck("no catalogs exit 1",p5.exitCode,1);
 auto p6=planRun({good2},true);
 ck("fix clean writes nothing",p6.writeAny,0);
 ck("fix clean exit 0",p6.exitCode,0);
 CatalogState malformed; malformed.wellFormed=false;
 ck("malformed invalid",catalogValid(malformed),0);
 CatalogState noname; noname.hasMissingName=true;
 ck("missing name invalid",catalogValid(noname),0);
 /* D7 guardrail wiring */
 ck("check in precommit",kCheckInPreCommit,1);
 ck("check in ci",kCheckInCiGuardrails,1);
 ck("fix never in hook",kFixInHook,0);
 ck("missing tool fails",kMissingToolFailsGuardrail,1);
 ck("fix command named",
    std::string(kFixCommand).find("--fix")!=std::string::npos,1);
 /* D8 Qt parameters */
 cks("status key",kStatusKey,"settings.language.catalog_status");
 cks("atspi name",kAtSpiName,"catalog_sort_status");
 cks("catalog dir",kCatalogDir,"i18n");
 ck("u66 pending",kQtWiringPendingU66,1);
 ck("defects not copied",defectsNotCopied(),1);
 ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1),1);
 ck("plan rejects gap",planOk(1,1,1,1,1,1,1,1,1,0),0);
 int64_t vv=0;const char*str=nullptr;int32_t o=0;
 ck("abi const pr",lp_c599_canonicalcatalogs_constant(0,&vv)==LP_OK&&vv==773,1);
 ck("abi const cycle",lp_c599_canonicalcatalogs_constant(1,&vv)==LP_OK&&vv==599,1);
 ck("abi const bad",lp_c599_canonicalcatalogs_constant(99,&vv)!=LP_OK,1);
 ck("abi const null",lp_c599_canonicalcatalogs_constant(0,nullptr)!=LP_OK,1);
 ck("abi string",lp_c599_canonicalcatalogs_string(1,&str)==LP_OK&&
    std::string(str)=="canonical_string_catalogs_harness",1);
 for(int k=0;k<4;++k)
  ck("abi decision",lp_c599_canonicalcatalogs_decision(k,&o)==LP_OK&&o==1,1);
 ck("abi decision bad",lp_c599_canonicalcatalogs_decision(9,&o)!=LP_OK,1);
 ck("abi plan",lp_c599_canonicalcatalogs_plan(1,1,1,1,1,1,1,1,1,1,&o)==LP_OK&&o==1,1);
 std::printf("%d/%d canonical_string_catalogs checks passed\n",ok,ok+bad);
 return bad?1:0;
}
