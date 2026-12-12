#pragma once
/* MergeQueueGuardrails — mirror cycle 494 (Linux):
 * Android PR #264 "fix(ci): restore broken build,
 * re-enforce guardrails, and enable Merge Queue"
 * (merge 8fe5468bfb05e6544f3dbd8a1b9c92ca761fdc7d,
 * head b796baa7, base f1e2af0f, 223 files
 * +20584/-21431). Exact via PAT gh.py
 * GH_LIMIT=10000000 pulls/264 + files (3 pages,
 * all 223 entries read).
 * SPLIT (restore/tooling vs substantive): the bulk
 * is restore + ktlint reformat — blank-line/import
 * reordering across ~119 src + 95 test files,
 * gradle/verification-keyring.keys 2939/2938,
 * ViewerSession/ViewerHost/WorldScreen reformats,
 * localization/lint restore, .editorconfig rule
 * disables, SDK 37.2 bump, dependabot ignore
 * removal. That territory is already mirrored
 * (c450 manifest, c451, c452 version, c457/c458/
 * c487 localization, c466 exec-bit) and is NOT
 * re-landed here. The ONE bounded substantive
 * slice not mirrored in cycles <=493 is Merge
 * Queue support: merge_group triggers, base_sha
 * diff/ratchet selection, and the ruleset
 * merge_queue rule. Linux had no .github/ and no
 * merge_group anywhere before this cycle.
 * Qt-free contract; CI/ruleset wiring PENDING
 * (labelled) — no workflow file is claimed live,
 * no ruleset is claimed applied server-side.
 * Linux params (TRANSLATE, never copy Android
 * jobs): one ci.yml (pull_request + merge_group +
 * workflow_dispatch) running the g++ ASan/UBSan
 * harness suite as the required check, a Qt6/
 * Filament job labelled pending until the distro
 * toolchain exists, fetch-depth 0 for diffing,
 * pinned action SHAs, no secrets on queue runs.
 * Never invent protocol behaviour. */
