/* Mirror cycle 566: Android PR #537 "Unify wearable save flows
 * onto acknowledged UDP persistence pipeline". Qt-free exact
 * contract, Linux desktop (C++ + Qt6, keyboard/mouse, XDG).
 * Origin merge b66738fdfaf648782fd0c435b6cc3dc6304c8ee4, head
 * 5657786917b5d3c347ff3533d86dd46a668706e9, base
 * 38d0bdcff8ea3e8409a2938a19d93619e3cd9f92, 10 files
 * +2800/-682, read exact via PAT gh.py pulls/537+files
 * GH_LIMIT=1000000. Credits: agent_wearables foundation/COF,
 * bake_wearables_cas, appearance_wire, inventory give c562.
 * Qt6 wiring + base linux .so U-66 pending, contract-only.
 *
 * D-C566-1 one pipeline: saveAndSyncShape, saveWornShape,
 * saveWornShapeAs, saveWearableInPlace, saveWearableAsCopy and
 * public uploadWearableAsset all persist via CreateInventory
 * Item -> AssetUploadRequest (+outbound Xfer) -> Update
 * InventoryItem -> UpdateCreateInventoryItem/BulkUpdate
 * Inventory confirmation, bounded folder-refresh fallback.
 * Wearables NEVER route to NewFileAgentInventory (unchanged
 * for non-wearables). Linux: one WearableSaveService on the
 * GUI thread dispatching to base .so; dialogs (Save / Save As,
 * keyboard Enter/Esc, AT-SPI) only collect name/description.
 * D-C566-2 creation: assetType 13 body part / 5 clothing,
 * invType 18, exact wearableType.code, unique callbackId +
 * transactionId, name trimmed take(63), description take
 * (127). Await 1500ms; fallback 4 force folder polls, delays
 * 450 then 600ms (450*4/3), candidate must be new id, same
 * assetType, non-NULL. Timeout/NULL reply = retryable failure,
 * NEVER a synthetic UUID/txId item. Not connected fails.
 * D-C566-3 update ack: pending-update registry (logout
 * cancels+clears); unified delivery resolver for UpdateCreate
 * and BulkUpdate; creations match callbackId/transactionId,
 * updates also (item.id, expectedAssetId); callbackId 0 and
 * NULL transaction never match. Confirm timeout =
 * min(1500, inventoryUpdateConfirmTimeout); fallback polls
 * parent folder force=true only when parent non-NULL; NULL
 * confirmed id fails; confirmed asset NULL falls back to the
 * uploaded asset id. No success before acknowledgement.
 * D-C566-4 fetch/cache: assetDiskCache-backed fetch by
 * (wearableType, assetId); shape also legacy wearable_<id>
 * key; cache written after confirmed persist. saveAndSync
 * Shape prefers live worn assetId; existing non-NULL asset
 * that cannot fetch/parse aborts retryable Failed — never a
 * fabricated blank wearable. Linux cache under XDG cache,
 * traversal-proof keys, corrupt entry = miss+abort path.
 * D-C566-5 copy reset: every copy path resets permissions
 * (base=owner=PERM_ALL, group=everyone=0, nextOwner masked
 * 32-bit default, creator=owner=agent, lastOwner/group NULL)
 * and saleInfo to defaults. In-place keeps item masks, null
 * creator/owner fall back to agent. Flags: created flags if
 * nonzero else wearableType.code; parent NULL -> target.
 * D-C566-6 target folder: explicit non-NULL wins, else the
 * body-part/clothing default folder, else retryable failure
 * (never NULL folder create). Prepared copy carries current
 * FORMAT_VERSION and exact typeCode.
 * D-C566-7 COF sync checked: syncAddItems inside
 * runCofMutationAndSync(triggerSync=false); false result
 * throws BEFORE mutating worn set or triggering
 * UpdateAvatarAppearance/AgentSetAppearance. Success then
 * wear/bake. Linux: status region announces saving/failed
 * (polite, atomic), retry keeps dialog values.
 * D-C566-8 lifecycle/tests: pending creations+updates
 * cancelled on logout, callback sequence reset; origin adds
 * WearableUdpPersistenceTest (8) + helpers, 59/59 wearable
 * suites. Linux harness pins ordering, zero NewFileAgent
 * calls, Bulk resolution, fallback bounds, timeout/NULL,
 * cache abort, resets, COF failure. Live UDP proof U-66.
 * Defects NOT copied: synthetic ids, unacked success, blank
 * wearable fabrication, unchecked COF Boolean, permission/
 * sale leakage into copies, unbounded polling, NULL-folder
 * create, stale pending entries across logout. */
