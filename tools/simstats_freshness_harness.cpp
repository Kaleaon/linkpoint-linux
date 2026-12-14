#include "linkpoint_linux/SimStatsFreshness.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <string>
#include <vector>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
  if(got==want){++ok;std::printf("[ok] %s\n",n);}
  else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
static void cks(const char*n,const std::string&got,const std::string&want){
  ck(n,got==want?1:0,1);}
static bool has(const std::string&s,const std::string&sub){
  return s.find(sub)!=std::string::npos;}
int main(){
  using namespace linkpoint::simfresh;
  ck("cycle",kCycle,578);ck("design",kDesign,645);
  ck("ledger row",kLedgerRow,697);ck("decisions",kDecisions,8);
  ck("live max age",kLiveMaxAgeMs,2500);
  ck("linux min px",kLinuxMinPx,36);
  ck("state max width",kStateMaxWidth,520);
  /* D1 four distinct */
  ck("four distinct",fourDistinct(),1);
  cks("icon loading",blockIcon(Block::Loading),"hourglass-empty");
  cks("icon empty",blockIcon(Block::Empty),"inbox");
  cks("icon error",blockIcon(Block::Error),"error-outline");
  cks("icon stale",blockIcon(Block::Stale),"history");
  ck("accent stale muted",(long long)blockAccent(Block::Stale),
     (long long)Accent::Muted);
  ck("accent error",(long long)blockAccent(Block::Error),
     (long long)Accent::Error);
  ck("accent loading primary",
     (long long)blockAccent(Block::Loading),(long long)Accent::Primary);
  ck("accent empty primary",
     (long long)blockAccent(Block::Empty),(long long)Accent::Primary);
  ck("assertive error only",blockAssertive(Block::Error),1);
  ck("stale polite",blockAssertive(Block::Stale),0);
  ck("loading polite",blockAssertive(Block::Loading),0);
  ck("empty polite",blockAssertive(Block::Empty),0);
  cks("key stale",blockMessageKey(Block::Stale),
      "state_stale_last_known");
  cks("key loading",blockMessageKey(Block::Loading),"state_loading");
  cks("key empty",blockMessageKey(Block::Empty),"state_empty");
  cks("key error",blockMessageKey(Block::Error),"state_error");
  cks("obj stale",blockObjectName(Block::Stale),"simstats_stale");
  cks("obj live",blockObjectName(Block::Loaded),"simstats_live");
  ck("resolve stale retained",
     (long long)resolveBlock(true,true,false,Fresh::Stale),
     (long long)Block::Stale);
  ck("resolve stale after failure",
     (long long)resolveBlock(true,false,true,Fresh::Stale),
     (long long)Block::Stale);
  ck("resolve live",(long long)resolveBlock(true,false,false,Fresh::Live),
     (long long)Block::Loaded);
  ck("resolve loading first fetch",
     (long long)resolveBlock(false,true,false,Fresh::NoSample),
     (long long)Block::Loading);
  ck("resolve empty no sample",
     (long long)resolveBlock(false,false,false,Fresh::NoSample),
     (long long)Block::Empty);
  ck("resolve error no sample",
     (long long)resolveBlock(false,false,true,Fresh::NoSample),
     (long long)Block::Error);
  ck("stale no spinner",staleShowsSpinner(Block::Stale),0);
  ck("loading spinner",staleShowsSpinner(Block::Loading),1);
  /* D2 classification */
  ck("classify nosample",(long long)classify(0,10000),
     (long long)Fresh::NoSample);
  ck("classify negative",(long long)classify(-5,10000),
     (long long)Fresh::NoSample);
  ck("classify live 0",(long long)classify(10000,10000),
     (long long)Fresh::Live);
  ck("classify live edge",(long long)classify(10000,12500),
     (long long)Fresh::Live);
  ck("classify stale past edge",(long long)classify(10000,12501),
     (long long)Fresh::Stale);
  ck("classify future stale",(long long)classify(20000,10000),
     (long long)Fresh::Stale);
  ck("age known",ageKnown(10000,12000),1);
  ck("age unknown future",ageKnown(20000,10000),0);
  ck("age ms",ageMs(10000,12000),2000);
  ck("age ms unknown",ageMs(0,12000),-1);
  ck("clear region",clearOnRegionChange(),1);
  ck("clear disconnect",clearOnDisconnect(),1);
  /* D3 age text */
  cks("age 2s",ageText(10000,12000),"updated 2s ago");
  cks("age 0s",ageText(10000,10999),"updated 0s ago");
  cks("age 59s",ageText(10000,69999),"updated 59s ago");
  cks("age 1m",ageText(10000,70000),"updated 1m ago");
  cks("age 59m",ageText(0+1000,1000+3599000),"updated 59m ago");
  cks("age 1h",ageText(1000,1000+3600000),"updated 1h ago");
  cks("age 2d",ageText(1000,1000+172800000),"updated 2d ago");
  cks("age unknown",ageText(20000,10000),"age unknown");
  cks("age nosample",ageText(0,10000),"age unknown");
  ck("figures need age",figuresNeedAge(),1);
  /* D4 source */
  cks("source region",sourceLabel("Bay City",""),
      "source: SimStats from Bay City");
  cks("source grid",sourceLabel("Bay City","Agni"),
      "source: SimStats from Bay City (Agni)");
  cks("source unknown",sourceLabel("","Agni"),"source: unknown");
  cks("source blank",sourceLabel("  ",""),"source: unknown");
  ck("source always named",sourceAlwaysNamed(),1);
  ck("mismatch dropped",regionMismatchDropped(1,2,1,3),1);
  ck("match kept",regionMismatchDropped(1,2,1,2),0);
  /* D5 stale presentation + date */
  cks("date ok",lastUpdateDate(2026,12,14,9,52,43),
      "2026-12-14 09:52:43");
  cks("date leap ok",lastUpdateDate(2024,2,29,0,0,0),
      "2024-02-29 00:00:00");
  cks("date leap bad",lastUpdateDate(2026,2,29,0,0,0),"");
  cks("date month bad",lastUpdateDate(2026,13,1,0,0,0),"");
  cks("date day bad",lastUpdateDate(2026,4,31,0,0,0),"");
  cks("date hour bad",lastUpdateDate(2026,1,1,24,0,0),"");
  cks("date sec bad",lastUpdateDate(2026,1,1,0,0,60),"");
  ck("civil ok",civilDateOk(2026,12,31,23,59,59),1);
  ck("civil pre-epoch",civilDateOk(1969,12,31,23,59,59),0);
  ck("leap 2000",leapYear(2000),1);
  ck("leap 1900",leapYear(1900),0);
  ck("header stale has STALE",has(headerWord(Fresh::Stale),"STALE"),1);
  ck("header stale no LIVE",has(headerWord(Fresh::Stale),"LIVE"),0);
  ck("header live has LIVE",has(headerWord(Fresh::Live),"LIVE"),1);
  ck("stale history label",staleLabelledHistory(Fresh::Stale),1);
  ck("live not history",staleLabelledHistory(Fresh::Live),0);
  ck("stale accent muted healthy",
     (long long)figureAccent(Fresh::Stale,true),(long long)Accent::Muted);
  ck("stale accent muted unhealthy",
     (long long)figureAccent(Fresh::Stale,false),(long long)Accent::Muted);
  ck("nosample accent muted",
     (long long)figureAccent(Fresh::NoSample,true),(long long)Accent::Muted);
  ck("ok colour stale banned",okColourAllowed(Fresh::Stale,true),0);
  ck("live colour stale banned",liveColourAllowed(Fresh::Stale),0);
  ck("threshold colouring stale off",thresholdColouring(Fresh::Stale),0);
  /* D6 live presentation */
  ck("live healthy ok",(long long)figureAccent(Fresh::Live,true),
     (long long)Accent::Ok);
  ck("live unhealthy warn",(long long)figureAccent(Fresh::Live,false),
     (long long)Accent::Warn);
  ck("ok colour live healthy",okColourAllowed(Fresh::Live,true),1);
  ck("ok colour live unhealthy",okColourAllowed(Fresh::Live,false),0);
  ck("live colour live",liveColourAllowed(Fresh::Live),1);
  ck("threshold colouring live",thresholdColouring(Fresh::Live),1);
  /* D7 freshness line + snapshot */
  {std::string l=freshnessLine(Fresh::Live,10000,12000,"Bay City","Agni","");
   ck("live line age",has(l,"updated 2s ago"),1);
   ck("live line source",has(l,"SimStats from Bay City (Agni)"),1);}
  {std::string l=freshnessLine(Fresh::Stale,10000,999999,"Bay City","",
      "2026-12-14 09:52:43");
   ck("stale line history",has(l,"last-known figures"),1);
   ck("stale line date",has(l,"last updated 2026-12-14 09:52:43"),1);
   ck("stale line source",has(l,"SimStats from Bay City"),1);}
  {std::string l=freshnessLine(Fresh::Stale,10000,70000,"Bay City","","");
   ck("stale line age fallback",has(l,"updated 1m ago"),1);}
  {std::string l=freshnessLine(Fresh::NoSample,0,10000,"Bay City","","");
   ck("nosample line",has(l,"no sample yet"),1);
   ck("nosample source",has(l,"source:"),1);}
  {std::string s=snapshotSuffix(Fresh::Stale,10000,999999,"Bay City","",
      "2026-12-14 09:52:43");
   ck("snapshot stale word",has(s,"STALE"),1);
   ck("snapshot stale date",has(s,"2026-12-14"),1);
   ck("snapshot no LIVE",has(s,"LIVE"),0);}
  {std::string s=snapshotSuffix(Fresh::Live,10000,12000,"Bay City","","");
   ck("snapshot live word",has(s,"LIVE"),1);
   ck("snapshot live age",has(s,"updated 2s ago"),1);}
  /* D8 announce + registries */
  ck("announce live->stale",announceTransition(Fresh::Live,Fresh::Stale),1);
  ck("announce stale->live",announceTransition(Fresh::Stale,Fresh::Live),1);
  ck("announce live->live quiet",announceTransition(Fresh::Live,Fresh::Live),0);
  ck("announce stale->stale quiet",
     announceTransition(Fresh::Stale,Fresh::Stale),0);
  ck("announce nosample->live quiet",
     announceTransition(Fresh::NoSample,Fresh::Live),0);
  {auto n=objectNames();ck("objectNames",(long long)n.size(),12);
   bool dup=false;
   for(size_t i=0;i<n.size();i++)for(size_t j=i+1;j<n.size();j++)
     if(std::string(n[i])==n[j])dup=true;
   ck("objectNames unique",dup?1:0,0);}
  {auto k=stringKeys();ck("stringKeys",(long long)k.size(),10);
   bool dup=false;
   for(size_t i=0;i<k.size();i++)for(size_t j=i+1;j<k.size();j++)
     if(std::string(k[i])==k[j])dup=true;
   ck("stringKeys unique",dup?1:0,0);}
  ck("defects not copied",defectsNotCopied(),1);
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1),1);
  ck("plan bad",planOk(1,1,1,1,1,1,1,1,1,0),0);
  /* ABI */
  {int64_t v=0;ck("abi const rc",
     lp_c578_freshness_constant(0,&v)==LP_OK?1:0,1);
   ck("abi const cycle",v,578);
   const char*s=nullptr;
   ck("abi string rc",lp_c578_freshness_string(3,&s)==LP_OK?1:0,1);
   cks("abi string",s?s:"","state_stale_last_known");
   int32_t d=0;
   for(int k=0;k<4;k++){
     ck("abi decision rc",lp_c578_freshness_decision(k,&d)==LP_OK?1:0,1);
     ck("abi decision ok",d,1);}
   ck("abi decision bad",
     lp_c578_freshness_decision(9,&d)==LP_OK?1:0,0);
   int32_t p=0;
   ck("abi plan rc",
     lp_c578_freshness_plan(1,1,1,1,1,1,1,1,1,1,&p)==LP_OK?1:0,1);
   ck("abi plan ok",p,1);}
  std::printf("simstats_freshness: %d ok, %d bad\n",ok,bad);
  return bad?1:0;
}
