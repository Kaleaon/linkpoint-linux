/* Mirror cycle 543 harness: PR #363 passwordless
 * local-simulator auto-start. Behavioural, no
 * source-string checks, no sockets. */
#include "linkpoint_linux/LocalSimAutoStart.h"
#include "linkpoint_base.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
using namespace linkpoint::localsim;
static int fails = 0;
static void ck(const char* n, bool ok) {
  printf("[%s] %s\n", ok ? "ok" : "FAIL", n);
  if (!ok) fails++;
}
static SubmitInput base(const char* key) {
  SubmitInput in;
  in.gridLabel = key;
  in.name = "Alex Resident";
  in.password = "";
  in.tosAccepted = false;
  in.requiresTos = requiresTermsAcceptance(key);
  in.passwordOptional = isPasswordOptional(key);
  return in;
}
int main() {
  ck("pr shape", kPrNumber == 363 && kPrFiles == 4 &&
                     kPrAdd == 148 && kPrDel == 10 &&
                     kPrCommits == 1);
  ck("merge sha", std::strcmp(kMergeSha,
      "bbf7a101eb8aafb9d606f55a641667fac1604440") == 0);
  ck("head sha", std::strcmp(kHeadSha,
      "0abf714ddb3b23e877e54fe02bd78ee88f2e7241") == 0);
  ck("base sha", std::strcmp(kBaseSha,
      "bfc2a50d3709cd1995047a3cbf16829ca5e51e1e") == 0);
  ck("defects 8", kDefectCount == 8);
  ck("timeout const", kStartTimeoutMs == 10000);
  ck("timeout msg", timeoutMessage(10000) ==
                        kTimeoutMessage);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1,1,1) &&
                    !planOk(1,1,1,1,1,1,1,1,1,0));
  /* D1 optional in every state, local only */
  ck("optional stopped",
     isPasswordOptional("local", SimState::Stopped));
  ck("optional starting",
     isPasswordOptional("local", SimState::Starting));
  ck("optional hosting",
     isPasswordOptional("local", SimState::Hosting));
  ck("optional failed",
     isPasswordOptional("local", SimState::Failed));
  ck("agni required", !isPasswordOptional("agni"));
  ck("aditi required", !isPasswordOptional("aditi"));
  ck("osgrid required", !isPasswordOptional("osgrid"));
  ck("custom required",
     !isPasswordOptional("custom-grid-1234"));
  ck("case exact", !isPasswordOptional("Local"));
  ck("tos complement",
     !requiresTermsAcceptance("local") &&
     requiresTermsAcceptance("agni"));
  ck("label optional",
     std::strcmp(passwordLabel("local"),
                 "Password (optional)") == 0 &&
     std::strcmp(passwordLabelKey("local"),
                 "shell_login_password_optional") == 0);
  ck("label external",
     std::strcmp(passwordLabel("agni"), "Password") == 0 &&
     std::strcmp(passwordLabelKey("agni"),
                 "shell_login_password") == 0);
  /* D2 submit blocker Android vectors + ordering */
  ck("local blank submits", canSubmitLogin(base("local")));
  {
    auto in = base("agni"); in.tosAccepted = true;
    ck("external blank blocked", !canSubmitLogin(in));
    ck("external blank reason",
       submitBlockerReason(in) ==
           "Enter your password to log in.");
    in.password = "pw";
    ck("external with pw submits", canSubmitLogin(in));
  }
  {
    auto in = base("local"); in.ui = LoginUi::Working;
    ck("working first",
       submitBlockerReason(in).rfind("Signing in", 0) == 0);
    in = base("agni"); in.name = "  ";
    ck("blank both reason", submitBlockerReason(in) ==
        "Enter your avatar name and password to log in.");
    in = base("local"); in.name = "";
    ck("local blank name reason",
       submitBlockerReason(in) ==
           "Enter your avatar name to log in.");
    in = base("local"); in.customStartMode = true;
    ck("custom destination blocks",
       !canSubmitLogin(in));
    in.hasSelectedDestination = true;
    ck("destination chosen submits", canSubmitLogin(in));
    in = base("agni"); in.password = "pw";
    ck("tos label reason", submitBlockerReason(in) ==
        "Accept agni Terms of Service to log in.");
    in.gridLabel = "  ";
    ck("tos generic reason", submitBlockerReason(in) ==
        "Accept the grid Terms of Service to log in.");
    in = base("agni"); in.password = "pw";
    in.tosAccepted = true; in.ui = LoginUi::NeedsMfa;
    ck("mfa empty blocks", !canSubmitLogin(in));
    in.mfaInput = "12 34-56";
    ck("mfa filled submits", canSubmitLogin(in));
    in.mfaInput = "!!!";
    ck("mfa sanitized empty blocks", !canSubmitLogin(in));
  }
  ck("mfa sanitize", sanitizeMfaToken("a!b c-d") == "ab c-d");
  ck("mfa sanitize cap",
     sanitizeMfaToken(std::string(40, '7')).size() == 32);
  /* D3 reconnect */
  ck("reconnect local blank",
     canReconnect(false, "Alex Resident", "", "local",
                  false));
  ck("reconnect external blank no",
     !canReconnect(false, "Alex Resident", "", "agni",
                   true));
  ck("reconnect external pw tos",
     canReconnect(false, "Alex Resident", "pw", "agni",
                  true));
  ck("reconnect external no tos",
     !canReconnect(false, "Alex Resident", "pw", "agni",
                   false));
  ck("reconnect working no",
     !canReconnect(true, "Alex Resident", "", "local",
                   false));
  ck("reconnect blank name no",
     !canReconnect(false, " ", "", "local", false));
  /* D4 ensure plan */
  ck("ensure hosting no start",
     !ensurePlan(SimState::Hosting).callStart &&
     ensurePlan(SimState::Hosting).alreadyHosting);
  ck("ensure stopped starts",
     ensurePlan(SimState::Stopped).callStart &&
     ensurePlan(SimState::Stopped).waitForTerminal);
  ck("ensure failed restarts",
     ensurePlan(SimState::Failed).callStart);
  ck("ensure starting waits only",
     !ensurePlan(SimState::Starting).callStart &&
     ensurePlan(SimState::Starting).waitForTerminal);
  ck("ensure outcome hosting",
     ensureOutcome(SimState::Stopped, SimState::Hosting,
                   false) == SimState::Hosting);
  ck("ensure outcome failed",
     ensureOutcome(SimState::Stopped, SimState::Failed,
                   false) == SimState::Failed);
  ck("ensure timeout failed",
     ensureOutcome(SimState::Starting, SimState::Starting,
                   true) == SimState::Failed);
  ck("proceeds only hosting",
     loginProceedsAfterEnsure(SimState::Hosting) &&
     !loginProceedsAfterEnsure(SimState::Failed) &&
     !loginProceedsAfterEnsure(SimState::Stopped) &&
     !loginProceedsAfterEnsure(SimState::Starting));
  /* D5 resolve: Android vectors + hardened defects */
  GridRef local{"local", kLocalGridLabel,
                "http://127.0.0.1:9000/login"};
  GridRef agni{"agni", "Agni",
               "https://login.agni.example/login"};
  HostingInfo hosting{"http://127.0.0.1:41234/login",
                      false, std::nullopt, 7};
  {
    auto r = resolveLocalLoginTarget(
        local, "", hosting,
        std::optional<std::string>("generated-local-secret"),
        7);
    ck("resolve hosting url",
       r.grid.loginUrl == "http://127.0.0.1:41234/login");
    ck("resolve hosting secret",
       r.password == "generated-local-secret" &&
       r.usedActiveSecret && maySendLoginRequest(r));
    auto fb = resolveLocalLoginTarget(
        local, "lan-invite-code", hosting, std::nullopt, 7);
    ck("resolve null secret fallback",
       fb.password == "lan-invite-code" &&
       !fb.usedActiveSecret);
    auto empty = resolveLocalLoginTarget(
        local, "lan-invite-code", hosting,
        std::optional<std::string>(""), 7);
    ck("resolve empty secret fallback (defect 1)",
       empty.password == "lan-invite-code");
    auto ext = resolveLocalLoginTarget(
        agni, "user-pass", hosting,
        std::optional<std::string>("generated-local-secret"),
        7);
    ck("external never rewritten",
       ext.outcome == ResolveOutcome::External &&
       ext.grid.loginUrl == agni.loginUrl &&
       ext.password == "user-pass");
    auto nr = resolveLocalLoginTarget(local, "",
                                      std::nullopt,
                                      std::nullopt, 0);
    ck("not ready no request (defect 2)",
       nr.outcome == ResolveOutcome::NotReady &&
       !maySendLoginRequest(nr));
    auto stale = resolveLocalLoginTarget(
        local, "", hosting,
        std::optional<std::string>("old-secret"), 6);
    ck("stale generation rejected (defect 3)",
       stale.outcome == ResolveOutcome::StaleGeneration &&
       !maySendLoginRequest(stale));
  }
  /* D6 retention + persistence */
  ck("retained local blank",
     retainedSecret("local", "lan-invite-code").empty());
  ck("retained external kept",
     retainedSecret("agni", "pw") == "pw");
  ck("persist local skip save",
     passwordPersistence("local", true, true) ==
         Persistence::Skip);
  ck("persist local skip clear",
     passwordPersistence("local", false, false) ==
         Persistence::Skip);
  ck("persist external save",
     passwordPersistence("agni", true, true) ==
         Persistence::Save);
  ck("persist external clear no-save",
     passwordPersistence("agni", false, true) ==
         Persistence::Clear);
  ck("persist external clear no-remember",
     passwordPersistence("agni", true, false) ==
         Persistence::Clear);
  ck("purge stale local (defect 4)",
     purgeStaleSavedLocal("local", true) &&
     !purgeStaleSavedLocal("local", false) &&
     !purgeStaleSavedLocal("agni", true));
  ck("prefs still recorded",
     prefsRecordedOnResult().savePasswordEnabled &&
     prefsRecordedOnResult().rememberedName);
  /* D7 ordering + single-flight */
  ck("entry accepted", loginEntryAccepted(false, true));
  ck("entry working rejected",
     !loginEntryAccepted(true, true));
  ck("entry connected rejected",
     !loginEntryAccepted(false, false));
  std::vector<Step> good = {
      Step::SubmitAccepted, Step::RetainedCleared,
      Step::Working, Step::EnsureReady,
      Step::ResolveTarget, Step::LoginRequest,
      Step::PersistenceAfterResult};
  ck("trace local good", traceOk(good, true, false));
  std::vector<Step> failed = {
      Step::SubmitAccepted, Step::Working,
      Step::EnsureReady};
  ck("trace failed start abort",
     traceOk(failed, true, true));
  std::vector<Step> badResolve = {
      Step::SubmitAccepted, Step::Working,
      Step::ResolveTarget, Step::EnsureReady,
      Step::LoginRequest};
  ck("trace resolve-before-ready rejected",
     !traceOk(badResolve, true, false));
  std::vector<Step> badFailed = {
      Step::SubmitAccepted, Step::Working,
      Step::EnsureReady, Step::LoginRequest};
  ck("trace request-after-failed rejected",
     !traceOk(badFailed, true, true));
  /* D8 shell parameters */
  ck("secret not in xdg", !secretPersistedToXdg());
  ck("invite fallback only", enteredInviteIsFallbackOnly());
  ck("one announcement", announcementsPerStart() == 1);
  /* ABI */
  {
    int64_t v = 0; const char* s = nullptr; int32_t d = -1;
    ck("abi constant", lp_c543_localsim_constant(0, &v) ==
                           LP_OK && v == 363);
    ck("abi string", lp_c543_localsim_string(1, &s) ==
                         LP_OK &&
                     std::strcmp(s,
                         "local_sim_auto_start_harness") == 0);
    ck("abi decision local",
       lp_c543_localsim_decision(0, &d) == LP_OK && d == 1);
    ck("abi decision external",
       lp_c543_localsim_decision(1, &d) == LP_OK && d == 0);
    ck("abi plan", lp_c543_localsim_plan(1,1,1,1,1,1,1,1,1,1,
                                         &d) == LP_OK && d == 1);
    ck("abi invalid", lp_c543_localsim_constant(99, &v) !=
                          LP_OK);
  }
  printf("TOTAL %d fails\n", fails);
  return fails ? 1 : 0;
}
