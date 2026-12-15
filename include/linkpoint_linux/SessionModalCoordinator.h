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
inline bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,
                   bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}

enum class ProfileLoadState { PendingBaseVerb, Loading, Loaded };
inline const char* loadStateName(ProfileLoadState s){
  switch(s){
    case ProfileLoadState::PendingBaseVerb: return "pending_base_verb";
    case ProfileLoadState::Loading: return "loading";
    case ProfileLoadState::Loaded: return "loaded";
  } return "unknown"; }

struct ResidentProfileTarget {
  std::string id;
  std::string name;
  ProfileLoadState loadState = ProfileLoadState::PendingBaseVerb;
  bool operator==(const ResidentProfileTarget& o) const {
    return id==o.id && name==o.name && loadState==o.loadState; }
  bool operator!=(const ResidentProfileTarget& o) const {
    return !(*this==o); }
};
/* D-C625-1: opening sets the initial load state. */
inline std::optional<ResidentProfileTarget> openedTarget(
    const std::string& id, const std::string& name, bool cached){
  if(id.empty()) return std::nullopt;
  return ResidentProfileTarget{id, name,
    cached ? ProfileLoadState::Loaded
           : ProfileLoadState::Loading};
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
  std::optional<ResidentProfileTarget> openMyProfile(
      const std::string& selfId, const std::string& displayName,
      bool cached=false){
    auto t = openedTarget(selfId, displayName, cached);
    if(!t) return std::nullopt;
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
    slurlDestination_.reset();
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
};

inline bool sessionModalOk(){
  Coordinator c; c.showAccountHub();
  auto t = c.openMyProfile("self-uuid","Resident Test");
  if(!t || t->loadState!=ProfileLoadState::Loading) return false;
  if(c.activeModal()!=ActiveModal::None) return false;
  if(!c.pendingTransition() || *c.pendingTransition()!=*t) return false;
  if(!c.completeDismissal()) return false;
  if(c.activeModal()!=ActiveModal::ResidentProfile) return false;
  ResidentProfileTarget bare{"self-uuid","Resident Test"};
  return bare != *t &&
         std::string(kSlurlTitleKey).find("Teleport")==std::string::npos;
}
}  // namespace linkpoint::sessionmodal
