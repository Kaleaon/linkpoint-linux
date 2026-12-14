/* Mirror cycle 564: Android PR #538 "Add unified EEP Settings
 * fetcher, inventory actions, and My Environments picker".
 * Qt-free exact contract, Linux desktop (C++ + Qt6,
 * Filament/Vulkan, mouse+keyboard). Origin merge
 * 8e18e321e893e6dbc768fb58817c50c4db952c19, head
 * ffe4983a24cc29c2b667dfa29b0f7c2f276f31a6, base
 * 38d0bdcff8ea3e8409a2938a19d93619e3cd9f92, 26 files
 * +1987/-23, read exact via gh_commit.py + gh_fetch.py
 * pulls/538+files, GH_LIMIT=1000000. Credits: LP_ASSET_SETTINGS
 * 56 + inventory labels (pr15/pr22/c447), RlvaEngine canSetEnv,
 * XmlGuard, HttpResponseCap, c473/c547 inventory, c562 give.
 * Qt6 wiring + base linux .so U-66 pending, contract-only.
 * Camera-bookmark + Linux #549 (c557) still owed separately.
 *
 * D-C564-1 fetcher: SettingsAssetFetcher over ViewerAsset
 * ?settings_id=<uuid>, Accept application/llsd+xml, timeout
 * 30000ms, maxConcurrent 4, RAM+disk cache prefix "settings",
 * label "Settings", maxCachedBytes 2MiB, size estimate sky
 * 2048 / water 1024 / day 1024+max(frames,1)*2048. peek /
 * request(join) / fetch(throw) / failure / trimMemory / clear;
 * completionVersion monotonic + revision stream for UI.
 * Missing cap: request null, fetch throws exactly "This region
 * does not advertise ViewerAsset" (disk cache may still serve).
 * Hardened (origin defects NOT copied): zero UUID rejected in
 * session fetch (origin only in host), maxConcurrent and
 * maxCachedBytes must be >0, capability must be non-blank
 * http(s) URL, estimate is a floor not exact (nested frames /
 * long names undercounted in origin -- cache bound is soft).
 * D-C564-2 parser: LLSD XML -> Sky/Water/DayCycle, normalize
 * sky/water. type trim+lowercase sky|water|daycycle|day_cycle;
 * else infer: tracks+frames=daycycle, water_fog_color|
 * waterFogColor|water_fog_density=water, sunlight_color|
 * sunlightColor|blue_horizon|blueHorizon=sky, else reject.
 * ExtEnvironment envelope environment.day_cycle unwraps.
 * Defaults dayLength 14400, dayOffset 57600; dayLength only
 * positive-finite else default, dayOffset finite else default
 * (Number or numeric String). Name blank -> "Linkpoint Sky" /
 * "Linkpoint Water" / "Linkpoint Day Cycle". Rejects: empty
 * bytes, blank/non-"<" , malformed, non-map root, empty map,
 * sky/water with no parameters, daycycle no frames/tracks,
 * unsupported type. Hardened: {type,name}-only also rejects
 * (origin size==1 check bypassed by a name), ASCII/C-locale
 * lowercase (origin locale-sensitive), dayOffset normalised
 * into [0,dayLength), name capped/control-chars stripped,
 * infer accepts frames-only or tracks-only like parseDayCycle
 * (origin inference required both -- inconsistent).
 * D-C564-3 apply locally: RLVa canSetEnvironment checked
 * before AND after fetch; blocked -> notice "Environment
 * changes are restricted by RLVa", returns null, no install.
 * Sky preserves active water, water preserves active sky
 * (sample at apply time), daycycle installs animated local
 * RegionEnvironment{fixed=null,fixedAssetId=assetId},
 * selection LOCAL, fixedSkyAssetId=assetId (all kinds).
 * Hardened: third check/generation at install (origin race
 * after 2nd check), notice via i18n catalogue not hardcoded.
 * D-C564-4 apply to grid: requireConnected; ExtEnvironment
 * PUT application/llsd+xml Accept same, timeout 30000,
 * parcel URL cap?parcelid=<id> else region; sky/water =
 * single-frame cycle preserving opposite slot; daycycle =
 * override cycle + its dayLength + dayOffset forwarded (not
 * hardcoded 0). Non-ok -> "ExtEnvironment update failed
 * (HTTP <status>)"; missing cap -> "This region does not
 * advertise ExtEnvironment"; success "Applied EEP environment
 * to parcel|region". Selection stays REGION (no local
 * install). Hardened: caps + parcelLocalId>=0 validated
 * BEFORE fetch (origin fetched first), confirmation token
 * required by core API (origin confirm was UI-only), RLVa
 * rechecked at confirm (origin parcel row was ungated).
 * D-C564-5 inventory: ASSET_SETTINGS=56 filter SETTINGS +
 * chip "Settings"; collectSettingsItems = effective type
 * (AT_LINK unwrapped) ==56, excludeTrash default true, query
 * trim, case-insensitive substring on item+resolved name and
 * description, sorted by name. inferSettingsKind: cached
 * parsed kind wins, else flags&0xFF 0=Sky 1=Water 2=DayCycle.
 * Hardened: subtype 3..255 = Unknown, never silently Sky
 * (origin else->SKY); sort/query use C-locale fold + stable
 * tie-break by item id (origin lowercase() locale-sensitive,
 * duplicate names unstable); dedupe by resolved asset id in
 * picker (origin showed duplicate rows).
 * D-C564-6 picker (My Environments): filters All/Sky/Water/
 * Day Cycle, search field, kind icon+label, folder breadcrumb,
 * active iff resolved assetId == phototools activeAssetId OR
 * fixedSkyAssetId (badge "Active", highlighted), RLVa banner
 * + rows/shared disabled, loading / error / empty states,
 * missing/zero assetId -> "This Settings item has no valid
 * asset UUID.", Use Shared Environment (hideable), entry from
 * Phototools + QuickPrefs (selected iff activeAssetId!=null;
 * preset chips selected only when activeAssetId==null) and
 * EEP editor "Load from Inventory". Tags my_environments_*.
 * Linux: QDialog + QListView/QSortFilterProxyModel, Ctrl+F
 * search, arrows/Enter/Esc, AT-SPI list/listitem+selected,
 * 48dp -> min row height, no bottom sheet. Hardened: error
 * cleared on query/filter change, breadcrumb omitted when
 * empty (origin trailing "kind . "), onSelect receives
 * resolved item consistently, loading is per-row generation
 * (origin single loadingItemId blocked all rows silently).
 * D-C564-7 inventory actions: caps.canUseItemActions gates
 * Settings branch: Apply Only to Myself, Apply to Parcel
 * (only when parcel present; confirm dialog "Apply Settings
 * Asset to Parcel?" / Apply "<name>" to <parcel>? Visitors on
 * this parcel will see this environment.), Open in EEP
 * Editor, Use Shared Environment. RLVa disables local/open/
 * shared with lock description. Open = pending item + pending
 * open flag, each consume-once, editor auto-loads
 * draft=fromParsedSettings(applied,currentEnv), status
 * Loaded "<name>" from Inventory. Hardened useShared: whole
 * operation RLVa-gated (origin cleared fixed env first, only
 * preset reset gated -- lock bypass + desync); pending item
 * expires on session change; preset name = resolved name.
 * D-C564-8 lifecycle/i18n: settingsAssets.clear() on session
 * teardown and host cache clear, trimMemory on memory
 * pressure; activeAssetId in PhototoolsSkyState (default
 * null, preset default "Region", sun 45/55) updated with
 * preset name + sun az/el from applied sample. 25 new strings
 * x 9 locales (inventory_filter_settings, inventory_settings_*
 * x10, my_environments_* x12, phototools_action_my_
 * environments, world_eep_editor_load_from_inventory) -> Qt
 * .ts catalogue, never hardcoded. Disk cache under XDG
 * ~/.cache/linkpoint/settings. No sockets in harness. */
