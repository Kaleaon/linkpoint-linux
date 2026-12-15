/* Mirror cycle 612 harness: TeleportFailurePolicy. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_linux/TeleportFailurePolicy.h"
#include "linkpoint_base.h"
using namespace linkpoint::teleportfailure;
static int ok = 0, fail = 0;
static void ck(const char* n, long long got, long long want) {
  if (got == want) { ok++; std::printf("  [ok] %s\n", n); }
  else { fail++; std::printf("  [FAIL] %s got=%lld want=%lld\n", n, got, want); }
}
static std::string slurp(const char* p) {
  std::ifstream in(p); std::stringstream ss; ss << in.rdbuf(); return ss.str();
}
int main() {
  ck("cycle", kCycle, 612);
  ck("pr", kPr, 851);
  ck("origin files", kOriginFiles, 16);
  ck("origin +327", kOriginAdditions, 327);
  ck("origin -2", kOriginDeletions, 2);
  ck("merge sha len", (long long)std::string(kMergeSha).size(), 40);
  ck("head sha len", (long long)std::string(kHeadSha).size(), 40);
  ck("canonical codes", (long long)table().size(), kCanonicalCodes);
  ck("prose fragments", (long long)proseFragments().size(), kProseFragments);
  ck("localized rows 55", (long long)localizedTable().size(), 55);
  /* D-1 new five + aliases + normalization */
  struct V { const char* raw; const char* code; };
  const V vs[] = {
      {"invalid_tport", "invalid_tport"},
      {"INVALID-TELEPORT", "invalid_tport"},
      {" teleport invalid ", "invalid_tport"},
      {"no_response", "no_response"},
      {"no-reply", "no_response"},
      {"destination no response", "no_response"},
      {"couldnt_start_teleport", "couldnt_start_teleport"},
      {"could_not_start_teleport", "couldnt_start_teleport"},
      {"failed_to_start_teleport", "couldnt_start_teleport"},
      {"too_many_requests", "too_many_requests"},
      {"teleport_throttled", "too_many_requests"},
      {"rate_limited", "too_many_requests"},
      {"no_home", "no_home"},
      {"home_not_set", "no_home"},
      {"no_host", "no_host"},
      {"landmark_not_found", "landmark_not_found"},
      {"region_full", "region_full"},
      {"access_denied", "access_denied"},
      {"maturity_restricted", "maturity_restricted"},
      {"payment_info_required", "payment_info_required"},
      {"in_progress", "in_progress"},
      {"cancelled", "cancelled"},
  };
  for (const V& v : vs) {
    Classified c = classifyFailure(v.raw);
    ck("classify code", c.reasonCode && *c.reasonCode == v.code, 1);
    ck("classify expected", c.expectedUserError, 1);
    /* cancelled is an English word in its own message;
     * every underscored canonical token must be absent. */
    ck("raw token not in message",
       std::string(v.code) == "cancelled" ||
           c.message.find(v.code) == std::string::npos, 1);
    ck("no auto-report", shouldAutoReport(c), 0);
    ck("localization key present",
       localizationKey(c.reasonCode).has_value(), 1);
  }
  /* empty / unknown / prose */
  { Classified c = classifyFailure("  ");
    ck("empty message", c.message == "Unable to complete teleport.", 1);
    ck("empty no code", c.reasonCode.has_value(), 0);
    ck("empty not expected", c.expectedUserError, 0);
    ck("empty auto-reports", shouldAutoReport(c), 1); }
  { Classified c = classifyFailure("Unexpected internal sim failure 0x42");
    ck("unknown verbatim", c.message == "Unexpected internal sim failure 0x42", 1);
    ck("unknown no code", c.reasonCode.has_value(), 0);
    ck("unknown auto-reports", shouldAutoReport(c), 1);
    ck("unknown no loc key", localizationKey(c.reasonCode).has_value(), 0);
    ck("unknown localized = verbatim",
       localizedMessage(c, "fr") == c.message, 1); }
  { Classified c = classifyFailure("Sorry, the region is full right now");
    ck("prose expected", c.expectedUserError, 1);
    ck("prose no code", c.reasonCode.has_value(), 0);
    ck("prose no auto-report", shouldAutoReport(c), 0); }
  /* defect (a) pinned: apostrophe not folded */
  { Classified c = classifyFailure("couldn't_start_teleport");
    ck("apostrophe falls through", c.reasonCode.has_value(), 0); }
  /* D-2 localization: all 11 locales x 5 new keys */
  const char* locales[] = {"en","ar","de","es","fr","it","ja","ko","pt_BR","ru","zh_CN"};
  const char* raws[] = {"invalid_tport","no_response","couldnt_start_teleport","too_many_requests","no_home"};
  for (const char* raw : raws) {
    Classified c = classifyFailure(raw);
    for (const char* loc : locales) {
      std::string m = localizedMessage(c, loc);
      ck("localized nonempty", !m.empty(), 1);
      ck("localized not raw token", m.find(raw) == std::string::npos, 1);
    }
    ck("en localized = canonical", localizedMessage(c, "en") == c.message, 1);
    ck("unknown locale -> en", localizedMessage(c, "xx_YY") == c.message, 1);
  }
  { Classified c = classifyFailure("invalid_tport");
    ck("fr_CA -> fr", localizedMessage(c, "fr_CA") == localizedMessage(c, "fr"), 1);
    ck("fr-CA hyphen", localizedMessage(c, "fr-CA") == localizedMessage(c, "fr"), 1);
    ck("pt -> pt_BR", localizedMessage(c, "pt") == localizedMessage(c, "pt_BR"), 1);
    ck("zh -> zh_CN", localizedMessage(c, "zh") == localizedMessage(c, "zh_CN"), 1);
    ck("key invalid", *localizationKey(c.reasonCode) == "teleport_error_invalid_tport", 1); }
  { Classified c = classifyFailure("couldnt_start_teleport");
    ck("key couldnt", *localizationKey(c.reasonCode) == "teleport_error_couldnt_start", 1); }
  /* D-3 auto-report matrix */
  ck("report unknown connected", shouldAutoReport(false,false,false,"x"), 1);
  ck("suppress expected", shouldAutoReport(true,false,false,"x"), 0);
  ck("suppress transient", shouldAutoReport(false,true,false,"x"), 0);
  ck("suppress reconnect circuit",
     shouldAutoReport(false,false,true,"The simulator did not answer the circuit request"), 0);
  ck("reconnect other text reports",
     shouldAutoReport(false,false,true,"other"), 1);
  /* D-4 dismiss guard */
  ck("dismiss same attempt clears", clearOnDismiss(7, 7), 1);
  ck("dismiss newer survives", clearOnDismiss(8, 7), 0);
  ck("dismiss none", clearOnDismiss(std::nullopt, 7), 0);
  ck("dismiss legacy 0==0 pinned", clearOnDismiss(0, 0), 1);
  /* D-5 arrival ordering */
  for (int promoted = 0; promoted < 2; promoted++)
    for (int children : {0, 1, 3}) {
      ArrivalPlan p = arrivalPlan(promoted, children, 0x1234);
      ck("arrival ordering ok", arrivalOrderingOk(p), 1);
      ck("snapshot before complete",
         stepIndex(p, ArrivalStep::Snapshot) <
             stepIndex(p, ArrivalStep::CompleteAgentMovement), 1);
      ck("encode before complete",
         stepIndex(p, ArrivalStep::EncodeInitial) <
             stepIndex(p, ArrivalStep::CompleteAgentMovement), 1);
      ck("initial flags kept", (long long)p.initialFlags, 0x1234);
      ck("child flags zero", (long long)p.childFlags, 0);
      ck("use-circuit iff fresh",
         stepIndex(p, ArrivalStep::UseCircuitCode) >= 0, !promoted);
    }
  { ArrivalPlan bad = arrivalPlan(false, 0, 0);
    bad.steps = {ArrivalStep::CompleteAgentMovement,
                 ArrivalStep::Snapshot, ArrivalStep::EncodeInitial,
                 ArrivalStep::SendInitial, ArrivalStep::RecordSent,
                 ArrivalStep::SyncAlwaysRun};
    ck("late snapshot rejected", arrivalOrderingOk(bad), 0); }
  /* D-6 post-crossing */
  { CrossingOutcome o = postCrossingFailure("invalid_tport");
    ck("crossing phase failed", o.phaseFailed, 1);
    ck("crossing still connected", o.stillConnected, 1);
    ck("crossing region unchanged", o.regionUnchanged, 1);
    ck("crossing code", o.classified.reasonCode &&
       *o.classified.reasonCode == "invalid_tport", 1);
    ck("notice prefix", o.classified.noticeText().rfind("Teleport failed: ", 0) == 0, 1);
    ck("notice no raw token",
       o.classified.noticeText().find("invalid_tport") == std::string::npos, 1); }
  /* D-7 Qt entry wiring present in real sources */
  { std::string sc = slurp("src/SessionController.cpp");
    std::string sch = slurp("include/linkpoint_linux/SessionController.h");
    std::string main_cpp = slurp("src/main.cpp");
    ck("slot declared", sch.find("reportTeleportFailure") != std::string::npos, 1);
    ck("signal declared", sch.find("teleportFailureNotice") != std::string::npos, 1);
    ck("slot classifies", sc.find("classifyFailure") != std::string::npos, 1);
    ck("slot canonical c632", sc.find("tf::localizedMessage") == std::string::npos, 1);
    ck("slot auto-report", sc.find("shouldAutoReport") != std::string::npos, 1);
    ck("main status bar", main_cpp.find("statusBar()->showMessage") != std::string::npos, 1);
    ck("main connects notice", main_cpp.find("teleportFailureNotice") != std::string::npos, 1); }
  ck("defects pinned", defectsNotCopied(), 1);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1), 1);
  ck("plan fail closed", planOk(1,1,1,1,1,1,1,1,1,0), 0);
  /* ABI */
  { int64_t v = 0; const char* str = nullptr; int32_t d = 0;
    ck("abi const cycle", lp_c612_teleportfailure_constant(1, &v) == LP_OK && v == 612, 1);
    ck("abi const null", lp_c612_teleportfailure_constant(0, nullptr) != LP_OK, 1);
    ck("abi const oob", lp_c612_teleportfailure_constant(99, &v) != LP_OK, 1);
    ck("abi string", lp_c612_teleportfailure_string(1, &str) == LP_OK &&
       std::string(str) == "teleport_failure_policy_harness", 1);
    ck("abi string oob", lp_c612_teleportfailure_string(99, &str) != LP_OK, 1);
    for (int i = 0; i < 4; i++)
      ck("abi decision", lp_c612_teleportfailure_decision(i, &d) == LP_OK && d == 1, 1);
    ck("abi decision oob", lp_c612_teleportfailure_decision(99, &d) != LP_OK, 1);
    ck("abi plan", lp_c612_teleportfailure_plan(1,1,1,1,1,1,1,1,1,1,&d) == LP_OK && d == 1, 1);
    ck("abi plan fail", lp_c612_teleportfailure_plan(1,1,1,1,1,1,1,1,1,0,&d) == LP_OK && d == 0, 1);
  }
  std::printf("teleport_failure_policy: %d [ok], %d [FAIL]\n", ok, fail);
  return fail ? 1 : 0;
}
