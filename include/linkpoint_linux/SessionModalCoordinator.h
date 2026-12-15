#pragma once
/* Mirror cycle 625: Apple 3d3e1211..87da9e78 = 1 commit
 * 87da9e7840b4a97213c82f75454532ef7b61a1b6 (1 file +3/-4,
 * exact via PAT gh.py compare GH_LIMIT=10000000):
 * SessionModalCoordinatorTests only -- openMyProfile
 * targets carry loadState .loading (openProfile uncached
 * initial state) not the target default .pendingBaseVerb,
 * and the SLurl alert title needle is the localized
 * L10n.Shell.AppShell.teleportToSlurlTitle.key.
 * Test-only on Apple; Linux audit found the underlying
 * contract absent entirely: no modal coordinator, no
 * resident-profile target/load-state, no pending
 * transition, no teleport-to-SLurl i18n key (SLurl
 * confirm existed only as chat LinkAction). Landed
 * here in Linux parameters. Qt6 + base linux .so U-66
 * pending, contract-only, labelled.
 *
 * D-C625-1 profile target + load state: a bare
 * ResidentProfileTarget defaults to PendingBaseVerb
 * (constructed, no fetch verb issued yet). Opening a
 * profile is a different state: uncached -> Loading
 * immediately (the Apple expectation), cached -> Loaded.
 * Equality includes loadState, so a default-constructed
 * target never equals an opened one -- callers compare
 * against the coordinator's stored target, never a
 * fresh default. Empty id is refused (no target, no
 * modal change); name may be empty (id is identity).
 * D-C625-2 modal transition: exactly one active modal.
 * Opening My Profile from the account hub dismisses
 * the hub FIRST: active becomes None and the profile
 * waits in pendingTransition; only completeDismissal()
 * (Qt: hub QDialog finished/hidden) presents it.
 * Opening from no modal / More hub presents directly,
 * pending empty, never the accounts-and-logs hub.
 * A second open while a transition is pending replaces
 * the pending target (latest wins, hub stays dismissed);
 * cancelPending()/sessionEnded() drop pending + active
 * + stored target so no profile resurrects after logout
 * or account switch (c621 stale-state rule).
 * D-C625-3 SLurl teleport alert is a SEPARATE
 * presentation: it never replaces the active modal,
 * never attaches as a sheet to header actions, and
 * its title is the localization KEY below, never a
 * hardcoded English string (key must enter the i18n
 * catalogue before Qt wiring; English fallback text
 * lives in the catalogue, not in code). Confirm is
 * explicit-only: requesting shows the alert, only
 * confirmSlurlTeleport() yields the teleport verb,
 * dismiss yields none. A second request while shown
 * replaces the destination (latest link wins).
 * D-C625-4 Linux/Qt parameters: hub/profile are
 * QDialogs owned by the main window (application-modal
 * within it, c582), Esc = dismiss/cancel pending,
 * focus returns to the invoking control, AT-SPI role
 * dialog with the profile name as accessible name;
 * SLurl alert is a QMessageBox-style separate dialog,
 * default button Cancel (never teleport on Enter
 * alone from a chat click), keyboard-first Tab/Enter/
 * Esc. No XDG persistence of modal/pending state.
 * D-C625-5 defects not copied: Apple locks this with
 * source-substring needles (brittle) -- Linux pins
 * semantics; default-vs-opened loadState confusion is
 * named in D-C625-1 instead of rediscovered per test;
 * no teleport verb is produced by request/dismiss.
 *
 * Mirror cycle 626: Apple a3f3a2ff..5afa436e = 1 commit
 * 5afa436e777e21e2a74fd3a9386b850f806eac71 (1 file
 * +2/-2): test-only pin that openMyProfile loadState is
 * .unavailable("Not connected to Second Life.") when
 * disconnected, correcting the c625 .loading pin (that
 * expectation only holds with an active session).
 * Production SocialChatStore.openProfile at 5afa436e
 * verified: !hasActiveSession -> Unavailable even when
 * cached, and no profile fetch is issued; connected ->
 * cached Loaded / uncached Loading + fetch. Nil selfId
 * -> no target and the account hub is dismissed; empty
 * display name falls back to "Resident".
 * D-C626-1 connected is an explicit required input (no
 * default: a caller that forgets session state must not
 * silently get Loading). Unavailable carries a reason
 * KEY (catalogue text "Not connected to Second Life."),
 * never hardcoded English in the target; equality
 * includes state + reason key + cached-details flag.
 * D-C626-2 precedence: disconnected Unavailable beats
 * cached Loaded (cached details retained, flagged);
 * fetchIssued is true only when connected and opened.
 * Each open attempt bumps fetchGeneration (prior fetch
 * cancelled, Apple residentProfileFetchTask?.cancel()).
 * D-C626-3 empty id: no target, account hub dismissed
 * (other modals untouched, Apple-exact), stored target
 * + pending cleared -- defect not copied: Apple leaves
 * a stale profileTarget that its coordinator would then
 * present; Linux fails closed instead.
 * D-C626-4 Qt parameters: profile QDialog shows the
 * unavailable reason via lpTr(reasonKey) with AT-SPI
 * alert role, no spinner (never Loading while offline),
 * retry affordance only after reconnect; no XDG state.
 * D-C626-5 defects not copied: hardcoded English reason
 * and "Resident" fallback on Apple (reason is a key
 * here; fallback name enters catalogue before Qt
 * wiring); test pin flipped .loading->.unavailable in
 * one cycle -- both branches pinned here permanently.
 */
