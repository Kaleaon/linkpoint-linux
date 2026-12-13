#pragma once
/* Mirror cycle 536 (Linux): Android PR #382 bundled
 * appearance-bake / wearables CAS slice, split out
 * unmirrored in cycle 512 (background notifications landed
 * then; this slice was queued separately). Merge
 * fea8865c9b9f31272fa3ee10196a6c05cac631ca, head
 * 45702e846a94ec01b2c925e20e2f1cf883e6f9d7, base
 * 3bb6ed93c20416397c8834dbabe09b0ec6b39301, 7 files
 * +584/-71 read exact via PAT gh.py pulls/382/files
 * (GH_LIMIT=1000000, uppercase). Slice files:
 * ViewerSession.kt +21/-13, AppearanceBakeCoordinator.kt
 * +7/-3, AppearanceBakeCoordinatorTest.kt +48.
 * Contract only: Qt6 wiring + base linux .so + live grid
 * U-66 pending. D-C536-1..7; defects not copied.
 *
 * Android semantics (exact):
 * (1) legacyBakeMutex: syncAppearanceToGrid launches a job
 *     that withLock{}s around ensureActive(), Baking(
 *     "Requesting grid bake..."), performLegacyBake(
 *     forcedRebakeIndices), Succeeded("Appearance synced
 *     to grid") / Failed(msg ?: "Appearance bake failed.",
 *     retryable=true); CancellationException rethrown.
 *     appearanceBakeJob.getAndSet(next)?.cancel() supersedes
 *     the previous job, but cancellation is cooperative, so
 *     the mutex is what stops two legacy bakes overlapping.
 * (2) wearablesRequestSent CAS false->true gates
 *     AgentWearablesRequest in exactly two outfit paths
 *     when !wearablesSyncedFromServer: wearItem (Failed +
 *     error notice "Syncing current wearables from server;
 *     try again in a moment") and wearOutfitFolder (only
 *     when wearableItems non-empty; Failed, no notice).
 * (3) AppearanceBakeCoordinator.requestSync(immediate &&
 *     !isSsaEnabled): under scheduleLock, bakeJob?.cancel()
 *     + null, effectiveRebake = pendingRebake || isRebake,
 *     pendingRebake=false, combined = pendingForced union
 *     forced, pendingForced cleared; then ONE
 *     dispatchLegacyAppearance(effectiveRebake, combined).
 *     The superseded debounced job must never fire later
 *     and clobber forcedRebakeIndices (new Android test:
 *     debounce 80ms, enqueue, immediate forced {0}, wait
 *     180ms, legacyCalls == [(false,{0})] exactly).
 *
 * Prior Linux (credited, not duplicated): c488
 * appwire::WearablesGate already CAS-gates the enter /
 * movement / foreground paths with reset on logout; c493
 * OutfitActions returns requestWearables=true
 * UNCONDITIONALLY on both unsynced outfit paths; c479
 * SsaShapeSave has sync-state strings but no coordinator,
 * no debounce, no bake serializer. Genuine gap = (1)+(3)
 * whole, and (2) applied to the outfit paths. Camera-
 * bookmark Linux catch-up remains owed separately; it is
 * NOT substituted by this chunk.
 *
 * Defects NOT copied: CAS never reset in the #382 diff
 * (a lost request latches forever; Linux re-arms on sync
 * arrival and on disconnect/reset, c488 reset kept);
 * superseded bake that already passed ensureActive can
 * still publish Succeeded/Failed over the newer bake
 * (Linux generation token suppresses stale publication);
 * mutex waiter cancelled while queued still entered
 * withLock in Android order only via ensureActive (Linux
 * checks generation before Baking, never publishes);
 * forced indices unvalidated (Linux drops baked indices
 * outside EBakedTextureIndex 0..10, c488 slot map);
 * hardcoded English notices stay catalogue keys on Linux.
 *
 * Linux parameters: std::mutex + std::atomic generation /
 * CAS, value types, no coroutines; Qt6 translation is a
 * single-shot QTimer debounce on the GUI thread, worker
 * bake on QThreadPool with queued status signals, AT-SPI
 * live-region announcement of Baking/Succeeded/Failed,
 * session-scoped state only (no XDG persistence). */
#include "linkpoint_linux/AppearanceWire.h"
#include <atomic>
#include <cstdint>
#include <mutex>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>