#pragma once
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::eepsettings {

inline constexpr int kPr = 538;
inline constexpr int kCycle = 564;
inline constexpr int kFiles = 26;
inline constexpr int kAdditions = 1987;
inline constexpr int kDeletions = 23;
inline constexpr int kAssetSettings = 56;
inline constexpr int kTimeoutMs = 30000;
inline constexpr int kMaxConcurrent = 4;
inline constexpr std::int64_t kMaxCacheBytes = 2LL * 1024 * 1024;
inline constexpr double kDefaultDayLength = 14400.0;
inline constexpr double kDefaultDayOffset = 57600.0;
inline constexpr int kStringCount = 25;
inline constexpr int kLocaleCount = 9;

enum class Kind { Sky, Water, DayCycle, Unknown };
enum class Filter { All, Sky, Water, DayCycle };
enum class Action { ApplyLocal, ApplyParcel, OpenEditor, UseShared };

inline std::string asciiLower(std::string s) {
  for (char& c : s)
    if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
  return s;
}
inline std::string trim(const std::string& s) {
  std::size_t a = 0, b = s.size();
  while (a < b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\n' ||
                   s[a] == '\r')) a++;
  while (b > a && (s[b-1] == ' ' || s[b-1] == '\t' ||
                   s[b-1] == '\n' || s[b-1] == '\r')) b--;
  return s.substr(a, b - a);
}

