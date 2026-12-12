#pragma once
/* InventoryFetchFallback — mirror cycle 495 (Linux):
 * Android PR #159 AIS->UDP inventory fallback +
 * circuit breaker + FetchInventoryDescendents.
 * Semantics per cycle-494 coordinator note: when
 * the AIS (FetchInventoryDescendents2 cap) fetch
 * fails, fall back to the UDP
 * FetchInventoryDescendents message, guarded by a
 * circuit breaker so a dead AIS endpoint is not
 * retried on every folder.
 * Suspected Android defects NOT copied (each is
 * pinned by a check below): no TTL (breaker /
 * in-flight / cached state lived forever),
 * non-idempotent replay (a replayed result could
 * apply twice), no in-flight dedupe, owner/sort
 * hardcoded instead of passed through, and
 * take(255) silent truncation of folder batches.
 * Qt-free contract; Qt wiring (inventory dock
 * fetch path) and base linux .so PENDING,
 * labelled — no live AIS/UDP leg is claimed.
 * Linux params (TRANSLATE, never copy Android):
 * fetch runs off the GUI thread, results marshal
 * back to the Qt inventory model, breaker state
 * surfaces as a status-bar hint only (no modal),
 * owner/sort come from the dock's current
 * account + sort menu, never constants.
 * Never invent protocol behaviour: the UDP
 * message name/shape is PR #159's; sort flags
 * are an opaque pass-through integer here. */
