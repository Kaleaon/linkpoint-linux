/* Mirror cycle 529: temporary/permanent derender
 * + Asset Blacklist manager. Spec: Android PR
 * #388 merge 2969e570 head 3efaaac5 base
 * 5486102b (19f +1518/-36): core
 * AssetBlacklistStore/Codec, WorldPicker skip,
 * Prefs per-account/grid, ViewerHost lifecycle,
 * Filament+GLES culler/particle filtering,
 * AssetBlacklistScreen search/filter/restore.
 * Qt-free contract, Linux desktop (C++ Qt6,
 * Filament Vulkan over base linux .so C ABI)
 * -- translation, never copy. Credits U-51
 * area-search derender/blacklist C ABI (object
 * vs asset keys); this is the distinct unified
 * typed temp+perm store, not a duplicate.
 *
 * D-C529-1: types/entry. Object/Avatar/Texture/
 * Sound, wire object/avatar/texture/sound.
 * Entry: UUID, name (trim, cap 160), type,
 * region (trim, cap 120), timestampMs >=0.
 * Zero UUID and self avatar are never valid
 * targets. UUIDs normalized lowercase canonical.
 * D-C529-2: store. Temporary = session-only,
 * permanent = persisted. Temp add rejected if
 * already permanent; permanent add promotes
 * (removes temp). Remove clears both scopes.
 * ClearTemporary / clearAll report change.
 * loadPermanent replaces permanent, optionally
 * clears temp, else drops temp duplicates of
 * loaded permanent, self/zero filtered.
 * Snapshot entries sorted timestamp-descending
 * (stable); id sets: all/temp/perm plus
 * object+avatar (cull/pick/particles), texture,
 * sound. Version bumps only on real change and
 * invalidates prepared-frame cache next frame.
 * D-C529-3: parent chain. Object/avatar is
 * derendered if own UUID or any ancestor within
 * 8 parent hops is in object+avatar set; child
 * prims and attachments follow roots. Self
 * avatar never derendered (own or ancestor).
 * Missing parent / cycle terminates safely.
 * Picker and both culler passes skip exactly
 * this predicate; restore is immediate.
 * D-C529-4: codec. Permanent JSON array of
 * {id,name,type,regionName,timestampMs}, cap
 * 5000 filter-then-cap, dedupe first-wins,
 * malformed/zero/duplicate entries skipped,
 * unknown keys ignored, missing type defaults
 * object (wire compat), caps/clamps on decode.
 * D-C529-5: persistence/lifecycle. Permanent
 * only, per account+grid key
 * asset_blacklist_v1_<sanitized>_<hash8> in
 * QSettings (XDG config). Load on CONNECTED
 * (clearing temp), clear temp on logout,
 * DISCONNECTED, and region-handle change;
 * same-region/no-handle does not clear.
 * D-C529-6: manager/actions. Qt6 dockable panel
 * (mouse+keyboard, multi-window): search over
 * name/UUID/region/type label (trim, case-
 * insensitive), scope All/Temporary/Permanent,
 * type filter All/Object/Avatar/Texture/Sound,
 * Clear temporary, per-entry Restore (Delete
 * key + context menu), AT-SPI labels. Context
 * actions Derender (Temp)/(Perm) for non-self
 * avatars and objects, resolving attachment/
 * linkset root (never an avatar root for an
 * object, never self). No touch gestures.
 * D-C529-7: hardening. Bounded decode payload
 * (4 MiB), UTF-8-safe caps, store cap 5000 per
 * scope, cycle guard, hash-suffixed keys.
 *
 * Defects in origin, NOT copied:
 * (1) unknown type silently becomes OBJECT (a
 *     texture/sound entry would derender an
 *     object); unknown type entries are skipped.
 * (2) one malformed entry / type mismatch makes
 *     whole decode empty; per-entry skip here.
 * (3) encode cap-before-dedupe/sanitize wastes
 *     slots; filter-then-cap here.
 * (4) initialPermanent not self-filtered and
 *     store unbounded; filtered + capped here.
 * (5) identical re-add / loadPermanent always
 *     bumps version, invalidating frame cache;
 *     bump only on real change here.
 * (6) sanitizeKey collisions can merge two
 *     account/grid keys; hash suffix here.
 * (7) name/region truncation can split a
 *     surrogate pair; UTF-8-safe caps here.
 * (8) snapshot id sets alias mutable HashSets;
 *     value snapshots here.
 */
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::assetblacklist {

inline constexpr int kPr = 388;
inline constexpr const char* kMergeShaShort = "2969e570";
inline constexpr std::size_t kMaxEntries = 5000;
inline constexpr std::size_t kMaxNameLength = 160;
inline constexpr std::size_t kMaxRegionLength = 120;
inline constexpr int kMaxParentDepth = 8;
inline constexpr std::size_t kMaxPayloadBytes = 4 * 1024 * 1024;
inline constexpr const char* kZeroUuid =
    "00000000-0000-0000-0000-000000000000";
inline constexpr const char* kKeyPrefix = "asset_blacklist_v1_";

enum class Type { Object, Avatar, Texture, Sound };
enum class Scope { All, Temporary, Permanent };

inline const char* wireKey(Type t) {
  switch (t) {
    case Type::Avatar: return "avatar";
    case Type::Texture: return "texture";
    case Type::Sound: return "sound";
    case Type::Object: return "object";
  }
  return "object";
}
inline const char* label(Type t) {
  switch (t) {
    case Type::Avatar: return "Avatar";
    case Type::Texture: return "Texture";
    case Type::Sound: return "Sound";
    case Type::Object: return "Object";
  }
  return "Object";
}
inline std::string lower(std::string s) {
  for (char& c : s) c = (char)std::tolower((unsigned char)c);
  return s;
}
inline std::string trim(const std::string& s) {
  std::size_t b = 0, e = s.size();
  while (b < e && std::isspace((unsigned char)s[b])) b++;
  while (e > b && std::isspace((unsigned char)s[e - 1])) e--;
  return s.substr(b, e - b);
}
inline std::optional<Type> parseType(const std::string& raw) {
  std::string k = lower(trim(raw));
  if (k == "object") return Type::Object;
  if (k == "avatar") return Type::Avatar;
  if (k == "texture") return Type::Texture;
  if (k == "sound") return Type::Sound;
  return std::nullopt;
}
inline std::string capUtf8(std::string s, std::size_t cap) {
  if (s.size() <= cap) return s;
  s.resize(cap);
  while (!s.empty() &&
         ((unsigned char)s.back() & 0xC0) == 0x80)
    s.pop_back();
  if (!s.empty() && ((unsigned char)s.back() & 0xC0) == 0xC0)
    s.pop_back();
  return s;
}
inline std::optional<std::string> normalizeUuid(
    const std::string& raw) {
  std::string s = lower(trim(raw));
  if (s.size() != 36) return std::nullopt;
  for (std::size_t i = 0; i < s.size(); i++) {
    if (i == 8 || i == 13 || i == 18 || i == 23) {
      if (s[i] != '-') return std::nullopt;
    } else if (!std::isxdigit((unsigned char)s[i])) {
      return std::nullopt;
    }
  }
  return s;
}
inline bool isValidTarget(const std::string& id,
                          const std::string& selfId = "") {
  auto n = normalizeUuid(id);
  if (!n || *n == kZeroUuid) return false;
  auto self = normalizeUuid(selfId);
  return !self || *n != *self;
}

struct Entry {
  std::string id;
  std::string name;
  Type type = Type::Object;
  std::string regionName;
  std::int64_t timestampMs = 0;
  bool operator==(const Entry& o) const {
    return id == o.id && name == o.name && type == o.type &&
           regionName == o.regionName &&
           timestampMs == o.timestampMs;
  }
};
inline std::optional<Entry> sanitize(const Entry& e,
                                     const std::string& selfId = "") {
  if (!isValidTarget(e.id, selfId)) return std::nullopt;
  Entry out = e;
  out.id = *normalizeUuid(e.id);
  out.name = capUtf8(trim(e.name), kMaxNameLength);
  out.regionName = capUtf8(trim(e.regionName), kMaxRegionLength);
  out.timestampMs = std::max<std::int64_t>(0, e.timestampMs);
  return out;
}

struct Snapshot {
  std::vector<Entry> temporaryEntries;
  std::vector<Entry> permanentEntries;
  std::set<std::string> temporaryIds, permanentIds, allIds;
  std::set<std::string> objectAndAvatarIds, textureIds, soundIds;
  bool isEmpty() const {
    return temporaryEntries.empty() && permanentEntries.empty();
  }
  bool contains(const std::string& id) const {
    auto n = normalizeUuid(id);
    return n && allIds.count(*n) > 0;
  }
  bool isTemporary(const std::string& id) const {
    auto n = normalizeUuid(id);
    return n && temporaryIds.count(*n) > 0;
  }
  bool isPermanent(const std::string& id) const {
    auto n = normalizeUuid(id);
    return n && permanentIds.count(*n) > 0;
  }
};

class Store {
 public:
  explicit Store(std::vector<Entry> initialPermanent = {},
                 const std::string& selfId = "") {
    for (auto& e : initialPermanent) {
      auto s = sanitize(e, selfId);
      if (s) upsert(permanent_, *s, true);
    }
  }
  std::int64_t version() const { return version_; }
  Snapshot snapshot() const {
    Snapshot snap;
    snap.temporaryEntries = sorted(temporary_);
    snap.permanentEntries = sorted(permanent_);
    for (auto& e : snap.temporaryEntries) fill(snap, e, true);
    for (auto& e : snap.permanentEntries) fill(snap, e, false);
    return snap;
  }
  bool addTemporary(const Entry& e, const std::string& selfId = "") {
    auto s = sanitize(e, selfId);
    if (!s || find(permanent_, s->id)) return false;
    if (!upsert(temporary_, *s, false)) return false;
    return true;
  }
  bool addPermanent(const Entry& e, const std::string& selfId = "") {
    auto s = sanitize(e, selfId);
    if (!s) return false;
    bool changed = erase(temporary_, s->id);
    bool up = upsert(permanent_, *s, false);
    if (!up && !changed) return false;
    if (changed && !up) bump();
    return true;
  }
  bool remove(const std::string& id) {
    auto n = normalizeUuid(id);
    if (!n) return false;
    bool changed = erase(temporary_, *n);
    changed = erase(permanent_, *n) || changed;
    if (changed) bump();
    return changed;
  }
  bool clearTemporary() {
    if (temporary_.empty()) return false;
    temporary_.clear(); bump(); return true;
  }
  bool clearAll() {
    if (temporary_.empty() && permanent_.empty()) return false;
    temporary_.clear(); permanent_.clear(); bump(); return true;
  }
  bool loadPermanent(std::vector<Entry> entries,
                     bool clearTemporaryFlag = false,
                     const std::string& selfId = "") {
    std::vector<Entry> next;
    for (auto& e : entries) {
      auto s = sanitize(e, selfId);
      if (s) upsert(next, *s, true);
    }
    std::vector<Entry> nextTemp = temporary_;
    if (clearTemporaryFlag) {
      nextTemp.clear();
    } else {
      for (auto& e : next) erase(nextTemp, e.id);
    }
    if (next == permanent_ && nextTemp == temporary_) return false;
    permanent_ = std::move(next);
    temporary_ = std::move(nextTemp);
    bump();
    return true;
  }
  bool isBlacklisted(const std::string& id) const {
    return snapshot().contains(id);
  }

 private:
  std::vector<Entry> temporary_, permanent_;
  std::int64_t version_ = 0;
  void bump() { version_++; }
  static std::vector<Entry> sorted(std::vector<Entry> v) {
    std::stable_sort(v.begin(), v.end(), [](const Entry& a,
                                            const Entry& b) {
      return a.timestampMs > b.timestampMs;
    });
    return v;
  }
  static void fill(Snapshot& snap, const Entry& e, bool temp) {
    (temp ? snap.temporaryIds : snap.permanentIds).insert(e.id);
    snap.allIds.insert(e.id);
    if (e.type == Type::Object || e.type == Type::Avatar)
      snap.objectAndAvatarIds.insert(e.id);
    if (e.type == Type::Texture) snap.textureIds.insert(e.id);
    if (e.type == Type::Sound) snap.soundIds.insert(e.id);
  }
  static const Entry* find(const std::vector<Entry>& v,
                           const std::string& id) {
    for (auto& e : v) if (e.id == id) return &e;
    return nullptr;
  }
  static bool erase(std::vector<Entry>& v, const std::string& id) {
    for (auto it = v.begin(); it != v.end(); ++it)
      if (it->id == id) { v.erase(it); return true; }
    return false;
  }
  bool upsert(std::vector<Entry>& v, const Entry& e, bool quiet) {
    for (auto& cur : v) {
      if (cur.id == e.id) {
        if (cur == e) return true;
        cur = e;
        if (!quiet) bump();
        return true;
      }
    }
    if (v.size() >= kMaxEntries) return false;
    v.push_back(e);
    if (!quiet) bump();
    return true;
  }
};

struct Node {
  std::int64_t localId = 0;
  std::string fullId;
  std::int64_t parentLocalId = 0;
  bool isAvatar = false;
};
inline bool isObjectDerendered(
    const Node& obj, const std::map<std::int64_t, Node>& scene,
    const std::set<std::string>& derenderedIds,
    const std::string& selfId = "") {
  if (derenderedIds.empty()) return false;
  auto self = normalizeUuid(selfId);
  auto hit = [&](const std::string& id) {
    auto n = normalizeUuid(id);
    return n && (!self || *n != *self) && derenderedIds.count(*n);
  };
  if (obj.isAvatar && self && normalizeUuid(obj.fullId) == self)
    return false;
  if (hit(obj.fullId)) return true;
  Node cur = obj;
  std::set<std::int64_t> seen{obj.localId};
  for (int depth = 0; depth < kMaxParentDepth; depth++) {
    if (cur.parentLocalId == 0) break;
    auto it = scene.find(cur.parentLocalId);
    if (it == scene.end()) break;
    if (!seen.insert(it->second.localId).second) break;
    if (hit(it->second.fullId)) return true;
    cur = it->second;
  }
  return false;
}

/* Codec */
inline std::string jsonEscape(const std::string& s) {
  std::string out;
  for (unsigned char c : s) {
    switch (c) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (c < 0x20) {
          char buf[8];
          std::snprintf(buf, sizeof buf, "\\u%04x", c);
          out += buf;
        } else out += (char)c;
    }
  }
  return out;
}
inline std::string encode(const std::vector<Entry>& entries) {
  std::vector<Entry> clean;
  std::set<std::string> seen;
  for (auto& e : entries) {
    auto s = sanitize(e);
    if (s && seen.insert(s->id).second) clean.push_back(*s);
    if (clean.size() >= kMaxEntries) break;
  }
  std::string out = "[";
  for (std::size_t i = 0; i < clean.size(); i++) {
    auto& e = clean[i];
    if (i) out += ",";
    out += "{\"id\":\"" + jsonEscape(e.id) + "\",\"name\":\"" +
           jsonEscape(e.name) + "\",\"type\":\"" + wireKey(e.type) +
           "\",\"regionName\":\"" + jsonEscape(e.regionName) +
           "\",\"timestampMs\":" + std::to_string(e.timestampMs) + "}";
  }
  return out + "]";
}
inline std::optional<std::string> jsonStringField(
    const std::string& obj, const std::string& key) {
  std::string needle = "\"" + key + "\"";
  std::size_t p = obj.find(needle);
  if (p == std::string::npos) return std::nullopt;
  p = obj.find(':', p + needle.size());
  if (p == std::string::npos) return std::nullopt;
  p++;
  while (p < obj.size() && std::isspace((unsigned char)obj[p])) p++;
  if (p >= obj.size() || obj[p] != '"') return std::nullopt;
  p++;
  std::string out;
  for (; p < obj.size(); p++) {
    char c = obj[p];
    if (c == '"') return out;
    if (c == '\\' && p + 1 < obj.size()) {
      char n = obj[++p];
      if (n == 'n') out += '\n';
      else if (n == 'r') out += '\r';
      else if (n == 't') out += '\t';
      else if (n == 'u' && p + 4 < obj.size()) {
        unsigned code = 0;
        bool ok = true;
        for (int i = 1; i <= 4; i++) {
          char h = obj[p + i];
          code <<= 4;
          if (h >= '0' && h <= '9') code += h - '0';
          else if (h >= 'a' && h <= 'f') code += h - 'a' + 10;
          else if (h >= 'A' && h <= 'F') code += h - 'A' + 10;
          else ok = false;
        }
        p += 4;
        if (ok && code < 0x80) out += (char)code;
        else if (ok && code < 0x800) {
          out += (char)(0xC0 | (code >> 6));
          out += (char)(0x80 | (code & 0x3F));
        } else if (ok) {
          out += (char)(0xE0 | (code >> 12));
          out += (char)(0x80 | ((code >> 6) & 0x3F));
          out += (char)(0x80 | (code & 0x3F));
        }
      } else out += n;
    } else out += c;
  }
  return std::nullopt;
}
inline std::int64_t jsonIntField(const std::string& obj,
                                 const std::string& key) {
  std::string needle = "\"" + key + "\"";
  std::size_t p = obj.find(needle);
  if (p == std::string::npos) return 0;
  p = obj.find(':', p + needle.size());
  if (p == std::string::npos) return 0;
  p++;
  while (p < obj.size() && std::isspace((unsigned char)obj[p])) p++;
  bool neg = false;
  if (p < obj.size() && obj[p] == '-') { neg = true; p++; }
  std::int64_t v = 0; bool any = false;
  for (; p < obj.size() && std::isdigit((unsigned char)obj[p]); p++) {
    any = true;
    if (v < (std::int64_t)4e18) v = v * 10 + (obj[p] - '0');
  }
  return any ? (neg ? -v : v) : 0;
}
inline std::vector<Entry> decode(const std::string& raw) {
  std::vector<Entry> out;
  std::string s = trim(raw);
  if (s.empty() || s.size() > kMaxPayloadBytes || s.front() != '[')
    return out;
  std::set<std::string> seen;
  std::size_t i = 0;
  while (i < s.size() && out.size() < kMaxEntries) {
    std::size_t b = s.find('{', i);
    if (b == std::string::npos) break;
    int depth = 0; bool inStr = false, esc = false;
    std::size_t e = b;
    for (; e < s.size(); e++) {
      char c = s[e];
      if (esc) { esc = false; continue; }
      if (c == '\\' && inStr) { esc = true; continue; }
      if (c == '"') inStr = !inStr;
      if (!inStr && c == '{') depth++;
      if (!inStr && c == '}' && --depth == 0) break;
    }
    if (e >= s.size()) break;
    std::string obj = s.substr(b, e - b + 1);
    i = e + 1;
    auto id = jsonStringField(obj, "id");
    if (!id) continue;
    Entry entry;
    entry.id = *id;
    entry.name = jsonStringField(obj, "name").value_or("");
    entry.regionName =
        jsonStringField(obj, "regionName").value_or("");
    entry.timestampMs = jsonIntField(obj, "timestampMs");
    auto typeRaw = jsonStringField(obj, "type");
    if (typeRaw) {
      auto t = parseType(*typeRaw);
      if (!t) continue;
      entry.type = *t;
    }
    auto clean = sanitize(entry);
    if (clean && seen.insert(clean->id).second)
      out.push_back(*clean);
  }
  return out;
}