/* D1 fetcher validation + estimate */
inline bool fetcherConfigOk(int maxConcurrent,
                            std::int64_t maxCachedBytes) {
  return maxConcurrent > 0 && maxCachedBytes > 0;
}
inline bool capabilityOk(const std::string& cap) {
  std::string t = trim(cap);
  return t.rfind("https://", 0) == 0 || t.rfind("http://", 0) == 0;
}
inline bool assetIdOk(const std::string& uuid) {
  return !uuid.empty() &&
         uuid != "00000000-0000-0000-0000-000000000000";
}
inline std::int64_t estimateBytes(Kind k, int frameCount) {
  switch (k) {
    case Kind::Sky: return 2048;
    case Kind::Water: return 1024;
    case Kind::DayCycle:
      return 1024 + std::int64_t(frameCount < 1 ? 1 : frameCount) * 2048;
    default: return 0;
  }
}
inline const char* queryParam() { return "settings_id"; }
inline const char* acceptHeader() { return "application/llsd+xml"; }
inline const char* cachePrefix() { return "settings"; }
inline const char* missingViewerAsset() {
  return "This region does not advertise ViewerAsset";
}
inline const char* missingExtEnvironment() {
  return "This region does not advertise ExtEnvironment";
}
inline const char* rlvaNotice() {
  return "Environment changes are restricted by RLVa";
}

/* D2 parser classification */
inline Kind kindFromType(const std::string& raw) {
  std::string t = asciiLower(trim(raw));
  if (t == "sky") return Kind::Sky;
  if (t == "water") return Kind::Water;
  if (t == "daycycle" || t == "day_cycle") return Kind::DayCycle;
  return Kind::Unknown;
}
inline bool hasKey(const std::vector<std::string>& keys,
                   const char* k) {
  for (auto& x : keys) if (x == k) return true;
  return false;
}
inline Kind inferKind(const std::vector<std::string>& keys) {
  if (hasKey(keys, "frames") || hasKey(keys, "tracks"))
    return Kind::DayCycle;
  if (hasKey(keys, "water_fog_color") ||
      hasKey(keys, "waterFogColor") ||
      hasKey(keys, "water_fog_density")) return Kind::Water;
  if (hasKey(keys, "sunlight_color") ||
      hasKey(keys, "sunlightColor") ||
      hasKey(keys, "blue_horizon") ||
      hasKey(keys, "blueHorizon")) return Kind::Sky;
  return Kind::Unknown;
}
/* parameter keys = keys other than type/name */
inline int parameterCount(const std::vector<std::string>& keys) {
  int n = 0;
  for (auto& k : keys) if (k != "type" && k != "name") n++;
  return n;
}
inline bool payloadAcceptable(Kind k,
                              const std::vector<std::string>& keys,
                              bool hasFrames, bool hasTracks) {
  if (k == Kind::Sky || k == Kind::Water)
    return parameterCount(keys) > 0;
  if (k == Kind::DayCycle) return hasFrames || hasTracks;
  return false;
}
inline const char* defaultName(Kind k) {
  switch (k) {
    case Kind::Sky: return "Linkpoint Sky";
    case Kind::Water: return "Linkpoint Water";
    case Kind::DayCycle: return "Linkpoint Day Cycle";
    default: return "";
  }
}
inline std::string sanitiseName(const std::string& raw, Kind k) {
  std::string out;
  for (unsigned char c : trim(raw)) {
    if (c < 0x20 || c == 0x7f) continue;
    out += char(c);
    if (out.size() >= 128) break;
  }
  return trim(out).empty() ? std::string(defaultName(k)) : out;
}
inline double positiveFinite(double v, double fallback) {
  return (std::isfinite(v) && v > 0.0) ? v : fallback;
}
inline double finiteOrDefault(double v, double fallback) {
  return std::isfinite(v) ? v : fallback;
}
inline double normaliseOffset(double offset, double dayLength) {
  double len = positiveFinite(dayLength, kDefaultDayLength);
  double o = finiteOrDefault(offset, kDefaultDayOffset);
  o = std::fmod(o, len);
  if (o < 0) o += len;
  return o;
}

