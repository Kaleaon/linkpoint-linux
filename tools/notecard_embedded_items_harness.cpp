#include "linkpoint_linux/NotecardEmbeddedItems.h"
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
 using namespace linkpoint::notecardembedded;
 ck("pr",kPr,806);ck("cycle",kCycle,593);
 ck("files",kChangedFiles,7);ck("additions",kAdditions,612);
 ck("deletions",kDeletions,66);ck("asset type",kAssetTypeNotecard,7);
 const std::string block1 =
  "LLEmbeddedItems version 1\n{\ncount 1\n{\next char index 0\n"
  "inv_item\t0\n\t{\n\titem_id\t11111111-2222-3333-4444-555555555555\n"
  "\tname\tPreserved Landmark|\n\t}\n}\n}";
 /* D-C593-1/3 round trip single item */
 auto enc=encode("Original notecard body",block1);
 ck("encode present",enc.has_value(),1);
 auto p=parse(*enc);
 ck("parse ok",(long long)p.status,(long long)Status::Ok);
 cks("body round trip",p.body,"Original notecard body");
 ck("count 1",p.embeddedCount,1);ck("entries 1",p.entryCount,1);
 ck("block verbatim",p.embeddedBlock&&*p.embeddedBlock==block1,1);
 ck("version 2",p.version,2);
 /* edit body, block survives byte-identical */
 auto enc2=encode("Edited body",p.embeddedBlock);
 auto p2=parse(*enc2);
 cks("edited body",p2.body,"Edited body");
 ck("block survives edit",p2.embeddedBlock&&*p2.embeddedBlock==block1,1);
 ck("count survives edit",p2.embeddedCount,1);
 /* absent block -> canonical count 0 */
 auto enc0=encode("plain",std::nullopt);
 auto p0=parse(*enc0);
 ck("count0 count",p0.embeddedCount,0);
 ck("count0 entries",p0.entryCount,0);
 ck("count0 block present",p0.embeddedBlock.has_value(),1);
 cks("count0 block canonical",*p0.embeddedBlock,
     "LLEmbeddedItems version 1\n{\ncount 0\n}");
 /* multiple items, nested braces, inner count/Text length */
 const std::string block2 =
  "LLEmbeddedItems version 1\n{\ncount 2\n"
  "{\next char index 0\ninv_item\t0\n\t{\n\tname\tFirst {brace} item|\n"
  "\tdesc\tcount 99 and Text length 5 inside|\n\t}\n}\n"
  "{\next char index 1\ninv_item\t0\n\t{\n\tname\tSecond } item|\n\t}\n}\n}";
 auto pm=parse(*encode("multi",block2));
 ck("multi ok",(long long)pm.status,(long long)Status::Ok);
 ck("multi count",pm.embeddedCount,2);
 ck("multi entries",pm.entryCount,2);
 ck("multi block verbatim",pm.embeddedBlock&&*pm.embeddedBlock==block2,1);
 cks("multi body",pm.body,"multi");
 /* braces in name/desc are values, not structure (D-C593-2) */
 ck("brace name not structure",pm.entryCount,2);
 /* CRLF headers */
 std::string crlf="Linden text version 2\r\n{\r\n"
  "LLEmbeddedItems version 1\r\n{\r\ncount 0\r\n}\r\n"
  "Text length 5\r\nhello\r\n}\r\n";
 auto pc=parse(crlf);
 ck("crlf ok",(long long)pc.status,(long long)Status::Ok);
 cks("crlf body",pc.body,"hello");
 /* version 1 */
 auto pv1=parse("Linden text version 1\n{\nText length 2\nhi\n}\n");
 ck("v1 ok",(long long)pv1.status,(long long)Status::Ok);
 ck("v1 version",pv1.version,1);cks("v1 body",pv1.body,"hi");
 ck("v1 no block",pv1.embeddedBlock.has_value(),0);
 /* plain UTF-8 fallback, BOM, empty */
 auto pp=parse("just some text\nwith lines");
 ck("plain status",(long long)pp.status,(long long)Status::PlainText);
 cks("plain body",pp.body,"just some text\nwith lines");
 ck("plain no block",pp.embeddedBlock.has_value(),0);
 auto pb=parse("\xEF\xBB\xBFhello");
 cks("bom plain body",pb.body,"hello");
 auto pe=parse("");
 ck("empty status",(long long)pe.status,(long long)Status::Empty);
 cks("empty body",pe.body,"");
 /* body byte length: multibyte + marker lines inside body */
 std::string ubody="caf\xC3\xA9 \xE2\x98\x83\nText length 999\n}\n{";
 auto pu=parse(*encode(ubody,block1));
 cks("utf8 body exact",pu.body,ubody);
 ck("utf8 block kept",pu.embeddedCount,1);
 /* trailing NUL + CRLF body normalisation */
 auto pn=parse(std::string("Linden text version 2\n{\nText length 6\na\r\nb")+std::string(2,'\0')+"\n}\n");
 cks("nul/crlf body",pn.body,"a\nb");
 /* D-C593-4 malformed fails closed */
 auto bad1=parse("Linden text version 2\n{\nLLEmbeddedItems version 1\n"
                 "{\ncount 1\nText length 2\nhi\n}\n");
 ck("unclosed block malformed",(long long)bad1.status,
    (long long)Status::Malformed);
 ck("unclosed block not dropped silently",bad1.ok(),0);
 auto bad2=parse("Linden text version 2\n{\nText length -3\nabc\n}\n");
 ck("negative length malformed",(long long)bad2.status,
    (long long)Status::Malformed);
 auto bad3=parse("Linden text version 2\n{\nText length 9999\nabc\n}\n");
 ck("oversize length malformed",(long long)bad3.status,
    (long long)Status::Malformed);
 auto bad4=parse("Linden text version 2\n{\nText length xyz\nabc\n}\n");
 ck("garbage length malformed",(long long)bad4.status,
    (long long)Status::Malformed);
 cks("malformed body not leaked",bad4.body,"");
 auto bad5=parse("Linden text version 2\n{\ncount 0\n}\n");
 ck("missing text length malformed",(long long)bad5.status,
    (long long)Status::Malformed);
 auto bad6=parse("Linden text version 2\n{\nLLEmbeddedItems version 1\n"
                 "{\ncount -1\n}\nText length 0\n\n}\n");
 ck("negative count malformed",(long long)bad6.status,
    (long long)Status::Malformed);
 auto bad7=parse("Linden text version 2\n{\nLLEmbeddedItems version 1\n"
                 "{\ncount 99999999999999999999\n}\nText length 0\n\n}\n");
 ck("overflow count malformed",(long long)bad7.status,
    (long long)Status::Malformed);
 auto bad8=parse("Linden text version 2\n{\nLLEmbeddedItems version 1\n"
                 "{\ncount 0\ncount 1\n}\nText length 0\n\n}\n");
 ck("duplicate count malformed",(long long)bad8.status,
    (long long)Status::Malformed);
 auto bad9=parse(encode("x",block1).value_or(""));
 ck("baseline still ok",bad9.ok(),1);
 std::string dup="Linden text version 2\n{\n"+block1+"\n"+block1+
                 "\nText length 1\nx\n}\n";
 ck("duplicate block malformed",(long long)parse(dup).status,
    (long long)Status::Malformed);
 auto badu=parse(std::string("Linden text version 2\n{\nText length 2\n")+
                 "\xFF\xFE"+"\n}\n");
 ck("invalid utf8 body malformed",(long long)badu.status,
    (long long)Status::Malformed);
 /* count mismatch: flagged, block preserved verbatim */
 const std::string blockMismatch =
  "LLEmbeddedItems version 1\n{\ncount 3\n{\ninv_item\t0\n\t{\n\t}\n}\n}";
 auto pmm=parse(*encode("mm",blockMismatch));
 ck("mismatch status",(long long)pmm.status,
    (long long)Status::CountMismatch);
 ck("mismatch declared",pmm.embeddedCount,3);
 ck("mismatch entries",pmm.entryCount,1);
 ck("mismatch block verbatim",
    pmm.embeddedBlock&&*pmm.embeddedBlock==blockMismatch,1);
 ck("mismatch still saveable",pmm.ok(),1);
 /* D-C593-3 encode validation */
 ck("valid block",validEmbeddedBlock(block1),1);
 ck("valid mismatch block",validEmbeddedBlock(blockMismatch),1);
 ck("empty block invalid",validEmbeddedBlock(""),0);
 ck("garbage block invalid",validEmbeddedBlock("hello"),0);
 ck("unclosed block invalid",
    validEmbeddedBlock("LLEmbeddedItems version 1\n{\ncount 0\n"),0);
 ck("injection block invalid",
    validEmbeddedBlock(block1+"\nText length 5\npwned"),0);
 ck("encode empty present fails",
    encode("x",std::string("")).has_value(),0);
 ck("encode garbage present fails",
    encode("x",std::string("count 0")).has_value(),0);
 ck("encode invalid utf8 body fails",
    encode(std::string("\xFF"),std::nullopt).has_value(),0);
 /* block without trailing newline gets exactly one */
 auto encN=encode("x",block1);
 ck("encode newline sep",
    encN->find("}\nText length 1\n")!=std::string::npos,1);
 /* ensureLinden */
 auto e1=ensureLinden("plain text");
 ck("ensure wraps plain",e1.has_value()&&isLindenNotecard(*e1),1);
 cks("ensure plain body",parse(*e1).body,"plain text");
 auto e2=ensureLinden(*enc);
 ck("ensure wrapped unchanged",e2&&*e2==*enc,1);
 ck("ensure malformed rejected",
    ensureLinden("Linden text version 2\n{\nText length 9\nx\n}\n")
        .has_value(),0);
 ck("isLinden plain",isLindenNotecard("hello"),0);
 ck("isLinden header",isLindenNotecard(*enc),1);
 ck("extractBodyText",extractBodyText(*enc)=="Original notecard body",1);
 /* D-C593-5 save resolution */
 SaveInput in;
 in.suppliedBlockPresent=true;in.suppliedBlockValid=true;
 ck("save supplied",(long long)resolveSave(in),
    (long long)SaveAction::UploadWithSuppliedBlock);
 in.suppliedBlockValid=false;
 ck("save supplied invalid aborts",(long long)resolveSave(in),
    (long long)SaveAction::AbortFailClosed);
 in=SaveInput{};in.hasAssetId=true;in.load=LoadOutcome::CacheHit;
 in.loadedHasBlock=true;
 ck("save cache hit",(long long)resolveSave(in),
    (long long)SaveAction::UploadWithLoadedBlock);
 in.load=LoadOutcome::ViewerAssetHit;
 ck("save viewerasset hit",(long long)resolveSave(in),
    (long long)SaveAction::UploadWithLoadedBlock);
 in.loadedHasBlock=false;
 ck("save loaded no block count0",(long long)resolveSave(in),
    (long long)SaveAction::UploadCountZero);
 in.load=LoadOutcome::Failed;in.loadedHasBlock=true;
 ck("save load failed aborts",(long long)resolveSave(in),
    (long long)SaveAction::AbortFailClosed);
 in=SaveInput{};in.hasAssetId=false;in.load=LoadOutcome::CacheHit;
 ck("save preserve no asset aborts",(long long)resolveSave(in),
    (long long)SaveAction::AbortFailClosed);
 in=SaveInput{};in.isCreate=true;in.preserveExisting=false;
 in.load=LoadOutcome::Failed;
 ck("save create fetches nothing",(long long)resolveSave(in),
    (long long)SaveAction::UploadCountZero);
 in=SaveInput{};in.hasAssetId=true;in.load=LoadOutcome::ViewerAssetHit;
 in.loadedMalformed=true;in.loadedHasBlock=true;
 ck("save loaded malformed aborts",(long long)resolveSave(in),
    (long long)SaveAction::AbortFailClosed);
 /* cache key grid-scoped */
 auto k1=cacheKey("agni","11111111-2222-3333-4444-555555555555");
 cks("cache key",*k1,
     "notecard_agni_11111111-2222-3333-4444-555555555555");
 ck("cache key grid differs",
    cacheKey("osgrid","11111111-2222-3333-4444-555555555555")!=k1,1);
 ck("cache key slash rejected",cacheKey("a/b","x").has_value(),0);
 ck("cache key dotdot rejected",cacheKey("..","x").has_value(),0);
 ck("cache key empty rejected",cacheKey("","x").has_value(),0);
 /* D-C593-6 editor state */
 EditorState st;st.openCard("item-a",p);
 ck("editor count",st.embeddedCount,1);
 ck("editor notice visible",st.noticeVisible(),1);
 st.openCard("item-b",p0);
 ck("editor reset on new card",st.embeddedCount,0);
 ck("editor notice hidden count0",st.noticeVisible(),0);
 st.reset();ck("editor reset id",st.itemId.empty(),1);
 ck("notice plural one",std::string(noticePluralForm(1))=="one",1);
 ck("notice plural other",std::string(noticePluralForm(2))=="other",1);
 ck("notice object name",
    std::string(kNoticeObjectName)==
        "notecard_editor_embedded_items_notice",1);
 ck("notice string key localised",
    std::string(kNoticeStringKey)==kNoticeObjectName,1);
 /* equality by content */
 ck("parsed equality",parse(*enc)==p,1);
 ck("parsed inequality",parse(*enc0)==p,0);
 /* ABI */
 int64_t v=0;const char*s=nullptr;int32_t d=0;
 ck("abi const pr",lp_c593_notecardembedded_constant(0,&v)==LP_OK&&v==806,1);
 ck("abi const cycle",lp_c593_notecardembedded_constant(1,&v)==LP_OK&&v==593,1);
 ck("abi const files",lp_c593_notecardembedded_constant(2,&v)==LP_OK&&v==7,1);
 ck("abi const bad",lp_c593_notecardembedded_constant(99,&v)!=LP_OK,1);
 ck("abi const null",lp_c593_notecardembedded_constant(0,nullptr)!=LP_OK,1);
 ck("abi string hdr",lp_c593_notecardembedded_string(0,&s)==LP_OK&&
    std::string(s).find("NotecardEmbeddedItems.h")!=std::string::npos,1);
 ck("abi string bad",lp_c593_notecardembedded_string(99,&s)!=LP_OK,1);
 for(int kind=0;kind<4;++kind){
   char nm[32];std::snprintf(nm,sizeof nm,"abi decision %d",kind);
   ck(nm,lp_c593_notecardembedded_decision(kind,&d)==LP_OK&&d==1,1);}
 ck("abi decision bad",lp_c593_notecardembedded_decision(9,&d)!=LP_OK,1);
 ck("abi plan all",lp_c593_notecardembedded_plan(
    1,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==1,1);
 ck("abi plan missing",lp_c593_notecardembedded_plan(
    1,1,1,1,1,1,1,1,1,0,&d)==LP_OK&&d==0,1);
 ck("planOk",planOk(1,1,1,1,1,1,1,1,1,1),1);
 ck("defects not copied",defectsNotCopied(),1);
 std::printf("notecard_embedded_items: %d ok, %d bad\n",ok,bad);
 return bad?1:0;
}