namespace linkpoint::bakecas {
inline constexpr int kPr=382;
inline constexpr int kCycle=536;
inline constexpr int kPrFiles=7,kPrAdditions=584,kPrDeletions=71;
inline constexpr int kSliceProdFiles=2,kSliceTestFiles=1;
inline constexpr int kBakedIndexMin=0,kBakedIndexMax=10;
inline constexpr int kTestDebounceMs=80,kTestWaitMs=180;
inline constexpr const char* kMergeSha=
  "fea8865c9b9f31272fa3ee10196a6c05cac631ca";
inline constexpr const char* kBakingMessage=
  "Requesting grid bake\xE2\x80\xA6";
inline constexpr const char* kSucceededMessage=
  "Appearance synced to grid";
inline constexpr const char* kFailedFallback=
  "Appearance bake failed.";
inline constexpr const char* kSyncingNotice=
  "Syncing current wearables from server; try again in a moment";
inline constexpr const char* kSyncingNoticeKey=
  "appearance.wearables_syncing";
inline bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,
                   bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}
inline bool validBakedIndex(int i){
  return i>=kBakedIndexMin&&i<=kBakedIndexMax;}

/* D-C536-1: debounced/immediate legacy-bake coordinator.
 * scheduleDebounced merges pending rebake+indices (the
 * wearItem enqueue path); fireDebounced is the QTimer
 * expiry. requestSync(immediate && !ssa) cancels the
 * pending debounced bake and dispatches exactly once with
 * merged state; every other requestSync takes the normal
 * schedule path (no dispatch yet), matching the Android
 * fall-through. Invalid baked indices are dropped and
 * counted, never dispatched. Thread-safe. */
struct Dispatch{
  bool dispatch=false;
  bool isRebake=false;
  std::set<int> indices;
  bool cancelledDebounced=false;
  int droppedInvalid=0;
};
class BakeCoordinator{
 public:
  void configureRegion(bool ssaEnabled){
    std::lock_guard<std::mutex> g(m_); ssa_=ssaEnabled;}
  bool ssaEnabled() const{
    std::lock_guard<std::mutex> g(m_); return ssa_;}
  Dispatch scheduleDebounced(bool isRebake,
                             const std::set<int>& indices){
    std::lock_guard<std::mutex> g(m_);
    Dispatch d; d.droppedInvalid=mergeLocked(isRebake,indices);
    return d;}
  Dispatch fireDebounced(){
    std::lock_guard<std::mutex> g(m_);
    Dispatch d;
    if(!pending_) return d;
    d.dispatch=true; d.isRebake=pendingRebake_;
    d.indices=pendingForced_; clearLocked();
    return d;}
  Dispatch requestSync(bool isRebake,bool immediate,
                       const std::set<int>& indices){
    std::lock_guard<std::mutex> g(m_);
    if(immediate&&!ssa_){
      Dispatch d; d.dispatch=true;
      d.cancelledDebounced=pending_;
      d.isRebake=pendingRebake_||isRebake;
      d.indices=pendingForced_;
      for(int i:indices){
        if(validBakedIndex(i)) d.indices.insert(i);
        else d.droppedInvalid++;}
      clearLocked();
      return d;}
    Dispatch d; d.droppedInvalid=mergeLocked(isRebake,indices);
    return d;}
  bool hasPending() const{
    std::lock_guard<std::mutex> g(m_); return pending_;}
  bool pendingRebake() const{
    std::lock_guard<std::mutex> g(m_); return pendingRebake_;}
  std::set<int> pendingIndices() const{
    std::lock_guard<std::mutex> g(m_); return pendingForced_;}
  /* Disconnect drops the debounced bake outright: a timer
   * firing into a dead session must not dispatch. */
  void onDisconnected(){
    std::lock_guard<std::mutex> g(m_); clearLocked();}
 private:
  int mergeLocked(bool isRebake,const std::set<int>& indices){
    int dropped=0; pending_=true;
    pendingRebake_=pendingRebake_||isRebake;
    for(int i:indices){
      if(validBakedIndex(i)) pendingForced_.insert(i);
      else dropped++;}
    return dropped;}
  void clearLocked(){
    pending_=false; pendingRebake_=false; pendingForced_.clear();}
  mutable std::mutex m_;
  bool ssa_=false,pending_=false,pendingRebake_=false;
  std::set<int> pendingForced_;
};

/* D-C536-2: legacy-bake serializer (legacyBakeMutex).
 * beginRequest supersedes any earlier generation (the
 * getAndSet+cancel). run() takes the mutex, re-checks the
 * generation BEFORE publishing Baking (ensureActive), and
 * only the still-latest generation may publish
 * Succeeded/Failed. Cancellation is rethrown as
 * BakeCancelled and never becomes Failed. */