/* D3/D4 apply decisions */
struct ApplyInput {
  bool connected = true;
  bool canSetEnvBefore = true;
  bool canSetEnvAfterFetch = true;
  bool canSetEnvAtInstall = true;
  bool hasViewerAsset = true;
  bool hasExtEnvironment = true;
  bool confirmed = true;
  int parcelLocalId = -2; /* -2 = region, >=0 parcel */
};
enum class ApplyResult { Ok, RlvaBlocked, NotConnected,
                         NoViewerAsset, NoExtEnvironment,
                         BadParcel, Unconfirmed };
inline ApplyResult applyLocalDecision(const ApplyInput& in) {
  if (!in.canSetEnvBefore) return ApplyResult::RlvaBlocked;
  if (!in.hasViewerAsset) return ApplyResult::NoViewerAsset;
  if (!in.canSetEnvAfterFetch || !in.canSetEnvAtInstall)
    return ApplyResult::RlvaBlocked;
  return ApplyResult::Ok;
}
inline ApplyResult applyGridDecision(const ApplyInput& in) {
  if (!in.connected) return ApplyResult::NotConnected;
  if (!in.hasExtEnvironment) return ApplyResult::NoExtEnvironment;
  if (in.parcelLocalId == -1 || in.parcelLocalId < -2)
    return ApplyResult::BadParcel;
  if (!in.confirmed) return ApplyResult::Unconfirmed;
  if (!in.canSetEnvAtInstall) return ApplyResult::RlvaBlocked;
  if (!in.hasViewerAsset) return ApplyResult::NoViewerAsset;
  return ApplyResult::Ok;
}
/* which slots a kind replaces: bit0 sky, bit1 water, bit2 cycle */
inline int replacedSlots(Kind k) {
  switch (k) {
    case Kind::Sky: return 1;
    case Kind::Water: return 2;
    case Kind::DayCycle: return 4;
    default: return 0;
  }
}
inline bool preservesOpposite(Kind k) {
  return k == Kind::Sky || k == Kind::Water;
}
inline std::string parcelUrl(const std::string& cap, int parcelId) {
  if (parcelId < 0) return cap;
  return cap + "?parcelid=" + std::to_string(parcelId);
}
inline std::string gridSuccess(bool parcel) {
  return parcel ? "Applied EEP environment to parcel"
                : "Applied EEP environment to region";
}
inline std::string gridHttpFailure(int status) {
  return "ExtEnvironment update failed (HTTP " +
         std::to_string(status) + ")";
}