#include <cctype>
#include <string>
#include <vector>
namespace linkpoint::mergeq {
inline constexpr int kPrFiles=223,kPrAdditions=20584;
inline constexpr int kPrDeletions=21431;
inline constexpr int kWorkflowsTouched=3;
inline constexpr int kRequiredChecks=4;
inline constexpr int kQueueTimeoutMinutes=60;
inline constexpr int kGuardrailScripts=8;
inline constexpr int kDefectCount=8;
inline const char* kGroupingStrategy="ALLGREEN";
inline const char* kMergeMethod="SQUASH";
inline const char* kRulesetRef="refs/heads/main";
inline const char* kCheckoutPin=
  "actions/checkout@"
  "fbc6f3992d24b796d5a048ff273f7fcc4a7b6c09";
/* D-C494-1 events (ci.yml / opensim-live.yml
 * exact): required-check workflows trigger on
 * pull_request AND merge_group, so a queued PR
 * still reports every required check; ci also
 * keeps workflow_dispatch, opensim-live also
 * push-to-main + schedule. An event that only
 * fires on pull_request would stall the queue
 * (checks never report), which is the defect
 * this slice exists to prevent. */
enum class Event{PullRequest,MergeGroup,Push,
  WorkflowDispatch,Schedule,Other};
inline Event parseEvent(const std::string&s){
  if(s=="pull_request")return Event::PullRequest;
  if(s=="merge_group")return Event::MergeGroup;
  if(s=="push")return Event::Push;
  if(s=="workflow_dispatch")
    return Event::WorkflowDispatch;
  if(s=="schedule")return Event::Schedule;
  return Event::Other;}
inline const char* eventName(Event e){
  switch(e){
    case Event::PullRequest:return "pull_request";
    case Event::MergeGroup:return "merge_group";
    case Event::Push:return "push";
    case Event::WorkflowDispatch:
      return "workflow_dispatch";
    case Event::Schedule:return "schedule";
    default:return "other";}}
inline bool reportsRequiredChecks(Event e){
  return e==Event::PullRequest||
         e==Event::MergeGroup;}
inline bool ciTriggers(Event e){
  return reportsRequiredChecks(e)||
         e==Event::WorkflowDispatch;}
inline bool opensimTriggers(Event e){
  return reportsRequiredChecks(e)||
         e==Event::Push||e==Event::Schedule;}
/* Change-detection checkout (fetch-depth: 0) runs
 * for pull_request, merge_group and push only —
 * schedule/dispatch have no diff base. */
inline bool needsDiffCheckout(Event e){
  return e==Event::PullRequest||
         e==Event::MergeGroup||e==Event::Push;}
inline bool isSha40(const std::string&s){
  if(s.size()!=40)return false;
  for(unsigned char c:s)
    if(!std::isxdigit(c))return false;
  return true;}
inline bool isZeroSha(const std::string&s){
  if(s.size()!=40)return false;
  for(char c:s)if(c!='0')return false;
  return true;}
/* D-C494-2 ratchet base selection
 * (reusable-verify.yml exact order): pull_request
 * with a head sha whose HEAD^2 equals that head
 * (merge-commit shape) ratchets from the PR base,
 * fetching it if absent locally; else merge_group
 * with a base_sha ratchets from merge_group
 * .base_sha, fetching if absent; else push with
 * a non-zero before sha present locally ratchets
 * from before; else HEAD~1 if present; else
 * none. The merge_group arm sits BEFORE the push
 * arm so queue runs never diff against a stale
 * push baseline. */
enum class BaseKind{PrBase,MergeGroupBase,
  PushBefore,HeadParent,None};
struct BaseInputs{
  Event event=Event::Other;
  std::string prBase,prHead,mergeGroupBase;
  std::string pushBefore;
  bool headParent2IsPrHead=false;
  bool basePresentLocally=false;
  bool pushBeforePresent=false;
  bool headParentPresent=false;};
struct BaseChoice{
  BaseKind kind=BaseKind::None;
  std::string sha;bool fetchFirst=false;};
inline BaseChoice ratchetBase(const BaseInputs&in){
  if(in.event==Event::PullRequest&&
     !in.prHead.empty()&&in.headParent2IsPrHead)
    return {BaseKind::PrBase,in.prBase,
            !in.basePresentLocally};
  if(in.event==Event::MergeGroup&&
     !in.mergeGroupBase.empty())
    return {BaseKind::MergeGroupBase,
            in.mergeGroupBase,
            !in.basePresentLocally};
  if(in.event==Event::Push&&
     !in.pushBefore.empty()&&
     !isZeroSha(in.pushBefore)&&
     in.pushBeforePresent)
    return {BaseKind::PushBefore,in.pushBefore,
            false};
  if(in.headParentPresent)
    return {BaseKind::HeadParent,"HEAD~1",false};
  return {};}
/* D-C494-3 OpenSim diff base (opensim-live.yml
 * exact): pull_request diffs pr.base..HEAD,
 * merge_group diffs merge_group.base_sha..HEAD,
 * everything else diffs before..HEAD_SHA. The
 * target ref is HEAD for PR/queue (the synthetic
 * merge commit) and the pushed sha for push. */
struct DiffChoice{std::string base,target;};
inline DiffChoice diffBase(Event e,
    const std::string&prBase,
    const std::string&mergeGroupBase,
    const std::string&pushBefore,
    const std::string&headSha){
  if(e==Event::PullRequest)return {prBase,"HEAD"};
  if(e==Event::MergeGroup)
    return {mergeGroupBase,"HEAD"};
  return {pushBefore,headSha};}
/* D-C494-4 always-reporting gate (OpenSim Live
 * Gate exact): the gate job runs if: always() and
 * reports success when the gated job passed OR
 * was intentionally skipped (docs/app-only), so
 * branch protection and the queue can require it
 * without stalling. Failure never passes.
 * Cancelled is unspecified upstream; here it
 * fails closed (defect list). */
enum class JobOutcome{Passed,SkippedIntentional,
  Failed,Cancelled};
inline bool gatePasses(JobOutcome o){
  return o==JobOutcome::Passed||
         o==JobOutcome::SkippedIntentional;}
/* D-C494-5 ruleset (docs/AUTO-PUBLISH.md exact):
 * refs/heads/main, no direct/force pushes or
 * deletion, bypass_actors empty, PRs required,
 * strict up-to-date checks, four required checks
 * each triggered on pull_request + merge_group,
 * plus the merge_queue rule ALLGREEN / SQUASH /
 * 60-minute check-response timeout. Validation
 * returns an issue bitmask; 0 = queue-ready. */
struct Ruleset{
  bool noDirectPush=true,noForcePush=true;
  bool noDeletion=true,bypassActorsEmpty=true;
  bool prRequired=true,strictUpToDate=true;
  bool checksTriggerBoth=true;
  bool mergeQueue=true;
  std::string grouping=kGroupingStrategy;
  std::string method=kMergeMethod;
  int timeoutMinutes=kQueueTimeoutMinutes;
  int requiredChecks=kRequiredChecks;};
inline int rulesetIssues(const Ruleset&r){
  int issues=0;
  if(!r.noDirectPush||!r.noForcePush||
     !r.noDeletion)issues|=1;
  if(!r.bypassActorsEmpty)issues|=2;
  if(!r.prRequired)issues|=4;
  if(!r.strictUpToDate)issues|=8;
  if(!r.checksTriggerBoth)issues|=16;
  if(!r.mergeQueue)issues|=32;
  if(r.grouping!=kGroupingStrategy)issues|=64;
  if(r.method!=kMergeMethod)issues|=128;
  if(r.timeoutMinutes!=kQueueTimeoutMinutes)
    issues|=256;
  if(r.requiredChecks!=kRequiredChecks)
    issues|=512;
  return issues;}
inline bool queueReady(const Ruleset&r){
  return rulesetIssues(r)==0;}
/* Required check names (AGENTS.md exact, four):
 * three verify jobs + the always-reporting gate.
 * The PR body summary names only three — the
 * AGENTS/AUTO-PUBLISH list governs (defects). */
inline std::vector<std::string> requiredChecks(){
  return {"verify / Core & MockGrid JVM Tests",
    "verify / Android App Unit Tests & Lint",
    "verify / Android App Debug & Release APKs",
    "OpenSim Live Gate"};}
/* D-C494-6 pinned actions (guardrail exact):
 * every external action ref is owner/repo@<40-hex
 * sha> with a version comment; tags (v5), branch
 * names and short shas are rejected. The queue
 * runs the same pinned refs as PR runs — no
 * floating ref may enter through merge_group. */
inline bool isPinnedActionRef(const std::string&s){
  auto at=s.rfind('@');
  if(at==std::string::npos||at==0)return false;
  if(s.find('/')==std::string::npos)return false;
  return isSha40(s.substr(at+1));}
/* Linux translation plan: ci.yml triggers, harness
 * required check, Qt job pending-labelled, pinned
 * actions, fetch-depth 0, no secrets on queue,
 * ruleset applied + verified, gate always-reports,
 * exec-bit guardrails, docs-only fast path. */
struct LinuxPlan{
  bool ciTriggers=false,harnessCheck=false;
  bool qtPendingLabelled=false,pinned=false;
  bool fetchDepth0=false,noQueueSecrets=false;
  bool rulesetApplied=false,gateAlways=false;
  bool execBitGuard=false,docsFastPath=false;};
inline bool planOk(bool a,bool b,bool c,bool d,
    bool e,bool f,bool g,bool h,bool i,bool j){
  LinuxPlan p{a,b,c,d,e,f,g,h,i,j};
  return p.ciTriggers&&p.harnessCheck&&
    p.qtPendingLabelled&&p.pinned&&p.fetchDepth0&&
    p.noQueueSecrets&&p.rulesetApplied&&
    p.gateAlways&&p.execBitGuard&&p.docsFastPath;}
/* Defects NOT copied (recorded): (a) dependabot
 * compose-bom/coil ignores dropped in the same
 * PR that bumps compileSdk — re-red risk carried
 * silently; (b) AGENTS.md states targetSdk 37 in
 * one line and 35 in another; (c) .editorconfig
 * disables seven ktlint rules + max_line_length
 * while the PR claims guardrails re-enforced;
 * (d) merge_queue is documented only — no
 * ruleset file changes in the 223, so nothing
 * server-side is proven applied; (e) PR ratchet
 * requires HEAD^2 == pr head, else silently
 * falls through to HEAD~1; (f) OpenSim else-arm
 * diffs schedule/dispatch as if push (empty
 * before); (g) gate cancelled outcome
 * unspecified upstream; (h) PR body lists three
 * required checks, AGENTS/AUTO-PUBLISH four. */
} // namespace linkpoint::mergeq