#include <cstdint>
#include <map>
#include <string>
#include <vector>
namespace linkpoint::invfallback {
inline constexpr int kDefectCount=5;
inline constexpr int kBreakerThreshold=3;
inline constexpr int64_t kBreakerCooldownMs=60000;
inline constexpr int64_t kInFlightTtlMs=30000;
inline constexpr int64_t kCacheTtlMs=30000;
inline constexpr int kMaxFoldersPerMessage=255;
inline constexpr const char* kUdpMessage=
  "FetchInventoryDescendents";
inline constexpr const char* kAisCap=
  "FetchInventoryDescendents2";
/* D-C495-1 request identity: owner and sort are
 * pass-through fields of every request and part
 * of its dedupe/cache key — never hardcoded.
 * An empty owner or folder id is invalid and
 * must not reach either transport. */
struct Request{
  std::string folderId;
  std::string ownerId;
  int32_t sortFlags=0;
  bool recursive=false;};
inline bool validRequest(const Request&r){
  return !r.folderId.empty()&&!r.ownerId.empty();}
inline std::string requestKey(const Request&r){
  return r.ownerId+"|"+r.folderId+"|"+
    std::to_string(r.sortFlags)+"|"+
    (r.recursive?"1":"0");}
/* D-C495-2 fallback decision. AIS success (even
 * an empty folder) never falls back. A missing
 * AIS cap falls back immediately and is NOT a
 * breaker failure (nothing was attempted).
 * AIS transport/HTTP/malformed failures fall
 * back and count toward the breaker. */
enum class AisOutcome{Success,CapMissing,
  HttpError,Timeout,Malformed,NotAttempted};
inline bool shouldFallback(AisOutcome o){
  return o==AisOutcome::CapMissing||
    o==AisOutcome::HttpError||
    o==AisOutcome::Timeout||
    o==AisOutcome::Malformed;}
inline bool countsTowardBreaker(AisOutcome o){
  return o==AisOutcome::HttpError||
    o==AisOutcome::Timeout||
    o==AisOutcome::Malformed;}
/* D-C495-3 circuit breaker with TTL: Closed
 * allows AIS; kBreakerThreshold consecutive
 * counted failures open it for
 * kBreakerCooldownMs (requests go straight to
 * UDP); after cooldown it is HalfOpen and admits
 * exactly ONE AIS probe — probe success closes
 * and resets, probe failure re-opens for a fresh
 * cooldown. Time is injected (monotonic ms) so
 * the contract is testable without sockets. */
enum class BreakerState{Closed,Open,HalfOpen};
enum class Route{UseAis,UseUdp,AisProbe};
class Breaker{
 public:
  BreakerState stateAt(int64_t nowMs)const{
    if(state_==BreakerState::Open&&
       nowMs-openedAtMs_>=kBreakerCooldownMs)
      return BreakerState::HalfOpen;
    return state_;}
  Route route(int64_t nowMs){
    BreakerState s=stateAt(nowMs);
    if(s==BreakerState::Closed)return Route::UseAis;
    if(s==BreakerState::Open)return Route::UseUdp;
    if(probeInFlight_)return Route::UseUdp;
    probeInFlight_=true;return Route::AisProbe;}
  void onAisOutcome(AisOutcome o,int64_t nowMs){
    if(o==AisOutcome::Success){
      failures_=0;state_=BreakerState::Closed;
      probeInFlight_=false;return;}
    if(!countsTowardBreaker(o)){
      probeInFlight_=false;return;}
    failures_++;probeInFlight_=false;
    if(stateAt(nowMs)==BreakerState::HalfOpen||
       failures_>=kBreakerThreshold){
      state_=BreakerState::Open;
      openedAtMs_=nowMs;}}
  int consecutiveFailures()const{return failures_;}
 private:
  BreakerState state_=BreakerState::Closed;
  int failures_=0;
  int64_t openedAtMs_=0;
  bool probeInFlight_=false;};
/* D-C495-4 in-flight dedupe + result cache, both
 * TTL-bounded: a second identical request while
 * one is in flight is a duplicate (join, do not
 * re-send); an in-flight entry older than
 * kInFlightTtlMs is stale and may be re-issued
 * (no forever-stuck folder); a completed result
 * is served from cache only within kCacheTtlMs. */
enum class BeginResult{Started,DuplicateInFlight,
  ServedFromCache,Invalid};
class FetchTracker{
 public:
  BeginResult begin(const Request&r,int64_t nowMs){
    if(!validRequest(r))return BeginResult::Invalid;
    std::string k=requestKey(r);
    auto c=cache_.find(k);
    if(c!=cache_.end()&&
       nowMs-c->second<kCacheTtlMs)
      return BeginResult::ServedFromCache;
    auto f=inFlight_.find(k);
    if(f!=inFlight_.end()&&
       nowMs-f->second<kInFlightTtlMs)
      return BeginResult::DuplicateInFlight;
    inFlight_[k]=nowMs;
    generation_[k]++;
    return BeginResult::Started;}
  int generation(const Request&r)const{
    auto g=generation_.find(requestKey(r));
    return g==generation_.end()?0:g->second;}
  /* D-C495-5 idempotent replay guard: a result
   * applies exactly once per (key,generation);
   * a replay of the same token and any stale-
   * generation result are ignored, never
   * double-applied to the inventory model. */
  bool applyResult(const Request&r,int gen,
                   int64_t nowMs){
    std::string k=requestKey(r);
    if(gen!=generation(r))return false;
    if(appliedGeneration_[k]==gen)return false;
    appliedGeneration_[k]=gen;
    inFlight_.erase(k);
    cache_[k]=nowMs;
    return true;}
  void abandon(const Request&r){
    inFlight_.erase(requestKey(r));}
 private:
  std::map<std::string,int64_t> inFlight_;
  std::map<std::string,int64_t> cache_;
  std::map<std::string,int> generation_;
  std::map<std::string,int> appliedGeneration_;};
/* D-C495-6 batching without silent truncation:
 * folder blocks go out in messages of at most
 * kMaxFoldersPerMessage; >255 folders produce
 * ceil(n/255) messages with a remainder batch —
 * every folder is sent exactly once, in order.
 * (Android's take(255) dropped the rest.) */
inline int batchCount(int folders){
  if(folders<=0)return 0;
  return (folders+kMaxFoldersPerMessage-1)/
    kMaxFoldersPerMessage;}
inline int batchSize(int folders,int batch){
  if(batch<0||batch>=batchCount(folders))return 0;
  int rest=folders-batch*kMaxFoldersPerMessage;
  return rest<kMaxFoldersPerMessage?rest:
    kMaxFoldersPerMessage;}
inline std::vector<std::vector<Request>> planBatches(
    const std::vector<Request>&reqs){
  std::vector<std::vector<Request>> out;
  for(size_t i=0;i<reqs.size();
      i+=(size_t)kMaxFoldersPerMessage){
    size_t end=i+(size_t)kMaxFoldersPerMessage;
    if(end>reqs.size())end=reqs.size();
    out.emplace_back(reqs.begin()+(long)i,
                     reqs.begin()+(long)end);}
  return out;}
inline bool planOk(bool a,bool b,bool c,bool d,
    bool e,bool f,bool g,bool h,bool i,bool j){
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;}
} // namespace linkpoint::invfallback
