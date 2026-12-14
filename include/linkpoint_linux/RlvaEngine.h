/* RlvaEngine.h — mirror cycle 456 (Dec 11, 2026).
 * Android PR #114 RLVa (merge ed89d920, feature
 * ec4793eb, HEAD form 5cec0993) mirrored to Linux:
 * #RLV shared folders, UI/session gates, camera
 * distance clamp, @setsphere vision sphere.
 * Qt-free exact logic; no Qt/session/inventory/
 * renderer surface exists in src/ yet, so this is
 * CONTRACT ONLY — Qt wiring pending, not claimed.
 * Desktop translation: mouse+keyboard shell must
 * gate its inventory/map/radar/phototools dialogs,
 * offer banner, touch (mouse pick) and camera zoom
 * through these predicates, keeping emergency
 * clear/disable reachable (docs/C456). */
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::rlva {

inline std::string lower(std::string s) {
  for (char& c : s) c = (char)std::tolower((unsigned char)c);
  return s; }
inline std::string trim(const std::string& s) {
  size_t a = 0, b = s.size();
  while (a < b && std::isspace((unsigned char)s[a])) a++;
  while (b > a && std::isspace((unsigned char)s[b - 1])) b--;
  return s.substr(a, b - a); }
inline std::vector<std::string> split(
    const std::string& s, const std::string& sep) {
  std::vector<std::string> out; size_t pos = 0;
  if (sep.empty()) { out.push_back(s); return out; }
  while (true) { size_t n = s.find(sep, pos);
    if (n == std::string::npos) {
      out.push_back(s.substr(pos)); break; }
    out.push_back(s.substr(pos, n - pos));
    pos = n + sep.size(); }
  return out; }
inline bool parseFloat(const std::string& s, float* out) {
  if (s.empty()) return false;
  try { size_t used = 0; float v = std::stof(s, &used);
    if (used != s.size()) return false;
    *out = v; return true;
  } catch (...) { return false; } }
inline bool parseInt(const std::string& s, int* out) {
  if (s.empty()) return false;
  try { size_t used = 0; int v = std::stoi(s, &used);
    if (used != s.size()) return false;
    *out = v; return true;
  } catch (...) { return false; } }
inline float clampf(float v, float lo, float hi) {
  return std::max(lo, std::min(v, hi)); }

/* AttachmentPoints.isHud: points 31..38. */
inline bool isHudPoint(int point) {
  return point >= 31 && point <= 38; }
/* Shared-attach attachmentPt: replace 0, over 0x80. */
inline int sharedAttachPoint(bool replaceExisting) {
  return replaceExisting ? 0 : 0x80; }
/* Session touch gate: HUD/self-attached exempt;
 * else blocked iff dist > limit + 1e-3. */
inline bool touchAllowed(bool hasLimit, float limit,
    float distance, bool hudOrSelfAttached) {
  if (!hasLimit || hudOrSelfAttached) return true;
  return !(distance > limit + 1e-3f); }

/* RlvaVisionSphereState (@setsphere). */
struct VisionSphereState {
  bool active = false;
  float distMinMeters = 0.f;    /* DEFAULT_DIST_MIN */
  float distMaxMeters = 10.f;   /* DEFAULT_DIST_MAX */
  float valueMin = 0.f, valueMax = 1.f;
  float tintRed = 0.f, tintGreen = 0.f, tintBlue = 0.f;
  int mode = 0;
  float computeOverlayAlpha(float cameraDistance) const {
    if (!active) return 0.f;
    float dMin = std::max(distMinMeters, 0.f);
    float dMax = std::max(distMaxMeters, dMin + 0.01f);
    float t = clampf((cameraDistance - dMin) /
                      (dMax - dMin), 0.f, 1.f);
    float vMin = clampf(valueMin, 0.f, 1.f);
    float vMax = clampf(valueMax, 0.f, 1.f);
    return clampf(vMin + (vMax - vMin) * t, 0.f, 0.94f); }
};

/* CameraRig distance limits (MIN 1.2, MAX 64). */
struct CameraLimits {
  static constexpr float kMinDistance = 1.2f;
  static constexpr float kMaxDistance = 64.f;
  bool hasMin = false, hasMax = false;
  float minLimit = 0.f, maxLimit = 0.f;
  float effectiveMax() const {
    return hasMax ? clampf(maxLimit, 0.f, kMaxDistance)
                  : kMaxDistance; }
  float effectiveMin() const {
    float hi = effectiveMax();
    float lo = hasMin ? clampf(minLimit, 0.f, kMaxDistance)
                      : kMinDistance;
    return std::min(lo, hi); }
  float clampDistance(float d) const {
    return clampf(d, effectiveMin(), effectiveMax()); }
  /* zoom(): mode 0 orbit, 1 mouselook. Returns
   * {newDistance, newMode}. */
  std::pair<float,int> zoom(float distance, int mode,
                            float delta) const {
    float lo = effectiveMin(), hi = effectiveMax();
    if (mode == 1) {
      if (delta > 0.2f && hi > 0.05f)
        return {clampf(2.5f, lo, hi), 0};
      return {distance, 1}; }
    float d = clampf(distance + delta, lo, hi);
    bool allowMouselook = !hasMin || minLimit <= kMinDistance;
    if (allowMouselook && d <= kMinDistance + 0.05f &&
        delta < 0.f)
      return {d, 1};
    return {d, mode}; }
};

/* Inventory model (ids as strings; UUID text). */
struct Folder { std::string id, parentId, name; };
struct Item { std::string id, folderId, name;
  int effectiveAssetType = 0; std::string linkTargetId; };
struct Inventory {
  std::string rootId; bool hasRoot = false;
  std::vector<Folder> folders;
  std::map<std::string, std::vector<Item>> items;
  std::vector<Folder> children(const std::string& id) const {
    std::vector<Folder> out;
    for (auto& f : folders) if (f.parentId == id) out.push_back(f);
    std::sort(out.begin(), out.end(),
      [](const Folder& a, const Folder& b){
        return lower(a.name) < lower(b.name); });
    return out; }
};

enum class EffectKind { ReplyOnChannel, ForceSit,
  ForceUnsit, ForceTeleport, ForceYaw, QuerySharedFolder,
  FindSharedFolder, AttachSharedFolder,
  DetachSharedFolder };
struct Effect {
  EffectKind kind = EffectKind::ReplyOnChannel;
  int channel = 0;
  std::string message;      /* reply / target / subPath */
  bool includeWornState = false;
  bool recursive = false, replaceExisting = false;
  float x = 0, y = 0, z = 0; };
struct Restriction { std::string objectId, objectName,
  behaviour, option; };

class Engine {
 public:
  bool enabled = false;
  explicit Engine(bool en = false) : enabled(en) {}

  bool isRlvaCommand(const std::string& m) const {
    return m.size() >= 2 && m[0] == '@'; }

  std::vector<Effect> processCommand(
      const std::string& objectId,
      const std::string& objectName,
      const std::string& raw) {
    std::vector<Effect> effects;
    if (!enabled || !isRlvaCommand(raw)) return effects;
    if (!trim(objectName).empty()) names_[objectId] = objectName;
    for (auto& rawToken : split(raw.substr(1), ",")) {
      std::string token = trim(rawToken);
      if (token.empty()) continue;
      size_t eq = token.find('=');
      std::string lhs = eq == std::string::npos
          ? token : trim(token.substr(0, eq));
      std::string param = eq == std::string::npos
          ? "" : trim(token.substr(eq + 1));
      size_t colon = lhs.find(':');
      std::string behaviour = lower(colon == std::string::npos
          ? lhs : lhs.substr(0, colon));
      std::string option = colon == std::string::npos
          ? "" : trim(lhs.substr(colon + 1));
      bool force = lower(param) == "force";
      int ch = 0; bool chOk = parseInt(param, &ch) && ch > 0;
      if (behaviour == "clear") {
        if (option.empty()) {
          byObject_.erase(objectId); sphere_.erase(objectId);
        } else {
          auto it = byObject_.find(objectId);
          if (it != byObject_.end()) {
            for (auto i = it->second.begin();
                 i != it->second.end();)
              if (lower(*i).find(lower(option)) !=
                  std::string::npos) i = it->second.erase(i);
              else ++i;
            if (it->second.empty()) byObject_.erase(it); }
          std::string lo = lower(option);
          if (lo.find("setsphere") != std::string::npos ||
              lo.find("sphere") != std::string::npos)
            sphere_.erase(objectId); }
      } else if (behaviour == "version" && chOk) {
        { Effect e; e.kind = EffectKind::ReplyOnChannel; e.channel = ch;
          e.message = "RestrainedLove viewer v2.9.28 (Linkpoint RLVa 2.4.2)"; effects.push_back(e); }
      } else if (behaviour == "versionnew" && chOk) {
        { Effect e; e.kind = EffectKind::ReplyOnChannel; e.channel = ch;
          e.message = "RestrainedLove viewer v2.9.28 (Linkpoint RLVa 2.4.2.0)"; effects.push_back(e); }
      } else if (behaviour == "versionnum" && chOk) {
        { Effect e; e.kind = EffectKind::ReplyOnChannel; e.channel = ch;
          e.message = "2092800"; effects.push_back(e); }
      } else if ((behaviour == "getstatus" ||
                  behaviour == "getstatusall") && chOk) {
        std::string filter = lower(option);
        std::set<std::string> all;
        if (behaviour == "getstatus") {
          auto it = byObject_.find(objectId);
          if (it != byObject_.end())
            all.insert(it->second.begin(), it->second.end());
        } else for (auto& kv : byObject_)
          all.insert(kv.second.begin(), kv.second.end());
        std::vector<std::string> list;
        for (auto& k : all)
          if (filter.empty() ||
              k.find(filter) != std::string::npos)
            list.push_back(k);
        std::string msg = "/";
        for (size_t i = 0; i < list.size(); i++) {
          if (i) msg += "/";
          msg += list[i]; }
        { Effect e; e.channel = ch; e.message = msg;
          effects.push_back(e); }
      } else if (behaviour == "sit") {
        if (force && !option.empty())
          { Effect e; e.kind = EffectKind::ForceSit;
            e.message = option; effects.push_back(e); }
        else applyRestriction(objectId, behaviour, option, param);
      } else if (behaviour == "unsit") {
        if (force) { Effect e; e.kind = EffectKind::ForceUnsit;
            effects.push_back(e); }
        else applyRestriction(objectId, behaviour, option, param);
      } else if (behaviour == "tpto") {
        if (force && !option.empty()) {
          std::vector<float> parts;
          for (auto& p : split(option, "/")) {
            float v; if (parseFloat(p, &v)) parts.push_back(v); }
          if (parts.size() >= 3) {
            Effect e; e.kind = EffectKind::ForceTeleport;
            e.x = parts[0]; e.y = parts[1]; e.z = parts[2];
            effects.push_back(e); } }
      } else if (behaviour == "setrot") {
        float rad;
        if (force && !option.empty() &&
            parseFloat(option, &rad)) {
          Effect e; e.kind = EffectKind::ForceYaw; e.x = rad;
          effects.push_back(e); }
      } else if (behaviour == "getinv" && chOk) {
        Effect e; e.kind = EffectKind::QuerySharedFolder;
        e.channel = ch; e.message = option;
        effects.push_back(e);
      } else if (behaviour == "getinvworn" && chOk) {
        Effect e; e.kind = EffectKind::QuerySharedFolder;
        e.channel = ch; e.message = option;
        e.includeWornState = true; effects.push_back(e);
      } else if (behaviour == "findfolder" && chOk) {
        { Effect e; e.kind = EffectKind::FindSharedFolder;
          e.channel = ch; e.message = option;
          effects.push_back(e); }
      } else if (behaviour == "attach" ||
                 behaviour == "attachover" ||
                 behaviour == "attachall" ||
                 behaviour == "attachallover") {
        if (force) {
          Effect e; e.kind = EffectKind::AttachSharedFolder;
          e.message = option;
          e.recursive = behaviour == "attachall" ||
                        behaviour == "attachallover";
          e.replaceExisting = behaviour == "attach" ||
                              behaviour == "attachall";
          effects.push_back(e);
        } else applyRestriction(objectId, "attach",
                                option, param);
      } else if (behaviour == "detach" ||
                 behaviour == "detachall") {
        if (force) {
          Effect e; e.kind = EffectKind::DetachSharedFolder;
          e.message = option;
          e.recursive = behaviour == "detachall";
          effects.push_back(e);
        } else applyRestriction(objectId, "detach",
                                option, param);
      } else if (behaviour == "setsphere") {
        handleSetSphere(objectId, option, param);
      } else if (behaviour.rfind("setsphere_", 0) == 0) {
        handleSetSphereParam(objectId, behaviour, option, param);
      } else {
        applyRestriction(objectId, behaviour, option, param);
      } }
    return effects; }

  void releaseObject(const std::string& id) {
    byObject_.erase(id); names_.erase(id); sphere_.erase(id); }
  void clearAll() {
    byObject_.clear(); names_.clear(); sphere_.clear(); }

  static std::string normalizeOption(std::string o) {
    o = trim(o);
    size_t a = o.find_first_not_of('/');
    size_t b = o.find_last_not_of('/');
    if (a == std::string::npos) return "";
    return lower(o.substr(a, b - a + 1)); }

  bool isRestricted(const std::string& behaviour,
                    const std::string& option = "") const {
    if (!enabled) return false;
    std::string b = lower(behaviour);
    std::string n = normalizeOption(option);
    std::string exact = n.empty() ? b : b + ":" + n;
    for (auto& kv : byObject_)
      if (kv.second.count(b) || kv.second.count(exact))
        return true;
    return false; }
  bool hasException(const std::string& behaviour,
                    const std::string& option) const {
    if (!enabled) return false;
    std::string n = normalizeOption(option);
    if (n.empty()) return false;
    std::string exact = lower(behaviour) + ":" + n;
    for (auto& kv : byObject_)
      if (kv.second.count(exact)) return true;
    return false; }

  bool canSit() const { return !isRestricted("sit"); }
  /* c591 (Android PR #796): run + ground-sit gates. */
  bool canSitGround() const {
    return !isRestricted("sitground"); }
  bool canAlwaysRun() const {
    return !isRestricted("alwaysrun"); }
  bool canTempRun() const {
    return !isRestricted("temprun"); }
  bool canUnsit() const { return !isRestricted("unsit"); }
  bool canTeleportLandmark() const {
    return !isRestricted("tplm"); }
  bool canTeleportLocation() const {
    return !isRestricted("tploc"); }
  bool canAcceptTeleportLure(
      const std::string& senderId = "") const {
    return !isRestricted("tplure") ||
      (!senderId.empty() &&
       hasException("tplure", senderId)); }
  bool canSendChat(int channel = 0) const {
    return channel == 0 ? !isRestricted("sendchat") : true; }
  bool canReceiveChat() const {
    return !isRestricted("recvchat"); }
  bool canSendIm(const std::string& t = "") const {
    return !isRestricted("sendim") ||
      (!t.empty() && hasException("sendim", t)); }
  bool canReceiveIm(const std::string& s = "") const {
    return !isRestricted("recvim") ||
      (!s.empty() && hasException("recvim", s)); }
  bool canFly() const { return !isRestricted("fly"); }
  bool canOpenInventory() const {
    return !isRestricted("showinv"); }
  bool canOpenWorldMap() const {
    return !isRestricted("showworldmap"); }
  bool canShowMinimap() const {
    return !isRestricted("showminimap"); }
  bool canShowNames() const {
    return !isRestricted("shownames") &&
           !isRestricted("shownametags"); }
  bool canShowLocation() const {
    return !isRestricted("showloc"); }
  bool canSetEnvironment() const {
    return !isRestricted("setenv"); }
  bool canDetach(const std::string& pt = "") const {
    return !isRestricted("detach") &&
      (pt.empty() || !isRestricted("detach", pt)); }
  bool canAddOutfit(const std::string& layer = "") const {
    return !isRestricted("addoutfit") &&
      (layer.empty() || !isRestricted("addoutfit", layer)); }
  bool canRemoveOutfit(const std::string& layer = "") const {
    return !isRestricted("remoutfit") &&
      (layer.empty() || !isRestricted("remoutfit", layer)); }
  bool canModifyOutfit() const {
    return canAddOutfit() && canRemoveOutfit(); }
  /* teleportHome gate: tploc AND tplm. */
  bool canTeleportHome() const {
    return canTeleportLocation() && canTeleportLandmark(); }

  bool canAttachSharedFolder(const std::string& path) const {
    if (!enabled) return true;
    if (isRestricted("sharedwear")) return false;
    for (auto& p : prefixes(path))
      if (isRestrictedExact("attach", p) ||
          isRestrictedExact("sharedwear", p)) return false;
    return true; }
  bool canDetachSharedFolder(const std::string& path) const {
    if (!enabled) return true;
    if (isRestricted("sharedunwear")) return false;
    for (auto& p : prefixes(path))
      if (isRestrictedExact("detach", p) ||
          isRestrictedExact("sharedunwear", p)) return false;
    return true; }
  bool isFolderLocked(const std::string& path) const {
    return !canAttachSharedFolder(path) ||
           !canDetachSharedFolder(path); }

  bool maxCameraDistance(float* out) const {
    return camLimit(true, out); }
  bool minCameraDistance(float* out) const {
    return camLimit(false, out); }
  CameraLimits cameraLimits() const {
    CameraLimits c; float v;
    if (minCameraDistance(&v)) { c.hasMin = true; c.minLimit = v; }
    if (maxCameraDistance(&v)) { c.hasMax = true; c.maxLimit = v; }
    return c; }
  bool maxTouchDistance(float* out) const {
    if (!enabled) return false;
    bool has = false; float limit = 0;
    for (auto& kv : byObject_) for (auto& k : kv.second) {
      if (k == "fartouch") {
        limit = has ? std::min(limit, 1.5f) : 1.5f; has = true;
      } else if (k.rfind("fartouch:", 0) == 0) {
        float d;
        if (parseFloat(k.substr(9), &d) && d >= 0.f) {
          limit = has ? std::min(limit, d) : d; has = true; } } }
    if (has) *out = limit;
    return has; }
  /* c591 @sittp / @sittp:<dist>: bare = 1.5 m, minimum
   * finite non-negative value wins; negative, NaN, Inf
   * and unparsable options are ignored (Android #796
   * accepted Inf -- defect not copied). Disabled or
   * unrestricted returns false, *out untouched. */
  bool maxSitDistance(float* out) const {
    if (!enabled || !out) return false;
    bool has = false; float limit = 0;
    for (auto& kv : byObject_) for (auto& k : kv.second) {
      if (k == "sittp") {
        limit = has ? std::min(limit, 1.5f) : 1.5f; has = true;
      } else if (k.rfind("sittp:", 0) == 0) {
        float d;
        if (parseFloat(k.substr(6), &d) && d >= 0.f &&
            std::isfinite(d)) {
          limit = has ? std::min(limit, d) : d; has = true; } } }
    if (has) *out = limit;
    return has; }

  VisionSphereState visionSphereState() const {
    if (!enabled || !isRestricted("setsphere"))
      return VisionSphereState{};
    std::vector<VisionSphereState> cfgs;
    for (auto& kv : byObject_)
      if (kv.second.count("setsphere")) {
        auto it = sphere_.find(kv.first);
        cfgs.push_back(it != sphere_.end() ? it->second
          : VisionSphereState{true}); }
    if (cfgs.empty()) return VisionSphereState{true};
    VisionSphereState r = cfgs[0]; r.active = true;
    for (size_t i = 1; i < cfgs.size(); i++) {
      r.distMinMeters = std::min(r.distMinMeters,
                                 cfgs[i].distMinMeters);
      r.distMaxMeters = std::min(r.distMaxMeters,
                                 cfgs[i].distMaxMeters);
      r.valueMin = std::max(r.valueMin, cfgs[i].valueMin);
      r.valueMax = std::max(r.valueMax, cfgs[i].valueMax);
      r.tintRed = cfgs[i].tintRed;
      r.tintGreen = cfgs[i].tintGreen;
      r.tintBlue = cfgs[i].tintBlue;
      r.mode = cfgs[i].mode; }
    r.distMaxMeters = std::max(r.distMaxMeters,
                               r.distMinMeters);
    return r; }

  /* ---- #RLV shared folders ---- */
  const Folder* findSharedRoot(const Inventory& inv) const {
    if (!inv.hasRoot) return nullptr;
    for (auto& f : inv.folders)
      if (f.parentId == inv.rootId &&
          lower(f.name) == "#rlv") return &f;
    return nullptr; }
  const Folder* resolveSharedFolder(
      const Inventory& inv, const std::string& sub) const {
    const Folder* cur = findSharedRoot(inv);
    if (!cur) return nullptr;
    for (auto& seg0 : split(sub, "/")) {
      std::string seg = trim(seg0);
      if (seg.empty()) continue;
      if (seg[0] == '.') return nullptr;
      const Folder* next = nullptr;
      for (auto& f : inv.folders)
        if (f.parentId == cur->id &&
            (f.name.empty() || f.name[0] != '.') &&
            lower(f.name) == lower(seg)) { next = &f; break; }
      if (!next) return nullptr;
      cur = next; }
    return cur; }
  std::vector<Folder> visibleSubfolders(
      const Inventory& inv, const std::string& id) const {
    std::vector<Folder> out;
    for (auto& f : inv.children(id))
      if (!trim(f.name).empty() && f.name[0] != '.')
        out.push_back(f);
    return out; }
  std::string querySharedFolderReply(
      const Inventory& inv, const std::string& sub,
      bool worn, const std::set<std::string>& wornIds) const {
    const Folder* target = resolveSharedFolder(inv, sub);
    if (!target) return "";
    auto children = visibleSubfolders(inv, target->id);
    std::string out;
    if (!worn) {
      for (size_t i = 0; i < children.size(); i++) {
        if (i) out += ",";
        out += children[i].name; }
      return out; }
    out = "|" + wornMask(inv, target->id, wornIds);
    for (auto& c : children)
      out += "," + c.name + "|" +
             wornMask(inv, c.id, wornIds);
    return out; }
  std::string wornMask(const Inventory& inv,
      const std::string& folderId,
      const std::set<std::string>& wornIds) const {
    int d = wornDigit(wearableItems(inv, folderId), wornIds);
    int e = wornDigit(descendantItems(inv, folderId), wornIds);
    return std::string(1, char('0' + d)) +
           std::string(1, char('0' + e)); }
  static int wornDigit(const std::vector<Item>& items,
      const std::set<std::string>& wornIds) {
    if (items.empty()) return 0;
    int worn = 0;
    for (auto& it : items)
      if (wornIds.count(it.id) ||
          (!it.linkTargetId.empty() &&
           wornIds.count(it.linkTargetId))) worn++;
    return worn == 0 ? 1
         : worn == (int)items.size() ? 3 : 2; }
  std::string findSharedFolderPath(
      const Inventory& inv, const std::string& criteria) const {
    const Folder* root = findSharedRoot(inv);
    if (!root) return "";
    std::vector<std::string> keywords;
    for (auto& k : split(criteria, "&&")) {
      std::string t = lower(trim(k));
      if (!t.empty()) keywords.push_back(t); }
    if (keywords.empty()) return "";
    std::vector<std::pair<Folder,std::string>> queue;
    for (auto& c : visibleSubfolders(inv, root->id))
      queue.push_back({c, c.name});
    std::set<std::string> visited;
    for (size_t qi = 0; qi < queue.size(); qi++) {
      auto [folder, rel] = queue[qi];
      if (!visited.insert(folder.id).second) continue;
      std::string lp = lower(rel); bool all = true;
      for (auto& k : keywords)
        if (lp.find(k) == std::string::npos) all = false;
      if (all) return rel;
      for (auto& c : visibleSubfolders(inv, folder.id))
        queue.push_back({c, rel + "/" + c.name}); }
    return ""; }
  std::vector<std::pair<std::string,Item>>
  collectSharedFolderItems(const Inventory& inv,
      const std::string& sub, bool recursive) const {
    std::vector<std::pair<std::string,Item>> out;
    const Folder* target = resolveSharedFolder(inv, sub);
    if (!target) return out;
    std::vector<std::pair<Folder,std::string>> queue;
    queue.push_back({*target, normalizeOption(sub)});
    std::set<std::string> visited;
    for (size_t qi = 0; qi < queue.size(); qi++) {
      auto [folder, rel] = queue[qi];
      if (!visited.insert(folder.id).second) continue;
      for (auto& it : wearableItems(inv, folder.id))
        out.push_back({rel, it});
      if (recursive)
        for (auto& c : visibleSubfolders(inv, folder.id))
          queue.push_back({c, rel.empty()
            ? lower(c.name) : rel + "/" + lower(c.name)}); }
    return out; }
  static std::string formatSharedFolderReply(
      std::vector<std::string> names, bool worn) {
    std::vector<std::string> clean;
    for (auto& n : names) {
      std::string t = trim(n);
      if (!t.empty() && t[0] != '.') clean.push_back(t); }
    std::sort(clean.begin(), clean.end());
    std::string out = worn ? "|00" : "";
    for (size_t i = 0; i < clean.size(); i++) {
      if (!out.empty()) out += ",";
      out += clean[i] + (worn ? "|00" : ""); }
    return out; }
  std::vector<Restriction> activeRestrictions() const {
    std::vector<Restriction> out;
    if (!enabled) return out;
    for (auto& kv : byObject_) {
      auto ni = names_.find(kv.first);
      std::string name = ni != names_.end() ? ni->second
                                           : kv.first.substr(0, 8);
      for (auto& k : kv.second) {
        size_t c = k.find(':');
        out.push_back({kv.first, name,
          c == std::string::npos ? k : k.substr(0, c),
          c == std::string::npos ? "" : k.substr(c + 1)}); } }
    return out; }
  int activeCount() const {
    if (!enabled) return 0;
    int n = 0;
    for (auto& kv : byObject_) n += (int)kv.second.size();
    return n; }

 private:
  std::map<std::string, std::set<std::string>> byObject_;
  std::map<std::string, std::string> names_;
  std::map<std::string, VisionSphereState> sphere_;

  void applyRestriction(const std::string& id,
      const std::string& behaviour, const std::string& option,
      const std::string& param) {
    std::string n = normalizeOption(option);
    std::string key = n.empty() ? behaviour
                                : behaviour + ":" + n;
    std::string p = lower(param);
    if (p == "n" || p == "add") byObject_[id].insert(key);
    else if (p == "y" || p == "rem") {
      auto it = byObject_.find(id);
      if (it != byObject_.end()) {
        it->second.erase(key);
        if (it->second.empty()) byObject_.erase(it); } } }
  void handleSetSphere(const std::string& id,
      const std::string& option, const std::string& param) {
    std::string p = lower(param);
    if (p == "n" || p == "add") {
      applyRestriction(id, "setsphere", "", "n");
      VisionSphereState cur = sphere_.count(id)
          ? sphere_[id] : VisionSphereState{true};
      cur.active = true;
      if (!option.empty()) {
        std::vector<float> parts;
        for (auto& s : split(option, "/")) {
          float v; if (parseFloat(s, &v)) parts.push_back(v); }
        if (parts.size() >= 2) {
          cur.distMinMeters = std::max(parts[0], 0.f);
          cur.distMaxMeters = std::max(parts[1],
                                       cur.distMinMeters);
        } else if (parts.size() == 1) {
          cur.distMaxMeters = std::max(parts[0], 0.1f); } }
      sphere_[id] = cur;
    } else if (p == "y" || p == "rem") {
      auto it = byObject_.find(id);
      if (it != byObject_.end()) {
        for (auto i = it->second.begin();
             i != it->second.end();)
          if (*i == "setsphere" ||
              i->rfind("setsphere:", 0) == 0)
            i = it->second.erase(i); else ++i;
        if (it->second.empty()) byObject_.erase(it); }
      sphere_.erase(id); } }
  void handleSetSphereParam(const std::string& id,
      const std::string& behaviour, const std::string& option,
      const std::string& param) {
    std::string p = lower(param);
    if (p != "force" && p != "n" && p != "add") return;
    VisionSphereState cur = sphere_.count(id)
        ? sphere_[id] : VisionSphereState{true};
    float v; int iv;
    if (behaviour == "setsphere_distmin" &&
        parseFloat(option, &v))
      cur.distMinMeters = std::max(v, 0.f);
    else if (behaviour == "setsphere_distmax" &&
             parseFloat(option, &v))
      cur.distMaxMeters = std::max(v, 0.f);
    else if (behaviour == "setsphere_valuemin" &&
             parseFloat(option, &v))
      cur.valueMin = clampf(v, 0.f, 1.f);
    else if (behaviour == "setsphere_valuemax" &&
             parseFloat(option, &v))
      cur.valueMax = clampf(v, 0.f, 1.f);
    else if (behaviour == "setsphere_mode" &&
             parseInt(option, &iv))
      cur.mode = std::max(0, std::min(iv, 2));
    else if (behaviour == "setsphere_tint") {
      std::vector<float> rgb;
      for (auto& s : split(option, "/")) {
        float f; if (parseFloat(s, &f)) rgb.push_back(f); }
      if (rgb.size() >= 3) {
        cur.tintRed = clampf(rgb[0], 0.f, 1.f);
        cur.tintGreen = clampf(rgb[1], 0.f, 1.f);
        cur.tintBlue = clampf(rgb[2], 0.f, 1.f); } }
    sphere_[id] = cur; }
  bool isRestrictedExact(const std::string& b,
                         const std::string& o) const {
    std::string n = normalizeOption(o);
    if (n.empty()) return false;
    std::string exact = lower(b) + ":" + n;
    for (auto& kv : byObject_)
      if (kv.second.count(exact)) return true;
    return false; }
  static std::vector<std::string> prefixes(
      const std::string& path) {
    std::vector<std::string> out; std::string acc;
    for (auto& seg : split(normalizeOption(path), "/")) {
      if (seg.empty()) continue;
      acc = acc.empty() ? seg : acc + "/" + seg;
      out.push_back(acc); }
    return out; }
  bool camLimit(bool isMax, float* out) const {
    if (!enabled) return false;
    bool has = false; float limit = 0;
    const char* a = isMax ? "camdistmax:" : "camdistmin:";
    const char* b = isMax ? "camzoommax:" : "camzoommin:";
    for (auto& kv : byObject_) for (auto& k : kv.second)
      if (k.rfind(a, 0) == 0 || k.rfind(b, 0) == 0) {
        float d;
        if (parseFloat(k.substr(k.find(':') + 1), &d) &&
            d >= 0.f) {
          limit = !has ? d
            : isMax ? std::min(limit, d)
                    : std::max(limit, d);
          has = true; } }
    if (has) *out = limit;
    return has; }
  std::vector<Item> wearableItems(const Inventory& inv,
      const std::string& folderId) const {
    std::vector<Item> out;
    auto it = inv.items.find(folderId);
    if (it == inv.items.end()) return out;
    for (auto& item : it->second) {
      int e = item.effectiveAssetType;
      if (e == 5 || e == 13 || e == 6 || e == 49)
        out.push_back(item); }
    return out; }
  std::vector<Item> descendantItems(const Inventory& inv,
      const std::string& folderId) const {
    std::vector<Item> out;
    std::vector<Folder> queue =
        visibleSubfolders(inv, folderId);
    std::set<std::string> visited;
    for (size_t qi = 0; qi < queue.size(); qi++) {
      if (!visited.insert(queue[qi].id).second) continue;
      auto items = wearableItems(inv, queue[qi].id);
      out.insert(out.end(), items.begin(), items.end());
      for (auto& c : visibleSubfolders(inv, queue[qi].id))
        queue.push_back(c); }
    return out; }
};

}  // namespace linkpoint::rlva