/* Persistence key + lifecycle + manager */
inline std::string persistenceKey(const std::string& accountGrid) {
  std::uint32_t hash = 2166136261u;
  for (unsigned char c : accountGrid) {
    hash ^= c; hash *= 16777619u;
  }
  std::string safe;
  for (char c : accountGrid) {
    safe += (std::isalnum((unsigned char)c) || c == '.' ||
             c == '_' || c == '-')
                ? c : '_';
  }
  safe = capUtf8(trim(safe), 96);
  if (safe.empty()) safe = "default";
  char buf[16];
  std::snprintf(buf, sizeof buf, "_%08x", hash);
  return std::string(kKeyPrefix) + safe + buf;
}
enum class Lifecycle { Connected, Disconnected, Logout,
                       RegionChanged, SameRegion };
struct LifecyclePlan { bool loadPermanent; bool clearTemporary; };
inline LifecyclePlan lifecyclePlan(Lifecycle e) {
  switch (e) {
    case Lifecycle::Connected: return {true, true};
    case Lifecycle::Disconnected:
    case Lifecycle::Logout:
    case Lifecycle::RegionChanged: return {false, true};
    case Lifecycle::SameRegion: return {false, false};
  }
  return {false, false};
}
struct Row { Entry entry; bool permanent; };
inline std::vector<Row> filterRows(const Snapshot& snap,
                                   Scope scope,
                                   std::optional<Type> type,
                                   const std::string& query) {
  std::vector<Row> rows;
  for (auto& e : snap.temporaryEntries) rows.push_back({e, false});
  for (auto& e : snap.permanentEntries) rows.push_back({e, true});
  std::string q = lower(trim(query));
  std::vector<Row> out;
  for (auto& r : rows) {
    if (scope == Scope::Temporary && r.permanent) continue;
    if (scope == Scope::Permanent && !r.permanent) continue;
    if (type && r.entry.type != *type) continue;
    if (!q.empty() &&
        lower(r.entry.name).find(q) == std::string::npos &&
        lower(r.entry.id).find(q) == std::string::npos &&
        lower(r.entry.regionName).find(q) == std::string::npos &&
        lower(label(r.entry.type)).find(q) == std::string::npos)
      continue;
    out.push_back(r);
  }
  return out;
}
inline std::optional<std::string> resolveDerenderTarget(
    const std::string& attachRootId, const std::string& linkRootId,
    const std::string& objectId, const std::string& selfId) {
  for (const std::string& cand :
       {attachRootId, linkRootId, objectId}) {
    if (isValidTarget(cand, selfId))
      return normalizeUuid(cand);
  }
  return std::nullopt;
}
inline bool preparedCacheMatches(std::int64_t preparedVersion,
                                 std::int64_t currentVersion) {
  return preparedVersion == currentVersion;
}
inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f,
                   bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::assetblacklist