struct BakeCancelled{};
enum class SyncKind{Idle,Baking,Succeeded,Failed,Cancelled};
struct SyncState{
  SyncKind kind=SyncKind::Idle;
  std::string message;
  bool retryable=false;
  bool isActive() const{return kind==SyncKind::Baking;}
};
struct RunResult{
  bool ran=false;
  bool published=false;
  SyncState state;
};
class LegacyBakeSerializer{
 public:
  uint64_t beginRequest(){
    return latest_.fetch_add(1)+1;}
  uint64_t latest() const{return latest_.load();}
  bool isCurrent(uint64_t gen) const{
    return gen!=0&&gen==latest_.load();}
  SyncState state() const{
    std::lock_guard<std::mutex> g(stateM_); return state_;}
  template<typename Fn>
  RunResult run(uint64_t gen,Fn&& perform){
    std::lock_guard<std::mutex> bake(legacyBakeMutex_);
    RunResult r;
    if(!isCurrent(gen)){ /* superseded while queued */
      r.state={SyncKind::Cancelled,"",false};
      return r;}
    publish({SyncKind::Baking,kBakingMessage,false});
    r.ran=true;
    try{
      perform();
    }catch(const BakeCancelled&){
      if(isCurrent(gen))
        publish({SyncKind::Idle,"",false});
      throw;
    }catch(const std::exception& e){
      std::string msg=e.what();
      if(msg.find_first_not_of(" \t\r\n")==std::string::npos)
        msg=kFailedFallback;
      r.state={SyncKind::Failed,msg,true};
      if(isCurrent(gen)){publish(r.state);r.published=true;}
      return r;
    }
    r.state={SyncKind::Succeeded,kSucceededMessage,false};
    if(isCurrent(gen)){publish(r.state);r.published=true;}
    return r;}
  void reset(){
    latest_.fetch_add(1); /* invalidate in-flight gen */
    publish({SyncKind::Idle,"",false});}
 private:
  void publish(SyncState s){
    std::lock_guard<std::mutex> g(stateM_);
    state_=std::move(s);}
  std::mutex legacyBakeMutex_;
  mutable std::mutex stateM_;
  std::atomic<uint64_t> latest_{0};
  SyncState state_;
};

/* D-C536-3: wearables-request CAS on the two outfit paths,
 * reusing the c488 gate (no second latch). wearItem:
 * unsynced -> Failed + error notice. wearOutfitFolder:
 * unsynced AND wearable items present -> Failed, no
 * notice; no wearables -> not blocked. The request itself
 * is sent only by the CAS winner. markSynced re-arms the
 * latch (reset+markSynced on the c488 gate) so a later
 * unsynced episode can request again; disconnect resets. */
enum class OutfitPath{WearItem,WearOutfitFolder};
struct GateDecision{
  bool blockedSyncing=false;
  bool sendWearablesRequest=false;
  bool noticeError=false;
  const char* noticeKey="";
};
class OutfitWearablesGate{
 public:
  GateDecision decide(OutfitPath path,bool hasWearables){
    GateDecision d;
    if(gate_.synced.load()) return d;
    if(path==OutfitPath::WearOutfitFolder&&!hasWearables)
      return d;
    d.blockedSyncing=true;
    d.noticeError=(path==OutfitPath::WearItem);
    d.noticeKey=kSyncingNoticeKey;
    d.sendWearablesRequest=gate_.tryRequest();
    return d;}
  bool synced() const{return gate_.synced.load();}
  bool requestSent() const{return gate_.requestSent.load();}
  void markSynced(){gate_.reset();gate_.markSynced();}
  void onDisconnected(){gate_.reset();}
 private:
  appwire::WearablesGate gate_;
};

/* D-C536-4..7 (translation pins): QTimer single-shot
 * debounce restarted on each enqueue; immediate dispatch
 * stops the timer before dispatching (cancel-then-merge
 * is one GUI-thread step, no timer race); bake worker
 * never touches widgets, status returns by queued signal;
 * AT-SPI live region announces Baking/Succeeded/Failed;
 * no state persists to XDG config/cache across sessions. */
inline constexpr bool kDebounceTimerSingleShot=true;
inline constexpr bool kImmediateStopsTimerFirst=true;
inline constexpr bool kStatusViaQueuedSignal=true;
inline constexpr bool kAtSpiLiveRegion=true;
inline constexpr bool kPersistsToXdg=false;
} // namespace linkpoint::bakecas
