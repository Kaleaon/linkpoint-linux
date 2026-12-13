/* Mirror cycle 533 harness: sit latch / pause parity / handover. */
#include "linkpoint_linux/SitPauseHandover.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
using namespace linkpoint::sitpausehandover;
static int fails=0;
static void ck(const char*n,bool ok){printf("[%s] %s\n",ok?"ok":"FAIL",n);if(!ok)fails++;}
int main(){
  ck("pr 373",kPr==373);
  ck("merge short",std::strcmp(kMergeShaShort,"ace173b6")==0);
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1)&&!planOk(1,1,1,1,1,1,1,1,1,0));
  ck("constants",kSitTransitionGraceMs==3000&&kSitRequestTimeoutMs==5000&&
     kSitAutopilotTimeoutMs==15000&&kStandUpLatchMs==600&&
     kSitOnGroundLatchMs==600&&kBackgroundPauseDelayMs==10000);
  ck("cadence constants",kAgentUpdateActiveMs==100&&kAgentUpdateIdleMs==1000&&
     kAgentUpdatePausedMs==2000&&kReconnectProbeMs==3000&&kProbePollMs==50);
  ck("flag values",kFlagStandUp==0x10000&&kFlagSitOnGround==0x20000);
  /* monotonic deadlines */
  ck("deadline add",deadlineFrom(1000,600).value()==1600);
  ck("deadline zero monotonic ok",deadlineFrom(-600,600).value()==0&&
     live(deadlineFrom(-600,600),-1)&&expired(deadlineFrom(-600,600),0));
  ck("deadline saturates",deadlineFrom(INT64_MAX-10,600).value()==INT64_MAX);
  ck("deadline negative dur clamps",deadlineFrom(100,-5).value()==100);
  ck("live strict",live(std::optional<int64_t>(100),99)&&
     !live(std::optional<int64_t>(100),100));
  ck("expired at deadline",expired(std::optional<int64_t>(100),100)&&
     !expired(std::optional<int64_t>(100),99));
  ck("no deadline neither",!live(std::nullopt,0)&&!expired(std::nullopt,0));
  /* sit request / autopilot / reject */
  { SitLatchState s; s.standUpLatchUntilMs=9999; s.requestSit(1000);
    ck("request clears stand latch",!s.standUpLatchUntilMs);
    ck("request deadline +5000",s.pendingSitRequestDeadlineMs.value()==6000);
    ck("request not expired early",!s.sitRequestExpired(5999));
    ck("request expired at deadline",s.sitRequestExpired(6000)); }
  { SitLatchState s; s.autopilotSit(0);
    ck("autopilot deadline +15000",s.pendingSitRequestDeadlineMs.value()==15000&&
       s.awaitingAutoPilotArrival); }
  { SitLatchState s; s.requestSit(0); s.pendingSitState=true;
    s.pendingSitUntilMs=3000; s.sitRejected();
    ck("rejected clears request+pending",!s.pendingSitRequestDeadlineMs&&
       !s.pendingSitState&&!s.pendingSitUntilMs); }
  /* confirm / stand / ground */
  { SitLatchState s; s.standUpLatchUntilMs=9; s.sitOnGroundLatchUntilMs=9;
    s.isGroundSitting=true; s.confirmSit(1000);
    ck("confirm clears latches",!s.standUpLatchUntilMs&&!s.sitOnGroundLatchUntilMs);
    ck("confirm grace +3000",s.pendingSitUntilMs.value()==4000&&
       s.pendingSitState.value()==true&&!s.isGroundSitting); }
  { SitLatchState s; s.sitOnGround(0); s.standUp(1000);
    ck("stand grace+latch",s.pendingSitUntilMs.value()==4000&&
       s.standUpLatchUntilMs.value()==1600&&!s.sitOnGroundLatchUntilMs);
    ck("stand optimistic",!s.isSeated&&!s.isGroundSitting&&
       s.pendingSitState.value()==false);
    ck("stand flag live",s.latchFlags(1599)==kFlagStandUp);
    ck("stand flag ends at latch",s.latchFlags(1600)==0); }
  { SitLatchState s; s.standUp(0); s.sitOnGround(1000);
    ck("ground grace+latch",s.pendingSitUntilMs.value()==4000&&
       s.sitOnGroundLatchUntilMs.value()==1600&&!s.standUpLatchUntilMs);
    ck("ground optimistic",s.isSeated&&s.isGroundSitting);
    ck("ground flag live",s.latchFlags(1000)==kFlagSitOnGround); }
  { SitLatchState s; s.standUpLatchUntilMs=2000; s.sitOnGroundLatchUntilMs=2000;
    ck("stand flag precedence",s.latchFlags(1000)==kFlagStandUp); }
  /* agent update delay */
  { SitLatchState s;
    ck("delay idle fg",s.agentUpdateDelayMs(0,false,false,false)==1000);
    ck("delay idle paused",s.agentUpdateDelayMs(0,false,false,true)==2000);
    ck("delay active controls",s.agentUpdateDelayMs(0,true,false,true)==100);
    ck("delay active autopilot",s.agentUpdateDelayMs(0,false,true,true)==100);
    s.standUp(0);
    ck("delay active latch",s.agentUpdateDelayMs(100,false,false,true)==100);
    ck("delay latch expiry",s.agentUpdateDelayMs(600,false,false,false)==1000); }
  /* followOwnAvatar */
  { SitLatchState s; s.sitOnGround(0);
    auto r=s.followOwnAvatar(100,false,true);
    ck("follow ground confirmed",r.adoptedSimPosture&&s.isGroundSitting&&
       !s.pendingSitState);
    ck("follow ground latch cleared on confirm",!s.sitOnGroundLatchUntilMs);
    ck("follow camera cleared unparented",r.clearSitCamera); }
  { SitLatchState s; s.sitOnGround(0);
    auto r=s.followOwnAvatar(100,false,false);
    ck("follow unconfirmed in grace keeps optimistic",!r.adoptedSimPosture&&
       s.isGroundSitting&&s.pendingSitState.has_value());
    ck("follow unconfirmed latch kept in grace",s.sitOnGroundLatchUntilMs.has_value()); }
  { SitLatchState s; s.sitOnGround(0);
    auto r=s.followOwnAvatar(3000,false,false);
    ck("follow grace expiry adopts sim",r.adoptedSimPosture&&!s.isSeated&&
       !s.isGroundSitting);
    ck("follow grace expiry clears both latches",!s.standUpLatchUntilMs&&
       !s.sitOnGroundLatchUntilMs&&!s.pendingSitState); }
  { SitLatchState s; s.standUp(0);
    auto r=s.followOwnAvatar(3000,true,false);
    ck("follow stand unconfirmed expiry",r.adoptedSimPosture&&s.isSeated&&
       !s.standUpLatchUntilMs);
    ck("follow parented keeps camera",!r.clearSitCamera); }
  { SitLatchState s; s.standUp(0);
    s.followOwnAvatar(100,false,false);
    ck("follow stand confirmed clears latch",!s.standUpLatchUntilMs&&
       !s.pendingSitState); }
  { SitLatchState s; s.sitOnGroundLatchUntilMs=5000; s.standUpLatchUntilMs=5000;
    s.followOwnAvatar(100,false,true);
    ck("follow no-pending clears ground latch",!s.sitOnGroundLatchUntilMs);
    ck("follow no-pending seated keeps stand latch",s.standUpLatchUntilMs.has_value()); }
  { SitLatchState s; s.standUpLatchUntilMs=5000;
    s.followOwnAvatar(100,false,false);
    ck("follow no-pending unseated clears stand latch",!s.standUpLatchUntilMs); }
  { SitLatchState s; s.autopilotSit(0);
    auto r=s.followOwnAvatar(15000,false,false);
    ck("follow expired autopilot request cancels",r.cancelledExpiredRequest&&
       r.stopWalkToSitAutoPilot&&!s.pendingSitRequestDeadlineMs); }
  { SitLatchState s; s.requestSit(0);
    auto r=s.followOwnAvatar(5000,false,false);
    ck("follow expired plain request no autopilot stop",
       r.cancelledExpiredRequest&&!r.stopWalkToSitAutoPilot); }
  /* pause lifecycle */
  { PauseState p;
    ck("pause init fg unpaused",p.inForeground&&!p.agentPaused&&p.pauseSerial==0);
    ck("idle interval fg",p.idleIntervalMs()==1000);
    auto a=p.setForeground(false,Conn::Connected,0);
    ck("background arms timer",a.timerArmed&&p.timerDeadlineMs.value()==10000);
    auto b=p.setForeground(false,Conn::Connected,5000);
    ck("repeat background no extend",b.timerArmed&&p.timerDeadlineMs.value()==10000);
    auto c=p.timerFired(Conn::Connected,9999);
    ck("timer early no pause",!c.sendPause&&!p.agentPaused);
    auto d=p.timerFired(Conn::Connected,10000);
    ck("timer fires pause serial1",d.sendPause&&d.serial==1&&!d.timerArmed);
    p.confirmPauseSent();
    ck("pause confirmed",p.agentPaused&&p.pauseSerial==1&&p.idleIntervalMs()==2000);
    auto e=p.timerFired(Conn::Connected,20000);
    ck("timer fires once",!e.sendPause);
    auto f=p.setForeground(true,Conn::Connected,21000);
    ck("foreground resume+update serial2",f.sendResume&&f.sendAgentUpdate&&f.serial==2);
    p.confirmResumeSent(21000);
    ck("resume confirmed",!p.agentPaused&&p.pauseSerial==2&&!p.resumeOwed); }
  { PauseState p; p.setForeground(false,Conn::Connected,0);
    auto a=p.setForeground(true,Conn::Connected,5000);
    ck("return before 10s no resume",!a.sendResume&&!p.timerArmed&&!p.agentPaused); }
  { PauseState p; auto a=p.setForeground(false,Conn::Disconnected,0);
    ck("background disconnected no timer",!a.timerArmed);
    auto b=p.setForeground(false,Conn::Reconnecting,0);
    ck("background reconnecting no timer",!b.timerArmed); }
  { PauseState p; p.inForeground=false; p.agentPaused=true;
    auto a=p.setForeground(true,Conn::Reconnecting,0);
    ck("fg while reconnecting keeps paused",!a.sendResume&&p.agentPaused);
    auto b=p.syncOnConnected(Conn::Connected,100);
    ck("sync on connected resumes",b.sendResume&&b.sendAgentUpdate&&b.serial==1);
    p.confirmResumeSent(100);
    ck("sync resume confirmed",!p.agentPaused&&p.pauseSerial==1); }
  { PauseState p; p.inForeground=false;
    auto a=p.syncOnConnected(Conn::Connected,0);
    ck("sync bg unpaused arms timer",a.timerArmed&&!a.sendResume&&
       p.timerDeadlineMs.value()==10000); }
  { PauseState p; p.inForeground=false; p.agentPaused=true;
    auto a=p.syncOnConnected(Conn::Connected,0);
    ck("sync bg paused parity kept",!a.sendResume&&!a.timerArmed&&p.agentPaused); }
  { PauseState p; auto a=p.syncOnConnected(Conn::Reconnecting,0);
    ck("sync no-op not connected",!a.sendResume&&!a.timerArmed); }
  /* rebind parity */
  { PauseState p; p.inForeground=false; p.agentPaused=true; p.pauseSerial=3;
    auto a=p.onRebind(Conn::Connected,0);
    ck("bg rebind preserves paused",!a.sendResume&&p.agentPaused&&!a.timerArmed); }
  { PauseState p; p.inForeground=false;
    auto a=p.onRebind(Conn::Connected,0);
    ck("bg rebind unpaused arms timer",a.timerArmed&&
       p.timerDeadlineMs.value()==10000); }
  { PauseState p; p.agentPaused=true; p.pauseSerial=3; p.armTimer(0);
    auto a=p.onRebind(Conn::Connected,100);
    ck("fg rebind resume owed serial4",a.sendResume&&a.serial==4&&!a.timerArmed);
    ck("fg rebind paused until confirm",p.agentPaused&&p.resumeOwed);
    p.sendFailed();
    ck("resume owed survives send failure",p.resumeOwed&&p.agentPaused);
    p.confirmResumeSent(200);
    ck("fg rebind resume confirmed",!p.agentPaused&&p.pauseSerial==4); }
  { PauseState p; auto a=p.onRebind(Conn::Connected,0);
    ck("fg rebind unpaused nothing",!a.sendResume&&!a.timerArmed); }
  { PauseState p; p.agentPaused=true; p.resumeOwed=true;
    p.inForeground=false; p.confirmResumeSent(0);
    ck("resume sent but backgrounded keeps parity+timer",p.agentPaused&&
       p.timerArmed&&p.pauseSerial==1); }
  /* reset for new circuit */
  { PauseState p; p.inForeground=false; p.agentPaused=true;
    auto a=p.resetForNewCircuit(true,Conn::Connected,0);
    ck("new circuit reset reschedules",!p.agentPaused&&a.timerArmed);
    ck("new circuit resume still owed",p.resumeOwed); }
  { PauseState p; p.inForeground=false; p.agentPaused=true;
    auto a=p.resetForNewCircuit(false,Conn::Connected,0);
    ck("new circuit reset no reschedule",!p.agentPaused&&!a.timerArmed); }
  { PauseState p; p.pauseSerial=7; p.agentPaused=true; p.resumeOwed=true;
    p.teardown();
    ck("teardown resets serial+flags",p.pauseSerial==0&&!p.agentPaused&&
       !p.resumeOwed&&!p.timerArmed); }
  /* handover coalescing */
  { HandoverState h;
    ck("handover rejected disconnected",
       h.request(Conn::Disconnected)==HandoverRequest::Rejected&&!h.pending);
    ck("handover rejected logging out",
       h.request(Conn::LoggingOut)==HandoverRequest::Rejected);
    ck("handover start owner",
       h.request(Conn::Connected)==HandoverRequest::StartOwner&&h.pending);
    ck("handover coalesced while owner",
       h.request(Conn::Reconnecting)==HandoverRequest::Coalesced&&h.pending);
    ck("consume pending once",h.consumePending()&&!h.consumePending());
    h.request(Conn::Connected);
    ck("should break probe on pending",h.shouldBreakProbe());
    h.teardown();
    ck("handover teardown clears",!h.pending&&!h.inProgress&&h.followUpsUsed==0); }
  { HandoverState h;
    ck("probe deadline +3000",h.probeDeadline(1000)==4000);
    ck("probe continue",h.probeWait(1000,4000,Conn::Connected,false)==ProbeWait::Continue);
    ck("probe answered",h.probeWait(1000,4000,Conn::Connected,true)==ProbeWait::Answered);
    ck("probe timeout",h.probeWait(4000,4000,Conn::Connected,false)==ProbeWait::TimedOut);
    ck("probe aborted state",h.probeWait(1000,4000,Conn::Disconnected,false)==ProbeWait::Aborted);
    h.pending=true;
    ck("probe breaks for pending first",
       h.probeWait(1000,4000,Conn::Connected,true)==ProbeWait::BreakForPending); }
  { HandoverState h;
    ck("after first answered sync",
       h.afterFirstProbe(Conn::Reconnecting,true)==HandoverStep::ConnectedSyncPause);
    ck("after first unanswered retry",
       h.afterFirstProbe(Conn::Connected,false)==HandoverStep::EnterReconnectingRetry);
    ck("after first invalid stop",
       h.afterFirstProbe(Conn::Disconnected,false)==HandoverStep::Stop);
    h.pending=true;
    ck("after first pending follow-up",
       h.afterFirstProbe(Conn::Connected,false)==HandoverStep::FollowUpRebind&&
       h.followUpsUsed==1); }
  { HandoverState h;
    ck("after retry answered sync",
       h.afterRetryProbe(Conn::Reconnecting,true,true)==HandoverStep::ConnectedSyncPause);
    ck("after retry failed rebind stale answer escalates",
       h.afterRetryProbe(Conn::Reconnecting,false,true)==HandoverStep::EscalateTeardown);
    ck("after retry unanswered escalates",
       h.afterRetryProbe(Conn::Reconnecting,true,false)==HandoverStep::EscalateTeardown);
    ck("after retry disconnected stops",
       h.afterRetryProbe(Conn::Disconnected,true,false)==HandoverStep::Stop);
    ck("after retry logging out stops",
       h.afterRetryProbe(Conn::LoggingOut,true,false)==HandoverStep::Stop); }
  { HandoverState h; h.followUpsUsed=kMaxHandoverFollowUps; h.pending=true;
    ck("follow-up bound escalates",
       h.afterFirstProbe(Conn::Connected,false)==HandoverStep::EscalateTeardown&&
       !h.pending);
    ck("follow-up cap value",kMaxHandoverFollowUps==4); }
  { HandoverState h; h.followUpsUsed=2;
    h.afterRetryProbe(Conn::Reconnecting,true,true);
    ck("answered resets follow-ups",h.followUpsUsed==0); }
  /* transition sync sites */
  ck("sync via handover",syncPauseOnTransition(Conn::Reconnecting,Conn::Connected,ConnectedVia::HandoverProbe));
  ck("sync via retry",syncPauseOnTransition(Conn::Reconnecting,Conn::Connected,ConnectedVia::HandoverRetry));
  ck("sync via recovery",syncPauseOnTransition(Conn::Reconnecting,Conn::Connected,ConnectedVia::UnresponsiveRecovery));
  ck("sync via collector",syncPauseOnTransition(Conn::Reconnecting,Conn::Connected,ConnectedVia::IncomingCollector));
  ck("no sync fresh login",!syncPauseOnTransition(Conn::Reconnecting,Conn::Connected,ConnectedVia::FreshLogin));
  ck("no sync teleport",!syncPauseOnTransition(Conn::Reconnecting,Conn::Connected,ConnectedVia::Teleport));
  ck("no sync wrong from",!syncPauseOnTransition(Conn::Connected,Conn::Connected,ConnectedVia::HandoverProbe));
  ck("no sync wrong to",!syncPauseOnTransition(Conn::Reconnecting,Conn::Reconnecting,ConnectedVia::HandoverProbe));
  /* rebind order */
  { const RebindSend s[]={RebindSend::UseCircuitCode,RebindSend::AgentResume,
      RebindSend::AgentUpdate,RebindSend::StartPingCheck,RebindSend::ChildAgentUpdate};
    ck("rebind order with resume",rebindOrderOk(s,5,true));
    ck("rebind order resume required",!rebindOrderOk(s,5,false)); }
  { const RebindSend s[]={RebindSend::UseCircuitCode,RebindSend::AgentUpdate,
      RebindSend::StartPingCheck,RebindSend::ChildAgentUpdate};
    ck("rebind order without resume",rebindOrderOk(s,4,false));
    ck("rebind order null rejected",!rebindOrderOk(nullptr,0,false)); }
  { const RebindSend s[]={RebindSend::AgentResume,RebindSend::UseCircuitCode,
      RebindSend::AgentUpdate,RebindSend::StartPingCheck,RebindSend::ChildAgentUpdate};
    ck("resume before circuit code rejected",!rebindOrderOk(s,5,true)); }
  /* linux translation + ABI */
  ck("clock boottime",std::strcmp(kClockSource,"CLOCK_BOOTTIME")==0);
  ck("pause/handover never persisted",!kPersistPauseState&&!kPersistHandoverState);
  ck("telemetry+notice strings",
     std::strcmp(kHandoverEscalatedTelemetry,"HANDOVER_RECONNECT_ESCALATED")==0&&
     std::strcmp(kHandoverNotice,"The simulator stopped responding")==0);
  { int64_t v=0; ck("abi constant",lp_c533_session_constant(0,&v)==LP_OK&&v==373);
    ck("abi constant latch",lp_c533_session_constant(2,&v)==LP_OK&&v==600);
    ck("abi constant bad",lp_c533_session_constant(99,&v)!=LP_OK);
    ck("abi constant null",lp_c533_session_constant(0,nullptr)!=LP_OK); }
  { const char* s=nullptr;
    ck("abi string",lp_c533_session_string(0,&s)==LP_OK&&
       std::strcmp(s,"include/linkpoint_linux/SitPauseHandover.h")==0);
    ck("abi string bad",lp_c533_session_string(9,&s)!=LP_OK); }
  { int32_t o=-1;
    ck("abi decision sync",lp_c533_session_decision(0,&o)==LP_OK&&o==1);
    ck("abi decision no-sync",lp_c533_session_decision(1,&o)==LP_OK&&o==0);
    ck("abi decision bad",lp_c533_session_decision(9,&o)!=LP_OK); }
  { int32_t o=-1;
    ck("abi plan",lp_c533_session_plan(1,1,1,1,1,1,1,1,1,1,&o)==LP_OK&&o==1);
    ck("abi plan false",lp_c533_session_plan(1,1,1,1,1,1,1,1,1,0,&o)==LP_OK&&o==0); }
  printf("%s sit_pause_handover failures=%d\n",fails?"FAIL":"PASS",fails);
  return fails?1:0;
}
