/* Mirror cycle 615: Apple PR #192 @Observable migration,
 * translated to Linux Qt6 parameters. Qt-free contract;
 * Qt6 moc/Q_PROPERTY compile + base linux .so U-66 pending.
 * Origin: merge 82939aea, head c1d36f9c, base a0cf949e,
 * 31 files +189/-173. Contract, not Swift copy: observable
 * state = QObject Q_PROPERTY(READ ... NOTIFY ...), fine-
 * grained invalidation = per-property NOTIFY (never a
 * coarse object-wide changed()), @ObservationIgnored =
 * plain member with no property, @State ownership =
 * QObject parent ownership, @Environment = explicit
 * single-instance injection, @Bindable = two-way property
 * binding only where a control writes back. */
#ifndef LINKPOINT_LINUX_OBSERVABLEMIGRATION_H
#define LINKPOINT_LINUX_OBSERVABLEMIGRATION_H
#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>
namespace linkpoint::observable {
inline constexpr int kCycle = 615;
inline constexpr int kOriginPr = 192;
inline constexpr int kOriginFiles = 31;
inline constexpr int kOriginAdditions = 189;
inline constexpr int kOriginDeletions = 173;
inline constexpr int kClaimedStores = 17;
inline constexpr int kPatchedObservable = 15;
inline constexpr int kPatchedIgnored = 55;

/* D-C615-1: property classification. Observed = Q_PROPERTY
 * with NOTIFY; Ignored = internal, no property/signal;
 * Computed = derived READ with NOTIFY of its inputs. */
enum class PropKind { Observed, Ignored, Computed };
enum class Access { ReadOnly, PrivateSet, ReadWrite };
struct Property {
  std::string name;
  PropKind kind = PropKind::Observed;
  Access access = Access::PrivateSet;
  bool uiRead = false;       /* a widget/binding reads it */
  bool hasNotify = false;    /* NOTIFY signal declared */
  bool equalityGuarded = false;
};
inline bool propertyValid(const Property& p) {
  if (p.name.empty()) return false;
  if (p.kind == PropKind::Ignored)
    return !p.uiRead && !p.hasNotify; /* D-3 below */
  /* Observed/Computed UI state must notify, guarded. */
  return p.hasNotify && p.equalityGuarded;
}
/* Computed must name at least one observed input, and
 * never be writable (no setter, no Bindable). */
inline bool computedValid(const Property& p, int inputs) {
  return p.kind == PropKind::Computed && inputs >= 1 &&
         p.access == Access::ReadOnly && propertyValid(p);
}

/* D-C615-2: fine-grained invalidation. A change to one
 * property invalidates only its readers; readers of other
 * properties (the old ObservableObject whole-object
 * invalidation) are untouched. Same-value set is a no-op:
 * @Observable fires on assignment regardless -- defect not
 * copied; Qt setters guard with == before emit. */
struct Reader { std::string id; std::set<std::string> reads; };
inline std::vector<std::string> invalidated(
    const std::vector<Reader>& rs,
    const std::set<std::string>& changed) {
  std::vector<std::string> out;
  for (auto& r : rs)
    for (auto& c : changed)
      if (r.reads.count(c)) { out.push_back(r.id); break; }
  return out;
}
template <typename T>
inline bool setGuarded(T& slot, const T& v) {
  if (slot == v) return false; /* no NOTIFY */
  slot = v; return true;       /* caller emits NOTIFY */
}
/* Batch/transaction: coalesce to one NOTIFY per property,
 * first-change order preserved; net no-op (set then set
 * back) emits nothing. */
struct Change { std::string prop; long long from, to; };
inline std::vector<std::string> coalesce(
    const std::vector<Change>& cs) {
  std::vector<std::string> order;
  std::set<std::string> seen;
  for (auto& c : cs) if (!seen.count(c.prop)) {
    seen.insert(c.prop); order.push_back(c.prop); }
  std::vector<std::string> out;
  for (auto& p : order) {
    long long first = 0, last = 0; bool f = true;
    for (auto& c : cs) if (c.prop == p) {
      if (f) { first = c.from; f = false; } last = c.to; }
    if (first != last) out.push_back(p);
  }
  return out;
}

/* D-C615-3: @ObservationIgnored classification. Internal
 * machinery is ignored; UI-read state never is. Origin
 * ignored isSnapshotPreviewPresented / floatingStack /
 * account / touchJoystickState -- if a view reads those,
 * it silently stops updating; not copied. */
enum class MemberRole { UiState, Task, Timer, Defaults,
  Callback, Cache, Engine, Transport, WeakRef, FileStore };
inline PropKind classify(MemberRole r, bool uiRead) {
  if (uiRead) return PropKind::Observed;
  return r == MemberRole::UiState ? PropKind::Observed
                                  : PropKind::Ignored;
}
inline bool ignoredAuditOk(const std::vector<Property>& ps) {
  for (auto& p : ps) if (!propertyValid(p)) return false;
  return true;
}

/* D-C615-4: identity / lifetime / injection.
 * StateOwned: created once, identity stable across view
 *   recreation, destroyed with owner (QObject parent).
 * Environment: exactly one provider instance; consumer
 *   without provider is a hard error, never a fresh copy.
 * Bindable: two-way only for ReadWrite properties a
 *   control writes; ReadOnly/PrivateSet never bindable.
 * Borrowed: plain pointer/reference, no ownership, must
 *   not outlive owner (QPointer guard in Qt shell).
 * Shared: singleton identity stable; storage form must
 *   not recreate it per view (origin plain-var shared). */
enum class Ownership { StateOwned, Environment, Bindable,
                       Borrowed, Shared };
struct StoreRef {
  Ownership own = Ownership::StateOwned;
  bool providerPresent = true;
  bool recreatedPerView = false;
  bool outlivesOwner = false;
  Access access = Access::PrivateSet;
};
inline bool storeRefValid(const StoreRef& s) {
  if (s.recreatedPerView || s.outlivesOwner) return false;
  if (s.own == Ownership::Environment)
    return s.providerPresent;
  if (s.own == Ownership::Bindable)
    return s.access == Access::ReadWrite;
  return true;
}
inline bool identityStable(Ownership o, bool recreated) {
  return !recreated &&
    (o == Ownership::StateOwned ||
     o == Ownership::Environment ||
     o == Ownership::Shared);
}

/* D-C615-5: threading / lifecycle. Mutation + NOTIFY on
 * GUI thread only (@MainActor stores); worker results
 * marshal via queued connection. NOTIFY handler mutating
 * the same property is deferred/coalesced, never recursed.
 * Destruction disconnects: no emit after destroy, no
 * dangling borrowed ref (QPointer nulls). */
enum class Thread { Gui, Worker };
enum class Emit { Now, QueueToGui, DeferReentrant, DropDestroyed };
inline Emit emitDecision(Thread t, bool destroyed,
                         bool inNotifyOfSameProp) {
  if (destroyed) return Emit::DropDestroyed;
  if (t == Thread::Worker) return Emit::QueueToGui;
  if (inNotifyOfSameProp) return Emit::DeferReentrant;
  return Emit::Now;
}

/* D-C615-6: migration completeness audit. Zero legacy
 * tokens in CODE (comments/strings stripped -- origin
 * test asserted a source substring; not copied), every
 * two-way binding backed by Bindable, every environment
 * consumer matched by a provider, claimed counts equal
 * actual (origin body claimed 17 stores / Navigation-
 * Coordinator; patch adds 15 @Observable, that file
 * absent -- claimed!=actual must flag, not pass). */
struct Audit {
  int legacyTokensInCode = 0;
  int bindings = 0, bindableBacked = 0;
  int envConsumers = 0, envProviders = 0;
  int claimed = 0, actual = 0;
};
inline bool auditOk(const Audit& a) {
  return a.legacyTokensInCode == 0 &&
         a.bindableBacked >= a.bindings &&
         a.envProviders >= 1 &&
         a.envConsumers >= 0 &&
         a.claimed == a.actual;
}
inline bool envMatched(const Audit& a) {
  return a.envConsumers == 0 || a.envProviders >= 1;
}
/* Legacy token scan over code only: strip // comments
 * and "..." strings first, whole-token match. */
inline int legacyTokenCount(std::string src) {
  std::string code;
  for (size_t i = 0; i < src.size();) {
    if (src.compare(i, 2, "//") == 0) {
      while (i < src.size() && src[i] != '\n') i++;
    } else if (src[i] == '"') {
      i++; while (i < src.size() && src[i] != '"') i++;
      if (i < src.size()) i++;
    } else code += src[i++];
  }
  static const char* toks[] = {"ObservableObject",
    "@Published", "@EnvironmentObject", "@ObservedObject",
    "@StateObject", "environmentObject", "import Combine"};
  int n = 0;
  for (auto* t : toks) {
    size_t p = 0;
    while ((p = code.find(t, p)) != std::string::npos) {
      n++; p += std::string(t).size(); }
  }
  return n;
}

/* D-C615-7: Linux store registry (the migrated set in Qt
 * parameters). SessionController is first real entry:
 * loggedIn/displayName Q_PROPERTYs, equality-guarded. */
inline const std::vector<std::string>& linuxStores() {
  static const std::vector<std::string> s = {
    "SessionController", "LoginDialog", "WorldToolsPanel",
    "LanguageSettingsDialog", "ViewportHost"};
  return s;
}
inline bool defectsNotCopied() {
  Property uiIgnored{"isSnapshotPreviewPresented",
    PropKind::Ignored, Access::PrivateSet, true, false, false};
  Audit claimed{0, 0, 0, 0, 1, kClaimedStores,
                kPatchedObservable};
  return !propertyValid(uiIgnored) && !auditOk(claimed) &&
         legacyTokenCount("// ObservableObject\n"
                          "\"@Published\"") == 0 &&
         legacyTokenCount("class X: ObservableObject {}")
           == 1;
}
/* D-C615-8: plan gate. */
inline bool planOk(bool fineGrained, bool guarded,
    bool ignoredAudit, bool identity, bool guiThread,
    bool audit, bool qtEntry, bool defects) {
  return fineGrained && guarded && ignoredAudit &&
         identity && guiThread && audit && qtEntry &&
         defects;
}

/* D-C616-1: follow-through audit (cycle 616). A declared
 * Q_PROPERTY nobody connects to is the Qt spelling of
 * @ObservationIgnored UI-read state: readers snapshot the
 * coarse event instead and go stale. Every observed
 * property needs >=1 live reader binding (connect in an
 * entry point) or an explicit external-consumer note;
 * every UI-read member is either an observed property
 * or derived in refresh() from one. */
struct Binding { std::string prop; std::string reader; };
inline bool bindingAuditOk(
    const std::vector<Property>& ps,
    const std::vector<Binding>& bs) {
  for (auto& p : ps) {
    if (!propertyValid(p)) return false;
    if (p.kind == PropKind::Ignored) continue;
    bool bound = false;
    for (auto& b : bs)
      if (b.prop == p.name && !b.reader.empty())
        bound = true;
    if (!bound) return false;
  }
  return true;
}
/* D-C616-2: actual Linux property inventory after the
 * follow-through (claimed == actual, D-C615-6): 2
 * SessionController + 2 LoginDialog + 3 WorldToolsPanel
 * + 1 LanguageSettingsDialog = 8, all NOTIFY + equality-
 * guarded, all UI-read. Internal members stay ignored:
 * deviceId/platformVersion/raw SessionInfo, widget
 * pointers, caps/entries payloads (counts observed). */
inline const std::vector<Property>& linuxProperties() {
  static const std::vector<Property> ps = {
    {"loggedIn", PropKind::Observed,
     Access::PrivateSet, true, true, true},
    {"displayName", PropKind::Computed,
     Access::ReadOnly, true, true, true},
    {"busy", PropKind::Observed,
     Access::PrivateSet, true, true, true},
    {"errorMessage", PropKind::Observed,
     Access::PrivateSet, true, true, true},
    {"probePending", PropKind::Observed,
     Access::PrivateSet, true, true, true},
    {"capabilityCount", PropKind::Computed,
     Access::ReadOnly, true, true, true},
    {"resultCount", PropKind::Computed,
     Access::ReadOnly, true, true, true},
    {"selectedTag", PropKind::Observed,
     Access::ReadWrite, true, true, true}};
  return ps;
}
inline const std::vector<Binding>& linuxBindings() {
  static const std::vector<Binding> bs = {
    {"loggedIn", "main status bar + world dock"},
    {"displayName", "main window title"},
    {"busy", "LoginDialog controls"},
    {"errorMessage", "LoginDialog error label"},
    {"probePending", "WorldToolsPanel status"},
    {"capabilityCount", "WorldToolsPanel status"},
    {"resultCount", "WorldToolsPanel results"},
    {"selectedTag", "LanguageSettingsDialog rows"}};
  return bs;
}
inline bool followThroughOk() {
  return linuxProperties().size() == 8 &&
         bindingAuditOk(linuxProperties(),
                        linuxBindings()) &&
         ignoredAuditOk(linuxProperties());
}
/* D-C616-3: setter suppression decision. Equal value:
 * no state write, no NOTIFY, no refresh/rebuild (the
 * panel results list and dialog rows are not rebuilt
 * for a same-value set). Changed: write, one NOTIFY,
 * readers refresh. */
enum class SetOutcome { Suppressed, Applied };
inline SetOutcome setOutcome(bool equal) {
  return equal ? SetOutcome::Suppressed
               : SetOutcome::Applied;
}

/* D-C617-1: derived values are computed, never stored
 * duplicates. Origin (Apple 646982e5, test-compile fix):
 * ResidentProfile.groupNames = groups.map(name) — a
 * computed projection, order preserved, no second stored
 * list to diverge (the c616-iOS duplicate-blacklist-store
 * defect class). Linux: ProfileDetails groupNames() is
 * already derived (blank names filtered — deliberate
 * divergence from the origin's verbatim map, recorded);
 * ViewportHostWidget::engineKind is computed from the
 * opt-in through selectEngine, never stored beside it.
 * A stored copy of a derivable value is a defect even if
 * it is currently equal. */
struct DerivedAudit {
  bool computedFromSource = false;
  bool storedDuplicate = false;
  bool orderPreserved = false;
};
inline bool derivedOk(const DerivedAudit& d) {
  return d.computedFromSource && !d.storedDuplicate &&
         d.orderPreserved;
}
/* One owner per observed value: readers bind to the
 * owner's NOTIFY; a second writable copy (snapshot +
 * settings + action checked-state, the pre-c617 viewport
 * opt-in) diverges silently. Persistence is a reader of
 * the owner, not a co-owner. */
inline bool singleOwnerOk(int writableCopies) {
  return writableCopies == 1;
}

/* D-C617-2: inventory after the ViewportHost wiring:
 * 8 (c616) + experimentalOptIn (ReadWrite, Settings
 * action writes) + sessionActive + surfaceAvailable +
 * engineKind (Computed from experimentalOptIn) = 12,
 * claimed == actual, all UI-read/NOTIFY/guarded, all
 * bound (bindingAuditOk). */
inline const std::vector<Property>& linuxProperties617() {
  static const std::vector<Property> ps = [] {
    std::vector<Property> v = linuxProperties();
    v.push_back({"experimentalOptIn", PropKind::Observed,
                 Access::ReadWrite, true, true, true});
    v.push_back({"sessionActive", PropKind::Observed,
                 Access::PrivateSet, true, true, true});
    v.push_back({"surfaceAvailable", PropKind::Observed,
                 Access::PrivateSet, true, true, true});
    v.push_back({"engineKind", PropKind::Computed,
                 Access::ReadOnly, true, true, true});
    return v;
  }();
  return ps;
}
inline const std::vector<Binding>& linuxBindings617() {
  static const std::vector<Binding> bs = [] {
    std::vector<Binding> v = linuxBindings();
    v.push_back({"experimentalOptIn",
                 "Settings action + QSettings persist"});
    v.push_back({"sessionActive",
                 "ViewportHostWidget detail/button"});
    v.push_back({"surfaceAvailable",
                 "ViewportHostWidget detail"});
    v.push_back({"engineKind",
                 "ViewportHostWidget detail engine name"});
    return v;
  }();
  return bs;
}
inline bool viewportHostOk() {
  return linuxProperties617().size() == 12 &&
         linuxBindings617().size() == 12 &&
         bindingAuditOk(linuxProperties617(),
                        linuxBindings617()) &&
         derivedOk({true, false, true}) &&
         singleOwnerOk(1);
}
/* D-C617-3: host detail state machine. Before login the
 * detail must not blame the system for a missing surface;
 * logged in without a surface it names the selected
 * engine; with a surface the unavailable copy is gone.
 * Graphics affordance enabled only in-session. */
enum class HostDetail { LoginFirst, UnavailableNamed,
                        SurfaceLive };
inline HostDetail hostDetail(bool sessionActive,
                             bool surfaceAvailable) {
  if (!sessionActive) return HostDetail::LoginFirst;
  return surfaceAvailable ? HostDetail::SurfaceLive
                          : HostDetail::UnavailableNamed;
}
inline bool graphicsAffordanceEnabled(bool sessionActive) {
  return sessionActive;
}
/* D-C618-1: account-switch refresh (cycle 618). Origin
 * Apple 66a36b7e..5d7076b1 is a test-compile fix only
 * (reconnectEnabled rename, idle announce false), so this
 * probes the named defect classes. Real Linux defect:
 * setSession while logged in emitted nothing when the
 * display name was unchanged -- a same-name different
 * agent, or the same agent with a new session/region/
 * seed, silently replaced the raw SessionInfo and every
 * bound reader (title, status, dock, viewport) stayed
 * stale. Identity is agentId; generation is a monotonic
 * sessionEpoch that never resets (no ABA: logout and
 * re-login are new generations, an identical refresh is
 * not). Epoch NOTIFY is emitted last, after the
 * fine-grained properties, so its readers see final
 * state and re-derive their projections even when
 * loggedIn/displayName did not change. */
enum class SessionTransition { FirstLogin, AccountSwitch,
  SessionRenewal, IdenticalRefresh, Logout, NoSession };
struct SessionIdentity {
  bool loggedIn = false;
  std::string agentId, sessionId, displayName;
};
inline SessionTransition classifyTransition(
    const SessionIdentity& prev,
    const SessionIdentity& next) {
  if (!prev.loggedIn && !next.loggedIn)
    return SessionTransition::NoSession;
  if (!prev.loggedIn) return SessionTransition::FirstLogin;
  if (!next.loggedIn) return SessionTransition::Logout;
  if (prev.agentId != next.agentId)
    return SessionTransition::AccountSwitch;
  if (prev.sessionId != next.sessionId)
    return SessionTransition::SessionRenewal;
  return SessionTransition::IdenticalRefresh;
}
struct NotifyPlan { bool loggedIn, displayName, agentId,
                    epoch, refreshDerived; };
inline NotifyPlan notifyPlan(const SessionIdentity& prev,
                             const SessionIdentity& next) {
  const auto t = classifyTransition(prev, next);
  const bool epoch = t != SessionTransition::IdenticalRefresh &&
                     t != SessionTransition::NoSession;
  return {prev.loggedIn != next.loggedIn,
          prev.displayName != next.displayName,
          prev.agentId != next.agentId, epoch, epoch};
}
inline long long nextEpoch(long long cur,
                           SessionTransition t) {
  if (t == SessionTransition::IdenticalRefresh ||
      t == SessionTransition::NoSession) return cur;
  return cur >= 9223372036854775807LL ? cur : cur + 1;
}
/* D-C618-2: voice reconnect derived projection (the
 * origin's corrected expectations, Linux desktop form:
 * menu item, not a 48pt touch target). reconnectEnabled
 * is computed, never stored: connected && no restart in
 * flight && owner window active. announceOnce only
 * while a restart is in flight in the active owner
 * window; idle announces nothing (origin fix). The
 * c546 shellSurface already implements this; pinned. */
inline bool voiceReconnectEnabled(bool connected,
    bool restartInFlight, bool ownerActive) {
  return connected && !restartInFlight && ownerActive;
}
inline bool voiceAnnounceOnce(bool connected,
    bool restartInFlight, bool ownerActive) {
  return connected && restartInFlight && ownerActive;
}
/* D-C618-3: inventory 12 + agentId + sessionEpoch = 14,
 * claimed == actual, all bound. agentId/sessionEpoch
 * are PrivateSet observed (UI-read via the main refresh
 * binding); raw SessionInfo stays ignored/internal. */
inline const std::vector<Property>& linuxProperties618() {
  static const std::vector<Property> ps = [] {
    std::vector<Property> v = linuxProperties617();
    v.push_back({"agentId", PropKind::Observed,
                 Access::PrivateSet, true, true, true});
    v.push_back({"sessionEpoch", PropKind::Observed,
                 Access::PrivateSet, true, true, true});
    return v;
  }();
  return ps;
}
inline const std::vector<Binding>& linuxBindings618() {
  static const std::vector<Binding> bs = [] {
    std::vector<Binding> v = linuxBindings617();
    v.push_back({"agentId",
                 "main session refresh (identity)"});
    v.push_back({"sessionEpoch",
                 "main title/status/dock/viewport refresh"});
    return v;
  }();
  return bs;
}
inline bool accountSwitchOk() {
  const SessionIdentity a{true, "agent-a", "s1", "Sam Resident"};
  const SessionIdentity b{true, "agent-b", "s2", "Sam Resident"};
  const NotifyPlan p = notifyPlan(a, b);
  return linuxProperties618().size() == 14 &&
         linuxBindings618().size() == 14 &&
         bindingAuditOk(linuxProperties618(),
                        linuxBindings618()) &&
         classifyTransition(a, b) ==
           SessionTransition::AccountSwitch &&
         !p.loggedIn && !p.displayName && p.agentId &&
         p.epoch && p.refreshDerived &&
         !voiceReconnectEnabled(false, false, true) &&
         !voiceAnnounceOnce(false, false, true);
}
/* D-C620-1: state ownership (design D693 App. C.42).
 * One owner per state: the login attempt's busy/error
 * belong to SessionController (the attempt owner), not
 * the dialog (a projection). Before c620 busy/error
 * lived in LoginDialog, reset by three separate main
 * handlers; the controller had no busy guard, so a
 * second login() raced the first, an in-flight
 * completion after logout resurrected the session, and
 * error was never cleared on logout. Rules: start only
 * when not busy (a refused start changes nothing);
 * every start/logout advances the attempt generation;
 * a completion is accepted only for the current
 * generation (a superseded/cancelled completion is
 * dropped, never applied -- the named one-shot loss);
 * busy/error reset on success AND on logout; error is
 * observed state on the owner, not only a one-shot
 * signal a stopped listener would miss. Derived
 * values stay recomputed (c617/c618) and equal values
 * suppress NOTIFY/rebuild (c615/c618) -- pinned, not
 * re-stored here. */
struct AttemptState {
  bool busy = false;
  std::string error;
  long long generation = 0;
};
inline bool attemptCanStart(const AttemptState& s) {
  return !s.busy;
}
inline AttemptState attemptStarted(AttemptState s) {
  if (!attemptCanStart(s)) return s;  // refused: no-op
  s.busy = true;
  s.error.clear();
  if (s.generation < 9223372036854775807LL)
    ++s.generation;
  return s;
}
inline bool attemptCompletionAccepted(
    const AttemptState& s, long long attempt) {
  return s.busy && attempt == s.generation;
}
inline AttemptState attemptSucceeded(
    AttemptState s, long long attempt) {
  if (!attemptCompletionAccepted(s, attempt)) return s;
  s.busy = false;
  s.error.clear();  // reset on success
  return s;
}
inline AttemptState attemptFailed(
    AttemptState s, long long attempt,
    const std::string& error) {
  if (!attemptCompletionAccepted(s, attempt)) return s;
  s.busy = false;
  s.error = error;  // observed until next start/logout
  return s;
}
inline AttemptState attemptCancelled(AttemptState s) {
  // Logout (even with no session, while busy): cancel
  // the attempt so its late completion is dropped, and
  // reset busy/error -- no stale snapshot past logout.
  s.busy = false;
  s.error.clear();
  if (s.generation < 9223372036854775807LL)
    ++s.generation;
  return s;
}
/* D-C620-2: lifecycle-gated collection. A stopped
 * collector is silent (no delivery, no queue); on
 * restart it replays the LATEST value only, re-derived
 * from the owner's current state -- never a backlog.
 * One-shot events emitted while stopped are lost, and
 * that loss is named here, not papered over: anything
 * the UI must not miss therefore lives in observed
 * state (busy/error/loggedIn), with one-shots only as
 * wake-ups. Qt form: disconnect on hide, reconnect +
 * re-derive from properties on show. */
enum class Delivery { Silent, LatestOnly, OneShotLost };
inline Delivery collectionDelivery(bool collecting,
                                   bool oneShot) {
  if (collecting) return Delivery::LatestOnly;
  return oneShot ? Delivery::OneShotLost
                 : Delivery::Silent;
}
inline bool restartReplaysBacklog() { return false; }
/* D-C620-3: presentation is observed, never masked by
 * imperative focus. An observed presentation change
 * (error shown, dialog presented) is delivered whether
 * or not a focus request accompanies it; focus may
 * follow presentation, it never suppresses it, and a
 * focus request alone presents nothing. */
inline bool presentationDelivered(bool observedChange,
                                  bool /*focusRequest*/) {
  return observedChange;
}
inline bool focusAlonePresents() { return false; }
/* D-C620-4: inventory 14 + busy + loginError = 16,
 * claimed == actual, all bound. Dialog busy/error stay
 * as the bound projection of the controller owner. */
inline const std::vector<Property>& linuxProperties620() {
  static const std::vector<Property> ps = [] {
    std::vector<Property> v = linuxProperties618();
    v.push_back({"busy", PropKind::Observed,
                 Access::PrivateSet, true, true, true});
    v.push_back({"loginError", PropKind::Observed,
                 Access::PrivateSet, true, true, true});
    return v;
  }();
  return ps;
}
inline const std::vector<Binding>& linuxBindings620() {
  static const std::vector<Binding> bs = [] {
    std::vector<Binding> v = linuxBindings618();
    v.push_back({"busy",
                 "main dialog busy projection"});
    v.push_back({"loginError",
                 "main dialog error projection"});
    return v;
  }();
  return bs;
}
inline bool stateOwnershipOk() {
  AttemptState s;
  const AttemptState run = attemptStarted(s);
  const AttemptState refused = attemptStarted(run);
  const AttemptState cancelled = attemptCancelled(run);
  return run.busy && run.error.empty() &&
         refused.generation == run.generation &&
         attemptCompletionAccepted(run, run.generation) &&
         !attemptCompletionAccepted(
             cancelled, run.generation) &&
         attemptSucceeded(run, run.generation)
             .error.empty() &&
         !attemptSucceeded(run, run.generation).busy &&
         attemptFailed(run, run.generation, "no")
                 .error == "no" &&
         cancelled.error.empty() && !cancelled.busy &&
         collectionDelivery(false, false) ==
             Delivery::Silent &&
         collectionDelivery(false, true) ==
             Delivery::OneShotLost &&
         collectionDelivery(true, true) ==
             Delivery::LatestOnly &&
         !restartReplaysBacklog() &&
         presentationDelivered(true, false) &&
         presentationDelivered(true, true) &&
         !presentationDelivered(false, true) &&
         !focusAlonePresents() &&
         linuxProperties620().size() == 16 &&
         linuxBindings620().size() == 16 &&
         bindingAuditOk(linuxProperties620(),
                        linuxBindings620());
}
/* D-C621-1: session-scoped reset (cycle 621). Origin
 * Apple c60fabbf..24b48f11 is a test-only agentId type
 * fix, so this probes the same stale-state class.
 * Real Linux defects: no logout trigger existed at all
 * (SessionController::logout was dead code while main
 * promised a return path); WorldTools caps/entries/
 * search/filters survived logout and account switch
 * (the dock was merely disabled, then re-enabled
 * showing the prior session's data with its caps
 * still live); ViewportHost surfaceAvailable survived
 * session end and could be set with no session, so
 * the next login inherited a phantom live surface;
 * LoginDialog and the main menus/actions never
 * retranslated, going stale after a language change.
 * Rule: state is scoped -- install state (language,
 * experimental opt-in, remembered grid/name/start,
 * device id) survives; session state (caps, area
 * entries, filters, surface) resets on every epoch
 * change (login, logout, switch, renewal), before
 * any new feed; attempt state is c620. Reset is
 * idempotent: a second reset notifies nothing. */
enum class StateScope { Install, Session, Attempt,
                        Presentation };
inline bool scopeSurvivesEpochChange(StateScope s) {
  return s == StateScope::Install;
}
struct SessionScopedState {
  bool capsLive = false;
  bool probePending = true;
  bool hasEntries = false;
  bool searchActive = false;
  bool kindFilter = false;
  bool forSaleOnly = false;
  bool surfaceAvailable = false;
  int resultCount = 0;
  int capabilityCount = 0;
};
inline bool sessionStateIsReset(
    const SessionScopedState& s) {
  return !s.capsLive && s.probePending &&
         !s.hasEntries && !s.searchActive &&
         !s.kindFilter && !s.forSaleOnly &&
         !s.surfaceAvailable && s.resultCount == 0 &&
         s.capabilityCount == 0;
}
inline SessionScopedState resetSessionState(
    SessionScopedState /*s*/) {
  return SessionScopedState{};
}
inline bool epochChangeRequiresReset(long long prev,
                                     long long next) {
  return prev != next;
}
struct ResetPlan { bool clearCaps, clearEntries,
  clearFilters, clearSurface, preserveInstall,
  notify; };
inline ResetPlan resetPlan(
    const SessionScopedState& s, long long prevEpoch,
    long long nextEpoch) {
  if (!epochChangeRequiresReset(prevEpoch, nextEpoch))
    return {false, false, false, false, true, false};
  const bool dirty = !sessionStateIsReset(s);
  return {s.capsLive || !s.probePending, s.hasEntries,
          s.searchActive || s.kindFilter ||
              s.forSaleOnly,
          s.surfaceAvailable, true, dirty};
}
/* D-C621-2: a surface belongs to a session. It can
 * only be available while a session is active; ending
 * the session clears it, and a feed arriving with no
 * session is refused, never stored for the next
 * login to inherit. */
inline bool surfaceCanBeAvailable(bool sessionActive,
                                  bool available) {
  return sessionActive && available;
}
inline bool normalizedSurface(bool sessionActive,
                              bool available) {
  return surfaceCanBeAvailable(sessionActive,
                               available);
}
/* D-C621-3: logout is reachable whenever there is
 * something to end -- a live session or an in-flight
 * attempt (c620: logout cancels the attempt). Idle
 * with neither, it is disabled, not a dead click. */
inline bool logoutActionEnabled(bool loggedIn,
                                bool busy) {
  return loggedIn || busy;
}
/* D-C621-4: retranslation is a projection refresh,
 * not a state change: every shell-owned string
 * (dialog labels/title/placeholders/button, menu and
 * action titles) re-derives on LanguageChange while
 * selections, entered text, busy and error state are
 * preserved exactly. */
inline bool retranslatePreservesState(
    bool selectionKept, bool textKept, bool busyKept,
    bool errorKept) {
  return selectionKept && textKept && busyKept &&
         errorKept;
}
inline bool sessionResetOk() {
  SessionScopedState dirty;
  dirty.capsLive = true; dirty.probePending = false;
  dirty.hasEntries = true; dirty.searchActive = true;
  dirty.kindFilter = true; dirty.forSaleOnly = true;
  dirty.surfaceAvailable = true;
  dirty.resultCount = 3; dirty.capabilityCount = 5;
  const auto plan = resetPlan(dirty, 4, 5);
  const auto reset = resetSessionState(dirty);
  const auto again = resetPlan(reset, 5, 6);
  return plan.clearCaps && plan.clearEntries &&
         plan.clearFilters && plan.clearSurface &&
         plan.preserveInstall && plan.notify &&
         sessionStateIsReset(reset) &&
         !again.notify && !again.clearCaps &&
         !resetPlan(dirty, 5, 5).notify &&
         scopeSurvivesEpochChange(StateScope::Install) &&
         !scopeSurvivesEpochChange(StateScope::Session) &&
         !scopeSurvivesEpochChange(StateScope::Attempt) &&
         normalizedSurface(true, true) &&
         !normalizedSurface(false, true) &&
         !normalizedSurface(true, false) &&
         logoutActionEnabled(true, false) &&
         logoutActionEnabled(false, true) &&
         !logoutActionEnabled(false, false) &&
         retranslatePreservesState(true, true, true,
                                   true) &&
         !retranslatePreservesState(false, true, true,
                                    true);
}

/* D-C630-1..4: typed status-bar notice, single owner
 * (mac @Observable/Text parity, Linux parameters).
 * Audit defect: QStatusBar text was a 5-writer untyped
 * string (session refresh, experimental toggle,
 * graphics, teleport, profile) with no owner, so a
 * language change retranslated menus/dialogs (c621)
 * but left the status bar in the old language, and
 * every redundant session NOTIFY (agentId/epoch,
 * c618) clobbered a transient teleport/profile
 * notice. Rule: writers set a typed StatusNotice on
 * the ONE owner in main; one applyStatus() projection
 * derives the string from (kind, arg, flag) through
 * lpTr at render time, so LanguageChange re-derives
 * it in the new language. Source strings are the
 * existing catalogue keys verbatim -- no new keys.
 * ProfileNotice was verbatim in c630; c631 types it
 * (below) so it retranslates like every other kind.
 * Session refresh replaces the notice only
 * on an epoch change or when the current notice is
 * itself the session notice; a transient notice
 * survives redundant NOTIFYs within its epoch. */
inline constexpr int kCycle630 = 630;
inline constexpr int kDecisions630 = 4;
enum class StatusNoticeKind { SessionLoggedIn,
  SessionLoggedOut, Experimental, GraphicsUnavailable,
  TeleportFailed, ProfileNotice };
/* c631 typed profile state (order mirrors
 * socialprofile::LoadState; reason is data, never a
 * preformatted/localized string). */
enum class ProfileNoticeState { Loading,
  PendingBaseVerb, Loaded, Unavailable };
enum class ProfileNoticeReason { None,
  UnresolvedUuid, NotConnected,
  GridServiceNotConnected };
struct StatusNotice {
  StatusNoticeKind kind =
      StatusNoticeKind::SessionLoggedOut;
  std::string arg;   /* name / message, never a format */
  bool flag = false; /* experimental on/off */
  std::string arg2;  /* c631: resident id (identity) */
  ProfileNoticeState profileState =
      ProfileNoticeState::Unavailable;
  ProfileNoticeReason profileReason =
      ProfileNoticeReason::None;
  /* c632: typed teleport state. arg holds the
   * canonical classified message (English table text
   * or unknown prose verbatim), never a localized
   * rendering; reason code + flags travel as data so
   * applyStatus re-localizes at projection time. */
  std::string teleportReasonCode;
  bool teleportExpected = false;
  bool teleportAutoReport = false;
  StatusNotice() = default;
  StatusNotice(StatusNoticeKind k, std::string a,
               bool f)
      : kind(k), arg(std::move(a)), flag(f) {}
  bool operator==(const StatusNotice& o) const {
    return kind == o.kind && arg == o.arg &&
           flag == o.flag && arg2 == o.arg2 &&
           profileState == o.profileState &&
           profileReason == o.profileReason &&
           teleportReasonCode ==
               o.teleportReasonCode &&
           teleportExpected == o.teleportExpected &&
           teleportAutoReport ==
               o.teleportAutoReport;
  }
};
inline bool statusNoticeIsSession(StatusNoticeKind k) {
  return k == StatusNoticeKind::SessionLoggedIn ||
         k == StatusNoticeKind::SessionLoggedOut;
}
inline const char* statusNoticeDomain(
    StatusNoticeKind k) {
  switch (k) {
    case StatusNoticeKind::SessionLoggedIn:
    case StatusNoticeKind::SessionLoggedOut:
      return "shell";
    case StatusNoticeKind::Experimental:
    case StatusNoticeKind::GraphicsUnavailable:
      return "settings";
    case StatusNoticeKind::TeleportFailed:
      return "world";
    case StatusNoticeKind::ProfileNotice:
      return "social";  /* c631: typed, retranslatable */
  }
  return "";
}
inline const char* statusNoticeSourceKey(
    StatusNoticeKind k) {
  switch (k) {
    case StatusNoticeKind::SessionLoggedIn:
      return "Logged in as %1";
    case StatusNoticeKind::SessionLoggedOut:
      return "Logged out";
    case StatusNoticeKind::Experimental:
      return "Experimental Filament engine: %1";
    case StatusNoticeKind::GraphicsUnavailable:
      return "Graphics settings are not available yet.";
    case StatusNoticeKind::TeleportFailed:
      return "Teleport failed: %1";
    case StatusNoticeKind::ProfileNotice:
      return "%1: %2";
  }
  return "%1";
}
inline bool statusNoticeRetranslatable(
    StatusNoticeKind /*k*/) {
  return true;  /* c631: profile typed too */
}
inline StatusNotice sessionStatusNotice(
    bool loggedIn, const std::string& displayName) {
  return loggedIn
      ? StatusNotice{StatusNoticeKind::SessionLoggedIn,
                     displayName, false}
      : StatusNotice{
            StatusNoticeKind::SessionLoggedOut, "",
            false};
}
inline bool sessionRefreshReplacesNotice(
    const StatusNotice& current, bool epochChanged) {
  return epochChanged ||
         statusNoticeIsSession(current.kind);
}
inline StatusNotice statusNoticeAfterSessionRefresh(
    const StatusNotice& current, bool epochChanged,
    bool loggedIn, const std::string& displayName) {
  return sessionRefreshReplacesNotice(current,
                                      epochChanged)
      ? sessionStatusNotice(loggedIn, displayName)
      : current;
}
inline bool statusNoticeOk() {
  const StatusNotice tp{
      StatusNoticeKind::TeleportFailed, "x", false};
  return kCycle630 == 630 && kDecisions630 == 4 &&
         statusNoticeIsSession(
             StatusNoticeKind::SessionLoggedIn) &&
         !statusNoticeIsSession(tp.kind) &&
         std::string(statusNoticeDomain(tp.kind)) ==
             "world" &&
         statusNoticeRetranslatable(tp.kind) &&
         statusNoticeRetranslatable(
             StatusNoticeKind::ProfileNotice) &&
         statusNoticeAfterSessionRefresh(
             tp, false, true, "A") == tp &&
         statusNoticeAfterSessionRefresh(
             tp, true, false, "")
                 .kind ==
             StatusNoticeKind::SessionLoggedOut &&
         sessionStatusNotice(true, "A").arg == "A";
}
/* D-C631-1..4: typed profile notice (c630 follow-on).
 * Origin this cycle is test-only (Apple 63b47380
 * declared-length stub finishLoading); no contract
 * there. Linux defect: SessionController emitted a
 * preformatted English string (hardcoded unresolved
 * text, or name + ": " + reason), main discarded
 * residentId/loadState, and ProfileNotice rendered
 * verbatim -- a language change left it stale, an
 * empty name rendered ": reason", and two residents
 * sharing a name/state suppressed each other.
 * D-C631-1 typed state: (displayName, residentId,
 * state, reason) travel as data; no localized text
 * crosses the signal. D-C631-2 one projection:
 * applyStatus renders "%1: %2" in the social domain,
 * reason via its existing source string, empty/
 * whitespace name -> localized "Resident" (c626).
 * D-C631-3 identity in equality: residentId+state+
 * reason participate, so a different resident or a
 * state change is never suppressed as a duplicate.
 * D-C631-4 reason mapping is exhaustive for the
 * pending gateway: invalid UUID -> Unavailable/
 * UnresolvedUuid, logged out -> Unavailable/
 * NotConnected (beats any cached name, c626),
 * otherwise PendingBaseVerb/GridServiceNotConnected
 * (honest Unsupported, never fabricated Loaded).
 * Qt parameters: QStatusBar plain text, focus never
 * stolen, no persistence; catalogue entries for the
 * source strings ride the i18n pass (lpTr fallback
 * is the English source until then). */
inline constexpr int kCycle631 = 631;
inline constexpr int kDecisions631 = 4;
inline const char* profileNoticeReasonSourceKey(
    ProfileNoticeReason r) {
  switch (r) {
    case ProfileNoticeReason::UnresolvedUuid:
      return "Resident UUID is unresolved.";
    case ProfileNoticeReason::NotConnected:
      return "Not connected to Second Life.";
    case ProfileNoticeReason::GridServiceNotConnected:
      return "Grid profile service is not connected.";
    case ProfileNoticeReason::None:
      return "";
  }
  return "";
}
inline std::string profileNoticeDisplayName(
    const std::string& name,
    const std::string& localizedResident) {
  const auto b = name.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return localizedResident;
  const auto e = name.find_last_not_of(" \t\r\n");
  return name.substr(b, e - b + 1);
}
inline StatusNotice profileStatusNotice(
    const std::string& displayName,
    const std::string& residentId,
    ProfileNoticeState state,
    ProfileNoticeReason reason) {
  StatusNotice n;
  n.kind = StatusNoticeKind::ProfileNotice;
  n.arg = displayName;
  n.arg2 = residentId;
  n.profileState = state;
  n.profileReason = reason;
  return n;
}
inline StatusNotice profileNoticeForOpen(
    const std::string& displayName,
    const std::string& residentId, bool validUuid,
    bool loggedIn) {
  if (!validUuid)
    return profileStatusNotice(
        displayName, residentId,
        ProfileNoticeState::Unavailable,
        ProfileNoticeReason::UnresolvedUuid);
  if (!loggedIn)
    return profileStatusNotice(
        displayName, residentId,
        ProfileNoticeState::Unavailable,
        ProfileNoticeReason::NotConnected);
  return profileStatusNotice(
      displayName, residentId,
      ProfileNoticeState::PendingBaseVerb,
      ProfileNoticeReason::GridServiceNotConnected);
}
inline bool profileNoticeOk631() {
  const auto a = profileNoticeForOpen("Ada", "id-1",
                                      true, true);
  const auto b = profileNoticeForOpen("Ada", "id-2",
                                      true, true);
  return kCycle631 == 631 && kDecisions631 == 4 &&
         a.profileState ==
             ProfileNoticeState::PendingBaseVerb &&
         a.profileReason == ProfileNoticeReason::
             GridServiceNotConnected &&
         !(a == b) &&
         profileNoticeForOpen("Ada", "id-1", false, true)
                 .profileReason ==
             ProfileNoticeReason::UnresolvedUuid &&
         profileNoticeForOpen("Ada", "id-1", true, false)
                 .profileReason ==
             ProfileNoticeReason::NotConnected &&
         profileNoticeDisplayName("  ", "Resident") ==
             "Resident" &&
         profileNoticeDisplayName(" Ada ", "Resident") ==
             "Ada" &&
         statusNoticeRetranslatable(
             StatusNoticeKind::ProfileNotice) &&
         std::string(statusNoticeDomain(
             StatusNoticeKind::ProfileNotice)) ==
             "social";
}
/* D-C632-1..4: typed teleport notice (c630/c631
 * follow-on; no new landing this cycle). Defect:
 * reportTeleportFailure localized at report time
 * with a caller-supplied locale tag, main discarded
 * reasonCode/expected/autoReport, and StatusNotice
 * arg held the frozen localized inner text -- a
 * language change retranslated only the "Teleport
 * failed: %1" wrapper, and same-text failures with
 * different reasons suppressed each other.
 * D-C632-1 canonical data crosses the signal:
 * (canonicalMessage, reasonCode, expected,
 * autoReport); no localized text, no locale tag.
 * D-C632-2 one retranslating projection: applyStatus
 * re-derives the inner text via
 * teleportfailure::localizedMessage for the ACTIVE
 * language (selectedTag resolved against system);
 * unknown prose (empty reason code) stays verbatim,
 * known codes never render the raw token.
 * D-C632-3 identity in equality: reason code +
 * expected + autoReport participate, so a reason or
 * reporting change is never suppressed.
 * D-C632-4 classification/auto-report policy is
 * unchanged (c612 D-1..D-3); autoReport still rides
 * for the future reporter, unfiled (U-66). */
inline constexpr int kCycle632 = 632;
inline constexpr int kDecisions632 = 4;
inline StatusNotice teleportStatusNotice(
    const std::string& canonicalMessage,
    const std::string& reasonCode, bool expected,
    bool autoReport) {
  StatusNotice n;
  n.kind = StatusNoticeKind::TeleportFailed;
  n.arg = canonicalMessage;
  n.teleportReasonCode = reasonCode;
  n.teleportExpected = expected;
  n.teleportAutoReport = autoReport;
  return n;
}
inline bool teleportNoticeOk632() {
  const auto a = teleportStatusNotice(
      "msg", "invalid_tport", true, false);
  const auto b = teleportStatusNotice(
      "msg", "no_home", true, false);
  const auto c = teleportStatusNotice(
      "msg", "invalid_tport", true, true);
  const auto prose =
      teleportStatusNotice("sim said no", "", false,
                           true);
  return kCycle632 == 632 && kDecisions632 == 4 &&
         a.kind == StatusNoticeKind::TeleportFailed &&
         !(a == b) && !(a == c) &&
         a == teleportStatusNotice(
                  "msg", "invalid_tport", true,
                  false) &&
         prose.teleportReasonCode.empty() &&
         prose.teleportAutoReport &&
         statusNoticeAfterSessionRefresh(
             a, false, true, "Ada") == a &&
         statusNoticeAfterSessionRefresh(
             a, true, false, "")
                 .kind ==
             StatusNoticeKind::SessionLoggedOut &&
         statusNoticeRetranslatable(
             StatusNoticeKind::TeleportFailed);
}

/* D-C633-1..4: typed loginError notice (c630-c632
 * follow-on; queued parity, no new origin). Defect:
 * loginError was a bare QString message -- the
 * LoginFailure code was discarded from the owner
 * property (only the loginFailed signal carried it,
 * Q_UNUSED in main), same-message/different-code
 * failures suppressed each other, the canonical
 * English froze across a language change (dialog
 * retranslate explicitly never rewrote the error),
 * and an empty message for a known code showed blank.
 * D-C633-1 typed state: (code, message) on the
 * controller owner; code identity participates in
 * equality, so a code change re-notifies even when
 * the message text is identical.
 * D-C633-2 one retranslating projection: known codes
 * render their canonical English source (table
 * below, verbatim from LpLoginFailure/Login.kt
 * describeFailure) through lpTr(login) at render
 * time -- never the raw token, never report-time
 * frozen text. Catalogue entries for these sources
 * are pending (generated .ts, never hand-edited);
 * until they land the English source renders.
 * D-C633-3 unknown prose verbatim: an unknown/empty
 * code shows the grid/base message word-for-word,
 * untranslated, in every language; empty message
 * falls back to the documented "Login failed".
 * critical_message keeps its grid suffix verbatim
 * after the retranslated label (the grid text IS
 * the message the user must read). A critical
 * message not carrying the canonical label is
 * shown verbatim whole -- never truncated.
 * D-C633-4 resets clear code+message together
 * (start/success/logout, c620 owner unchanged);
 * loginFailed still carries (message, code). */
inline constexpr int kCycle633 = 633;
inline constexpr int kDecisions633 = 4;
inline constexpr int kLoginErrorCodes633 = 9;
struct LoginErrorState {
  std::string code;    /* LoginFailure code, identity */
  std::string message; /* canonical or grid prose */
  bool empty() const {
    return code.empty() && message.empty();
  }
  bool operator==(const LoginErrorState& o) const {
    return code == o.code && message == o.message;
  }
};
inline const char* loginErrorCanonical(
    const std::string& code) {
  struct Row { const char* code; const char* text; };
  static constexpr Row rows[] = {
      {"mfa_required",
       "This account uses multi-factor "
       "authentication. Enter the code from your "
       "authenticator app."},
      {"bad_credentials",
       "The name or password is incorrect."},
      {"already_logged_in",
       "This account is already logged in. Wait a "
       "minute and try again, or log out of the "
       "other session."},
      {"terms",
       "The grid requires you to accept its Terms "
       "of Service before logging in."},
      {"update_required",
       "The grid requires a newer viewer version."},
      {"critical_message",
       "The grid has a critical message that must "
       "be read before logging in:"},
      {"account_disabled",
       "This account has been disabled."},
      {"mfa_failed",
       "The multi-factor code was not accepted. "
       "Try the next code."},
      {"login_failed", "Login failed"},
  };
  for (const auto& r : rows)
    if (code == r.code) return r.text;
  return nullptr;
}
struct LoginErrorDisplay {
  std::string source; /* lpTr source or verbatim */
  std::string suffix; /* verbatim grid suffix */
  bool translateSource = false;
  bool known = false;
};
inline LoginErrorDisplay loginErrorDisplay(
    const LoginErrorState& s) {
  const char* canon = loginErrorCanonical(s.code);
  if (canon && s.code == "critical_message" &&
      !s.message.empty() &&
      s.message.rfind(canon, 0) != 0)
    return {s.message, "", false, true};
  if (canon) {
    std::string suffix;
    if (s.code == "critical_message" &&
        s.message.size() > std::string(canon).size())
      suffix = s.message.substr(
          std::string(canon).size());
    return {canon, suffix, true, true};
  }
  if (!s.message.empty())
    return {s.message, "", false, false};
  return {"Login failed", "", true, false};
}
inline bool loginErrorOk633() {
  const LoginErrorState a{"bad_credentials", "x"};
  const LoginErrorState b{"account_disabled", "x"};
  const auto crit = loginErrorDisplay(
      {"critical_message",
       std::string(loginErrorCanonical(
           "critical_message")) + " Grid words."});
  const auto prose =
      loginErrorDisplay({"weird_code", "Sim said no."});
  return kCycle633 == 633 && kDecisions633 == 4 &&
         kLoginErrorCodes633 == 9 && !(a == b) &&
         a == LoginErrorState{"bad_credentials", "x"} &&
         LoginErrorState{}.empty() &&
         loginErrorDisplay(a).translateSource &&
         loginErrorDisplay(a).source.find(
             "bad_credentials") == std::string::npos &&
         loginErrorDisplay({"terms", ""}).source ==
             loginErrorCanonical("terms") &&
         crit.translateSource &&
         crit.suffix == " Grid words." &&
         !prose.translateSource && !prose.known &&
         prose.source == "Sim said no." &&
         loginErrorDisplay({"", ""}).source ==
             "Login failed";
}
}  // namespace linkpoint::observable
#endif
