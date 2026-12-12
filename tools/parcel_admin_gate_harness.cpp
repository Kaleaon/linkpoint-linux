/* parcel_admin_gate_harness — cycle 491 PR #177(b). */
#include "linkpoint_base.h"
#include "linkpoint_linux/ParcelAdminGate.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::pgate;
static int checks=0,failures=0;
static void ck(const char*n,long long got,long long want){
  checks++; if(got!=want){failures++;
    std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}
  else std::printf("[ok] %s\n",n);}
static Uuid U(uint64_t v){return {v,v,true};}
int main(){
  ck("pr files",kPrFiles,31);ck("pr add",kPrAdditions,17402);
  ck("pr del",kPrDeletions,9821);
  ck("save timeout",kSaveConfirmTimeoutMs,5000);
  ck("tabs",kAdminTabCount,5);
  ck("powers",kPowerCount,18);
  ck("mask powers",kMaskPowerCount,17);
  const int shifts[18]={15,16,17,18,19,20,21,22,23,25,
                        26,27,28,29,33,34,37,48};
  for(int i=0;i<kPowerCount;i++){
    ck("power bit",powerBit(i)==(1ULL<<shifts[i])?1:0,1);
    ck("power in mask",inManageMask(powerBit(i))?1:0,
       shifts[i]==37?0:1);}
  ck("power oob lo",(long long)powerBit(-1),0);
  ck("power oob hi",(long long)powerBit(18),0);
  ck("mask excludes moderator",
     (kManageParcelMask&kSessionModerator)!=0?1:0,0);
  ck("mask identity",(kManageParcelMask&
     kLandChangeIdentity)!=0?1:0,1);
  ck("mask return owned",(kManageParcelMask&
     kLandReturnGroupOwned)!=0?1:0,1);
  /* canManage: Android test vectors exact */
  Uuid self=U(1),other=U(2),grp=U(3),nil{0,0,true},
       absent{};
  Parcel owned{true,1,self,absent,false};
  Parcel visitor{true,2,other,absent,false};
  Parcel pub{true,3,nil,absent,false};
  Parcel unowned{true,4,absent,absent,false};
  Parcel groupP{true,5,grp,grp,true};
  Parcel none{false,-1,self,absent,false};
  Parcel neg{true,-1,self,absent,false};
  std::vector<Group> noG;
  ck("owner manages",canManage(owned,self,noG,absent,false),1);
  ck("visitor denied",canManage(visitor,self,noG,absent,false),0);
  ck("public denied",canManage(pub,self,noG,absent,false),0);
  ck("unowned denied",canManage(unowned,self,noG,absent,false),0);
  ck("null self denied",canManage(owned,absent,noG,absent,false),0);
  ck("nil self denied",canManage(owned,nil,noG,absent,false),0);
  ck("no parcel denied",canManage(none,self,noG,absent,false),0);
  ck("neg local denied",canManage(neg,self,noG,absent,false),0);
  ck("estate owner",canManage(visitor,self,noG,self,false),1);
  ck("estate other",canManage(visitor,self,noG,other,false),0);
  ck("godlike",canManage(visitor,self,noG,absent,true),1);
  ck("godlike no parcel",canManage(none,self,noG,absent,true),0);
  ck("godlike null self exact",
     canManage(visitor,absent,noG,absent,true),1);
  ck("session no godlike",
     sessionCanManage(visitor,self,noG,absent),0);
  ck("session estate",sessionCanManage(visitor,self,noG,self),1);
  std::vector<Group> member={{grp,"Builders",0,true,0}};
  std::vector<Group> officer={{grp,"Builders",
    kLandChangeIdentity,true,0}};
  std::vector<Group> returner={{grp,"Builders",
    kLandReturnGroupOwned,true,0}};
  std::vector<Group> unrelated={{U(9),"Other",
    kManageParcelMask,true,0}};
  std::vector<Group> moderator={{grp,"Builders",
    kSessionModerator,true,0}};
  ck("group no groups",canManage(groupP,self,noG,absent,false),0);
  ck("group member no powers",
     canManage(groupP,self,member,absent,false),0);
  ck("group unrelated officer",
     canManage(groupP,self,unrelated,absent,false),0);
  ck("group identity officer",
     canManage(groupP,self,officer,absent,false),1);
  ck("group return officer",
     canManage(groupP,self,returner,absent,false),1);
  ck("group moderator only denied",
     canManage(groupP,self,moderator,absent,false),0);
  for(int i=0;i<kPowerCount;i++){
    std::vector<Group> g={{grp,"G",powerBit(i),true,0}};
    ck("each power gate",canManage(groupP,self,g,absent,false),
       shifts[i]==37?0:1);}
  ck("reason owner",(int)canManageReason(owned,self,noG,
     absent,false),(int)Reason::Owner);
  ck("reason denied",(int)canManageReason(visitor,self,noG,
     absent,false),(int)Reason::Denied);
  ck("reason group",(int)canManageReason(groupP,self,officer,
     absent,false),(int)Reason::GroupPower);
  ck("reason estate",(int)canManageReason(visitor,self,noG,
     self,false),(int)Reason::EstateOwner);
  ck("reason unowned",(int)canManageReason(pub,self,noG,
     absent,false),(int)Reason::Unowned);
  /* mutation gate */
  ck("mutations",kMutationCount,5);
  for(int i=0;i<kMutationCount;i++)
    ck("mutation gate need",
       mutationNeedsGate((Mutation)i)?1:0,i==4?0:1);
  ck("gate owner update",(int)mutationGate(
     Mutation::UpdateProperties,owned,self,noG,absent,
     false,true),(int)GateResult::Allowed);
  ck("gate visitor update",(int)mutationGate(
     Mutation::UpdateProperties,visitor,self,noG,absent,
     false,true),(int)GateResult::Denied);
  ck("gate visitor access",(int)mutationGate(
     Mutation::AccessList,visitor,self,noG,absent,
     false,true),(int)GateResult::Denied);
  ck("gate visitor return",(int)mutationGate(
     Mutation::ReturnObjects,visitor,self,noG,absent,
     false,true),(int)GateResult::Denied);
  ck("gate visitor terraform linux",(int)mutationGate(
     Mutation::Terraform,visitor,self,noG,absent,
     false,true),(int)GateResult::Denied);
  ck("gate visitor read request",(int)mutationGate(
     Mutation::RequestAccessLists,visitor,self,noG,absent,
     false,true),(int)GateResult::Allowed);
  ck("gate owner disconnected",(int)mutationGate(
     Mutation::UpdateProperties,owned,self,noG,absent,
     false,false),(int)GateResult::Disconnected);
  ck("gate no parcel",(int)mutationGate(
     Mutation::UpdateProperties,none,self,noG,absent,
     false,true),(int)GateResult::NoParcel);
  ck("access allow flag",accessListFlag(false),1);
  ck("access ban flag",accessListFlag(true),2);
  ck("return owner flag",returnFlag(0),2);
  ck("return group flag",returnFlag(1),4);
  ck("return other flag",returnFlag(2),8);
  ck("return bad flag",returnFlag(3),0);
  /* panel plan */
  auto wait=panelPlan(false,false,false);
  ck("panel waiting",wait.waiting,1);
  ck("panel waiting no banner",wait.banner,0);
  ck("panel waiting no save",wait.saveEnabled,0);
  auto ro=panelPlan(true,false,false);
  ck("panel ro banner",ro.banner,1);
  ck("panel ro fields",ro.fieldsReadOnly,1);
  ck("panel ro controls",ro.controlsEnabled,0);
  ck("panel ro save",ro.saveEnabled,0);
  ck("panel ro tabs",ro.tabsEnabled,1);
  auto rw=panelPlan(true,true,false);
  ck("panel rw no banner",rw.banner,0);
  ck("panel rw fields",rw.fieldsReadOnly,0);
  ck("panel rw controls",rw.controlsEnabled,1);
  ck("panel rw save",rw.saveEnabled,1);
  auto saving=panelPlan(true,true,true);
  ck("panel saving save off",saving.saveEnabled,0);
  ck("panel saving controls on",saving.controlsEnabled,1);
  for(int i=0;i<kAdminTabCount;i++)
    ck("tab tag nonempty",std::strlen(tabTag(i))>0?1:0,1);
  ck("tab tag oob",std::strlen(tabTag(5)),0);
  ck("readonly key",std::strcmp(readonlyKey(),
     "settings_parcel_admin_readonly_notice"),0);
  ck("notauth key",std::strcmp(notAuthorizedKey(),
     "settings_parcel_admin_not_authorized"),0);
  /* simulator sync */
  Revision rev; ck("rev starts 0",rev.value,0);
  ck("rev bump",rev.onParcelProperties(7),1);
  ck("rev bump2",rev.onParcelProperties(7),2);
  ck("rev local",rev.localId,7);
  ck("save confirmed",(int)saveOutcome(true,true,2,3,7,7,
     100),(int)SaveOutcome::Confirmed);
  ck("save wrong parcel pending",(int)saveOutcome(true,
     true,2,3,7,8,100),(int)SaveOutcome::Pending);
  ck("save timeout",(int)saveOutcome(true,true,2,2,7,7,
     5000),(int)SaveOutcome::Timeout);
  ck("save pending",(int)saveOutcome(true,true,2,2,7,7,
     4999),(int)SaveOutcome::Pending);
  ck("save notauth",(int)saveOutcome(false,false,2,3,7,7,
     0),(int)SaveOutcome::NotAuthorized);
  ck("save notsent",(int)saveOutcome(true,false,2,3,7,7,
     0),(int)SaveOutcome::NotSent);
  ck("draft survives dirty same",draftSurvivesRefresh(
     true,true),1);
  ck("draft clean refresh",draftSurvivesRefresh(false,true),0);
  ck("draft other parcel",draftSurvivesRefresh(true,false),0);
  /* group list apply */
  std::vector<Group> in={{U(3),"beta",kLandAdmin,true,42},
    {U(4),"Alpha",0,true,0},{U(3),"dup",0,true,0},
    {U(5),"",kLandEdit,false,0}};
  auto out=applyGroupList(in);
  ck("groups deduped",(long long)out.size(),3);
  ck("groups sorted alpha",out[0].name=="Alpha"?1:0,1);
  ck("groups sorted beta",out[1].name=="beta"?1:0,1);
  ck("groups first wins powers",
     out[1].powers==kLandAdmin?1:0,1);
  ck("groups contribution",out[1].contribution,42);
  ck("groups blank dash",out[2].name.size()>0?1:0,1);
  ck("empty update clears linux",emptyGroupUpdateClears(),1);
  ck("plan ok",planOk(1,1,1,1,1,1),1);
  ck("plan no qt",planOk(1,1,1,1,1,0),0);
  /* C ABI */
  int64_t c=0; int32_t v=0; const char*s=nullptr;
  ck("abi const status",lp_c491_pgate_constant(0,&c),0);
  ck("abi const pr files",c,31);
  ck("abi const mask status",lp_c491_pgate_constant(3,&c),0);
  ck("abi const mask",c==(int64_t)kManageParcelMask?1:0,1);
  ck("abi const oob",lp_c491_pgate_constant(99,&c)!=0?1:0,1);
  ck("abi const null",lp_c491_pgate_constant(0,nullptr)!=0?1:0,1);
  ck("abi string status",lp_c491_pgate_string(0,&s),0);
  ck("abi string header",std::strcmp(s,
     "include/linkpoint_linux/ParcelAdminGate.h"),0);
  ck("abi string oob",lp_c491_pgate_string(3,&s)!=0?1:0,1);
  ck("abi can status",lp_c491_pgate_can_manage(1,1,1,0,0,0,&v),0);
  ck("abi can owner",v,1);
  ck("abi can visitor status",
     lp_c491_pgate_can_manage(1,2,1,0,0,0,&v),0);
  ck("abi can visitor",v,0);
  ck("abi can group status",lp_c491_pgate_can_manage(
     1,3,1,(int64_t)kLandChangeIdentity,0,0,&v),0);
  ck("abi can group",v,1);
  ck("abi plan status",lp_c491_pgate_plan(1,1,1,1,1,1,&v),0);
  ck("abi plan ok",v,1);
  ck("abi plan no qt status",
     lp_c491_pgate_plan(1,1,1,1,1,0,&v),0);
  ck("abi plan no qt",v,0);
  std::printf("parcel_admin_gate: %d checks, %d failures\n",
              checks,failures);
  return failures?1:0;
}
