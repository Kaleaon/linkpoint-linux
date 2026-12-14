#include "linkpoint_linux/ScriptWireIds.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <string>
static int ok=0,bad=0;
static void ck(const char*n,long long got,long long want){
 if(got==want){++ok;std::printf("[ok] %s\n",n);}
 else{++bad;std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}}
int main(){
 using namespace linkpoint::scriptwire;
 ck("pr",800,800); ck("cycle",590,590);
 ck("files",kChangedFiles,6); ck("additions",kAdditions,198);
 ck("deletions",kDeletions,17);
 ck("table size",(long long)kTable.size(),6);
 ck("low prefix",(long long)kLowPrefix,0xFFFF0000LL);
 struct Want{const char*name;int num;long long wire;
   int trusted;int zero;int viewer;int b2;int b3;};
 const Want wants[]={
  {"ScriptAnswerYes",132,0xFFFF0084LL,0,0,1,0x00,0x84},
  {"ScriptQuestion",188,0xFFFF00BCLL,1,0,0,0x00,0xBC},
  {"ScriptControlChange",189,0xFFFF00BDLL,1,0,0,0x00,0xBD},
  {"ForceScriptControlRelease",192,0xFFFF00C0LL,0,0,1,0x00,0xC0},
  {"RevokePermissions",193,0xFFFF00C1LL,0,0,1,0x00,0xC1},
  {"LoadURL",194,0xFFFF00C2LL,1,1,0,0x00,0xC2}};
 for(const auto&w:wants){
  const Entry*e=byName(w.name);
  ck("entry present",e!=nullptr,1);
  if(!e) continue;
  ck("low number",e->lowNumber,w.num);
  ck("wire id",(long long)e->wireId(),w.wire);
  ck("trusted",e->trusted,w.trusted);
  ck("zerocoded",e->zerocoded,w.zero);
  ck("viewer sent",
     e->direction==Direction::ViewerSent,w.viewer);
  auto b=e->headerBytes();
  ck("byte0",b[0],0xFF); ck("byte1",b[1],0xFF);
  ck("byte2",b[2],w.b2); ck("byte3",b[3],w.b3);
  ck("by number roundtrip",byLowNumber(e->lowNumber)==e,1);
  ck("by wire roundtrip",byWireId(e->wireId())==e,1);
  ck("lowWireId",lowWireId(e->lowNumber).has_value()&&
     (long long)*lowWireId(e->lowNumber)==w.wire,1);
 }
 /* D-C590-1/2 old wrong values rejected, no alias */
 ck("answer not 189",byName("ScriptAnswerYes")->lowNumber!=189,1);
 ck("control not 193",
    byName("ScriptControlChange")->lowNumber!=193,1);
 ck("189 is control only",
    byLowNumber(189)==byName("ScriptControlChange"),1);
 ck("193 is revoke only",
    byLowNumber(193)==byName("RevokePermissions"),1);
 ck("132 is answer only",
    byLowNumber(132)==byName("ScriptAnswerYes"),1);
 ck("old rejected",oldValuesRejected(),1);
 ck("distinct",allDistinct(),1);
 ck("sorted",sortedByNumber(),1);
 /* unknown / non-low never resolves */
 ck("unknown name",byName("ScriptAnswerNo")==nullptr,1);
 ck("empty name",byName("")==nullptr,1);
 ck("case sensitive",byName("scriptansweryes")==nullptr,1);
 ck("190 not in table",byLowNumber(190)==nullptr,1);
 ck("191 not in table",byLowNumber(191)==nullptr,1);
 ck("0 not in table",byLowNumber(0)==nullptr,1);
 ck("non-low prefix",byWireId(0x00000084u)==nullptr,1);
 ck("medium prefix",byWireId(0xFF000084u)==nullptr,1);
 ck("low unknown wire",byWireId(0xFFFF00BEu)==nullptr,1);
 ck("lowWireId zero",lowWireId(0).has_value(),0);
 ck("lowWireId too big",lowWireId(0x10000).has_value(),0);
 ck("lowWireId max",lowWireId(0xFFFF).has_value()&&
    *lowWireId(0xFFFF)==0xFFFFFFFFu,1);
 /* only LoadURL zerocoded; trust split 3/3 */
 {int z=0,t=0,v=0;
  for(const auto&e:kTable){z+=e.zerocoded;t+=e.trusted;
   v+=e.direction==Direction::ViewerSent;}
  ck("zerocoded count",z,1); ck("trusted count",t,3);
  ck("viewer-sent count",v,3);}
 /* ABI */
 {int64_t v=0; const char*s=nullptr; int32_t dd=0;
  ck("abi const pr",lp_c590_scriptwire_constant(0,&v)==LP_OK&&v==800,1);
  ck("abi const cycle",lp_c590_scriptwire_constant(1,&v)==LP_OK&&v==590,1);
  ck("abi const answer",lp_c590_scriptwire_constant(2,&v)==LP_OK&&v==132,1);
  ck("abi const control",lp_c590_scriptwire_constant(3,&v)==LP_OK&&v==189,1);
  ck("abi const bad",lp_c590_scriptwire_constant(99,&v)!=LP_OK,1);
  ck("abi const null",lp_c590_scriptwire_constant(0,nullptr)!=LP_OK,1);
  ck("abi string 0",lp_c590_scriptwire_string(0,&s)==LP_OK&&
     std::string(s)=="include/linkpoint_linux/ScriptWireIds.h",1);
  ck("abi string 1",lp_c590_scriptwire_string(1,&s)==LP_OK&&
     std::string(s)=="script_wire_ids_harness",1);
  ck("abi string 3",lp_c590_scriptwire_string(3,&s)==LP_OK&&
     std::string(s)=="ScriptAnswerYes",1);
  ck("abi string bad",lp_c590_scriptwire_string(9,&s)!=LP_OK,1);
  for(int k=0;k<4;++k)
   ck("abi decision",lp_c590_scriptwire_decision(k,&dd)==LP_OK&&dd==1,1);
  ck("abi decision bad",lp_c590_scriptwire_decision(9,&dd)!=LP_OK,1);
  ck("abi plan all",lp_c590_scriptwire_plan(1,1,1,1,1,1,1,1,1,1,&dd)==LP_OK&&dd==1,1);
  ck("abi plan one off",lp_c590_scriptwire_plan(1,1,1,1,1,1,1,1,1,0,&dd)==LP_OK&&dd==0,1);}
 ck("defects",defectsNotCopied(),1);
 std::printf("%d [ok] %d fail\n",ok,bad);
 return bad?1:0;
}
