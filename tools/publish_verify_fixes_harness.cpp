#include "linkpoint_linux/PublishVerifyFixes.h"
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
 using namespace linkpoint::publishverify;
 ck("files",kAndroidFiles,24);
 ck("additions",kAndroidAdditions,75);
 ck("deletions",kAndroidDeletions,60);
 ck("locale catalogs",kLocaleCatalogs,11);
 ck("chip h spacing",kChipHSpacingPx,6);
 ck("chip v spacing",kChipVSpacingPx,4);
 ck("header v spacing",kHeaderVSpacingPx,4);
 ck("header h padding",kHeaderHPaddingPx,16);
 ck("header v padding",kHeaderVPaddingPx,4);
 cks("removed key",kRemovedKey,
     "inventory_library_read_only_badge");
 cks("object name",kObjectName,"publish_verify_status");
 /* D1 census header */
 CensusHeader wide; wide.titleWidthPx=200;
 wide.chipsWidthPx=300; wide.availableWidthPx=900;
 auto pw=censusPlan(wide);
 ck("wide not stacked",pw.stacked,0);
 ck("wide chips visible",pw.chipsVisible,1);
 ck("wide no hscroll",pw.horizontalScroll,0);
 ck("wide wraps",pw.wraps,1);
 ck("focus title first",pw.focusOrderTitle,0);
 ck("focus chips second",pw.focusOrderChips,1);
 CensusHeader narrow=wide; narrow.availableWidthPx=320;
 auto pn=censusPlan(narrow);
 ck("narrow stacked",pn.stacked,1);
 ck("narrow no hscroll",pn.horizontalScroll,0);
 ck("narrow wraps",pn.wraps,1);
 ck("narrow focus order kept",
    pn.focusOrderTitle<pn.focusOrderChips,1);
 CensusHeader obj=wide; obj.objectMode=true;
 ck("object mode hides chips",censusPlan(obj).chipsVisible,0);
 CensusHeader exact=wide;
 exact.availableWidthPx=200+6+300+32;
 ck("exact fit not stacked",censusPlan(exact).stacked,0);
 exact.availableWidthPx-=1;
 ck("one px under stacks",censusPlan(exact).stacked,1);
 /* chip rows */
 ck("rows empty",chipRows({},300),0);
 ck("rows zero width",chipRows({50},0),0);
 ck("rows one",chipRows({50,60,70},300),1);
 ck("rows two",chipRows({120,120,120},300),2);
 ck("rows three",chipRows({120,120,120},130),3);
 ck("rows oversize chip own row",chipRows({400,50},300),2);
 ck("rows spacing counted",chipRows({147,147},300),1);
 ck("rows spacing overflow",chipRows({148,148},300),2);
 /* D2 toggle chip: checked derived from active */
 ToggleChip on; on.active=true; on.actionLabel="Beacon";
 on.entityName="Harbor";
 ck("on checked",chipChecked(on),1);
 ck("on consistent",chipConsistent(on),1);
 cks("accessible name",chipAccessibleName(on),
     "Beacon: Harbor");
 auto off=chipToggled(on);
 ck("toggled inactive",off.active,0);
 ck("toggled unchecked",chipChecked(off),0);
 ck("toggled consistent",chipConsistent(off),1);
 ck("double toggle restores",chipToggled(off).active,1);
 ToggleChip bare; bare.actionLabel="Beacon";
 cks("bare name",chipAccessibleName(bare),"Beacon");
 ToggleChip nolabel; nolabel.active=true;
 ck("no label inconsistent",chipConsistent(nolabel),0);
 for(int i=0;i<2;++i){
   ToggleChip c; c.active=(i!=0); c.actionLabel="Beacon";
   ck("checked equals active",chipChecked(c),c.active?1:0);
 }
 /* D3 textbox byte limit */
 auto valid=textBox("hello",10,"too long");
 ck("valid bytes",valid.bytes,5);
 ck("valid not over",valid.overLimit,0);
 ck("valid no error",valid.isError,0);
 ck("valid no message",valid.errorMessage.empty(),1);
 ck("valid no error line",valid.errorLineCount,0);
 ck("valid consistent",textBoxConsistent(valid),1);
 auto atLimit=textBox("0123456789",10,"too long");
 ck("at limit not over",atLimit.overLimit,0);
 auto over=textBox("0123456789x",10,"Reply too long");
 ck("over bytes",over.bytes,11);
 ck("over flagged",over.overLimit,1);
 ck("over isError",over.isError,1);
 cks("over message single source",over.errorMessage,
     "Reply too long");
 ck("over one error line",over.errorLineCount,1);
 ck("over semantics",over.errorSemantics,1);
 ck("over no focus steal",over.stealsFocus,0);
 ck("over consistent",textBoxConsistent(over),1);
 /* UTF-8 bytes, not characters: e-acute = 2 bytes */
 std::string e="\xC3\xA9\xC3\xA9\xC3\xA9";
 ck("utf8 bytes counted",utf8Bytes(e),6);
 ck("utf8 over by bytes",textBox(e,5,"x").overLimit,1);
 ck("utf8 within bytes",textBox(e,6,"x").overLimit,0);
 auto noMsg=textBox("0123456789x",10,"");
 ck("blank message inconsistent",
    textBoxConsistent(noMsg),0);
 ck("zero max no limit",textBox("abc",0,"x").overLimit,0);
 ck("empty valid",textBox("",10,"x").overLimit,0);
 /* D4 catalog key removal */
 CatalogKey dead{kRemovedKey,false,11};
 ck("dead key removal allowed",removalAllowed(dead,11),1);
 CatalogKey live{"live_key",true,11};
 ck("live key never removed",removalAllowed(live,11),0);
 CatalogKey partial{kRemovedKey,false,10};
 ck("partial presence blocked",removalAllowed(partial,11),0);
 ck("zero catalogs blocked",removalAllowed(dead,0),0);
 CatalogKey gone{kRemovedKey,false,0};
 ck("removal complete",removalComplete(gone),1);
 ck("removal incomplete",removalComplete(dead),0);
 /* D5 event-driven awaiting */
 auto ap=awaitPlan();
 ck("event driven",ap.eventDriven,1);
 ck("no wall clock polling",ap.wallClockPolling,0);
 ck("thread safe fake",ap.threadSafeFake,1);
 ck("timeout bound only",ap.timeoutBoundOnly,1);
 ck("await consistent",awaitConsistent(ap),1);
 AwaitPlan poll=ap; poll.wallClockPolling=true;
 ck("polling rejected",awaitConsistent(poll),0);
 /* D6 derived counts */
 ck("derived count ok",countDerived(11,11,false),1);
 ck("copied literal rejected",countDerived(11,11,true),0);
 ck("stale count rejected",countDerived(11,10,false),0);
 ck("defects not copied",defectsNotCopied(),1);
 ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1),1);
 ck("plan rejects gap",planOk(1,1,1,1,1,1,1,1,1,0),0);
 /* ABI */
 int64_t vv=0;const char*str=nullptr;int32_t o=0;
 ck("abi const files",
    lp_c600_publishverify_constant(0,&vv)==LP_OK&&vv==24,1);
 ck("abi const cycle",
    lp_c600_publishverify_constant(1,&vv)==LP_OK&&vv==600,1);
 ck("abi const bad",
    lp_c600_publishverify_constant(99,&vv)!=LP_OK,1);
 ck("abi const null",
    lp_c600_publishverify_constant(0,nullptr)!=LP_OK,1);
 ck("abi string",
    lp_c600_publishverify_string(1,&str)==LP_OK&&
    std::string(str)=="publish_verify_fixes_harness",1);
 ck("abi string bad",
    lp_c600_publishverify_string(9,&str)!=LP_OK,1);
 for(int k=0;k<4;++k)
  ck("abi decision",
     lp_c600_publishverify_decision(k,&o)==LP_OK&&o==1,1);
 ck("abi decision bad",
    lp_c600_publishverify_decision(9,&o)!=LP_OK,1);
 ck("abi plan",
    lp_c600_publishverify_plan(1,1,1,1,1,1,1,1,1,1,&o)==LP_OK&&o==1,1);
 ck("abi plan null",
    lp_c600_publishverify_plan(1,1,1,1,1,1,1,1,1,1,nullptr)!=LP_OK,1);
 std::printf("%d/%d publish_verify_fixes checks passed\n",
             ok,ok+bad);
 return bad?1:0;
}
