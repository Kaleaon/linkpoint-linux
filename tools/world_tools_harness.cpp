/* Mirror cycle 607 harness: WorldTools. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_linux/WorldTools.h"
#include "linkpoint_base.h"
using namespace linkpoint::worldtools;
static int ok=0, fail=0;
static void ck(const char* n,long long got,long long want){ if(got==want){ok++;std::printf("  [ok] %s\n",n);} else {fail++;std::printf("  [FAIL] %s got=%lld want=%lld\n",n,got,want);} }
int main(){
  ck("cycle", kCycle, 607);
  ck("origin files", kOriginFiles, 19);
  ck("origin +3107", kOriginAdditions, 3107);
  ck("origin -124", kOriginDeletions, 124);
  ck("origin sha len", (long long)std::string(kOriginSha).size(), 40);
  ck("head sha len", (long long)std::string(kHeadSha).size(), 40);
  ck("base sha len", (long long)std::string(kBaseSha).size(), 40);
  ck("cap count const", kCapabilityCount, 12);
  ck("mute max name", kMuteMaxNameLength, 160);
  Capabilities none; ck("none caps", capabilityCount(none), 0);
  ck("all caps", capabilityCount(allLive()), 12);
  ck("unpack none", supportsSlice1Unpack(none), 0);
  ck("unpack all", supportsSlice1Unpack(allLive()), 1);
  { Capabilities c; c.taskInventory=true;
    ck("unpack task only", supportsSlice1Unpack(c), 0);
    c.deleteObject=true;
    ck("unpack both", supportsSlice1Unpack(c), 1); }
  ck("slice2 none", supportsSlice2AnyParcelMutation(none), 0);
  { Capabilities c; c.returnParcelObjects=true;
    ck("slice2 return", supportsSlice2AnyParcelMutation(c), 1); }
  { Capabilities c; c.updateParcelAccessList=true;
    ck("slice2 access", supportsSlice2AnyParcelMutation(c), 1); }
  { Capabilities c; c.updateParcelProperties=true;
    ck("slice2 props", supportsSlice2AnyParcelMutation(c), 1); }
  { Capabilities c; c.muteListSync=true;
    ck("slice2 mute no", supportsSlice2AnyParcelMutation(c), 0); }
  ck("probe absent", verbEnabled(ProbeHit::Absent), 0);
  ck("probe property only refused", verbEnabled(ProbeHit::PropertyOnly), 0);
  ck("probe exact verb", verbEnabled(ProbeHit::ExactVerb), 1);
  ck("derender no store", derenderEnabled(false), 0);
  ck("derender store", derenderEnabled(true), 1);
  ck("probe gen match", probeAccepted(3,3), 1);
  ck("probe gen stale", probeAccepted(2,3), 0);
  ck("probe gen zero", probeAccepted(0,0), 0);
  ck("destructive cap+confirm", destructiveAllowed(true,true), 1);
  ck("destructive no confirm", destructiveAllowed(true,false), 0);
  ck("destructive no cap", destructiveAllowed(false,true), 0);
  ck("unpack confirm 0 kept", (long long)unpackOutcome(0), 0);
  ck("unpack confirm 1 deleted", (long long)unpackOutcome(1), 1);
  ck("unpack confirm 42 deleted", (long long)unpackOutcome(42), 1);
  for(int t=-1;t<=5;t++)
    ck("isForSale range", isForSale(t), (t>=1&&t<=3)?1:0);
  ck("label original", std::string(saleTypeLabel(1))=="Original", 1);
  ck("label copy", std::string(saleTypeLabel(2))=="Copy", 1);
  ck("label contents", std::string(saleTypeLabel(3))=="Contents", 1);
  ck("label invalid", std::string(saleTypeLabel(4))=="Not for Sale", 1);
  AreaEntry obj; obj.localId=12345; obj.fullId="AAAA-BBBB";
  obj.name="Wooden Chair"; obj.creatorName="Ada Maker";
  obj.ownerName="Bob Owner"; obj.saleType=2;
  AreaEntry av; av.localId=99; av.name="Zoe"; av.isAvatar=true;
  AreaEntry an; an.localId=7; an.name="Dragon";
  an.isAnimeshRoot=true;
  ck("area all empty q", areaMatches("",AreaKind::All,false,obj), 1);
  ck("area objects obj", areaMatches("",AreaKind::Objects,false,obj), 1);
  ck("area objects av no", areaMatches("",AreaKind::Objects,false,av), 0);
  ck("area avatars av", areaMatches("",AreaKind::Avatars,false,av), 1);
  ck("area avatars obj no", areaMatches("",AreaKind::Avatars,false,obj), 0);
  ck("area animesh an", areaMatches("",AreaKind::Animesh,false,an), 1);
  ck("area animesh obj no", areaMatches("",AreaKind::Animesh,false,obj), 0);
  ck("area forsale obj", areaMatches("",AreaKind::All,true,obj), 1);
  ck("area forsale av no", areaMatches("",AreaKind::All,true,av), 0);
  ck("area q name", areaMatches("chair",AreaKind::All,false,obj), 1);
  ck("area q name case", areaMatches("CHAIR",AreaKind::All,false,obj), 1);
  ck("area q creator", areaMatches("ada",AreaKind::All,false,obj), 1);
  ck("area q owner", areaMatches("bob",AreaKind::All,false,obj), 1);
  ck("area q localid", areaMatches("234",AreaKind::All,false,obj), 1);
  ck("area q uuid", areaMatches("bbbb",AreaKind::All,false,obj), 1);
  ck("area q miss", areaMatches("zzz",AreaKind::All,false,obj), 0);
  ck("area q avatar token", areaMatches("avatar",AreaKind::All,false,av), 1);
  ck("area q avatar on obj", areaMatches("avatar",AreaKind::All,false,obj), 0);
  ck("area q single a no kind", areaMatches("a",AreaKind::All,false,av), 0);
  ck("area q object token", areaMatches("object",AreaKind::All,false,obj), 1);
  ck("area q animesh token", areaMatches("animesh",AreaKind::All,false,an), 1);
  for(int v=-1;v<=6;v++)
    ck("mute wire", (long long)muteTypeFromWire(v),
       (v>=0&&v<=4)?v:0);
  ck("mute name trim", normalizedMuteName("  Ada  ")=="Ada", 1);
  ck("mute name empty", normalizedMuteName("   ").empty(), 1);
  ck("mute name cap", (long long)normalizedMuteName(
       std::string(200,'x')).size(), 160);
  ck("mute byname named", muteEntryValid(false,"Ada",MuteType::ByName,false), 1);
  ck("mute byname unnamed", muteEntryValid(true,"",MuteType::ByName,false), 0);
  ck("mute resident uuid", muteEntryValid(true,"",MuteType::Resident,false), 1);
  ck("mute resident name", muteEntryValid(false,"Ada",MuteType::Resident,false), 1);
  ck("mute resident neither", muteEntryValid(false,"",MuteType::Resident,false), 0);
  ck("mute self refused", muteEntryValid(true,"Me",MuteType::Resident,true), 0);
  ck("mute group uuid", muteEntryValid(true,"",MuteType::Group,false), 1);
  ck("mute external neither", muteEntryValid(false," ",MuteType::External,false), 0);
  { auto v=muteDeduplicatedSorted({
      {"id2","bob",MuteType::Resident,0},
      {"id1","Ada",MuteType::Resident,0},
      {"id1","ada",MuteType::Resident,0},
      {"id1","Ada",MuteType::Resident,1},
      {"id1","Ada",MuteType::Object,0}});
    ck("mute dedup flags kept", (long long)v.size(), 4);
    ck("mute sort first", v[0].name=="Ada", 1);
    ck("mute sort last", v[3].name=="bob", 1); }
  ck("return others action", (long long)requiredAction(ParcelReturnKind::Others), 0);
  ck("return group action", (long long)requiredAction(ParcelReturnKind::Group), 1);
  ck("return owner action", (long long)requiredAction(ParcelReturnKind::Owner), 2);
  /* C609 verification repairs. */
  ck("mute self byname refused", muteEntryValid(false,"Me",MuteType::ByName,true), 0);
  ck("mute self nouuid refused", muteEntryValid(false,"Me",MuteType::Resident,true), 0);
  ck("state readonly", (long long)verbState(false,false,false,false), 0);
  ck("state pending", (long long)verbState(false,true,true,true), 1);
  ck("state needs confirm", (long long)verbState(true,false,true,false), 2);
  ck("state enabled plain", (long long)verbState(true,false,false,false), 3);
  ck("state enabled destructive", (long long)verbState(true,false,true,true), 3);
  ck("state absent confirmed readonly", (long long)verbState(false,false,true,true), 0);
  { Capabilities c; c.buyObject=true; c.returnParcelObjects=true;
    ck("delete wrong cap refused", destructiveVerbAllowed(DestructiveVerb::DeleteObject,c,true), 0);
    ck("return own cap", destructiveVerbAllowed(DestructiveVerb::ReturnParcelObjects,c,true), 1);
    ck("return unconfirmed refused", destructiveVerbAllowed(DestructiveVerb::ReturnParcelObjects,c,false), 0);
    ck("unpack gated no caps kept", (long long)unpackOutcome(c,true,1), 0); }
  { Capabilities c; c.taskInventory=true; c.deleteObject=true;
    ck("delete own cap", destructiveVerbAllowed(DestructiveVerb::DeleteObject,c,true), 1);
    ck("unpack gated deleted", (long long)unpackOutcome(c,true,1), 1);
    ck("unpack gated unconfirmed kept", (long long)unpackOutcome(c,false,1), 0);
    ck("unpack gated copy0 kept", (long long)unpackOutcome(c,true,0), 0); }
  /* C610 adversarial probes (#167 halves re-verified):
   * derender default is false (only allLive/store turns
   * it on); kind words are whole tokens only, so
   * prefixes/plurals never reverse-substring match. */
  ck("derender default false", Capabilities{}.localAssetDerender, 0);
  ck("derender allLive true", allLive().localAssetDerender, 1);
  ck("area q ava prefix no", areaMatches("ava",AreaKind::All,false,av), 0);
  ck("area q avatars plural no", areaMatches("avatars",AreaKind::All,false,av), 0);
  ck("area q obj prefix no", areaMatches("obj",AreaKind::All,false,obj), 0);
  ck("area q ani prefix no", areaMatches("ani",AreaKind::All,false,an), 0);
  ck("area q avatar kind objects refused", areaMatches("avatar",AreaKind::Objects,false,av), 0);
  ck("area q object kind avatars refused", areaMatches("object",AreaKind::Avatars,false,obj), 0);
  { AreaEntry bad=obj; bad.saleType=4;
    ck("area forsale invalid4 refused", areaMatches("",AreaKind::All,true,bad), 0);
    bad.saleType=3;
    ck("area forsale contents ok", areaMatches("",AreaKind::All,true,bad), 1); }
  ck("defects not copied", defectsNotCopied(), 1);
  { int64_t v=0; ck("abi constant cycle", lp_c607_worldtools_constant(1,&v)==LP_OK && v==607, 1);
    ck("abi constant files", lp_c607_worldtools_constant(2,&v)==LP_OK && v==19, 1);
    ck("abi constant bad", lp_c607_worldtools_constant(99,&v)==LP_INVALID_ARGUMENT, 1);
    ck("abi constant null", lp_c607_worldtools_constant(1,nullptr)==LP_INVALID_ARGUMENT, 1);
    const char* s=nullptr; ck("abi string header", lp_c607_worldtools_string(0,&s)==LP_OK && std::string(s).find("WorldTools")!=std::string::npos, 1);
    ck("abi string bad", lp_c607_worldtools_string(9,&s)==LP_INVALID_ARGUMENT, 1);
    int32_t d=0; for(int k=0;k<4;k++){ ck("abi decision", lp_c607_worldtools_decision(k,&d)==LP_OK && d==1, 1); }
    ck("abi decision bad", lp_c607_worldtools_decision(9,&d)==LP_INVALID_ARGUMENT, 1);
    ck("abi plan all", lp_c607_worldtools_plan(1,1,1,1,1,1,1,1,1,1,&d)==LP_OK && d==1, 1);
    ck("abi plan missing", lp_c607_worldtools_plan(1,1,1,1,1,1,1,1,1,0,&d)==LP_OK && d==0, 1);
  }

  /* C611 live wiring: real Qt entry point, honest caps. */
  { auto slurp=[](const char* path){ std::ifstream in(path);
      std::stringstream ss; ss<<in.rdbuf(); return ss.str(); };
    auto has=[](const std::string& t,const char* n){
      return t.find(n)!=std::string::npos?1:0; };
    std::string panel=slurp("src/WorldToolsPanel.cpp");
    std::string main_cpp=slurp("src/main.cpp");
    std::string cm=slurp("CMakeLists.txt");
    ck("c611 panel readable", panel.empty()?0:1, 1);
    for(const char* m:{"world_tools_panel","verbState(",
        "destructiveVerbAllowed(","areaMatches(",
        "QMessageBox::question","QEvent::LanguageChange",
        "isForSale(","saleTypeLabel(","NeedsConfirmation",
        "probePending"})
      ck(m, has(panel,m), 1);
    ck("c611 panel never allLive", has(panel,"allLive"), 0);
    ck("c611 main never allLive", has(main_cpp,"allLive"), 0);
    ck("c611 main docks panel", has(main_cpp,"WorldToolsPanel"), 1);
    ck("c611 main addDockWidget", has(main_cpp,"addDockWidget"), 1);
    ck("c611 main dock name", has(main_cpp,"world_tools_dock"), 1);
    ck("c611 cmake panel cpp", has(cm,"src/WorldToolsPanel.cpp"), 1);
    ck("c611 cmake panel hdr",
       has(cm,"include/linkpoint_linux/WorldToolsPanel.h"), 1);
  }
  std::printf("world_tools: %d ok, %d fail\n", ok, fail);
  return fail?1:0; }