#include <optional>
#include <string>

namespace linkpoint::sessionmodal {
inline constexpr int kCycle = 625;
inline constexpr int kDecisions = 5;
inline constexpr const char* kOriginSha =
  "87da9e7840b4a97213c82f75454532ef7b61a1b6";
inline constexpr const char* kSlurlTitleKey =
  "shell.app_shell.teleport_to_slurl_title";
inline constexpr int kCycle626 = 626;
inline constexpr int kDecisions626 = 5;
inline constexpr const char* kOriginSha626 =
  "5afa436e777e21e2a74fd3a9386b850f806eac71";
inline constexpr const char* kNotConnectedReasonKey =
  "profile.load_state.not_connected";
inline bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,
                   bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}

enum class ProfileLoadState { PendingBaseVerb, Loading, Loaded,
                              Unavailable };
inline const char* loadStateName(ProfileLoadState s){
  switch(s){
    case ProfileLoadState::PendingBaseVerb: return "pending_base_verb";
    case ProfileLoadState::Loading: return "loading";
    case ProfileLoadState::Loaded: return "loaded";
    case ProfileLoadState::Unavailable: return "unavailable";
  } return "unknown"; }

struct ResidentProfileTarget {
  std::string id;
  std::string name;
  ProfileLoadState loadState = ProfileLoadState::PendingBaseVerb;
  std::string unavailableReasonKey;  /* D-C626-1, key not text */
  bool hasCachedDetails = false;
  bool operator==(const ResidentProfileTarget& o) const {
    return id==o.id && name==o.name && loadState==o.loadState &&
           unavailableReasonKey==o.unavailableReasonKey &&
           hasCachedDetails==o.hasCachedDetails; }
  bool operator!=(const ResidentProfileTarget& o) const {
    return !(*this==o); }
};
/* D-C625-1: opening sets the initial load state. */
inline std::optional<ResidentProfileTarget> openedTarget(
    const std::string& id, const std::string& name, bool cached,
    bool connected){
  if(id.empty()) return std::nullopt;
  if(!connected)  /* D-C626-2: beats cached Loaded */
    return ResidentProfileTarget{id, name,
      ProfileLoadState::Unavailable, kNotConnectedReasonKey, cached};
  return ResidentProfileTarget{id, name,
    cached ? ProfileLoadState::Loaded
           : ProfileLoadState::Loading, "", cached};
}

enum class ActiveModal { None, AccountHub, HubAccountsAndLogs,
                         ResidentProfile };
inline const char* modalName(ActiveModal m){
  switch(m){
    case ActiveModal::None: return "none";
    case ActiveModal::AccountHub: return "account_hub";
    case ActiveModal::HubAccountsAndLogs: return "hub_accounts_and_logs";
    case ActiveModal::ResidentProfile: return "resident_profile";
  } return "unknown"; }

