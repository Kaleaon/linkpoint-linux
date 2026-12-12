/* destructive_guard_harness — cycle 490 PR #177(a). */
#include "linkpoint_base.h"
#include "linkpoint_linux/DestructiveGuard.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::dguard;
static int checks=0,failures=0;
static void ck(const char*n,long long got,long long want){
  checks++; if(got!=want){failures++;
    std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}
  else std::printf("[ok] %s\n",n);}
int main(){
  ck("pr files",kPrFiles,31);ck("pr add",kPrAdditions,17402);
  ck("pr del",kPrDeletions,9821);
  ck("undo timeout",kUndoTimeoutMs,5000);
  ck("min target",kMinTargetPx,48);
  ck("confirm kinds",kConfirmKindCount,17);
  ck("undo kinds",kUndoKindCount,6);
  for(int i=0;i<kConfirmKindCount;i++){
    ck("confirm valid",validConfirmKind(i)?1:0,1);
    ck("confirm required",
       requiresConfirm((ConfirmKind)i)?1:0,1);
    ck("confirm key nonempty",
       std::strlen(confirmKey((ConfirmKind)i))>0?1:0,1);
    ck("confirm tag nonempty",
       std::strlen(confirmTestTag((ConfirmKind)i))>0?1:0,1);}
  ck("confirm kind -1",validConfirmKind(-1)?1:0,0);
  ck("confirm kind 17",validConfirmKind(17)?1:0,0);
  ck("confirm key oob",std::strlen(confirmKey(
       (ConfirmKind)99)),0);
  ck("parcel return others flag",
     parcelReturnFlag(ConfirmKind::ParcelReturnOthers),8);
  ck("parcel return group flag",
     parcelReturnFlag(ConfirmKind::ParcelReturnGroup),4);
  ck("logout no parcel flag",
     parcelReturnFlag(ConfirmKind::Logout),0);
  auto plan=confirmPlan("Delete?","Cannot undo.","Delete",
                        "Cancel");
  ck("plan valid",plan.valid?1:0,1);
  ck("plan default cancel",plan.defaultIsCancel?1:0,1);
  ck("plan esc dismisses",plan.escDismisses?1:0,1);
  ck("plan enter no confirm",plan.enterConfirms?1:0,0);
  ck("plan target",plan.minTargetPx,48);
  ck("plan blank title invalid",
     confirmPlan("","m","Delete","Cancel").valid?1:0,0);
  ck("plan blank message invalid",
     confirmPlan("t","","Delete","Cancel").valid?1:0,0);
  ck("plan blank confirm invalid",
     confirmPlan("t","m","","Cancel").valid?1:0,0);
  ck("plan blank dismiss invalid",
     confirmPlan("t","m","Delete","").valid?1:0,0);
  ConfirmSession cs;
  ck("session idle",cs.isPending()?1:0,0);
  ck("request ok",cs.request(
       ConfirmKind::WorldDeleteObject,true)?1:0,1);
  ck("session pending",cs.isPending()?1:0,1);
  ck("second request rejected",cs.request(
       ConfirmKind::Logout,true)?1:0,0);
  ck("pending unchanged",cs.pending&&
     *cs.pending==ConfirmKind::WorldDeleteObject?1:0,1);
  auto fired=cs.confirm();
  ck("confirm fires kind",fired&&
     *fired==ConfirmKind::WorldDeleteObject?1:0,1);
  ck("confirm clears",cs.isPending()?1:0,0);
  ck("double confirm no fire",cs.confirm()?1:0,0);
  ck("request logout",cs.request(ConfirmKind::Logout,
       true)?1:0,1);
  ck("dismiss had pending",cs.dismiss()?1:0,1);
  ck("dismiss clears",cs.isPending()?1:0,0);
  ck("dismiss idle",cs.dismiss()?1:0,0);
  ck("targetless refused",cs.request(
       ConfirmKind::DeleteAoSet,false)?1:0,0);
  ck("invalid kind refused",cs.request(
       (ConfirmKind)99,true)?1:0,0);
  for(int i=0;i<kUndoKindCount;i++){
    ck("undo valid",validUndoKind(i)?1:0,1);
    ck("undo key nonempty",
       std::strlen(undoKey((UndoKind)i))>0?1:0,1);
    ck("undo restore nonempty",
       std::strlen(undoRestore((UndoKind)i))>0?1:0,1);}
  ck("undo kind -1",validUndoKind(-1)?1:0,0);
  ck("undo kind 6",validUndoKind(6)?1:0,0);
  ck("offer with snapshot",shouldOfferUndo(
       true,false,true)?1:0,1);
  ck("no offer w/o snapshot",shouldOfferUndo(
       false,false,true)?1:0,0);
  ck("no offer noop",shouldOfferUndo(true,true,true)?1:0,0);
  ck("no offer w/o host",shouldOfferUndo(
       true,false,false)?1:0,0);
  UndoWindow w;
  uint64_t g1=w.offer(UndoKind::ContactDelete,1000);
  ck("offer gen",g1?1:0,1);
  ck("remaining full",w.remainingMs(1000),5000);
  ck("remaining half",w.remainingMs(3500),2500);
  ck("expire early refused",w.expire(g1,5999)?1:0,0);
  ck("undo wrong gen",w.undo(g1+9,2000)?1:0,0);
  ck("undo in window",w.undo(g1,5999)?1:0,1);
  ck("undo twice refused",w.undo(g1,5999)?1:0,0);
  uint64_t g2=w.offer(UndoKind::ShapeResetNeutral,10000);
  ck("gen increments",g2>g1?1:0,1);
  ck("undo at deadline refused",w.undo(g2,15000)?1:0,0);
  ck("expire at deadline",w.expire(g2,15000)?1:0,1);
  ck("remaining after expire",w.remainingMs(15000),0);
  uint64_t g3=w.offer(UndoKind::PoserResetAll,20000);
  uint64_t g4=w.offer(UndoKind::ControlsClearPad,21000);
  ck("replacement gen",g4>g3?1:0,1);
  ck("old timer cannot expire new",w.expire(g3,26000)?1:0,0);
  ck("new still undoable",w.undo(g4,25999)?1:0,1);
  uint64_t g5=w.offer(UndoKind::BugReportsClearAll,30000);
  ck("dismiss wrong gen",w.dismiss(g5+1)?1:0,0);
  ck("dismiss own gen",w.dismiss(g5)?1:0,1);
  ck("zero timeout refused",
     w.offer(UndoKind::ContactDelete,0,0)?1:0,0);
  ck("negative timeout refused",
     w.offer(UndoKind::ContactDelete,0,-5)?1:0,0);
  ck("invalid undo kind refused",
     w.offer((UndoKind)99,0)?1:0,0);
  auto merged=mergeRestore({"a","b"},{"c","a"});
  ck("merge size",(long long)merged.size(),3);
  ck("merge order0",merged[0]=="a"?1:0,1);
  ck("merge order1",merged[1]=="b"?1:0,1);
  ck("merge order2",merged[2]=="c"?1:0,1);
  ck("merge empty snapshot",
     (long long)mergeRestore({},{"x"}).size(),1);
  ck("merge empty both",
     (long long)mergeRestore({},{}) .size(),0);
  ck("plan ok",planOk(true,true,true,true)?1:0,1);
  ck("plan not ok",planOk(true,false,true,true)?1:0,0);
  int64_t v=0;const char*s=nullptr;int32_t o=0;
  ck("abi const files",lp_c490_dguard_constant(0,&v)==LP_OK
     &&v==31?1:0,1);
  ck("abi const timeout",lp_c490_dguard_constant(3,&v)==LP_OK
     &&v==5000?1:0,1);
  ck("abi const oob",lp_c490_dguard_constant(99,&v)!=LP_OK
     ?1:0,1);
  ck("abi string",lp_c490_dguard_string(0,&s)==LP_OK&&s?1:0,1);
  ck("abi confirm count",lp_c490_dguard_catalogue(0,&o)==LP_OK
     &&o==17?1:0,1);
  ck("abi undo count",lp_c490_dguard_catalogue(1,&o)==LP_OK
     &&o==6?1:0,1);
  ck("abi plan",lp_c490_dguard_plan(1,1,1,1,&o)==LP_OK&&o==1
     ?1:0,1);
  ck("abi undo window",lp_c490_dguard_undo(1000,5999,&o)==LP_OK
     &&o==1?1:0,1);
  ck("abi undo expired",lp_c490_dguard_undo(1000,6000,&o)==LP_OK
     &&o==0?1:0,1);
  std::printf("destructive_guard: %d checks, %d failures\n",
              checks,failures);
  return failures?1:0;
}
