/* merge_queue_guardrails_harness — cycle 494
 * PR #264 bounded slice. */
#include "linkpoint_base.h"
#include "linkpoint_linux/MergeQueueGuardrails.h"
#include <cstdio>
#include <string>
using namespace linkpoint::mergeq;
static int checks=0,failures=0;
static void ck(const char*n,long long got,long long want){
  checks++;if(got!=want){failures++;
    std::printf("[FAIL] %s got %lld want %lld\n",n,got,want);}
  else std::printf("[ok] %s\n",n);}
static void cks(const char*n,const std::string&got,
                const char*want){ck(n,got==want?1:0,1);}
int main(){
  ck("pr files",kPrFiles,223);
  ck("pr add",kPrAdditions,20584);
  ck("pr del",kPrDeletions,21431);
  ck("workflows",kWorkflowsTouched,3);
  ck("required checks",kRequiredChecks,4);
  ck("timeout",kQueueTimeoutMinutes,60);
  ck("guardrail scripts",kGuardrailScripts,8);
  ck("defects",kDefectCount,8);
  cks("grouping",kGroupingStrategy,"ALLGREEN");
  cks("method",kMergeMethod,"SQUASH");
  cks("ref",kRulesetRef,"refs/heads/main");
  /* events */
  ck("parse pr",(int)parseEvent("pull_request"),0);
  ck("parse mg",(int)parseEvent("merge_group"),1);
  ck("parse push",(int)parseEvent("push"),2);
  ck("parse dispatch",
     (int)parseEvent("workflow_dispatch"),3);
  ck("parse schedule",(int)parseEvent("schedule"),4);
  ck("parse other",(int)parseEvent("release"),5);
  ck("parse empty",(int)parseEvent(""),5);
  cks("name mg",eventName(Event::MergeGroup),
      "merge_group");
  cks("name pr",eventName(Event::PullRequest),
      "pull_request");
  ck("reports pr",
     reportsRequiredChecks(Event::PullRequest)?1:0,1);
  ck("reports mg",
     reportsRequiredChecks(Event::MergeGroup)?1:0,1);
  ck("reports push",
     reportsRequiredChecks(Event::Push)?1:0,0);
  ck("reports dispatch",
     reportsRequiredChecks(
       Event::WorkflowDispatch)?1:0,0);
  ck("ci dispatch",ciTriggers(
       Event::WorkflowDispatch)?1:0,1);
  ck("ci mg",ciTriggers(Event::MergeGroup)?1:0,1);
  ck("ci push",ciTriggers(Event::Push)?1:0,0);
  ck("ci schedule",ciTriggers(Event::Schedule)?1:0,0);
  ck("opensim mg",
     opensimTriggers(Event::MergeGroup)?1:0,1);
  ck("opensim push",opensimTriggers(Event::Push)?1:0,1);
  ck("opensim schedule",
     opensimTriggers(Event::Schedule)?1:0,1);
  ck("opensim dispatch",opensimTriggers(
       Event::WorkflowDispatch)?1:0,0);
  ck("diff checkout mg",
     needsDiffCheckout(Event::MergeGroup)?1:0,1);
  ck("diff checkout pr",
     needsDiffCheckout(Event::PullRequest)?1:0,1);
  ck("diff checkout push",
     needsDiffCheckout(Event::Push)?1:0,1);
  ck("diff checkout schedule",
     needsDiffCheckout(Event::Schedule)?1:0,0);
  /* sha helpers */
  const std::string sha(40,'a'),zero(40,'0');
  ck("sha40 ok",isSha40(sha)?1:0,1);
  ck("sha40 short",isSha40("abc")?1:0,0);
  ck("sha40 nonhex",isSha40(std::string(40,'z'))?1:0,0);
  ck("sha40 empty",isSha40("")?1:0,0);
  ck("zero ok",isZeroSha(zero)?1:0,1);
  ck("zero no",isZeroSha(sha)?1:0,0);
  ck("zero short",isZeroSha("000")?1:0,0);
  /* ratchet base selection */
  BaseInputs in;
  in.event=Event::PullRequest;in.prBase="base1";
  in.prHead="head1";in.headParent2IsPrHead=true;
  auto c=ratchetBase(in);
  ck("ratchet pr kind",(int)c.kind,0);
  cks("ratchet pr sha",c.sha,"base1");
  ck("ratchet pr fetch",c.fetchFirst?1:0,1);
  in.basePresentLocally=true;c=ratchetBase(in);
  ck("ratchet pr nofetch",c.fetchFirst?1:0,0);
  in.headParent2IsPrHead=false;
  in.headParentPresent=true;c=ratchetBase(in);
  ck("ratchet pr nonmerge falls through",
     (int)c.kind,3);
  in.event=Event::MergeGroup;
  in.mergeGroupBase="mgbase";in.basePresentLocally=false;
  c=ratchetBase(in);
  ck("ratchet mg kind",(int)c.kind,1);
  cks("ratchet mg sha",c.sha,"mgbase");
  ck("ratchet mg fetch",c.fetchFirst?1:0,1);
  in.basePresentLocally=true;c=ratchetBase(in);
  ck("ratchet mg nofetch",c.fetchFirst?1:0,0);
  in.mergeGroupBase="";c=ratchetBase(in);
  ck("ratchet mg empty falls through",(int)c.kind,3);
  in.event=Event::Push;in.pushBefore=sha;
  in.pushBeforePresent=true;c=ratchetBase(in);
  ck("ratchet push kind",(int)c.kind,2);
  cks("ratchet push sha",c.sha,sha.c_str());
  ck("ratchet push nofetch",c.fetchFirst?1:0,0);
  in.pushBefore=zero;c=ratchetBase(in);
  ck("ratchet push zero rejected",(int)c.kind,3);
  in.pushBefore=sha;in.pushBeforePresent=false;
  c=ratchetBase(in);
  ck("ratchet push absent falls through",(int)c.kind,3);
  in.headParentPresent=false;c=ratchetBase(in);
  ck("ratchet none",(int)c.kind,4);
  ck("ratchet none nofetch",c.fetchFirst?1:0,0);
  /* merge_group arm precedes push arm */
  in.event=Event::MergeGroup;in.mergeGroupBase="mg2";
  in.pushBefore=sha;in.pushBeforePresent=true;
  c=ratchetBase(in);
  ck("ratchet mg before push",(int)c.kind,1);
  /* diff base */
  auto d=diffBase(Event::PullRequest,"pb","mb","bf","hs");
  cks("diff pr base",d.base,"pb");
  cks("diff pr target",d.target,"HEAD");
  d=diffBase(Event::MergeGroup,"pb","mb","bf","hs");
  cks("diff mg base",d.base,"mb");
  cks("diff mg target",d.target,"HEAD");
  d=diffBase(Event::Push,"pb","mb","bf","hs");
  cks("diff push base",d.base,"bf");
  cks("diff push target",d.target,"hs");
  /* gate */
  ck("gate passed",gatePasses(JobOutcome::Passed)?1:0,1);
  ck("gate skipped",gatePasses(
       JobOutcome::SkippedIntentional)?1:0,1);
  ck("gate failed",gatePasses(JobOutcome::Failed)?1:0,0);
  ck("gate cancelled fails closed",
     gatePasses(JobOutcome::Cancelled)?1:0,0);
  /* ruleset */
  Ruleset r;
  ck("ruleset clean",rulesetIssues(r),0);
  ck("ruleset ready",queueReady(r)?1:0,1);
  r.mergeQueue=false;
  ck("ruleset no queue",rulesetIssues(r),32);
  r.mergeQueue=true;r.checksTriggerBoth=false;
  ck("ruleset checks one trigger",rulesetIssues(r),16);
  r.checksTriggerBoth=true;r.grouping="HEADGREEN";
  ck("ruleset grouping",rulesetIssues(r),64);
  r.grouping=kGroupingStrategy;r.method="MERGE";
  ck("ruleset method",rulesetIssues(r),128);
  r.method=kMergeMethod;r.timeoutMinutes=30;
  ck("ruleset timeout",rulesetIssues(r),256);
  r.timeoutMinutes=60;r.requiredChecks=3;
  ck("ruleset check count",rulesetIssues(r),512);
  r.requiredChecks=4;r.bypassActorsEmpty=false;
  ck("ruleset bypass",rulesetIssues(r),2);
  r.bypassActorsEmpty=true;r.strictUpToDate=false;
  ck("ruleset strict",rulesetIssues(r),8);
  r.strictUpToDate=true;r.noForcePush=false;
  ck("ruleset force",rulesetIssues(r),1);
  r.noForcePush=true;r.prRequired=false;
  ck("ruleset pr",rulesetIssues(r),4);
  auto names=requiredChecks();
  ck("check names count",(long long)names.size(),4);
  cks("check name gate",names[3],"OpenSim Live Gate");
  ck("check name verify prefix",
     names[0].rfind("verify / ",0)==0?1:0,1);
  /* pinned actions */
  ck("pin checkout",isPinnedActionRef(kCheckoutPin)?1:0,1);
  ck("pin tag rejected",
     isPinnedActionRef("actions/checkout@v5")?1:0,0);
  ck("pin branch rejected",
     isPinnedActionRef("actions/checkout@main")?1:0,0);
  ck("pin short rejected",
     isPinnedActionRef("actions/checkout@fbc6f39")?1:0,0);
  ck("pin no owner rejected",
     isPinnedActionRef("checkout@"+sha)?1:0,0);
  ck("pin no at rejected",
     isPinnedActionRef("actions/checkout")?1:0,0);
  /* plan */
  ck("plan ok",planOk(1,1,1,1,1,1,1,1,1,1)?1:0,1);
  ck("plan missing",planOk(1,1,1,1,1,1,0,1,1,1)?1:0,0);
  /* C ABI */
  int64_t v=0;const char*str=nullptr;int32_t out=0;
  ck("abi const",lp_c494_mergeq_constant(0,&v),LP_OK);
  ck("abi const files",(long long)v,223);
  ck("abi const oob",lp_c494_mergeq_constant(99,&v),
     LP_INVALID_ARGUMENT);
  ck("abi string",lp_c494_mergeq_string(1,&str),LP_OK);
  cks("abi harness name",str?str:"",
      "merge_queue_guardrails_harness");
  ck("abi event",lp_c494_mergeq_event(1,&out),LP_OK);
  ck("abi event mg reports",out,1);
  ck("abi event push",lp_c494_mergeq_event(2,&out),LP_OK);
  ck("abi event push no report",out,0);
  ck("abi gate",lp_c494_mergeq_gate(1,&out),LP_OK);
  ck("abi gate skipped",out,1);
  ck("abi gate failed",lp_c494_mergeq_gate(2,&out),LP_OK);
  ck("abi gate failed val",out,0);
  ck("abi plan",lp_c494_mergeq_plan(1,1,1,1,1,1,1,1,1,1,
     &out),LP_OK);
  ck("abi plan ok",out,1);
  std::printf("%d checks, %d failures\n",checks,failures);
  return failures?1:0;
}