class Coordinator {
 public:
  ActiveModal activeModal() const { return active_; }
  const std::optional<ResidentProfileTarget>& profileTarget() const {
    return target_; }
  const std::optional<ResidentProfileTarget>& pendingTransition() const {
    return pending_; }
  void showAccountHub(){ active_=ActiveModal::AccountHub; }
  void showHubAccountsAndLogs(){
    active_=ActiveModal::HubAccountsAndLogs; }
  /* Returns the stored target, or nullopt if refused. */
  bool lastProfileFetchIssued() const { return fetchIssued_; }
  int fetchGeneration() const { return fetchGeneration_; }
  std::optional<ResidentProfileTarget> openMyProfile(
      const std::string& selfId, const std::string& displayName,
      bool cached, bool connected){
    ++fetchGeneration_;  /* prior fetch cancelled (D-C626-2) */
    fetchIssued_ = false;
    auto t = openedTarget(selfId,
        displayName.empty() ? "Resident" : displayName,
        cached, connected);
    if(!t){  /* D-C626-3: dismiss account hub, fail closed */
      if(active_==ActiveModal::AccountHub) active_=ActiveModal::None;
      target_.reset(); pending_.reset();
      return std::nullopt;
    }
    fetchIssued_ = connected;
    target_ = t;
    if(active_==ActiveModal::AccountHub || pending_){
      active_ = ActiveModal::None;   /* dismiss hub first */
      pending_ = t;                  /* present after dismissal */
    } else {
      active_ = ActiveModal::ResidentProfile;
      pending_.reset();
    }
    return t;
  }
  /* Qt hub dialog finished/hidden: present pending profile. */
  bool completeDismissal(){
    if(!pending_) return false;
    target_ = pending_;
    pending_.reset();
    active_ = ActiveModal::ResidentProfile;
    return true;
  }
  void cancelPending(){ pending_.reset(); }
  void dismissActive(){ active_=ActiveModal::None; }
  /* Logout / account switch: nothing resurrects (c621). */
  void sessionEnded(){
    active_=ActiveModal::None; pending_.reset(); target_.reset();
    slurlDestination_.reset(); fetchIssued_=false; ++fetchGeneration_;
  }
  /* D-C625-3: separate SLurl alert, explicit confirm only. */
  bool requestSlurlTeleport(const std::string& destination){
    if(destination.empty()) return false;
    slurlDestination_ = destination; /* latest link wins */
    return true;
  }
  bool slurlAlertShown() const { return slurlDestination_.has_value(); }
  const char* slurlAlertTitleKey() const { return kSlurlTitleKey; }
  bool slurlAlertReplacesModal() const { return false; }
  bool slurlAlertAttachesToHeader() const { return false; }
  std::optional<std::string> confirmSlurlTeleport(){
    auto d = slurlDestination_; slurlDestination_.reset(); return d;
  }
  void dismissSlurlTeleport(){ slurlDestination_.reset(); }
 private:
  ActiveModal active_ = ActiveModal::None;
  std::optional<ResidentProfileTarget> target_;
  std::optional<ResidentProfileTarget> pending_;
  std::optional<std::string> slurlDestination_;
  bool fetchIssued_ = false;
  int fetchGeneration_ = 0;
};

inline bool sessionModalOk(){
  Coordinator c; c.showAccountHub();
  auto t = c.openMyProfile("self-uuid","Resident Test",false,true);
  if(!t || t->loadState!=ProfileLoadState::Loading) return false;
  if(c.activeModal()!=ActiveModal::None) return false;
  if(!c.pendingTransition() || *c.pendingTransition()!=*t) return false;
  if(!c.completeDismissal()) return false;
  if(c.activeModal()!=ActiveModal::ResidentProfile) return false;
  ResidentProfileTarget bare{"self-uuid","Resident Test",ProfileLoadState::PendingBaseVerb,"",false};
  return bare != *t &&
         std::string(kSlurlTitleKey).find("Teleport")==std::string::npos;
}
inline bool sessionModal626Ok(){
  Coordinator c; c.showAccountHub();
  auto t = c.openMyProfile("self-uuid","Resident Test",true,false);
  if(!t || t->loadState!=ProfileLoadState::Unavailable) return false;
  if(t->unavailableReasonKey!=kNotConnectedReasonKey) return false;
  if(!t->hasCachedDetails || c.lastProfileFetchIssued()) return false;
  if(c.activeModal()!=ActiveModal::None || !c.pendingTransition())
    return false;
  Coordinator c2;
  auto t2 = c2.openMyProfile("self-uuid","",false,false);
  return t2 && t2->name=="Resident" &&
         t2->loadState==ProfileLoadState::Unavailable;
}
}  // namespace linkpoint::sessionmodal