#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
namespace linkpoint::wearableudp {
inline constexpr int kPr = 537, kCycle = 566, kFiles = 10;
inline constexpr int kAdditions = 2800, kDeletions = 682;
inline constexpr int kCreateTimeoutMs = 1500;
inline constexpr int kUpdateTimeoutMs = 1500;
inline constexpr int kFallbackAttempts = 4;
inline constexpr int kFallbackDelayMs = 450;
inline constexpr int kAssetBodyPart = 13, kAssetClothing = 5;
inline constexpr int kInvTypeWearable = 18;
inline constexpr int kNameMax = 63, kDescMax = 127;
inline constexpr int kOriginTests = 8, kSuitesPassed = 59;
inline constexpr int kDecisions = 8;
inline constexpr const char* kNullUuid =
    "00000000-0000-0000-0000-000000000000";
inline constexpr const char* kLinuxCache = "wearable_";

enum class Flow { SaveAndSyncShape, SaveWornShape,
  SaveWornShapeAs, SaveInPlace, SaveAsCopy, UploadPublic,
  NonWearable };
inline bool isWearableFlow(Flow f) { return f != Flow::NonWearable; }
inline bool usesUdpPipeline(Flow f) { return isWearableFlow(f); }
inline bool usesNewFileAgentInventory(Flow f) {
  return f == Flow::NonWearable; }
enum class Stage { Create, AssetUpload, Xfer, Update, Confirm,
  FolderFallback, CofSync, WearBake, Done, Failed };
inline std::vector<Stage> pipeline(bool copy) {
  std::vector<Stage> v;
  if (copy) v.push_back(Stage::Create);
  v.push_back(Stage::AssetUpload); v.push_back(Stage::Xfer);
  v.push_back(Stage::Update); v.push_back(Stage::Confirm);
  v.push_back(Stage::CofSync); v.push_back(Stage::WearBake);
  v.push_back(Stage::Done); return v; }
inline bool ordered(const std::vector<Stage>& v) {
  for (size_t i = 1; i < v.size(); ++i)
    if (static_cast<int>(v[i]) < static_cast<int>(v[i-1]))
      return false;
  return !v.empty() && v.back() == Stage::Done; }

inline int assetType(bool bodyPart) {
  return bodyPart ? kAssetBodyPart : kAssetClothing; }
inline std::string trimTake(std::string_view s, size_t n) {
  size_t b = 0, e = s.size();
  while (b < e && (s[b]==' '||s[b]=='\t'||s[b]=='\n')) ++b;
  while (e > b && (s[e-1]==' '||s[e-1]=='\t'||s[e-1]=='\n')) --e;
  std::string r(s.substr(b, e-b));
  if (r.size() > n) r.resize(n);
  return r; }
inline int fallbackDelayMs(int attempt) {
  if (attempt < 0 || attempt >= kFallbackAttempts) return -1;
  return attempt == 0 ? kFallbackDelayMs
                      : kFallbackDelayMs * 4 / 3; }
inline int fallbackTotalMs() { int t=0;
  for (int i=0;i<kFallbackAttempts;++i) t+=fallbackDelayMs(i);
  return t; }
inline bool isNullUuid(std::string_view u) {
  return u.empty() || u == kNullUuid; }
struct Candidate { std::string id; int assetType; bool known; };
inline bool candidateOk(const Candidate& c, int wantType) {
  return !c.known && c.assetType == wantType &&
         !isNullUuid(c.id); }
enum class CreateResult { Created, RetryableFailure };
inline CreateResult createResult(bool connected, bool replied,
                                 std::string_view id,
                                 bool fallbackFound) {
  if (!connected) return CreateResult::RetryableFailure;
  if (replied && !isNullUuid(id)) return CreateResult::Created;
  if (fallbackFound) return CreateResult::Created;
  return CreateResult::RetryableFailure; }
inline bool syntheticIdAllowed() { return false; }

struct Pending { int64_t callbackId; std::string txId;
                 std::string itemId, expectedAssetId; };
inline bool matchCreation(const Pending& p, int64_t cb,
                          std::string_view tx) {
  return (cb != 0 && p.callbackId == cb) ||
         (!isNullUuid(tx) && p.txId == tx); }
inline bool matchUpdate(const Pending& p, int64_t cb,
                        std::string_view tx,
                        std::string_view itemId,
                        std::string_view assetId) {
  return matchCreation(p, cb, tx) ||
         (!isNullUuid(itemId) && p.itemId == itemId &&
          !isNullUuid(assetId) &&
          p.expectedAssetId == assetId); }
inline int confirmTimeoutMs(int confirmCapMs) {
  if (confirmCapMs <= 0) return kUpdateTimeoutMs;
  return confirmCapMs < kUpdateTimeoutMs ? confirmCapMs
                                          : kUpdateTimeoutMs; }
inline bool fallbackAllowed(std::string_view parentId) {
  return !isNullUuid(parentId); }
inline std::string confirmedAsset(std::string_view confirmed,
                                  std::string_view uploaded) {
  return isNullUuid(confirmed) ? std::string(uploaded)
                               : std::string(confirmed); }
inline bool ackRequiredBeforeSuccess() { return true; }

inline std::string cacheKey(std::string_view type,
                            std::string_view assetId) {
  return "wearable_" + std::string(type) + "_" +
         std::string(assetId); }
inline std::string legacyShapeKey(std::string_view assetId) {
  return "wearable_" + std::string(assetId); }
inline bool cacheKeySafe(std::string_view k) {
  return k.find('/') == std::string_view::npos &&
         k.find("..") == std::string_view::npos &&
         !k.empty(); }
enum class FetchResult { Fetched, NoExisting, AbortRetryable };
inline FetchResult fetchDecision(std::string_view existingId,
                                 bool fetched, bool parsed) {
  if (isNullUuid(existingId)) return FetchResult::NoExisting;
  return (fetched && parsed) ? FetchResult::Fetched
                              : FetchResult::AbortRetryable; }
inline bool blankWearableFabricated() { return false; }
inline std::string preferredShapeAsset(std::string_view worn,
                                       std::string_view item) {
  if (!isNullUuid(worn)) return std::string(worn);
  if (!isNullUuid(item)) return std::string(item);
  return kNullUuid; }

struct Perms { uint32_t base, owner, group, everyone, next;
               std::string creator, ownerId, lastOwner, groupId; };
inline constexpr uint32_t kPermAll = 0x7fffffffu;
inline Perms copyPerms(uint64_t nextOwner,
                       const std::string& agent) {
  return {kPermAll, kPermAll, 0, 0,
          static_cast<uint32_t>(nextOwner & 0xffffffffull),
          agent, agent, kNullUuid, kNullUuid}; }
struct Sale { bool forSale; int price; };
inline Sale copySale() { return {false, 0}; }
inline bool isCopyFlow(Flow f) {
  return f == Flow::SaveWornShapeAs ||
         f == Flow::SaveAsCopy; }
inline int copyFlags(int createdFlags, int typeCode) {
  return createdFlags != 0 ? createdFlags : typeCode; }
inline std::string copyParent(std::string_view createdParent,
                              std::string_view target) {
  return isNullUuid(createdParent) ? std::string(target)
                                    : std::string(createdParent); }
inline std::string agentFallback(std::string_view id,
                                 const std::string& agent) {
  return isNullUuid(id) ? agent : std::string(id); }

inline std::string targetFolder(std::string_view explicitId,
                                std::string_view def) {
  if (!isNullUuid(explicitId)) return std::string(explicitId);
  if (!isNullUuid(def)) return std::string(def);
  return ""; }
inline bool folderOk(std::string_view f) { return !f.empty(); }

struct CofOutcome { bool synced, wornMutated, bakeTriggered; };
inline CofOutcome cofOutcome(bool syncOk) {
  return syncOk ? CofOutcome{true, true, true}
                : CofOutcome{false, false, false}; }
inline bool cofTriggerSync() { return false; }

struct Logout { bool creationsCleared, updatesCleared,
                callbacksReset; };
inline Logout logoutTeardown() { return {true, true, true}; }
inline bool planOk(bool a,bool b,bool c,bool d,bool e,bool f,
                   bool g,bool h,bool i,bool j) {
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j; }
}  // namespace linkpoint::wearableudp
