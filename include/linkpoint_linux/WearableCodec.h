/* Mirror cycle 530: canonical LLWearable v22 codec
 * + avatar_lad.xml slider bounds. Spec: Android
 * PR #332 merge 629029d6 head 9b78c38c base
 * 5486102b (9f +682/-654): VisualParams single
 * valueMin/valueMax, LLWearable parse/serialize/
 * slider mapping, deprecated wrappers delegate,
 * ViewerSession paths unified, NULL_UUID filtered
 * only at legacy-baking call site. Qt-free
 * contract, Linux desktop (C++ Qt6, Filament
 * Vulkan over base linux .so C ABI) -- translation,
 * never copy. Credits c479 SSA shape save (old
 * serializer: blank line, sorted, normalized --
 * superseded here), c486 shape editor sliders,
 * c488 appearance wire. Camera-bookmark closed
 * c525, not revived.
 *
 * D-C530-1: slider bounds. ONE canonical pair
 * valueMin/valueMax (no minValue/maxValue dup).
 * Hydrated from wireParams for shape AND curated
 * skin/hair/eyes/clothing sliders; absent wire
 * entry falls back 0..1. 83 shape sliders, 64
 * non-unit (e.g. height 33: -2.3..2.0, skin 110:
 * 0..0.1, shoe 654: 0..2.0). normalized<->raw
 * via bounds only, clamped 0..1 normalized.
 * Lookup type-aware; untyped lookup gives shape
 * (editable) precedence on shared ids 656/675/
 * 676/678.
 * D-C530-2: parse. Versions 16..22 only, UTF-8
 * BOM + trailing NUL stripped, CRLF tolerated,
 * leading blank lines skipped. Name/description
 * lines preserved unless a real section header
 * (permissions/sale_info/type/parameters/
 * textures, token-boundary). Permissions masks
 * hex &0xffffffff, ids UUID; sale_info type/
 * price; type code preserved; parameters and
 * textures insertion-ordered, duplicates
 * overwrite in place, NULL_UUID textures kept.
 * D-C530-3: serialize. Always version 22, name
 * + description single-line sanitized, NO blank
 * line before tab-permissions, tab sale_info,
 * type, parameters/textures in insertion order
 * with true avatar_lad range floats (%.6f).
 * Round-trip parse->edit->serialize lossless.
 * D-C530-4: slider mapping. readSliderNormalized
 * (wearableParamId, default fallback),
 * withSliderNormalized, withVisualParams (249-
 * byte array, paramIndex, preserves unedited),
 * applyToVisualParams (type-filtered or spec
 * list, byte = normalized*255 truncated, short
 * base padded from defaults, extra preserved),
 * createDefault from spec defaults via bounds.
 * D-C530-5: one codec. Legacy codec/asset/
 * baking wrappers delegate to this parse/
 * serialize only -- no second parser, formatter
 * or scaling. NULL_UUID filtering is a call-
 * site choice (legacy baking), never in parser.
 * D-C530-6: Linux/Qt6. Appearance dock + shape
 * dialog QSliders (keyboard arrows/PgUp/PgDn,
 * focus order, AT-SPI value text normalized +
 * raw), Ctrl+S save, multi-window single model,
 * bounds table from base .so, no new XDG keys,
 * resizable desktop. Contract-only U-66.
 * D-C530-7: hardening. Bounded payload/params/
 * textures, non-finite rejected, counts bounded
 * by actual lines.
 *
 * Defects in origin, NOT copied:
 * (1) isSectionHeader prefix match eats a name
 *     like "permissionsXYZ"; token boundary here.
 * (2) non-finite param serialized as 0.0,
 *     silently corrupting shape; omitted here
 *     (and rejected on parse).
 * (3) NaN normalized clamps unpredictably;
 *     spec default here. Invalid span likewise.
 * (4) unbounded payload/counts; capped here.
 * (5) negative sale_price preserved; clamped 0.
 * (6) c479-era blank line + sorted + normalized
 *     floats (the corruption PR #332 fixes).
 */
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::wearablecodec {

inline constexpr int kPr = 332;
inline constexpr const char* kMergeShaShort = "629029d6";
inline constexpr int kFormatVersion = 22;
inline constexpr int kMinVersion = 16;
inline constexpr int kShapeSliders = 83;
inline constexpr int kNonUnitSliders = 64;
inline constexpr int kStandardParamCount = 249;
inline constexpr std::size_t kMaxPayloadBytes = 1024 * 1024;
inline constexpr std::size_t kMaxParameters = 4096;
inline constexpr std::size_t kMaxTextures = 256;
inline constexpr uint32_t kPermAll = 0x7fffffffu;
inline constexpr uint32_t kPermDefaultNextOwner = 0x00082000u;
inline constexpr const char* kNullUuid =
    "00000000-0000-0000-0000-000000000000";

inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f,
                   bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

/* ---- D-C530-1: slider bounds ---- */
enum class WearableType { Shape, Skin, Hair, Eyes, Clothing, Other };
struct SliderSpec {
  int id = 0;
  int wearableParamId = 0; /* defaults to id at construction sites */
  int paramIndex = -1;
  WearableType type = WearableType::Shape;
  double valueMin = 0.0; /* THE canonical pair */
  double valueMax = 1.0;
  double defaultNormalized = 0.5;
};
inline SliderSpec hydrate(SliderSpec s,
                          std::optional<std::pair<double, double>> wire) {
  if (s.wearableParamId == 0) s.wearableParamId = s.id;
  s.valueMin = wire ? wire->first : 0.0;
  s.valueMax = wire ? wire->second : 1.0;
  return s;
}
inline bool spanValid(const SliderSpec& s) {
  return std::isfinite(s.valueMin) && std::isfinite(s.valueMax) &&
         s.valueMax > s.valueMin;
}
inline double clamp01(double v, double fallback) {
  if (!std::isfinite(v)) return std::clamp(fallback, 0.0, 1.0);
  return std::clamp(v, 0.0, 1.0);
}
inline double normalizedToWearableFloat(const SliderSpec& s, double n) {
  double c = clamp01(n, s.defaultNormalized);
  if (!spanValid(s)) return c;
  return s.valueMin + c * (s.valueMax - s.valueMin);
}
inline double wearableFloatToNormalized(const SliderSpec& s, double raw) {
  if (!spanValid(s) || !std::isfinite(raw))
    return clamp01(s.defaultNormalized, 0.5);
  return clamp01((raw - s.valueMin) / (s.valueMax - s.valueMin),
                 s.defaultNormalized);
}
inline std::optional<SliderSpec> sliderById(
    const std::vector<SliderSpec>& specs, int id,
    std::optional<WearableType> type = std::nullopt) {
  if (type) {
    for (auto& s : specs)
      if (s.id == id && s.type == *type) return s;
    return std::nullopt;
  }
  for (auto& s : specs) /* editable/shape precedence, shared ids */
    if (s.id == id && s.type == WearableType::Shape) return s;
  for (auto& s : specs)
    if (s.id == id) return s;
  return std::nullopt;
}

/* ---- D-C530-2/3: canonical model + codec ---- */
struct Permissions {
  int version = 0;
  uint32_t baseMask = kPermAll, ownerMask = kPermAll;
  uint32_t groupMask = 0, everyoneMask = 0;
  uint32_t nextOwnerMask = kPermDefaultNextOwner;
  std::string creatorId = kNullUuid, ownerId = kNullUuid;
  std::string lastOwnerId = kNullUuid, groupId = kNullUuid;
};
struct SaleInfo {
  int version = 0;
  std::string saleType = "not";
  int salePrice = 10;
};
struct Wearable {
  int version = kFormatVersion;
  std::string name = "New Shape";
  std::string description;
  int typeCode = 0;
  Permissions permissions;
  SaleInfo saleInfo;
  std::vector<std::pair<int, double>> parameters; /* insertion order */
  std::vector<std::pair<int, std::string>> textures;
  std::optional<double> parameter(int id) const {
    for (auto& p : parameters)
      if (p.first == id) return p.second;
    return std::nullopt;
  }
  void setParameter(int id, double v) {
    for (auto& p : parameters)
      if (p.first == id) { p.second = v; return; }
    if (parameters.size() < kMaxParameters) parameters.emplace_back(id, v);
  }
  void setTexture(int idx, std::string uuid) {
    for (auto& t : textures)
      if (t.first == idx) { t.second = std::move(uuid); return; }
    if (textures.size() < kMaxTextures)
      textures.emplace_back(idx, std::move(uuid));
  }
};

inline std::string trim(const std::string& s) {
  size_t b = s.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return "";
  return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}
inline bool validUuid(const std::string& s) {
  if (s.size() != 36) return false;
  for (size_t i = 0; i < s.size(); i++) {
    if (i == 8 || i == 13 || i == 18 || i == 23) {
      if (s[i] != '-') return false;
    } else if (!std::isxdigit((unsigned char)s[i])) return false;
  }
  return true;
}
inline std::string lowerUuid(std::string s) {
  for (auto& c : s) c = (char)std::tolower((unsigned char)c);
  return s;
}
inline bool isSectionHeader(const std::string& raw) {
  std::string t = trim(raw);
  for (const char* k : {"permissions", "sale_info", "type",
                        "parameters", "textures"}) {
    std::string key = k;
    if (t.rfind(key, 0) == 0 &&
        (t.size() == key.size() || t[key.size()] == ' ' ||
         t[key.size()] == '\t'))
      return true;
  }
  return false;
}
inline std::vector<std::string> splitWs(const std::string& s) {
  std::vector<std::string> out;
  size_t i = 0;
  while (i < s.size()) {
    while (i < s.size() && std::isspace((unsigned char)s[i])) i++;
    size_t b = i;
    while (i < s.size() && !std::isspace((unsigned char)s[i])) i++;
    if (i > b) out.push_back(s.substr(b, i - b));
  }
  return out;
}

inline std::optional<Wearable> parse(std::string text) {
  if (text.size() > kMaxPayloadBytes) return std::nullopt;
  if (text.rfind("\xEF\xBB\xBF", 0) == 0) text.erase(0, 3);
  while (!text.empty() && text.back() == '\0') text.pop_back();
  std::vector<std::string> lines;
  size_t pos = 0;
  while (pos <= text.size()) {
    size_t nl = text.find('\n', pos);
    std::string l = text.substr(
        pos, nl == std::string::npos ? std::string::npos : nl - pos);
    if (!l.empty() && l.back() == '\r') l.pop_back();
    lines.push_back(l);
    if (nl == std::string::npos) break;
    pos = nl + 1;
  }
  size_t idx = 0;
  while (idx < lines.size() && trim(lines[idx]).empty()) idx++;
  if (idx >= lines.size()) return std::nullopt;
  std::string header = trim(lines[idx++]);
  const std::string prefix = "LLWearable version ";
  if (header.rfind(prefix, 0) != 0) return std::nullopt;
  char* end = nullptr;
  long ver = std::strtol(header.c_str() + prefix.size(), &end, 10);
  if (end == header.c_str() + prefix.size() || *end != '\0' ||
      ver < kMinVersion || ver > kFormatVersion)
    return std::nullopt;
  Wearable w;
  w.version = (int)ver;
  auto takeText = [&]() {
    if (idx < lines.size() && !isSectionHeader(lines[idx])) {
      std::string v = lines[idx++];
      while (!v.empty() && (v.back() == ' ' || v.back() == '\t'))
        v.pop_back();
      return v;
    }
    return std::string();
  };
  w.name = takeText();
  w.description = takeText();
  auto braced = [&]() {
    std::vector<std::string> block;
    while (idx < lines.size() && trim(lines[idx]).empty()) idx++;
    if (idx < lines.size() && trim(lines[idx]) == "{") {
      idx++;
      while (idx < lines.size() && trim(lines[idx]) != "}")
        block.push_back(lines[idx++]);
      if (idx < lines.size()) idx++; /* } */
    }
    return block;
  };
  for (; idx < lines.size();) {
    std::string t = trim(lines[idx]);
    if (t.empty()) { idx++; continue; }
    auto tok = splitWs(t);
    if (tok.empty()) { idx++; continue; }
    if (tok[0] == "permissions") {
      if (tok.size() > 1) w.permissions.version = std::atoi(tok[1].c_str());
      idx++;
      for (auto& bl : braced()) {
        auto bt = splitWs(trim(bl));
        if (bt.size() < 2) continue;
        auto mask = [&]() {
          return (uint32_t)(std::strtoul(bt[1].c_str(), nullptr, 16) &
                            0xfffffffful);
        };
        if (bt[0] == "base_mask") w.permissions.baseMask = mask();
        else if (bt[0] == "owner_mask") w.permissions.ownerMask = mask();
        else if (bt[0] == "group_mask") w.permissions.groupMask = mask();
        else if (bt[0] == "everyone_mask")
          w.permissions.everyoneMask = mask();
        else if (bt[0] == "next_owner_mask")
          w.permissions.nextOwnerMask = mask();
        else if (bt[0] == "creator_id" && validUuid(bt[1]))
          w.permissions.creatorId = lowerUuid(bt[1]);
        else if (bt[0] == "owner_id" && validUuid(bt[1]))
          w.permissions.ownerId = lowerUuid(bt[1]);
        else if (bt[0] == "last_owner_id" && validUuid(bt[1]))
          w.permissions.lastOwnerId = lowerUuid(bt[1]);
        else if (bt[0] == "group_id" && validUuid(bt[1]))
          w.permissions.groupId = lowerUuid(bt[1]);
      }
    } else if (tok[0] == "sale_info") {
      if (tok.size() > 1) w.saleInfo.version = std::atoi(tok[1].c_str());
      idx++;
      for (auto& bl : braced()) {
        auto bt = splitWs(trim(bl));
        if (bt.size() < 2) continue;
        if (bt[0] == "sale_type") w.saleInfo.saleType = bt[1];
        else if (bt[0] == "sale_price")
          w.saleInfo.salePrice = std::max(0, std::atoi(bt[1].c_str()));
      }
    } else if (tok[0] == "type") {
      if (tok.size() < 2) return std::nullopt;
      w.typeCode = std::atoi(tok[1].c_str());
      idx++;
    } else if (tok[0] == "parameters" || tok[0] == "textures") {
      bool tex = tok[0] == "textures";
      long n = tok.size() > 1 ? std::atol(tok[1].c_str()) : 0;
      idx++;
      for (long k = 0; k < n && idx < lines.size(); k++, idx++) {
        auto et = splitWs(trim(lines[idx]));
        if (et.size() < 2) continue;
        int id = std::atoi(et[0].c_str());
        if (tex) {
          if (validUuid(et[1])) w.setTexture(id, lowerUuid(et[1]));
        } else {
          char* e = nullptr;
          double v = std::strtod(et[1].c_str(), &e);
          if (e != et[1].c_str() && std::isfinite(v))
            w.setParameter(id, v);
        }
      }
    } else {
      idx++; /* unknown line: skip, never fatal */
    }
  }
  return w;
}

inline std::string sanitizeSingleLine(std::string s) {
  for (auto& c : s)
    if (c == '\r' || c == '\n') c = ' ';
  return s;
}
inline std::string formatMask(uint32_t m) {
  char buf[16];
  std::snprintf(buf, sizeof buf, "%08x", m);
  return buf;
}
inline std::string serialize(const Wearable& w) {
  std::string out = "LLWearable version " +
                    std::to_string(kFormatVersion) + "\n";
  out += sanitizeSingleLine(w.name) + "\n";
  out += sanitizeSingleLine(w.description) + "\n"; /* no blank line */
  const auto& p = w.permissions;
  out += "\tpermissions " + std::to_string(p.version) + "\n\t{\n";
  out += "\t\tbase_mask\t" + formatMask(p.baseMask) + "\n";
  out += "\t\towner_mask\t" + formatMask(p.ownerMask) + "\n";
  out += "\t\tgroup_mask\t" + formatMask(p.groupMask) + "\n";
  out += "\t\teveryone_mask\t" + formatMask(p.everyoneMask) + "\n";
  out += "\t\tnext_owner_mask\t" + formatMask(p.nextOwnerMask) + "\n";
  out += "\t\tcreator_id\t" + p.creatorId + "\n";
  out += "\t\towner_id\t" + p.ownerId + "\n";
  out += "\t\tlast_owner_id\t" + p.lastOwnerId + "\n";
  out += "\t\tgroup_id\t" + p.groupId + "\n\t}\n";
  out += "\tsale_info\t" + std::to_string(w.saleInfo.version) + "\n\t{\n";
  out += "\t\tsale_type\t" +
         (trim(w.saleInfo.saleType).empty() ? std::string("not")
                                            : w.saleInfo.saleType) +
         "\n";
  out += "\t\tsale_price\t" +
         std::to_string(std::max(0, w.saleInfo.salePrice)) + "\n\t}\n";
  out += "type " + std::to_string(w.typeCode) + "\n";
  std::vector<std::pair<int, double>> params;
  for (auto& kv : w.parameters)
    if (std::isfinite(kv.second)) params.push_back(kv);
  out += "parameters " + std::to_string(params.size()) + "\n";
  char buf[64];
  for (auto& kv : params) {
    std::snprintf(buf, sizeof buf, "%d %.6f\n", kv.first, kv.second);
    out += buf;
  }
  out += "textures " + std::to_string(w.textures.size()) + "\n";
  for (auto& kv : w.textures)
    out += std::to_string(kv.first) + " " + kv.second + "\n";
  return out;
}

/* ---- D-C530-4: slider mapping ---- */
inline double readSliderNormalized(const Wearable& w,
                                   const SliderSpec& s) {
  auto raw = w.parameter(s.wearableParamId ? s.wearableParamId : s.id);
  if (!raw) return clamp01(s.defaultNormalized, 0.5);
  return wearableFloatToNormalized(s, *raw);
}
inline Wearable withSliderNormalized(Wearable w, const SliderSpec& s,
                                     double n) {
  w.setParameter(s.wearableParamId ? s.wearableParamId : s.id,
                 normalizedToWearableFloat(s, n));
  w.version = kFormatVersion;
  return w;
}
inline Wearable withVisualParams(
    Wearable w, const std::vector<uint8_t>& visual,
    const std::vector<SliderSpec>& specs) {
  for (auto& s : specs)
    if (s.paramIndex >= 0 && s.paramIndex < (int)visual.size())
      w.setParameter(s.wearableParamId ? s.wearableParamId : s.id,
                     normalizedToWearableFloat(
                         s, visual[s.paramIndex] / 255.0));
  w.version = kFormatVersion;
  return w;
}
inline std::vector<uint8_t> applyToVisualParams(
    const Wearable& w, std::vector<uint8_t> base,
    const std::vector<SliderSpec>& specs,
    const std::vector<uint8_t>& defaults = {}) {
  if ((int)base.size() < kStandardParamCount) {
    std::vector<uint8_t> out(kStandardParamCount, 0);
    for (size_t i = 0; i < defaults.size() && i < out.size(); i++)
      out[i] = defaults[i];
    for (size_t i = 0; i < base.size(); i++) out[i] = base[i];
    base = out;
  }
  for (auto& s : specs) {
    auto raw = w.parameter(s.wearableParamId ? s.wearableParamId : s.id);
    if (!raw || s.paramIndex < 0 || s.paramIndex >= (int)base.size())
      continue;
    double n = wearableFloatToNormalized(s, *raw);
    base[s.paramIndex] = (uint8_t)std::clamp((int)(n * 255.0), 0, 255);
  }
  return base;
}
inline Wearable createDefault(int typeCode, std::string name,
                              std::string description,
                              const std::vector<SliderSpec>& specs) {
  Wearable w;
  w.typeCode = typeCode;
  w.name = std::move(name);
  w.description = std::move(description);
  for (auto& s : specs)
    w.setParameter(s.wearableParamId ? s.wearableParamId : s.id,
                   normalizedToWearableFloat(s, s.defaultNormalized));
  return w;
}

/* ---- D-C530-5: legacy wrappers delegate only ---- */
inline std::optional<Wearable> legacyParse(const std::string& t) {
  return parse(t);
}
inline std::string legacySerialize(const Wearable& w) {
  return serialize(w);
}
/* Call-site NULL filtering (legacy baking), parser keeps them. */
inline std::vector<std::string> textureUuidsForBaking(const Wearable& w) {
  std::vector<std::string> out;
  for (auto& t : w.textures)
    if (t.second != kNullUuid) out.push_back(t.second);
  return out;
}

} /* namespace linkpoint::wearablecodec */
