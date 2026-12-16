/* Mirror cycle 615 harness: ObservableMigration. */
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include "linkpoint_linux/ObservableMigration.h"
#include "linkpoint_linux/TeleportFailurePolicy.h"
#include "linkpoint_linux/IceRestart.h"
#include "linkpoint_base.h"
using namespace linkpoint::observable;
static int ok = 0, fail = 0;
static void ck(const char* n, long long got, long long want) {
  if (got == want) { ok++; std::printf("  [ok] %s\n", n); }
  else { fail++; std::printf("  [FAIL] %s got=%lld want=%lld\n", n, got, want); }
}
static void cks(const char* n, const char* got, const char* want) {
  ck(n, std::string(got ? got : "") == want, 1);
}
static std::string slurp(const char* p) {
  std::ifstream in(p); std::stringstream ss; ss << in.rdbuf(); return ss.str();
}
int main() {
  ck("cycle", kCycle, 615); ck("pr", kOriginPr, 192);
  ck("files", kOriginFiles, 31);
  ck("additions", kOriginAdditions, 189);
  ck("deletions", kOriginDeletions, 173);
  ck("claimed stores", kClaimedStores, 17);
  ck("patched observable", kPatchedObservable, 15);
  ck("patched ignored", kPatchedIgnored, 55);
  ck("claimed != patched flags", kClaimedStores != kPatchedObservable, 1);
  /* D1 property validity matrix */
  Property obs{"state", PropKind::Observed, Access::PrivateSet, true, true, true};
  ck("observed valid", propertyValid(obs), 1);
  Property noNotify = obs; noNotify.hasNotify = false;
  ck("observed no notify invalid", propertyValid(noNotify), 0);
  Property noGuard = obs; noGuard.equalityGuarded = false;
  ck("observed unguarded invalid", propertyValid(noGuard), 0);
  Property ign{"timer", PropKind::Ignored, Access::PrivateSet, false, false, false};
  ck("ignored internal valid", propertyValid(ign), 1);
  Property ignUi = ign; ignUi.uiRead = true;
  ck("ignored ui-read invalid", propertyValid(ignUi), 0);
  Property ignNotify = ign; ignNotify.hasNotify = true;
  ck("ignored with notify invalid", propertyValid(ignNotify), 0);
  Property empty = obs; empty.name = "";
  ck("empty name invalid", propertyValid(empty), 0);
  Property comp{"displayName", PropKind::Computed, Access::ReadOnly, true, true, true};
  ck("computed valid", computedValid(comp, 2), 1);
  ck("computed no inputs invalid", computedValid(comp, 0), 0);
  Property compW = comp; compW.access = Access::ReadWrite;
  ck("computed writable invalid", computedValid(compW, 1), 0);
  ck("observed not computed", computedValid(obs, 1), 0);
  /* D2 fine-grained invalidation */
  std::vector<Reader> rs = {{"radar", {"showBackdrop"}},
    {"chat", {"chatMode"}}, {"hud", {"chatMode", "showBackdrop"}},
    {"idle", {}}};
  ck("one prop invalidates readers only",
     (long long)invalidated(rs, {"chatMode"}).size(), 2);
  ck("other prop disjoint-ish",
     (long long)invalidated(rs, {"showBackdrop"}).size(), 2);
  ck("both props union no dup",
     (long long)invalidated(rs, {"chatMode", "showBackdrop"}).size(), 3);
  ck("unknown prop invalidates none",
     (long long)invalidated(rs, {"nope"}).size(), 0);
  ck("no change invalidates none",
     (long long)invalidated(rs, {}).size(), 0);
  ck("reader order preserved",
     invalidated(rs, {"chatMode"})[0] == "chat", 1);
  /* equality guard */
  int v = 3; ck("same set no notify", setGuarded(v, 3), 0);
  ck("same set value kept", v, 3);
  ck("diff set notifies", setGuarded(v, 4), 1);
  ck("diff set value", v, 4);
  std::string s = "a"; ck("string same no notify", setGuarded(s, std::string("a")), 0);
  ck("string diff notifies", setGuarded(s, std::string("b")), 1);
  bool b = false; ck("bool same no notify", setGuarded(b, false), 0);
  ck("bool diff notifies", setGuarded(b, true), 1);
  /* coalesce */
  ck("coalesce dup prop once",
     (long long)coalesce({{"a",0,1},{"a",1,2},{"b",0,1}}).size(), 2);
  ck("coalesce order first-change",
     coalesce({{"b",0,1},{"a",0,1},{"b",1,2}})[0] == "b", 1);
  ck("coalesce net noop dropped",
     (long long)coalesce({{"a",0,1},{"a",1,0}}).size(), 0);
  ck("coalesce empty", (long long)coalesce({}).size(), 0);
  ck("coalesce single", (long long)coalesce({{"a",0,1}}).size(), 1);
  ck("coalesce noop+real",
     (long long)coalesce({{"a",0,1},{"a",1,0},{"b",0,5}}).size(), 1);
  /* D3 classification */
  ck("ui state observed", (int)classify(MemberRole::UiState, false), (int)PropKind::Observed);
  ck("task ignored", (int)classify(MemberRole::Task, false), (int)PropKind::Ignored);
  ck("timer ignored", (int)classify(MemberRole::Timer, false), (int)PropKind::Ignored);
  ck("defaults ignored", (int)classify(MemberRole::Defaults, false), (int)PropKind::Ignored);
  ck("callback ignored", (int)classify(MemberRole::Callback, false), (int)PropKind::Ignored);
  ck("cache ignored", (int)classify(MemberRole::Cache, false), (int)PropKind::Ignored);
  ck("engine ignored", (int)classify(MemberRole::Engine, false), (int)PropKind::Ignored);
  ck("transport ignored", (int)classify(MemberRole::Transport, false), (int)PropKind::Ignored);
  ck("weakref ignored", (int)classify(MemberRole::WeakRef, false), (int)PropKind::Ignored);
  ck("filestore ignored", (int)classify(MemberRole::FileStore, false), (int)PropKind::Ignored);
  ck("ui-read task observed", (int)classify(MemberRole::Task, true), (int)PropKind::Observed);
  ck("ui-read cache observed", (int)classify(MemberRole::Cache, true), (int)PropKind::Observed);
  ck("ignored audit ok", ignoredAuditOk({obs, ign, comp}), 1);
  ck("ignored audit catches ui", ignoredAuditOk({obs, ignUi}), 0);
  ck("ignored audit empty ok", ignoredAuditOk({}), 1);
  /* D4 identity/lifetime */
  ck("state owned valid", storeRefValid({Ownership::StateOwned,true,false,false,Access::PrivateSet}), 1);
  ck("state recreated invalid", storeRefValid({Ownership::StateOwned,true,true,false,Access::PrivateSet}), 0);
  ck("env with provider valid", storeRefValid({Ownership::Environment,true,false,false,Access::PrivateSet}), 1);
  ck("env no provider invalid", storeRefValid({Ownership::Environment,false,false,false,Access::PrivateSet}), 0);
  ck("bindable readwrite valid", storeRefValid({Ownership::Bindable,true,false,false,Access::ReadWrite}), 1);
  ck("bindable privateset invalid", storeRefValid({Ownership::Bindable,true,false,false,Access::PrivateSet}), 0);
  ck("bindable readonly invalid", storeRefValid({Ownership::Bindable,true,false,false,Access::ReadOnly}), 0);
  ck("borrowed valid", storeRefValid({Ownership::Borrowed,true,false,false,Access::PrivateSet}), 1);
  ck("borrowed outlives invalid", storeRefValid({Ownership::Borrowed,true,false,true,Access::PrivateSet}), 0);
  ck("shared valid", storeRefValid({Ownership::Shared,true,false,false,Access::PrivateSet}), 1);
  ck("shared recreated invalid", storeRefValid({Ownership::Shared,true,true,false,Access::PrivateSet}), 0);
  ck("identity state stable", identityStable(Ownership::StateOwned, false), 1);
  ck("identity env stable", identityStable(Ownership::Environment, false), 1);
  ck("identity shared stable", identityStable(Ownership::Shared, false), 1);
  ck("identity borrowed not owned", identityStable(Ownership::Borrowed, false), 0);
  ck("identity recreated unstable", identityStable(Ownership::StateOwned, true), 0);
  /* D5 threading */
  ck("gui emit now", (int)emitDecision(Thread::Gui,false,false), (int)Emit::Now);
  ck("worker queued", (int)emitDecision(Thread::Worker,false,false), (int)Emit::QueueToGui);
  ck("reentrant deferred", (int)emitDecision(Thread::Gui,false,true), (int)Emit::DeferReentrant);
  ck("destroyed dropped", (int)emitDecision(Thread::Gui,true,false), (int)Emit::DropDestroyed);
  ck("destroyed worker dropped", (int)emitDecision(Thread::Worker,true,true), (int)Emit::DropDestroyed);
  /* D6 audit + token scan */
  Audit good{0,3,3,5,1,15,15};
  ck("audit ok", auditOk(good), 1);
  Audit legacy = good; legacy.legacyTokensInCode = 1;
  ck("audit legacy fails", auditOk(legacy), 0);
  Audit unbound = good; unbound.bindableBacked = 2;
  ck("audit unbacked binding fails", auditOk(unbound), 0);
  Audit claimed = good; claimed.claimed = 17;
  ck("audit claimed!=actual fails", auditOk(claimed), 0);
  ck("env matched", envMatched(good), 1);
  Audit noProv = good; noProv.envProviders = 0;
  ck("env unmatched", envMatched(noProv), 0);
  ck("token code counted", legacyTokenCount("class X: ObservableObject {}"), 1);
  ck("token comment ignored", legacyTokenCount("// ObservableObject\nint x;"), 0);
  ck("token string ignored", legacyTokenCount("s=\"@Published\";"), 0);
  ck("token published counted", legacyTokenCount("@Published var x"), 1);
  ck("token envobject counted", legacyTokenCount("@EnvironmentObject var x"), 1);
  ck("token stateobject counted", legacyTokenCount("@StateObject var x"), 1);
  ck("token observedobject counted", legacyTokenCount("@ObservedObject var x"), 1);
  ck("token combine counted", legacyTokenCount("import Combine"), 1);
  ck("token clean zero", legacyTokenCount("@Observable final class X {}"), 0);
  ck("token multi counted", legacyTokenCount("@Published @Published"), 2);
  /* D7 registry + real Qt entry source pins */
  ck("linux stores count", (long long)linuxStores().size(), 5);
  ck("session controller first", linuxStores()[0] == "SessionController", 1);
  std::string sc = slurp("include/linkpoint_linux/SessionController.h");
  ck("qt loggedIn property", sc.find("Q_PROPERTY(bool loggedIn") != std::string::npos, 1);
  ck("qt displayName property", sc.find("Q_PROPERTY(QString displayName") != std::string::npos, 1);
  ck("qt loggedIn notify", sc.find("NOTIFY loggedInChanged") != std::string::npos, 1);
  ck("qt displayName notify", sc.find("NOTIFY displayNameChanged") != std::string::npos, 1);
  std::string cpp = slurp("src/SessionController.cpp");
  ck("qt emit loggedInChanged", cpp.find("emit loggedInChanged") != std::string::npos, 1);
  ck("qt emit displayNameChanged", cpp.find("emit displayNameChanged") != std::string::npos, 1);
  ck("qt equality guard present", cpp.find("wasLoggedIn") != std::string::npos, 1);
  /* D8 defects + plan + ABI */
  ck("defects not copied", defectsNotCopied(), 1);
  ck("plan ok", planOk(1,1,1,1,1,1,1,1), 1);
  ck("plan needs fine-grained", planOk(0,1,1,1,1,1,1,1), 0);
  ck("plan needs guard", planOk(1,0,1,1,1,1,1,1), 0);
  ck("plan needs identity", planOk(1,1,1,0,1,1,1,1), 0);
  ck("plan needs gui thread", planOk(1,1,1,1,0,1,1,1), 0);
  ck("plan needs audit", planOk(1,1,1,1,1,0,1,1), 0);
  ck("plan needs qt entry", planOk(1,1,1,1,1,1,0,1), 0);
  int64_t c = 0; ck("abi constant cycle", lp_c615_observable_constant(1, &c) == LP_OK && c == 615, 1);
  ck("abi constant pr", lp_c615_observable_constant(2, &c) == LP_OK && c == 192, 1);
  ck("abi constant bad", lp_c615_observable_constant(99, &c) != LP_OK, 1);
  ck("abi constant null", lp_c615_observable_constant(0, nullptr) != LP_OK, 1);
  const char* str = nullptr;
  ck("abi string harness", lp_c615_observable_string(1, &str) == LP_OK &&
     std::string(str) == "observable_migration_harness", 1);
  ck("abi string bad", lp_c615_observable_string(99, &str) != LP_OK, 1);
  int32_t d = 0;
  for (int k = 0; k < 4; k++)
    ck("abi decision", lp_c615_observable_decision(k, &d) == LP_OK && d == 1, 1);
  ck("abi decision bad", lp_c615_observable_decision(99, &d) != LP_OK, 1);
  ck("abi plan ok", lp_c615_observable_plan(1,1,1,1,1,1,1,1,0,0,&d) == LP_OK && d == 1, 1);
  ck("abi plan blocked", lp_c615_observable_plan(0,1,1,1,1,1,1,1,0,0,&d) == LP_OK && d == 0, 1);
  /* D-C616 follow-through: inventory + bindings audit */
  ck("c616 inventory 8", (long long)linuxProperties().size(), 8);
  ck("c616 bindings 8", (long long)linuxBindings().size(), 8);
  ck("c616 follow-through ok", followThroughOk(), 1);
  ck("c616 binding audit ok",
     bindingAuditOk(linuxProperties(), linuxBindings()), 1);
  { auto bs = linuxBindings(); bs.pop_back();
    ck("c616 unbound property fails",
       bindingAuditOk(linuxProperties(), bs), 0); }
  { auto bs = linuxBindings(); bs[0].reader = "";
    ck("c616 empty reader fails",
       bindingAuditOk(linuxProperties(), bs), 0); }
  { auto ps = linuxProperties(); ps[2].hasNotify = false;
    ck("c616 notify-less ui prop fails",
       bindingAuditOk(ps, linuxBindings()), 0); }
  { auto ps = linuxProperties(); ps[2].equalityGuarded = false;
    ck("c616 unguarded ui prop fails",
       bindingAuditOk(ps, linuxBindings()), 0); }
  for (auto& p : linuxProperties()) {
    ck("c616 prop valid", propertyValid(p), 1);
    ck("c616 prop ui-read notified guarded",
       p.uiRead && p.hasNotify && p.equalityGuarded, 1);
  }
  ck("c616 selectedTag bindable readwrite",
     linuxProperties()[7].access == Access::ReadWrite, 1);
  ck("c616 displayName computed readonly",
     linuxProperties()[1].kind == PropKind::Computed &&
     linuxProperties()[1].access == Access::ReadOnly, 1);
  ck("c616 equal suppressed",
     setOutcome(true) == SetOutcome::Suppressed, 1);
  ck("c616 changed applied",
     setOutcome(false) == SetOutcome::Applied, 1);
  /* D-C616 real Qt entry source pins */
  std::string main = slurp("src/main.cpp");
  ck("c616 main connects loggedInChanged",
     main.find("SessionController::loggedInChanged") !=
       std::string::npos, 1);
  ck("c616 main connects displayNameChanged",
     main.find("SessionController::displayNameChanged") !=
       std::string::npos, 1);
  ck("c616 main resets busy on success",
     main.find("dialog.setBusy(session.isBusy())") !=
       std::string::npos, 1);  // c620: owner projection
  ck("c616 main clears password",
     main.find("dialog.clearPassword()") !=
       std::string::npos, 1);
  std::string ld = slurp("include/linkpoint_linux/LoginDialog.h");
  ck("c616 login busy property",
     ld.find("Q_PROPERTY(bool busy") != std::string::npos, 1);
  ck("c616 login error property",
     ld.find("Q_PROPERTY(QString errorMessage") !=
       std::string::npos, 1);
  std::string ldc = slurp("src/LoginDialog.cpp");
  ck("c616 busy equality guard",
     ldc.find("if (m_busy == busy) return;") !=
       std::string::npos, 1);
  ck("c616 clearError clears text",
     ldc.find("m_errorLabel->clear()") !=
       std::string::npos, 1);
  std::string wp = slurp("include/linkpoint_linux/WorldToolsPanel.h");
  ck("c616 panel probePending property",
     wp.find("Q_PROPERTY(bool probePending") !=
       std::string::npos, 1);
  ck("c616 panel capabilityCount property",
     wp.find("Q_PROPERTY(int capabilityCount") !=
       std::string::npos, 1);
  ck("c616 panel resultCount property",
     wp.find("Q_PROPERTY(int resultCount") !=
       std::string::npos, 1);
  std::string wpc = slurp("src/WorldToolsPanel.cpp");
  ck("c616 caps equality suppression",
     wpc.find("capsEqual(m_caps, caps)") !=
       std::string::npos, 1);
  ck("c616 entries equality suppression",
     wpc.find("entryEqual(entries[i], m_entries[i])") !=
       std::string::npos, 1);
  std::string lg =
    slurp("include/linkpoint_linux/LanguageSettingsDialog.h");
  ck("c616 selectedTag property write",
     lg.find("WRITE setSelectedTag") != std::string::npos, 1);
  std::string lgc = slurp("src/LanguageSettingsDialog.cpp");
  ck("c616 activation updates selectedTag",
     lgc.find("setSelectedTag(tag);") != std::string::npos, 1);
  ck("c616 selectedTag equality guard",
     lgc.find("if (m_selectedTag == tag) return;") !=
       std::string::npos, 1);
  ck("c616 displayName empty-parts guard",
     sc.find("firstName.isEmpty()") != std::string::npos, 1);
  /* D-C617 viewport host observable + derived rule */
  ck("c617 inventory 12", (long long)linuxProperties617().size(), 12);
  ck("c617 bindings 12", (long long)linuxBindings617().size(), 12);
  ck("c617 viewport host ok", viewportHostOk(), 1);
  ck("c617 binding audit ok",
     bindingAuditOk(linuxProperties617(), linuxBindings617()), 1);
  { auto bs = linuxBindings617(); bs.pop_back();
    ck("c617 unbound engineKind fails",
       bindingAuditOk(linuxProperties617(), bs), 0); }
  for (auto& pr : linuxProperties617()) {
    ck("c617 prop valid", propertyValid(pr), 1);
    ck("c617 prop ui-read notified guarded",
       pr.uiRead && pr.hasNotify && pr.equalityGuarded, 1);
  }
  ck("c617 optIn bindable readwrite",
     linuxProperties617()[8].access == Access::ReadWrite, 1);
  ck("c617 engineKind computed readonly",
     linuxProperties617()[11].kind == PropKind::Computed &&
     linuxProperties617()[11].access == Access::ReadOnly, 1);
  ck("c617 derived ok", derivedOk({true, false, true}), 1);
  ck("c617 stored duplicate fails",
     derivedOk({true, true, true}), 0);
  ck("c617 uncomputed fails", derivedOk({false, false, true}), 0);
  ck("c617 unordered fails", derivedOk({true, false, false}), 0);
  ck("c617 single owner", singleOwnerOk(1), 1);
  ck("c617 three copies fail", singleOwnerOk(3), 0);
  ck("c617 zero copies fail", singleOwnerOk(0), 0);
  ck("c617 detail login first",
     hostDetail(false, false) == HostDetail::LoginFirst, 1);
  ck("c617 detail login first even if surface",
     hostDetail(false, true) == HostDetail::LoginFirst, 1);
  ck("c617 detail unavailable named",
     hostDetail(true, false) == HostDetail::UnavailableNamed, 1);
  ck("c617 detail surface live",
     hostDetail(true, true) == HostDetail::SurfaceLive, 1);
  ck("c617 graphics enabled in session",
     graphicsAffordanceEnabled(true), 1);
  ck("c617 graphics disabled pre-login",
     graphicsAffordanceEnabled(false), 0);
  /* D-C617 real Qt entry source pins */
  std::string vh =
    slurp("include/linkpoint_linux/ViewportHostWidget.h");
  ck("c617 optIn property",
     vh.find("Q_PROPERTY(bool experimentalOptIn") !=
       std::string::npos, 1);
  ck("c617 sessionActive property",
     vh.find("Q_PROPERTY(bool sessionActive") !=
       std::string::npos, 1);
  ck("c617 surfaceAvailable property",
     vh.find("Q_PROPERTY(bool surfaceAvailable") !=
       std::string::npos, 1);
  ck("c617 engineKind property",
     vh.find("Q_PROPERTY(int engineKind") !=
       std::string::npos, 1);
  ck("c617 engineKind computed not stored",
     vh.find("selectEngine(") != std::string::npos &&
     vh.find("m_engineKind") == std::string::npos, 1);
  std::string vhc = slurp("src/ViewportHostWidget.cpp");
  ck("c617 optIn equality guard",
     vhc.find("if (m_experimentalOptIn == enabled) return;") !=
       std::string::npos, 1);
  ck("c617 session equality guard",
     vhc.find("if (m_sessionActive == active) {") !=
       std::string::npos, 1);
  ck("c617 surface equality guard",
     vhc.find("if (m_surfaceAvailable == normalized) return;") !=
       std::string::npos, 1);
  ck("c617 retranslate on language change",
     vhc.find("QEvent::LanguageChange") !=
       std::string::npos, 1);
  ck("c617 engine named in detail",
     vhc.find("Experimental Filament engine") !=
       std::string::npos, 1);
  ck("c617 login-first detail",
     vhc.find("Log in to enter the world.") !=
       std::string::npos, 1);
  ck("c617 main uses widget",
     main.find("ViewportHostWidget") != std::string::npos, 1);
  ck("c617 main no discarded selection",
     main.find("Q_UNUSED(viewportSelection)") ==
       std::string::npos, 1);
  ck("c617 main action writes property",
     main.find("ViewportHostWidget::setExperimentalOptIn") !=
       std::string::npos, 1);
  ck("c617 main persist reads notify",
     main.find("experimentalOptInChanged") !=
       std::string::npos, 1);
  ck("c617 main binds session",
     main.find("setSessionActive(loggedIn)") !=
       std::string::npos, 1);
  std::string cm = slurp("CMakeLists.txt");
  ck("c617 cmake widget cpp",
     cm.find("src/ViewportHostWidget.cpp") !=
       std::string::npos, 1);
  ck("c617 cmake widget hdr",
     cm.find("include/linkpoint_linux/ViewportHostWidget.h") !=
       std::string::npos, 1);
  /* D-C617 ABI */
  ck("c617 abi constant cycle",
     lp_c617_viewporthost_constant(1, &c) == LP_OK && c == 617, 1);
  ck("c617 abi constant inventory",
     lp_c617_viewporthost_constant(5, &c) == LP_OK && c == 12, 1);
  ck("c617 abi constant bad",
     lp_c617_viewporthost_constant(99, &c) != LP_OK, 1);
  ck("c617 abi constant null",
     lp_c617_viewporthost_constant(0, nullptr) != LP_OK, 1);
  ck("c617 abi string harness",
     lp_c617_viewporthost_string(1, &str) == LP_OK &&
     std::string(str) == "observable_migration_harness", 1);
  ck("c617 abi string bad",
     lp_c617_viewporthost_string(99, &str) != LP_OK, 1);
  for (int k = 0; k < 4; k++)
    ck("c617 abi decision",
       lp_c617_viewporthost_decision(k, &d) == LP_OK && d == 1, 1);
  ck("c617 abi decision bad",
     lp_c617_viewporthost_decision(99, &d) != LP_OK, 1);
  ck("c617 abi plan ok",
     lp_c617_viewporthost_plan(1,1,1,1,1,1,1,1,0,0,&d) == LP_OK &&
     d == 1, 1);
  ck("c617 abi plan blocked",
     lp_c617_viewporthost_plan(0,1,1,1,1,1,1,1,0,0,&d) == LP_OK &&
     d == 0, 1);

  /* D-C618 account-switch refresh + voice projection */
  { SessionIdentity out{false,"","",""};
    SessionIdentity a{true,"agent-a","s1","Sam Resident"};
    SessionIdentity b{true,"agent-b","s2","Sam Resident"};
    SessionIdentity a2{true,"agent-a","s9","Sam Resident"};
    SessionIdentity c{true,"agent-c","s3","Jo Resident"};
    ck("c618 first login", classifyTransition(out,a)==SessionTransition::FirstLogin,1);
    ck("c618 same-name switch", classifyTransition(a,b)==SessionTransition::AccountSwitch,1);
    ck("c618 renewal", classifyTransition(a,a2)==SessionTransition::SessionRenewal,1);
    ck("c618 identical", classifyTransition(a,a)==SessionTransition::IdenticalRefresh,1);
    ck("c618 logout", classifyTransition(a,out)==SessionTransition::Logout,1);
    ck("c618 no session", classifyTransition(out,out)==SessionTransition::NoSession,1);
    auto p=notifyPlan(a,b);
    ck("c618 switch no loggedIn notify",p.loggedIn,0);
    ck("c618 switch no name notify",p.displayName,0);
    ck("c618 switch agent notify",p.agentId,1);
    ck("c618 switch epoch notify",p.epoch,1);
    ck("c618 switch refresh derived",p.refreshDerived,1);
    auto pr=notifyPlan(a,a2);
    ck("c618 renewal epoch only",!pr.loggedIn&&!pr.displayName&&!pr.agentId&&pr.epoch,1);
    auto pi=notifyPlan(a,a);
    ck("c618 identical silent",!pi.loggedIn&&!pi.displayName&&!pi.agentId&&!pi.epoch&&!pi.refreshDerived,1);
    auto pf=notifyPlan(out,a);
    ck("c618 first all notify",pf.loggedIn&&pf.displayName&&pf.agentId&&pf.epoch,1);
    auto po=notifyPlan(a,out);
    ck("c618 logout all notify",po.loggedIn&&po.displayName&&po.agentId&&po.epoch,1);
    auto pc=notifyPlan(a,c);
    ck("c618 diff-name switch name notify",pc.displayName&&pc.agentId&&pc.epoch&&!pc.loggedIn,1);
    ck("c618 epoch first",nextEpoch(0,SessionTransition::FirstLogin),1);
    ck("c618 epoch switch",nextEpoch(1,SessionTransition::AccountSwitch),2);
    ck("c618 epoch logout no reset",nextEpoch(2,SessionTransition::Logout),3);
    ck("c618 epoch relogin no ABA",nextEpoch(3,SessionTransition::FirstLogin),4);
    ck("c618 epoch identical holds",nextEpoch(4,SessionTransition::IdenticalRefresh),4);
    ck("c618 epoch nosession holds",nextEpoch(4,SessionTransition::NoSession),4);
    ck("c618 epoch saturates",nextEpoch(9223372036854775807LL,SessionTransition::AccountSwitch)==9223372036854775807LL,1);
  }
  ck("c618 voice idle disabled",voiceReconnectEnabled(false,false,true),0);
  ck("c618 voice idle no announce",voiceAnnounceOnce(false,false,true),0);
  ck("c618 voice connected enabled",voiceReconnectEnabled(true,false,true),1);
  ck("c618 voice inflight disabled",voiceReconnectEnabled(true,true,true),0);
  ck("c618 voice inflight announce",voiceAnnounceOnce(true,true,true),1);
  ck("c618 voice non-owner disabled",voiceReconnectEnabled(true,false,false),0);
  ck("c618 voice non-owner no announce",voiceAnnounceOnce(true,true,false),0);
  { namespace ir=linkpoint::icerestart;
    auto idle=ir::shellSurface(ir::SessionState::Idle,false,true);
    ck("c618 shell idle disabled",idle.menuItemEnabled,0);
    ck("c618 shell idle no announce",idle.announceOncePerEpisode,0);
    auto conn=ir::shellSurface(ir::SessionState::Connected,false,true);
    ck("c618 shell connected enabled",conn.menuItemEnabled,1);
    auto fly=ir::shellSurface(ir::SessionState::Connected,true,true);
    ck("c618 shell inflight disabled",fly.menuItemEnabled,0);
    ck("c618 shell inflight announce",fly.announceOncePerEpisode,1);
    auto bg=ir::shellSurface(ir::SessionState::Connected,true,false);
    ck("c618 shell non-owner no announce",bg.announceOncePerEpisode,0);
  }
  ck("c618 inventory 14",linuxProperties618().size(),14);
  ck("c618 bindings 14",linuxBindings618().size(),14);
  ck("c618 binding audit",bindingAuditOk(linuxProperties618(),linuxBindings618()),1);
  ck("c618 accountSwitchOk",accountSwitchOk(),1);
  { auto bs=linuxBindings618(); bs.pop_back();
    ck("c618 unbound epoch fails",bindingAuditOk(linuxProperties618(),bs),0); }
  for(auto& pr: linuxProperties618()){
    ck("c618 prop valid",propertyValid(pr),1);
    ck("c618 prop ui-read notified guarded",pr.uiRead&&pr.hasNotify&&pr.equalityGuarded,1);
  }
  ck("c618 agentId privateset",linuxProperties618()[12].access==Access::PrivateSet,1);
  ck("c618 epoch privateset",linuxProperties618()[13].access==Access::PrivateSet,1);
  { std::string sc=slurp("include/linkpoint_linux/SessionController.h");
    ck("c618 agentId property",sc.find("Q_PROPERTY(QString agentId")!=std::string::npos,1);
    ck("c618 epoch property",sc.find("Q_PROPERTY(qint64 sessionEpoch")!=std::string::npos,1);
    std::string scc=slurp("src/SessionController.cpp");
    ck("c618 identical suppression",scc.find("if (identical) return;")!=std::string::npos,1);
    ck("c618 epoch increment",scc.find("++m_sessionEpoch;")!=std::string::npos,1);
    ck("c618 epoch emitted",scc.find("emit sessionEpochChanged(m_sessionEpoch);")!=std::string::npos,1);
    ck("c618 agent emitted",scc.find("emit agentIdChanged(agentId());")!=std::string::npos,1);
    ck("c618 main epoch binding",main.find("sessionEpochChanged")!=std::string::npos,1);
    ck("c618 main agent binding",main.find("agentIdChanged")!=std::string::npos,1);
    ck("c618 main refresh fn",main.find("refreshSessionUi")!=std::string::npos,1);
  }
  ck("c618 abi constant cycle",lp_c618_accountswitch_constant(1,&c)==LP_OK&&c==618,1);
  ck("c618 abi constant inventory",lp_c618_accountswitch_constant(5,&c)==LP_OK&&c==14,1);
  ck("c618 abi constant bad",lp_c618_accountswitch_constant(99,&c)!=LP_OK,1);
  ck("c618 abi constant null",lp_c618_accountswitch_constant(0,nullptr)!=LP_OK,1);
  ck("c618 abi string harness",lp_c618_accountswitch_string(1,&str)==LP_OK&&std::string(str)=="observable_migration_harness",1);
  ck("c618 abi string bad",lp_c618_accountswitch_string(99,&str)!=LP_OK,1);
  for(int k=0;k<4;k++)
    ck("c618 abi decision",lp_c618_accountswitch_decision(k,&d)==LP_OK&&d==1,1);
  ck("c618 abi decision bad",lp_c618_accountswitch_decision(99,&d)!=LP_OK,1);
  ck("c618 abi plan ok",lp_c618_accountswitch_plan(1,1,1,1,1,1,1,1,0,0,&d)==LP_OK&&d==1,1);
  ck("c618 abi plan blocked",lp_c618_accountswitch_plan(0,1,1,1,1,1,1,1,0,0,&d)==LP_OK&&d==0,1);
  /* D-C620 state ownership (App. C.42) */
  { AttemptState s;
    ck("c620 idle can start",attemptCanStart(s),1);
    ck("c620 idle not busy",s.busy,0);
    auto run=attemptStarted(s);
    ck("c620 started busy",run.busy,1);
    ck("c620 started error clear",run.error.empty(),1);
    ck("c620 generation advanced",run.generation,s.generation+1);
    ck("c620 busy cannot start",attemptCanStart(run),0);
    auto refused=attemptStarted(run);
    ck("c620 refused start no-op gen",refused.generation,run.generation);
    ck("c620 refused start still busy",refused.busy,1);
    ck("c620 current completion accepted",attemptCompletionAccepted(run,run.generation),1);
    ck("c620 stale completion rejected",attemptCompletionAccepted(run,run.generation-1),0);
    ck("c620 future completion rejected",attemptCompletionAccepted(run,run.generation+1),0);
    auto okS=attemptSucceeded(run,run.generation);
    ck("c620 success busy reset",okS.busy,0);
    ck("c620 success error reset",okS.error.empty(),1);
    auto bad=attemptFailed(run,run.generation,"grid down");
    ck("c620 failure busy reset",bad.busy,0);
    ck("c620 failure error observed",bad.error=="grid down",1);
    auto retry=attemptStarted(bad);
    ck("c620 retry clears error",retry.error.empty(),1);
    ck("c620 retry busy",retry.busy,1);
    auto cancelled=attemptCancelled(run);
    ck("c620 logout busy reset",cancelled.busy,0);
    ck("c620 logout error reset",cancelled.error.empty(),1);
    ck("c620 logout advances gen",cancelled.generation,run.generation+1);
    ck("c620 late completion dropped",attemptCompletionAccepted(cancelled,run.generation),0);
    ck("c620 late success no resurrect",attemptSucceeded(cancelled,run.generation).busy,0);
    ck("c620 late failure no error",attemptFailed(cancelled,run.generation,"x").error.empty(),1);
    AttemptState err; err.error="stale";
    ck("c620 cancel clears stale error",attemptCancelled(err).error.empty(),1);
    AttemptState sat; sat.generation=9223372036854775807LL;
    ck("c620 gen saturates",attemptCancelled(sat).generation==9223372036854775807LL,1);
  }
  ck("c620 stopped silent",collectionDelivery(false,false)==Delivery::Silent,1);
  ck("c620 stopped oneshot lost named",collectionDelivery(false,true)==Delivery::OneShotLost,1);
  ck("c620 collecting latest",collectionDelivery(true,false)==Delivery::LatestOnly,1);
  ck("c620 collecting oneshot delivered",collectionDelivery(true,true)==Delivery::LatestOnly,1);
  ck("c620 restart no backlog",restartReplaysBacklog(),0);
  ck("c620 presentation no focus delivered",presentationDelivered(true,false),1);
  ck("c620 presentation with focus delivered",presentationDelivered(true,true),1);
  ck("c620 focus alone presents nothing",presentationDelivered(false,true),0);
  ck("c620 no change no presentation",presentationDelivered(false,false),0);
  ck("c620 focusAlonePresents false",focusAlonePresents(),0);
  ck("c620 inventory 16",linuxProperties620().size(),16);
  ck("c620 bindings 16",linuxBindings620().size(),16);
  ck("c620 binding audit",bindingAuditOk(linuxProperties620(),linuxBindings620()),1);
  ck("c620 stateOwnershipOk",stateOwnershipOk(),1);
  { auto bs=linuxBindings620(); bs.pop_back();
    ck("c620 unbound loginError fails",bindingAuditOk(linuxProperties620(),bs),0); }
  for(auto& pr: linuxProperties620()){
    ck("c620 prop valid",propertyValid(pr),1);
    ck("c620 prop ui-read notified guarded",pr.uiRead&&pr.hasNotify&&pr.equalityGuarded,1);
  }
  ck("c620 busy privateset",linuxProperties620()[14].access==Access::PrivateSet,1);
  ck("c620 loginError privateset",linuxProperties620()[15].access==Access::PrivateSet,1);
  { std::string sc=slurp("include/linkpoint_linux/SessionController.h");
    ck("c620 busy property",sc.find("Q_PROPERTY(bool busy READ isBusy")!=std::string::npos,1);
    ck("c620 loginError property",sc.find("Q_PROPERTY(QString loginError")!=std::string::npos,1);
    std::string scc=slurp("src/SessionController.cpp");
    ck("c620 busy guard",scc.find("if (m_busy) return;")!=std::string::npos,1);
    ck("c620 attempt capture",scc.find("const qint64 attempt = ++m_attempt;")!=std::string::npos,1);
    ck("c620 stale completion drop",scc.find("if (attempt != m_attempt || !m_busy) return;")!=std::string::npos,1);
    ck("c620 logout cancels attempt",scc.find("++m_attempt;")!=std::string::npos,1);
    ck("c620 error observed set c633",scc.find("setLoginError(message, code);")!=std::string::npos,1);
    ck("c620 busy equality guard",scc.find("if (m_busy == busy) return;")!=std::string::npos,1);
    ck("c620 main busy binding",main.find("SessionController::busyChanged")!=std::string::npos,1);
    ck("c620 main error binding",main.find("SessionController::loginErrorChanged")!=std::string::npos,1);
    ck("c620 main projection seed",main.find("projectAttempt();  // seed")!=std::string::npos,1);
    ck("c620 main no scattered reset",main.find("dialog.setBusy(false)")==std::string::npos,1);
    std::string ldc=slurp("src/LoginDialog.cpp");
    ck("c620 dialog no busy write on click",ldc.find("setBusy(true)")==std::string::npos,1);
    ck("c620 dialog error no busy mask",ldc.find("setBusy(false)")==std::string::npos,1);
  }
  ck("c620 abi constant cycle",lp_c620_stateownership_constant(1,&c)==LP_OK&&c==620,1);
  ck("c620 abi constant inventory",lp_c620_stateownership_constant(5,&c)==LP_OK&&c==16,1);
  ck("c620 abi constant bad",lp_c620_stateownership_constant(99,&c)!=LP_OK,1);
  ck("c620 abi constant null",lp_c620_stateownership_constant(0,nullptr)!=LP_OK,1);
  ck("c620 abi string harness",lp_c620_stateownership_string(1,&str)==LP_OK&&std::string(str)=="observable_migration_harness",1);
  ck("c620 abi string bad",lp_c620_stateownership_string(99,&str)!=LP_OK,1);
  for(int k=0;k<4;k++)
    ck("c620 abi decision",lp_c620_stateownership_decision(k,&d)==LP_OK&&d==1,1);
  ck("c620 abi decision bad",lp_c620_stateownership_decision(99,&d)!=LP_OK,1);
  ck("c620 abi plan ok",lp_c620_stateownership_plan(1,1,1,1,1,1,1,1,0,0,&d)==LP_OK&&d==1,1);
  ck("c620 abi plan blocked",lp_c620_stateownership_plan(0,1,1,1,1,1,1,1,0,0,&d)==LP_OK&&d==0,1);
  /* D-C621 session-scoped reset + logout + retranslate */
  { SessionScopedState d;
    ck("c621 default is reset",sessionStateIsReset(d),1);
    d.capsLive=true; d.probePending=false; d.hasEntries=true;
    d.searchActive=true; d.kindFilter=true; d.forSaleOnly=true;
    d.surfaceAvailable=true; d.resultCount=3; d.capabilityCount=5;
    ck("c621 dirty not reset",sessionStateIsReset(d),0);
    auto plan=resetPlan(d,4,5);
    ck("c621 plan clears caps",plan.clearCaps,1);
    ck("c621 plan clears entries",plan.clearEntries,1);
    ck("c621 plan clears filters",plan.clearFilters,1);
    ck("c621 plan clears surface",plan.clearSurface,1);
    ck("c621 plan preserves install",plan.preserveInstall,1);
    ck("c621 plan notifies",plan.notify,1);
    auto r=resetSessionState(d);
    ck("c621 reset clean",sessionStateIsReset(r),1);
    ck("c621 reset probe pending",r.probePending,1);
    ck("c621 reset counts zero",r.resultCount+r.capabilityCount,0);
    auto again=resetPlan(r,5,6);
    ck("c621 second reset silent",again.notify,0);
    ck("c621 second reset no clears",
       again.clearCaps||again.clearEntries||again.clearFilters||again.clearSurface,0);
    ck("c621 same epoch no reset",resetPlan(d,5,5).notify,0);
    ck("c621 epoch change requires",epochChangeRequiresReset(5,6),1);
    ck("c621 epoch same no",epochChangeRequiresReset(5,5),0);
    SessionScopedState partial; partial.hasEntries=true;
    auto pp=resetPlan(partial,1,2);
    ck("c621 partial clears entries only",pp.clearEntries&&!pp.clearCaps&&!pp.clearSurface,1);
  }
  ck("c621 install survives",scopeSurvivesEpochChange(StateScope::Install),1);
  ck("c621 session resets",scopeSurvivesEpochChange(StateScope::Session),0);
  ck("c621 attempt resets",scopeSurvivesEpochChange(StateScope::Attempt),0);
  ck("c621 presentation resets",scopeSurvivesEpochChange(StateScope::Presentation),0);
  ck("c621 surface live in session",normalizedSurface(true,true),1);
  ck("c621 surface refused logged out",normalizedSurface(false,true),0);
  ck("c621 surface off in session",normalizedSurface(true,false),0);
  ck("c621 surface off logged out",normalizedSurface(false,false),0);
  ck("c621 surfaceCanBeAvailable gate",surfaceCanBeAvailable(false,true),0);
  ck("c621 logout enabled logged in",logoutActionEnabled(true,false),1);
  ck("c621 logout enabled busy",logoutActionEnabled(false,true),1);
  ck("c621 logout enabled both",logoutActionEnabled(true,true),1);
  ck("c621 logout disabled idle",logoutActionEnabled(false,false),0);
  ck("c621 retranslate preserves",retranslatePreservesState(true,true,true,true),1);
  ck("c621 retranslate selection loss fails",retranslatePreservesState(false,true,true,true),0);
  ck("c621 retranslate text loss fails",retranslatePreservesState(true,false,true,true),0);
  ck("c621 retranslate busy loss fails",retranslatePreservesState(true,true,false,true),0);
  ck("c621 retranslate error loss fails",retranslatePreservesState(true,true,true,false),0);
  ck("c621 sessionResetOk",sessionResetOk(),1);
  { std::string wt=slurp("src/WorldToolsPanel.cpp");
    ck("c621 panel reset exists",wt.find("WorldToolsPanel::resetSessionState()")!=std::string::npos,1);
    ck("c621 panel reset idempotent",wt.find("if (alreadyReset) return;")!=std::string::npos,1);
    ck("c621 panel reset caps",wt.find("m_caps = worldtools::Capabilities{};")!=std::string::npos,1);
    ck("c621 panel reset probe",wt.find("m_probePending = true;")!=std::string::npos,1);
    ck("c621 panel reset entries",wt.find("m_entries.clear();")!=std::string::npos,1);
    ck("c621 panel reset signal-blocked",wt.find("QSignalBlocker blockSearch")!=std::string::npos,1);
    std::string vh=slurp("src/ViewportHostWidget.cpp");
    ck("c621 viewport surface cleared on end",vh.find("if (!active && m_surfaceAvailable)")!=std::string::npos,1);
    ck("c621 viewport surface refused logged out",vh.find("surfaceAllowed(\n            m_sessionActive, m_gate.state())")!=std::string::npos,1);
    std::string ld=slurp("src/LoginDialog.cpp");
    ck("c621 dialog language change",ld.find("QEvent::LanguageChange")!=std::string::npos,1);
    ck("c621 dialog retranslate",ld.find("LoginDialog::retranslate()")!=std::string::npos,1);
    ck("c621 dialog busy-aware button",ld.find("m_busy ? lpTr")!=std::string::npos,1);
    ck("c621 main logout action",main.find("session_logout")!=std::string::npos,1);
    ck("c621 main logout wired",main.find("&linkpoint::SessionController::logout")!=std::string::npos,1);
    ck("c621 main epoch reset",main.find("worldTools->resetSessionState();")!=std::string::npos,1);
    ck("c621 main epoch tracked",main.find("seenEpoch = session.sessionEpoch();")!=std::string::npos,1);
    ck("c621 main menus retitled",main.find("sessionMenu->setTitle")!=std::string::npos&&main.find("settingsMenu->setTitle")!=std::string::npos,1);
  }
  ck("c621 abi constant cycle",lp_c621_sessionreset_constant(1,&c)==LP_OK&&c==621,1);
  ck("c621 abi constant scopes",lp_c621_sessionreset_constant(2,&c)==LP_OK&&c==4,1);
  ck("c621 abi constant bad",lp_c621_sessionreset_constant(99,&c)!=LP_OK,1);
  ck("c621 abi constant null",lp_c621_sessionreset_constant(0,nullptr)!=LP_OK,1);
  ck("c621 abi string harness",lp_c621_sessionreset_string(1,&str)==LP_OK&&std::string(str)=="observable_migration_harness",1);
  ck("c621 abi string reset",lp_c621_sessionreset_string(3,&str)==LP_OK&&std::string(str)=="resetSessionState",1);
  ck("c621 abi string bad",lp_c621_sessionreset_string(99,&str)!=LP_OK,1);
  for(int k=0;k<4;k++)
    ck("c621 abi decision",lp_c621_sessionreset_decision(k,&d)==LP_OK&&d==1,1);
  ck("c621 abi decision bad",lp_c621_sessionreset_decision(99,&d)!=LP_OK,1);
  ck("c621 abi plan ok",lp_c621_sessionreset_plan(1,1,1,1,1,1,1,1,0,0,&d)==LP_OK&&d==1,1);
  ck("c621 abi plan blocked",lp_c621_sessionreset_plan(0,1,1,1,1,1,1,1,0,0,&d)==LP_OK&&d==0,1);

  /* c630 typed status notice single owner */
  { ck("c630 cycle",kCycle630,630);
    ck("c630 decisions",kDecisions630,4);
    ck("c630 session in",statusNoticeIsSession(StatusNoticeKind::SessionLoggedIn),1);
    ck("c630 session out",statusNoticeIsSession(StatusNoticeKind::SessionLoggedOut),1);
    ck("c630 exp not session",statusNoticeIsSession(StatusNoticeKind::Experimental),0);
    ck("c630 gfx not session",statusNoticeIsSession(StatusNoticeKind::GraphicsUnavailable),0);
    ck("c630 tp not session",statusNoticeIsSession(StatusNoticeKind::TeleportFailed),0);
    ck("c630 profile not session",statusNoticeIsSession(StatusNoticeKind::ProfileNotice),0);
    cks("c630 domain in",statusNoticeDomain(StatusNoticeKind::SessionLoggedIn),"shell");
    cks("c630 domain out",statusNoticeDomain(StatusNoticeKind::SessionLoggedOut),"shell");
    cks("c630 domain exp",statusNoticeDomain(StatusNoticeKind::Experimental),"settings");
    cks("c630 domain gfx",statusNoticeDomain(StatusNoticeKind::GraphicsUnavailable),"settings");
    cks("c630 domain tp",statusNoticeDomain(StatusNoticeKind::TeleportFailed),"world");
    cks("c630 domain profile social c631",statusNoticeDomain(StatusNoticeKind::ProfileNotice),"social");
    cks("c630 key in",statusNoticeSourceKey(StatusNoticeKind::SessionLoggedIn),"Logged in as %1");
    cks("c630 key out",statusNoticeSourceKey(StatusNoticeKind::SessionLoggedOut),"Logged out");
    cks("c630 key exp",statusNoticeSourceKey(StatusNoticeKind::Experimental),"Experimental Filament engine: %1");
    cks("c630 key gfx",statusNoticeSourceKey(StatusNoticeKind::GraphicsUnavailable),"Graphics settings are not available yet.");
    cks("c630 key tp",statusNoticeSourceKey(StatusNoticeKind::TeleportFailed),"Teleport failed: %1");
    cks("c630 key profile c631",statusNoticeSourceKey(StatusNoticeKind::ProfileNotice),"%1: %2");
    ck("c630 retranslate in",statusNoticeRetranslatable(StatusNoticeKind::SessionLoggedIn),1);
    ck("c630 retranslate exp",statusNoticeRetranslatable(StatusNoticeKind::Experimental),1);
    ck("c630 retranslate tp",statusNoticeRetranslatable(StatusNoticeKind::TeleportFailed),1);
    ck("c630 profile retranslatable c631",statusNoticeRetranslatable(StatusNoticeKind::ProfileNotice),1);
    auto in=sessionStatusNotice(true,"Ada");
    ck("c630 session notice kind",in.kind==StatusNoticeKind::SessionLoggedIn,1);
    cks("c630 session notice arg",in.arg.c_str(),"Ada");
    auto out=sessionStatusNotice(false,"Ada");
    ck("c630 logout notice kind",out.kind==StatusNoticeKind::SessionLoggedOut,1);
    ck("c630 logout arg cleared",out.arg.empty(),1);
    StatusNotice tp{StatusNoticeKind::TeleportFailed,"nope",false};
    ck("c630 transient survives notify",statusNoticeAfterSessionRefresh(tp,false,true,"Ada")==tp,1);
    ck("c630 transient epoch replaced",statusNoticeAfterSessionRefresh(tp,true,false,"").kind==StatusNoticeKind::SessionLoggedOut,1);
    ck("c630 session notice refreshed",statusNoticeAfterSessionRefresh(in,false,true,"Bob").arg=="Bob",1);
    ck("c630 refresh replaces session",sessionRefreshReplacesNotice(in,false),1);
    ck("c630 refresh keeps transient",sessionRefreshReplacesNotice(tp,false),0);
    ck("c630 refresh epoch always",sessionRefreshReplacesNotice(tp,true),1);
    StatusNotice exp{StatusNoticeKind::Experimental,"",true};
    ck("c630 exp flag in equality",!(exp==StatusNotice{StatusNoticeKind::Experimental,"",false}),1);
    ck("c630 equality same",exp==exp,1);
    ck("c630 statusNoticeOk",statusNoticeOk(),1);
    std::string mn=slurp("src/main.cpp");
    ck("c630 one showMessage",mn.find("showMessage")==mn.rfind("showMessage"),1);
    ck("c630 one applyTitle",mn.find("auto applyTitle")==mn.rfind("auto applyTitle"),1);
    ck("c630 owner typed",mn.find("ob::StatusNotice statusNotice")!=std::string::npos,1);
    ck("c630 language rederives status",mn.find("applyTitle();\n                                 applyStatus();")!=std::string::npos,1);
    ck("c630 teleport typed c632",mn.find("ob::teleportStatusNotice(")!=std::string::npos,1);
    ck("c630 profile typed",mn.find("K::ProfileNotice")!=std::string::npos,1);
    ck("c630 refresh rule wired",mn.find("statusNoticeAfterSessionRefresh(")!=std::string::npos,1);
  }
  ck("c630 abi constant cycle",lp_c630_statusnotice_constant(1,&c)==LP_OK&&c==630,1);
  ck("c630 abi constant kinds",lp_c630_statusnotice_constant(3,&c)==LP_OK&&c==6,1);
  ck("c630 abi constant bad",lp_c630_statusnotice_constant(99,&c)!=LP_OK,1);
  ck("c630 abi constant null",lp_c630_statusnotice_constant(0,nullptr)!=LP_OK,1);
  ck("c630 abi string harness",lp_c630_statusnotice_string(1,&str)==LP_OK&&std::string(str)=="observable_migration_harness",1);
  ck("c630 abi string type",lp_c630_statusnotice_string(3,&str)==LP_OK&&std::string(str)=="StatusNotice",1);
  ck("c630 abi string bad",lp_c630_statusnotice_string(99,&str)!=LP_OK,1);
  for(int k=0;k<4;k++)
    ck("c630 abi decision",lp_c630_statusnotice_decision(k,&d)==LP_OK&&d==1,1);
  ck("c630 abi decision bad",lp_c630_statusnotice_decision(99,&d)!=LP_OK,1);
  ck("c630 abi plan ok",lp_c630_statusnotice_plan(1,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==1,1);
  ck("c630 abi plan blocked",lp_c630_statusnotice_plan(0,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==0,1);

  /* c631 typed profile notice */
  { ck("c631 cycle",kCycle631,631);
    ck("c631 decisions",kDecisions631,4);
    auto pend=profileNoticeForOpen("Ada","id-1",true,true);
    ck("c631 pending kind",pend.kind==StatusNoticeKind::ProfileNotice,1);
    cks("c631 pending name",pend.arg.c_str(),"Ada");
    cks("c631 pending id",pend.arg2.c_str(),"id-1");
    ck("c631 pending state",pend.profileState==ProfileNoticeState::PendingBaseVerb,1);
    ck("c631 pending reason",pend.profileReason==ProfileNoticeReason::GridServiceNotConnected,1);
    auto disc=profileNoticeForOpen("Ada","id-1",true,false);
    ck("c631 disconnected state",disc.profileState==ProfileNoticeState::Unavailable,1);
    ck("c631 disconnected reason",disc.profileReason==ProfileNoticeReason::NotConnected,1);
    auto bad=profileNoticeForOpen("Ada","",false,true);
    ck("c631 unresolved state",bad.profileState==ProfileNoticeState::Unavailable,1);
    ck("c631 unresolved reason",bad.profileReason==ProfileNoticeReason::UnresolvedUuid,1);
    auto badDisc=profileNoticeForOpen("Ada","",false,false);
    ck("c631 unresolved beats disconnected",badDisc.profileReason==ProfileNoticeReason::UnresolvedUuid,1);
    cks("c631 reason key unresolved",profileNoticeReasonSourceKey(ProfileNoticeReason::UnresolvedUuid),"Resident UUID is unresolved.");
    cks("c631 reason key notconnected",profileNoticeReasonSourceKey(ProfileNoticeReason::NotConnected),"Not connected to Second Life.");
    cks("c631 reason key grid",profileNoticeReasonSourceKey(ProfileNoticeReason::GridServiceNotConnected),"Grid profile service is not connected.");
    cks("c631 reason key none",profileNoticeReasonSourceKey(ProfileNoticeReason::None),"");
    cks("c631 name empty fallback",profileNoticeDisplayName("","Resident").c_str(),"Resident");
    cks("c631 name spaces fallback",profileNoticeDisplayName("  \t ","Resident").c_str(),"Resident");
    cks("c631 name trimmed",profileNoticeDisplayName(" Ada ","Resident").c_str(),"Ada");
    cks("c631 name kept",profileNoticeDisplayName("Ada Lovelace","Resident").c_str(),"Ada Lovelace");
    auto other=profileNoticeForOpen("Ada","id-2",true,true);
    ck("c631 identity not suppressed",!(pend==other),1);
    ck("c631 same notice equal",pend==profileNoticeForOpen("Ada","id-1",true,true),1);
    ck("c631 state change not suppressed",!(pend==disc),1);
    ck("c631 reason change not suppressed",!(disc==bad),1);
    ck("c631 name change not suppressed",!(pend==profileNoticeForOpen("Bob","id-1",true,true)),1);
    ck("c631 transient survives notify",statusNoticeAfterSessionRefresh(pend,false,true,"Ada")==pend,1);
    ck("c631 transient epoch replaced",statusNoticeAfterSessionRefresh(pend,true,false,"").kind==StatusNoticeKind::SessionLoggedOut,1);
    ck("c631 profileNoticeOk631",profileNoticeOk631(),1);
    ck("c631 state order loading",static_cast<int>(ProfileNoticeState::Loading),0);
    ck("c631 state order pending",static_cast<int>(ProfileNoticeState::PendingBaseVerb),1);
    ck("c631 state order loaded",static_cast<int>(ProfileNoticeState::Loaded),2);
    ck("c631 state order unavailable",static_cast<int>(ProfileNoticeState::Unavailable),3);
    std::string mn=slurp("src/main.cpp");
    ck("c631 main typed construct",mn.find("ob::profileStatusNotice(")!=std::string::npos,1);
    ck("c631 main reason key",mn.find("profileNoticeReasonSourceKey(")!=std::string::npos,1);
    ck("c631 main resident fallback",mn.find("profileNoticeDisplayName(")!=std::string::npos,1);
    ck("c631 main no verbatim profile",mn.find("owner-localized, verbatim")==std::string::npos,1);
    ck("c631 main nothing discarded",mn.find("Q_UNUSED(loadState)")==std::string::npos,1);
    std::string sc=slurp("src/SessionController.cpp");
    ck("c631 controller typed",sc.find("profileNoticeForOpen(")!=std::string::npos,1);
    ck("c631 controller no hardcoded text",sc.find("QStringLiteral(\"Resident UUID")==std::string::npos,1);
    ck("c631 controller no preformat",sc.find("displayName + QStringLiteral")==std::string::npos,1);
    std::string sh=slurp("include/linkpoint_linux/SessionController.h");
    ck("c631 signal reason kind",sh.find("int reasonKind")!=std::string::npos,1);
  }
  ck("c631 abi constant cycle",lp_c631_profilenotice_constant(1,&c)==LP_OK&&c==631,1);
  ck("c631 abi constant decisions",lp_c631_profilenotice_constant(2,&c)==LP_OK&&c==4,1);
  ck("c631 abi constant states",lp_c631_profilenotice_constant(3,&c)==LP_OK&&c==4,1);
  ck("c631 abi constant reasons",lp_c631_profilenotice_constant(4,&c)==LP_OK&&c==4,1);
  ck("c631 abi constant bad",lp_c631_profilenotice_constant(99,&c)!=LP_OK,1);
  ck("c631 abi constant null",lp_c631_profilenotice_constant(0,nullptr)!=LP_OK,1);
  ck("c631 abi string harness",lp_c631_profilenotice_string(1,&str)==LP_OK&&std::string(str)=="observable_migration_harness",1);
  ck("c631 abi string type",lp_c631_profilenotice_string(3,&str)==LP_OK&&std::string(str)=="ProfileNoticeReason",1);
  ck("c631 abi string bad",lp_c631_profilenotice_string(99,&str)!=LP_OK,1);
  for(int k=0;k<4;k++)
    ck("c631 abi decision",lp_c631_profilenotice_decision(k,&d)==LP_OK&&d==1,1);
  ck("c631 abi decision bad",lp_c631_profilenotice_decision(99,&d)!=LP_OK,1);
  ck("c631 abi plan ok",lp_c631_profilenotice_plan(1,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==1,1);
  ck("c631 abi plan blocked",lp_c631_profilenotice_plan(0,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==0,1);

  /* c632 typed teleport notice */
  { namespace tf=linkpoint::teleportfailure;
    ck("c632 cycle",kCycle632,632);
    ck("c632 decisions",kDecisions632,4);
    auto cls=tf::classifyFailure("invalid_tport");
    auto n=teleportStatusNotice(cls.message,cls.reasonCode?*cls.reasonCode:"",cls.expectedUserError,tf::shouldAutoReport(cls));
    ck("c632 kind",n.kind==StatusNoticeKind::TeleportFailed,1);
    cks("c632 canonical arg",n.arg.c_str(),cls.message.c_str());
    cks("c632 reason code",n.teleportReasonCode.c_str(),"invalid_tport");
    ck("c632 expected",n.teleportExpected,1);
    ck("c632 no autoreport expected",n.teleportAutoReport,0);
    ck("c632 raw token not in arg",n.arg.find("invalid_tport")==std::string::npos,1);
    auto relocalize=[&](const StatusNotice& s,const char* tag){
      tf::Classified c; c.message=s.arg;
      if(!s.teleportReasonCode.empty()) c.reasonCode=s.teleportReasonCode;
      c.expectedUserError=s.teleportExpected;
      return tf::localizedMessage(c,tag); };
    cks("c632 relocalize en canonical",relocalize(n,"en").c_str(),cls.message.c_str());
    ck("c632 relocalize fr differs",relocalize(n,"fr")!=cls.message,1);
    ck("c632 relocalize fr stable",relocalize(n,"fr")==relocalize(n,"fr_CA"),1);
    ck("c632 relocalize unknown locale en",relocalize(n,"xx")==cls.message,1);
    auto prose=teleportStatusNotice("Sim said no.","",false,true);
    cks("c632 prose verbatim fr",relocalize(prose,"fr").c_str(),"Sim said no.");
    ck("c632 prose autoreport kept",prose.teleportAutoReport,1);
    ck("c632 reason change not suppressed",!(n==teleportStatusNotice(n.arg,"no_home",true,false)),1);
    ck("c632 expected change not suppressed",!(n==teleportStatusNotice(n.arg,"invalid_tport",false,false)),1);
    ck("c632 autoreport change not suppressed",!(n==teleportStatusNotice(n.arg,"invalid_tport",true,true)),1);
    ck("c632 same notice equal",n==teleportStatusNotice(n.arg,"invalid_tport",true,false),1);
    ck("c632 transient survives notify",statusNoticeAfterSessionRefresh(n,false,true,"Ada")==n,1);
    ck("c632 transient epoch replaced",statusNoticeAfterSessionRefresh(n,true,false,"").kind==StatusNoticeKind::SessionLoggedOut,1);
    ck("c632 teleportNoticeOk632",teleportNoticeOk632(),1);
    std::string mn=slurp("src/main.cpp");
    ck("c632 main typed construct",mn.find("ob::teleportStatusNotice(")!=std::string::npos,1);
    ck("c632 main relocalizes",mn.find("tf::localizedMessage(")!=std::string::npos,1);
    ck("c632 main active tag",mn.find("resolveActive(")!=std::string::npos,1);
    ck("c632 main nothing discarded",mn.find("Q_UNUSED(reasonCode)")==std::string::npos,1);
    std::string sc=slurp("src/SessionController.cpp");
    ck("c632 controller canonical",sc.find("QString::fromUtf8(c.message)")!=std::string::npos,1);
    ck("c632 controller no localize",sc.find("tf::localizedMessage")==std::string::npos,1);
    ck("c632 controller no locale tag",sc.find("localeTag")==std::string::npos,1);
    std::string sh=slurp("include/linkpoint_linux/SessionController.h");
    ck("c632 slot no locale tag",sh.find("const QString& localeTag")==std::string::npos,1);
  }
  ck("c632 abi constant cycle",lp_c632_teleportnotice_constant(1,&c)==LP_OK&&c==632,1);
  ck("c632 abi constant decisions",lp_c632_teleportnotice_constant(2,&c)==LP_OK&&c==4,1);
  ck("c632 abi constant codes",lp_c632_teleportnotice_constant(3,&c)==LP_OK&&c==13,1);
  ck("c632 abi constant bad",lp_c632_teleportnotice_constant(99,&c)!=LP_OK,1);
  ck("c632 abi constant null",lp_c632_teleportnotice_constant(0,nullptr)!=LP_OK,1);
  ck("c632 abi string harness",lp_c632_teleportnotice_string(1,&str)==LP_OK&&std::string(str)=="observable_migration_harness",1);
  ck("c632 abi string type",lp_c632_teleportnotice_string(3,&str)==LP_OK&&std::string(str)=="teleportStatusNotice",1);
  ck("c632 abi string bad",lp_c632_teleportnotice_string(99,&str)!=LP_OK,1);
  for(int k=0;k<4;k++)
    ck("c632 abi decision",lp_c632_teleportnotice_decision(k,&d)==LP_OK&&d==1,1);
  ck("c632 abi decision bad",lp_c632_teleportnotice_decision(99,&d)!=LP_OK,1);
  ck("c632 abi plan ok",lp_c632_teleportnotice_plan(1,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==1,1);
  ck("c632 abi plan blocked",lp_c632_teleportnotice_plan(0,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==0,1);

  /* c633 typed loginError notice */
  { ck("c633 cycle",kCycle633,633);
    ck("c633 decisions",kDecisions633,4);
    ck("c633 codes",kLoginErrorCodes633,9);
    const char* codes[]={"mfa_required","bad_credentials","already_logged_in","terms","update_required","critical_message","account_disabled","mfa_failed","login_failed"};
    for(const char* code:codes){
      auto d=loginErrorDisplay({code,""});
      ck("c633 known canonical",d.known&&d.translateSource&&!d.source.empty(),1);
      ck("c633 raw token never shown",d.source.find(code)==std::string::npos,1);
    }
    cks("c633 bad creds text",loginErrorDisplay({"bad_credentials","anything"}).source.c_str(),"The name or password is incorrect.");
    ck("c633 code identity equality",!(LoginErrorState{"terms","x"}==LoginErrorState{"update_required","x"}),1);
    ck("c633 same state equal",LoginErrorState{"terms","x"}==LoginErrorState{"terms","x"},1);
    ck("c633 empty state",LoginErrorState{}.empty(),1);
    ck("c633 code-only not empty",!LoginErrorState{"terms",""}.empty(),1);
    auto crit=loginErrorDisplay({"critical_message",std::string(loginErrorCanonical("critical_message"))+" Grid words."});
    ck("c633 critical label translates",crit.translateSource&&crit.known,1);
    cks("c633 critical suffix verbatim",crit.suffix.c_str()," Grid words.");
    auto critBare=loginErrorDisplay({"critical_message",""});
    ck("c633 critical bare label",critBare.suffix.empty()&&critBare.source==loginErrorCanonical("critical_message"),1);
    auto critOdd=loginErrorDisplay({"critical_message","Grid only words."});
    ck("c633 critical nonlabel verbatim",!critOdd.translateSource&&critOdd.source=="Grid only words.",1);
    auto prose=loginErrorDisplay({"weird_code","Sim said no."});
    ck("c633 unknown prose verbatim",!prose.known&&!prose.translateSource&&prose.source=="Sim said no.",1);
    auto nocode=loginErrorDisplay({"","Grid prose."});
    ck("c633 empty code prose verbatim",!nocode.translateSource&&nocode.source=="Grid prose.",1);
    cks("c633 empty fallback",loginErrorDisplay({"weird",""}).source.c_str(),"Login failed");
    ck("c633 loginErrorOk633",loginErrorOk633(),1);
    std::string mn=slurp("src/main.cpp");
    ck("c633 main typed display",mn.find("ob::loginErrorDisplay(state)")!=std::string::npos,1);
    ck("c633 main code projected",mn.find("session.loginErrorCode()")!=std::string::npos,1);
    ck("c633 main code notify wired",mn.find("loginErrorCodeChanged")!=std::string::npos,1);
    std::string sc=slurp("src/SessionController.cpp");
    ck("c633 controller code owner",sc.find("setLoginError(message, code)")!=std::string::npos,1);
    ck("c633 controller pair equality",sc.find("m_loginErrorCode == code")!=std::string::npos,1);
    std::string sh=slurp("include/linkpoint_linux/SessionController.h");
    ck("c633 code property",sh.find("Q_PROPERTY(QString loginErrorCode")!=std::string::npos,1);
    std::string ld=slurp("src/LoginDialog.cpp");
    ck("c633 dialog relocalizes",ld.find("renderError();  // c633")!=std::string::npos,1);
    ck("c633 dialog lpTr login",ld.find("lpTr(Strings::kLogin,")!=std::string::npos,1);
  }
  ck("c633 abi constant cycle",lp_c633_loginerror_constant(1,&c)==LP_OK&&c==633,1);
  ck("c633 abi constant decisions",lp_c633_loginerror_constant(2,&c)==LP_OK&&c==4,1);
  ck("c633 abi constant codes",lp_c633_loginerror_constant(3,&c)==LP_OK&&c==9,1);
  ck("c633 abi constant bad",lp_c633_loginerror_constant(99,&c)!=LP_OK,1);
  ck("c633 abi constant null",lp_c633_loginerror_constant(0,nullptr)!=LP_OK,1);
  ck("c633 abi string harness",lp_c633_loginerror_string(1,&str)==LP_OK&&std::string(str)=="observable_migration_harness",1);
  ck("c633 abi string type",lp_c633_loginerror_string(3,&str)==LP_OK&&std::string(str)=="LoginErrorState",1);
  ck("c633 abi string bad",lp_c633_loginerror_string(99,&str)!=LP_OK,1);
  for(int k=0;k<4;k++)
    ck("c633 abi decision",lp_c633_loginerror_decision(k,&d)==LP_OK&&d==1,1);
  ck("c633 abi decision bad",lp_c633_loginerror_decision(99,&d)!=LP_OK,1);
  ck("c633 abi plan ok",lp_c633_loginerror_plan(1,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==1,1);
  ck("c633 abi plan blocked",lp_c633_loginerror_plan(0,1,1,1,1,1,1,1,1,1,&d)==LP_OK&&d==0,1);
  std::printf("observable_migration: %d [ok], %d [FAIL]\n", ok, fail);
  return fail ? 1 : 0;
}