/* D5 inventory collect/infer */
struct Item {
  std::string id, name, description, resolvedName,
      resolvedDescription, assetId;
  int effectiveType = 0;
  std::int64_t flags = 0;
  bool inTrash = false;
};
inline Kind inferFromFlags(std::int64_t flags) {
  switch (flags & 0xFF) {
    case 0: return Kind::Sky;
    case 1: return Kind::Water;
    case 2: return Kind::DayCycle;
    default: return Kind::Unknown;
  }
}
inline Kind inferKind(const Item& it, bool hasCached, Kind cached) {
  return hasCached ? cached : inferFromFlags(it.flags);
}
inline bool containsFold(const std::string& hay,
                         const std::string& needle) {
  if (needle.empty()) return true;
  return asciiLower(hay).find(asciiLower(needle)) !=
         std::string::npos;
}
inline std::vector<Item> collectSettings(
    const std::vector<Item>& items, const std::string& query,
    bool excludeTrash = true) {
  std::string q = trim(query);
  std::vector<Item> out;
  for (auto& it : items) {
    if (it.effectiveType != kAssetSettings) continue;
    if (excludeTrash && it.inTrash) continue;
    if (!q.empty() && !containsFold(it.name, q) &&
        !containsFold(it.resolvedName, q) &&
        !containsFold(it.description, q) &&
        !containsFold(it.resolvedDescription, q)) continue;
    bool dup = false;
    if (!it.assetId.empty())
      for (auto& o : out) if (o.assetId == it.assetId) dup = true;
    if (!dup) out.push_back(it);
  }
  for (std::size_t i = 1; i < out.size(); i++)
    for (std::size_t j = i; j > 0; j--) {
      std::string a = asciiLower(out[j-1].name);
      std::string b = asciiLower(out[j].name);
      if (a < b || (a == b && out[j-1].id <= out[j].id)) break;
      Item t = out[j-1]; out[j-1] = out[j]; out[j] = t;
    }
  return out;
}

/* D6 picker */
inline bool filterMatches(Filter f, Kind k) {
  switch (f) {
    case Filter::All: return k != Kind::Unknown;
    case Filter::Sky: return k == Kind::Sky;
    case Filter::Water: return k == Kind::Water;
    case Filter::DayCycle: return k == Kind::DayCycle;
  }
  return false;
}
inline bool isActive(const std::string& assetId,
                     const std::string& phototoolsActive,
                     const std::string& fixedSkyAssetId) {
  return assetIdOk(assetId) &&
         (assetId == phototoolsActive ||
          assetId == fixedSkyAssetId);
}
inline bool presetChipSelected(bool hasActiveAsset,
                               bool presetMatches) {
  return !hasActiveAsset && presetMatches;
}
inline bool rowEnabled(bool rlvaLocked, bool loading) {
  return !rlvaLocked && !loading;
}
inline const char* filterTag(Filter f) {
  switch (f) {
    case Filter::All: return "my_environments_filter_all";
    case Filter::Sky: return "my_environments_filter_sky";
    case Filter::Water: return "my_environments_filter_water";
    case Filter::DayCycle:
      return "my_environments_filter_day_cycle";
  }
  return "";
}
inline std::string supportingLine(const char* kindLabel,
                                  const std::string& breadcrumb) {
  if (trim(breadcrumb).empty()) return kindLabel;
  return std::string(kindLabel) + " \xC2\xB7 " + breadcrumb;
}

/* D7 actions */
inline bool actionVisible(Action a, bool canUseItemActions,
                          bool hasParcel) {
  if (!canUseItemActions) return false;
  if (a == Action::ApplyParcel) return hasParcel;
  return true;
}
inline bool actionEnabled(Action a, bool rlvaLocked) {
  if (a == Action::ApplyParcel) return true; /* confirm rechecks */
  return !rlvaLocked;
}
inline bool useSharedAllowed(bool rlvaLocked) { return !rlvaLocked; }
inline std::string confirmBody(const std::string& name,
                               const std::string& parcel) {
  return "Apply \"" + name + "\" to " + parcel +
         "? Visitors on this parcel will see this environment.";
}
struct PendingEditor {
  bool hasItem = false, open = false;
  bool consumeItem() {
    bool v = hasItem; hasItem = false; return v;
  }
  bool consumeOpen() {
    bool v = open; open = false; return v;
  }
};

inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::eepsettings
