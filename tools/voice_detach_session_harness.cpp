/* Mirror cycle 537 harness: PR #381 detach slice. */
#include "linkpoint_linux/VoiceDetachSession.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::voicedetach;
static int fails=0;
static void ck(const char*n,bool ok){
  printf("[%s] %s\n",ok?"ok":"FAIL",n);if(!ok)fails++;}
static Controller attached(SpecKind k=SpecKind::Local){
  Controller c;c.attach(42,k,"Local voice",8);
  c.setPtt(false,false,true);c.setMuted(false);
  c.setRetryJob(77);c.setFailure("old failure");
  c.setAvailabilityWebRtc();c.setPeerVolumes(3);
  c.setIncomingCall(true);c.setIntent(true,true,true);
  return c;}
int main(){
  ck("pr 381",kPr==381&&kCycle==537);
  ck("pr shape",kPrFiles==7&&kPrAdditions==1170&&
     kPrDeletions==26);
  ck("slice 27/7",kSliceAdditions==27&&kSliceDeletions==7);
  ck("merge sha",std::strcmp(kMergeSha,
    "3bb6ed93c20416397c8834dbabe09b0ec6b39301")==0);
  ck("head sha",std::strcmp(kHeadSha,
    "d7ea1814a718ac1943ca930adb0bd6e2c1177542")==0);
  ck("base sha",std::strcmp(kBaseSha,
    "5486102b2ab66db7e2cfcf6103d881f7788db06b")==0);
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1)&&
               !planOk(1,1,1,1,1,1,1,1,1,0));
  /* detach exact */
  {Controller c=attached();
   ck("attached",c.sessionId()==42&&c.generation()==1);
   ck("attach no clobber",!c.attach(43,SpecKind::Local,"x",8));
   ck("attach zero refused",!Controller().attach(0,
      SpecKind::Local,"x",8));
   Detached d=c.detach(true,999);
   ck("detach had session",d.hadSession&&d.sessionId==42);
   ck("detach generation",d.generation==1);
   ck("session nulled",c.sessionId()==0&&
      c.spec()==SpecKind::None&&c.channelUri().empty());
   ck("retry cancelled",d.retryCancelled&&c.retryJob()==0);
   ck("mirror jobs cancelled",d.mirrorJobsCancelled==8&&
      c.mirrorJobs()==0);
   ck("idle",c.state()==SessionState::Idle);
   ck("participants empty",c.participants()==0&&c.known()==0);
   ck("label cleared",c.label().empty());
   ck("intent cleared",!c.spatialDesired()&&
      !c.pendingParcel()&&!c.pendingMulti());
   ck("fields reset",!c.spatial()&&!c.capture()&&
      !c.pttActive()&&!c.listenOnly()&&!c.moderatorMuted());
   ck("mute open-mic",!c.muted());
   ck("failure not reset",c.failure()=="old failure");
   ck("trace size",d.trace.size()==8);
   ck("trace order",d.trace[0]=="clear-intent"&&
      d.trace[1]=="cancel-retry"&&
      d.trace[2]=="null-session"&&
      d.trace[3]=="reset-fields"&&
      d.trace[4]=="clear-known"&&
      d.trace[5]=="cancel-mirror-jobs"&&
      d.trace[6]=="idle-if-had"&&
      d.trace[7]=="return-session");
   Detached d2=c.detach(true,999);
   ck("second detach no session",!d2.hadSession&&
      d2.sessionId==0);
   ck("second detach trace",d2.trace.size()==7&&
      d2.trace[1]=="retry-none");}
  /* ptt mute reset */
  {Controller c=attached();c.setPtt(true,false,true);
   c.detach(true,0);ck("ptt mute reset true",c.muted());}
  {Controller c=attached();c.setPtt(false,true,false);
   c.detach(true,0);ck("openMicMuted reset",c.muted());}
  /* retry caller exempt + quarantine */
  {Controller c=attached();Detached d=c.detach(true,77);
   ck("retry exempt",d.retryExempt&&!d.retryCancelled);
   ck("retry quarantined",c.quarantinedRetry()==77&&
      c.retryJob()==0);}
  /* detach keep intent/label */
  {Controller c=attached();Detached d=c.detach(false,0);
   ck("keep intent trace",d.trace[0]=="cancel-retry");
   ck("label kept",c.label()=="Local voice");
   ck("intent kept",c.spatialDesired()&&c.pendingParcel());}
  /* no-session detach leaves state/participants */
  {Controller c;c.setPtt(true,false,true);
   Detached d=c.detach(true,0);
   ck("no-session detach",!d.hadSession);
   ck("no-session fields reset",!c.pttActive()&&c.muted());}
  /* leaveInternal successor guard */
  {Controller c=attached();Detached d=c.leaveBegin(999);
   ck("leave begin detached",d.hadSession&&c.sessionId()==0);
   ck("successor attaches",c.attach(43,SpecKind::Local,
      "New voice",8));
   LeaveCompletion lc=c.leaveComplete(d,false);
   ck("successor preserved",lc.successorPreserved&&
      !lc.reassertedIdle);
   ck("successor state kept",c.state()==
      SessionState::Connected&&c.participants()==2);
   ck("successor label kept",c.label()=="New voice");}
  {Controller c=attached();Detached d=c.leaveBegin(0);
   LeaveCompletion lc=c.leaveComplete(d,false);
   ck("no successor reassert",lc.reassertedIdle&&
      c.state()==SessionState::Idle&&c.participants()==0);}
  {Controller c=attached();Detached d=c.leaveBegin(0);
   LeaveCompletion lc=c.leaveComplete(d,true);
   ck("leave threw still reasserts",lc.leaveThrew&&
      lc.reassertedIdle);}
  {Controller c;Detached d=c.leaveBegin(0);
   LeaveCompletion lc=c.leaveComplete(d,false);
   ck("leave no session noop",!lc.reassertedIdle&&
      !lc.successorPreserved);}
  /* generation ABA */
  {Controller c=attached();Detached d=c.detach(true,0);
   c.attach(42,SpecKind::Local,"Again",8);
   ck("generation advances",c.generation()==2&&
      d.generation==1);
   LeaveCompletion lc=c.leaveComplete(d,false);
   ck("aba successor preserved",lc.successorPreserved&&
      c.sessionId()==42);}
  /* onDisconnected preserve Local */
  {Controller c=attached();
   DisconnectPlan p=c.onDisconnected(true);
   ck("disconnect detached sync",p.detached.hadSession&&
      c.sessionId()==0);
   ck("disconnect queued leave",p.queuedLeave&&
      c.queuedLeaves()==1);
   ck("preserve local intent",c.spatialDesired()&&
      !c.pendingMulti()&&!c.pendingParcel());
   ck("preserve label",c.label()=="Local voice");
   ck("availability unknown",c.availability()==
      Availability::Unknown&&!c.parcelVoice());
   ck("peer volumes cleared",c.peerVolumes()==0&&
      !c.incomingCall());
   ck("region gen",c.regionGeneration()==1);
   ck("queued leave runs",c.runQueuedLeaves({0})==1&&
      c.leaveOk()==1&&c.queuedLeaves()==0);}
  /* onDisconnected preserve Multiagent */
  {Controller c=attached(SpecKind::Multiagent);
   c.onDisconnected(true);
   ck("preserve multi intent",c.pendingMulti()&&
      !c.spatialDesired()&&!c.pendingParcel());}
  /* onDisconnected no preserve */
  {Controller c=attached();DisconnectPlan p=
     c.onDisconnected(false);
   ck("no-preserve intent cleared",!c.spatialDesired()&&
      !c.pendingMulti()&&c.label().empty());
   ck("no-preserve queued",p.queuedLeave);}
  /* onDisconnected no session: no launch */
  {Controller c;c.setAvailabilityWebRtc();
   DisconnectPlan p=c.onDisconnected(false);
   ck("disconnect null no queue",!p.queuedLeave&&
      c.queuedLeaves()==0);
   ck("disconnect null availability",c.availability()==
      Availability::Unknown&&!c.parcelVoice());}
  /* queued leave outcomes */
  {Controller c=attached();c.onDisconnected(false);
   c.runQueuedLeaves({1});
   ck("leave error counted",c.leaveErrors()==1&&
      c.leaveOk()==0);}
  {Controller c=attached();c.onDisconnected(false);
   c.runQueuedLeaves({2});
   ck("leave cancel not swallowed",c.leaveCancelled()==1&&
      c.leaveErrors()==0);}
  /* stale queued leave cannot touch successor */
  {Controller c=attached();c.onDisconnected(true);
   c.attach(99,SpecKind::Local,"Successor",8);
   c.runQueuedLeaves({0});
   ck("stale leave successor intact",c.sessionId()==99&&
      c.state()==SessionState::Connected&&
      c.label()=="Successor");}
  /* translation pins */
  ck("detach gui thread",kDetachOnGuiThread);
  ck("leave queued signal",kLeaveViaQueuedSignal);
  ck("token generation",kTokenCarriesGeneration);
  ck("atspi idle",kAtSpiAnnouncesIdle);
  ck("no xdg persistence",!kPersistsToXdg);
  /* C ABI */
  {int64_t v=0;const char*str=nullptr;int32_t out=-1;
   ck("abi const pr",lp_c537_voicedetach_constant(0,&v)==
      LP_OK&&v==381);
   ck("abi const cycle",lp_c537_voicedetach_constant(5,&v)==
      LP_OK&&v==537);
   ck("abi const slice",lp_c537_voicedetach_constant(3,&v)==
      LP_OK&&v==27);
   ck("abi const range",lp_c537_voicedetach_constant(99,&v)!=
      LP_OK);
   ck("abi const null",lp_c537_voicedetach_constant(0,
      nullptr)!=LP_OK);
   ck("abi string header",lp_c537_voicedetach_string(0,&str)==
      LP_OK&&std::strstr(str,"VoiceDetachSession.h")!=nullptr);
   ck("abi string harness",lp_c537_voicedetach_string(1,&str)==
      LP_OK&&std::strcmp(str,"voice_detach_session_harness")==0);
   ck("abi decision preserve",lp_c537_voicedetach_decision(1,
      &out)==LP_OK&&out==1);
   ck("abi decision clear",lp_c537_voicedetach_decision(0,
      &out)==LP_OK&&out==1);
   ck("abi decision range",lp_c537_voicedetach_decision(9,
      &out)!=LP_OK);
   ck("abi plan",lp_c537_voicedetach_plan(1,1,1,1,1,1,1,1,1,1,
      &out)==LP_OK&&out==1);
   ck("abi plan false",lp_c537_voicedetach_plan(1,1,1,1,1,1,1,
      1,1,0,&out)==LP_OK&&out==0);}
  printf("%s voice_detach_session_harness\n",
         fails?"FAIL":"PASS");
  return fails?1:0;
}
