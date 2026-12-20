/* AoPerSlotConfigPolicy - c825,
 * c826 canonical sit-mode decode.
 * c826 origin: Apple 02d10712 (f908743c..
 * 02d10712 = 1c/3f) canonicalize AO sit
 * mode on codec decode; Android 60d6af71
 * cache plurals queued. D-C826-1 decode:
 * OFF/ALWAYS are exactly what legacy
 * overrideSits derives, so they decode
 * to absent explicit mode; only SMART
 * (not derivable) stays explicit.
 * D-C826-2 resolved mode + overrideSits
 * unchanged in every case; explicit
 * OFF/ALWAYS canonicalize to legacy
 * form, legacy sets round-trip
 * identically for both boolean values.
 * D-C826-3 wire format unchanged (encode
 * still writes resolved mode key +
 * legacy flag); unknown mode still
 * falls back to legacy flag, then
 * canonicalizes the same way.
 * D-C826-4 consumer unchanged: Qt6 AO
 * drawer objectNames, not a live
 * region, counters/teardown as c825.
 * Defect not copied: explicit OFF/
 * ALWAYS surviving decode and breaking
 * profile round-trip equality.
 *
 * Origin: newest Android 5176cc1e..
 * f6aba4f1 = 2c/5f benchmark-only
 * (e5ddcc0a FrameTimingBenchmark fix +
 * merge, no Linux facet); newest Apple
 * d0a60766..eddad618 = 2c/9f (625628ae
 * cache bucket/size labels = Linux c824
 * duplicate; eddad618 "Mirror AO
 * per-slot config, sit mode, and codec
 * extension (Android 88a4220f facet)"
 * genuine). Android 88a4220f is the
 * Firestorm-parity AO facet: per-slot
 * cycling config, yield-to-HUD-AO,
 * mouselook stand disable, Smart Sit
 * override mode, animation reorder, and
 * an AoCodec extension (trailing set
 * fields + slotcfg lines) with legacy
 * decode. Linux gap grep-verified: c339
 * legacy AO only (stand cycle / shuffle
 * / override-sits, 5-field set line), no
 * AoSlotConfig / slotcfg / yieldToHudAo
 * / SitOverride contract in tree.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, resizable
 * multi-window AO drawer (c339), Filament
 * Vulkan over base linuxX64/linuxArm64
 * C ABI; codec text persists verbatim in
 * the per-account ao.conf (D-D261-L6),
 * byte-compatible with Android/Apple.
 * Controller cycling / mouselook / smart-
 * sit runtime suppression and drawer UI
 * + 17x11 strings stay queued (as on
 * Apple) -- no fake wiring. No Compose /
 * SwiftUI parameter is copied.
 *
 * D-C825-1 slot config model: each of
 *   the 13 slots (c339 order STAND..
 *   TURN_RIGHT, no FALL/TYPING) may carry
 *   an explicit config {cycleEnabled,
 *   randomize, cycleSeconds}; interval
 *   defaults 30 s and clamps 5..600 on
 *   every read/write. slotConfigFor:
 *   explicit config clamped; STAND with
 *   none derives cycle-ON from the legacy
 *   stand fields (interval clamped,
 *   shuffle = randomizeStands); every
 *   other slot defaults cycle-off/30 s.
 *   withSlotConfig stores the clamped
 *   config and, for STAND only, mirrors
 *   interval+shuffle back into the legacy
 *   fields so old readers stay correct.
 * D-C825-2 sit override mode: OFF (yield
 *   to all furniture sits) / SMART (yield
 *   only when a foreign in-world script
 *   animates the avatar, else AO Sit) /
 *   ALWAYS (always AO Sit seated).
 *   Explicit mode wins; absent mode
 *   derives from legacy overrideSits
 *   (true=ALWAYS, false=OFF).
 *   withSitOverrideMode keeps the legacy
 *   flag in sync (true only for ALWAYS,
 *   so SMART never reads as override to
 *   a legacy consumer). fromKey trims and
 *   matches case-insensitively; blank /
 *   unknown is invalid, never a default.
 *   yieldToHudAo + mouselookStandDisable
 *   are persisted booleans, default
 *   false, controller wiring queued.
 *   Animation reorder within a slot:
 *   out-of-range or same-index is a
 *   whole no-op, never a partial move.
 * D-C825-3 codec extension: set line
 *   gains trailing |<yieldToHudAo>|
 *   <mouselookStandDisable>|<SITMODE>
 *   and explicit configs emit
 *   slotcfg|<set id>|<SLOT>|<cycle>|
 *   <randomize>|<seconds> in slot-enum
 *   order, only for explicit configs.
 *   Encode derives the legacy stand
 *   interval/shuffle from slotConfigFor
 *   (STAND) and legacy overrideSits from
 *   resolved mode == ALWAYS. Legacy
 *   5-field set lines decode with legacy
 *   defaults (mode from overrideSits, no
 *   explicit configs, yield/mouselook
 *   false); unknown sit-mode text falls
 *   back to the legacy flag; trailing
 *   booleans are true only for exact
 *   "true". slotcfg lines for an unknown
 *   set (incl. before its set line), an
 *   unknown slot (FALL/TYPING included),
 *   or a non-true/false boolean are
 *   skipped whole; unparsable seconds
 *   become 30, then clamp 5..600.
 *   Escaping is c339 verbatim: \ -> \\,
 *   | -> \p, newline -> \n, CR dropped.
 * D-C825-4 consumer: stable unlocalized
 *   objectNames (ao_drawer_dialog,
 *   ao_slot_config_status,
 *   ao_sit_override_mode); status is not
 *   a live region (config edits must not
 *   spam AT-SPI); counters encoded /
 *   decoded / skippedLines / invalid;
 *   teardown clears counters and refuses
 *   further encode/decode. Unknown slot
 *   index / blank set id on encode is
 *   invalid, never silently defaulted.
 * Defects not copied: legacy-only codec
 * (per-slot config lost on save), SMART
 * collapsing into overrideSits, stand
 * config diverging from legacy fields,
 * unknown sit mode defaulting silently,
 * slotcfg-before-set resurrecting a set,
 * bad-boolean slotcfg half-applying,
 * interval outside 5..600, reorder
 * clamping instead of no-op, localized
 * objectNames, live-region spam.
 */
#pragma once
#include <array>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::aoperslot {

inline constexpr int kCycle = 825;
inline constexpr int kDecisions = 4;
inline constexpr int kSlotCount = 13;
inline constexpr int kDefaultCycleSeconds = 30;
inline constexpr int kMinCycleSeconds = 5;
inline constexpr int kMaxCycleSeconds = 600;
inline constexpr const char* kStatusObjectName =
    "ao_slot_config_status";
inline constexpr const char* kStatusKey =
    "shell.ao.per_slot_config_status";
inline constexpr const char* kDialogName =
    "ao_drawer_dialog";
inline constexpr const char* kSitModeName =
    "ao_sit_override_mode";

inline constexpr std::array<const char*, 13>
    kSlotKeys = {"STAND", "WALK", "RUN", "FLY",
                 "HOVER", "FLY_UP", "FLY_DOWN",
                 "SIT", "GROUND_SIT", "JUMP",
                 "CROUCH", "TURN_LEFT",
                 "TURN_RIGHT"};
inline constexpr int kStand = 0;
inline constexpr int kWalk = 1;

inline int clampSeconds(int seconds) {
  if (seconds < kMinCycleSeconds)
    return kMinCycleSeconds;
  if (seconds > kMaxCycleSeconds)
    return kMaxCycleSeconds;
  return seconds;
}

inline std::string trim(const std::string& s) {
  std::size_t b = 0, e = s.size();
  while (b < e &&
         std::isspace(
             static_cast<unsigned char>(s[b])))
    ++b;
  while (e > b &&
         std::isspace(
             static_cast<unsigned char>(s[e - 1])))
    --e;
  return s.substr(b, e - b);
}

inline bool iequals(const std::string& a,
                    const char* b) {
  std::size_t n = std::strlen(b);
  if (a.size() != n) return false;
  for (std::size_t i = 0; i < n; ++i)
    if (std::tolower(
            static_cast<unsigned char>(a[i])) !=
        std::tolower(
            static_cast<unsigned char>(b[i])))
      return false;
  return true;
}

struct SlotConfig {
  bool cycleEnabled = false;
  bool randomize = false;
  int cycleSeconds = kDefaultCycleSeconds;
  SlotConfig clamped() const {
    SlotConfig next = *this;
    next.cycleSeconds = clampSeconds(cycleSeconds);
    return next;
  }
  bool operator==(const SlotConfig& o) const {
    return cycleEnabled == o.cycleEnabled &&
           randomize == o.randomize &&
           cycleSeconds == o.cycleSeconds;
  }
};

enum class SitMode { kOff, kSmart, kAlways };

inline const char* sitModeKey(SitMode mode) {
  switch (mode) {
    case SitMode::kSmart: return "SMART";
    case SitMode::kAlways: return "ALWAYS";
    case SitMode::kOff: return "OFF";
  }
  return "OFF";
}

// Trim + case-insensitive; blank/unknown
// invalid (nullopt), never a default.
inline std::optional<SitMode> sitModeFromKey(
    const std::string& raw) {
  std::string key = trim(raw);
  if (key.empty()) return std::nullopt;
  if (iequals(key, "OFF")) return SitMode::kOff;
  if (iequals(key, "SMART"))
    return SitMode::kSmart;
  if (iequals(key, "ALWAYS"))
    return SitMode::kAlways;
  return std::nullopt;
}

inline std::optional<int> slotFromKey(
    const std::string& raw) {
  std::string key = trim(raw);
  for (int i = 0; i < kSlotCount; ++i)
    if (iequals(key, kSlotKeys[i])) return i;
  return std::nullopt;
}

struct AoSet {
  std::string id = "default_ao";
  std::string name = "Default AO";
  int standCycleSeconds = kDefaultCycleSeconds;
  bool randomizeStands = false;
  bool overrideSits = false;
  bool yieldToHudAo = false;
  bool mouselookStandDisable = false;
  std::optional<SitMode> sitOverrideMode;
  std::array<std::optional<SlotConfig>, 13>
      slotConfigs{};
  std::array<std::vector<std::string>, 13>
      animNames{};

  SitMode resolvedSitOverrideMode() const {
    if (sitOverrideMode) return *sitOverrideMode;
    return overrideSits ? SitMode::kAlways
                        : SitMode::kOff;
  }

  std::optional<SlotConfig> slotConfigFor(
      int slot) const {
    if (slot < 0 || slot >= kSlotCount)
      return std::nullopt;
    if (slotConfigs[slot])
      return slotConfigs[slot]->clamped();
    if (slot == kStand) {
      SlotConfig derived;
      derived.cycleEnabled = true;
      derived.randomize = randomizeStands;
      derived.cycleSeconds =
          clampSeconds(standCycleSeconds);
      return derived;
    }
    return SlotConfig{};
  }

  std::optional<AoSet> withSlotConfig(
      int slot, SlotConfig config) const {
    if (slot < 0 || slot >= kSlotCount)
      return std::nullopt;
    AoSet next = *this;
    SlotConfig normalized = config.clamped();
    next.slotConfigs[slot] = normalized;
    if (slot == kStand) {
      next.standCycleSeconds =
          normalized.cycleSeconds;
      next.randomizeStands = normalized.randomize;
    }
    return next;
  }

  AoSet withSitOverrideMode(SitMode mode) const {
    AoSet next = *this;
    next.overrideSits = mode == SitMode::kAlways;
    next.sitOverrideMode = mode;
    return next;
  }

  // Out-of-range / same-index: whole no-op.
  AoSet withAnimationMoved(int slot, int from,
                           int to) const {
    if (slot < 0 || slot >= kSlotCount)
      return *this;
    const auto& current = animNames[slot];
    int n = static_cast<int>(current.size());
    if (from < 0 || from >= n || to < 0 ||
        to >= n || from == to)
      return *this;
    AoSet next = *this;
    std::string moved = next.animNames[slot][from];
    next.animNames[slot].erase(
        next.animNames[slot].begin() + from);
    next.animNames[slot].insert(
        next.animNames[slot].begin() + to,
        std::move(moved));
    return next;
  }
};

inline std::string esc(const std::string& s) {
  std::string out;
  for (char c : s) {
    if (c == '\\') out += "\\\\";
    else if (c == '|') out += "\\p";
    else if (c == '\n') out += "\\n";
    else if (c == '\r') continue;
    else out += c;
  }
  return out;
}

inline std::string unesc(const std::string& s) {
  std::string out;
  for (std::size_t i = 0; i < s.size(); ++i) {
    if (s[i] == '\\' && i + 1 < s.size()) {
      char n = s[++i];
      if (n == 'p') out += '|';
      else if (n == 'n') out += '\n';
      else out += n;
    } else {
      out += s[i];
    }
  }
  return out;
}

inline std::vector<std::string> splitPipe(
    const std::string& line) {
  std::vector<std::string> parts;
  std::size_t start = 0;
  while (true) {
    std::size_t pos = line.find('|', start);
    if (pos == std::string::npos) {
      parts.push_back(line.substr(start));
      break;
    }
    parts.push_back(line.substr(start, pos - start));
    start = pos + 1;
  }
  return parts;
}

inline int parseSecondsOrDefault(
    const std::string& raw) {
  try {
    std::size_t used = 0;
    int value = std::stoi(trim(raw), &used);
    if (used != trim(raw).size())
      return kDefaultCycleSeconds;
    return clampSeconds(value);
  } catch (...) {
    return kDefaultCycleSeconds;
  }
}

inline const char* boolText(bool value) {
  return value ? "true" : "false";
}

struct EncodeResult {
  bool valid = false;
  std::vector<std::string> lines;
};

struct DecodeResult {
  bool valid = false;
  AoSet set;
  int skippedLines = 0;
};

class Policy {
 public:
  EncodeResult encodeSet(const AoSet& set) {
    EncodeResult out;
    if (tornDown_) return out;
    if (trim(set.id).empty()) {
      ++invalid_;
      return out;
    }
    SlotConfig stand =
        set.slotConfigFor(kStand).value_or(
            SlotConfig{});
    SitMode mode = set.resolvedSitOverrideMode();
    std::string line = "set|" + esc(set.id) + "|" +
        esc(set.name) + "|" +
        std::to_string(stand.cycleSeconds) + "|" +
        boolText(stand.randomize) + "|" +
        boolText(mode == SitMode::kAlways) + "|" +
        boolText(set.yieldToHudAo) + "|" +
        boolText(set.mouselookStandDisable) + "|" +
        sitModeKey(mode);
    out.lines.push_back(line);
    for (int slot = 0; slot < kSlotCount; ++slot) {
      if (!set.slotConfigs[slot]) continue;
      SlotConfig cfg =
          set.slotConfigs[slot]->clamped();
      out.lines.push_back(
          "slotcfg|" + esc(set.id) + "|" +
          kSlotKeys[slot] + "|" +
          boolText(cfg.cycleEnabled) + "|" +
          boolText(cfg.randomize) + "|" +
          std::to_string(cfg.cycleSeconds));
    }
    out.valid = true;
    ++encoded_;
    return out;
  }

  // One set's lines (set line + its slotcfg
  // lines, any order). slotcfg before its
  // set line / for another set is skipped.
  DecodeResult decodeSet(
      const std::vector<std::string>& lines) {
    DecodeResult out;
    if (tornDown_) return out;
    bool haveSet = false;
    for (const std::string& line : lines) {
      std::vector<std::string> parts =
          splitPipe(line);
      if (!parts.empty() && parts[0] == "set" &&
          parts.size() >= 6) {
        AoSet set;
        set.id = unesc(parts[1]);
        std::string name = unesc(parts[2]);
        set.name = trim(name).empty() ? "AO Set"
                                      : name;
        set.standCycleSeconds =
            parseSecondsOrDefault(parts[3]);
        set.randomizeStands = parts[4] == "true";
        bool sits = parts[5] == "true";
        set.yieldToHudAo =
            parts.size() > 6 && parts[6] == "true";
        set.mouselookStandDisable =
            parts.size() > 7 && parts[7] == "true";
        SitMode mode =
            (parts.size() > 8
                 ? sitModeFromKey(parts[8])
                 : std::nullopt)
                .value_or(sits ? SitMode::kAlways
                               : SitMode::kOff);
        // Canonical form (c826): OFF/ALWAYS
        // are derivable from overrideSits,
        // so only SMART stays explicit.
        set.sitOverrideMode =
            mode == SitMode::kSmart
                ? std::optional<SitMode>(mode)
                : std::nullopt;
        set.overrideSits = mode == SitMode::kAlways;
        out.set = set;
        haveSet = true;
      } else if (!parts.empty() &&
                 parts[0] == "slotcfg") {
        bool applied = false;
        if (haveSet && parts.size() >= 6 &&
            unesc(parts[1]) == out.set.id) {
          auto slot = slotFromKey(parts[2]);
          bool boolsOk =
              (parts[3] == "true" ||
               parts[3] == "false") &&
              (parts[4] == "true" ||
               parts[4] == "false");
          if (slot && boolsOk) {
            SlotConfig cfg;
            cfg.cycleEnabled = parts[3] == "true";
            cfg.randomize = parts[4] == "true";
            cfg.cycleSeconds =
                parseSecondsOrDefault(parts[5]);
            auto next =
                out.set.withSlotConfig(*slot, cfg);
            if (next) {
              out.set = *next;
              applied = true;
            }
          }
        }
        if (!applied) ++out.skippedLines;
      } else if (!trim(line).empty()) {
        ++out.skippedLines;
      }
    }
    out.valid = haveSet;
    if (haveSet) ++decoded_;
    else ++invalid_;
    skipped_ += out.skippedLines;
    return out;
  }

  int64_t encodedCount() const { return encoded_; }
  int64_t decodedCount() const { return decoded_; }
  int64_t skippedCount() const { return skipped_; }
  int64_t invalidCount() const { return invalid_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    encoded_ = decoded_ = skipped_ = invalid_ = 0;
    tornDown_ = true;
  }

 private:
  bool tornDown_ = false;
  int64_t encoded_ = 0, decoded_ = 0;
  int64_t skipped_ = 0, invalid_ = 0;
};

inline bool aoPerSlotOk825() {
  Policy p;
  // Legacy derivation: STAND cycle-on from
  // legacy fields, WALK defaults off/30.
  AoSet legacy;
  legacy.standCycleSeconds = 45;
  legacy.randomizeStands = true;
  auto stand = legacy.slotConfigFor(kStand);
  auto walk = legacy.slotConfigFor(kWalk);
  bool deriveOk = stand && stand->cycleEnabled &&
                  stand->randomize &&
                  stand->cycleSeconds == 45 &&
                  walk && !walk->cycleEnabled &&
                  walk->cycleSeconds == 30 &&
                  !legacy.slotConfigFor(99);
  // Clamp + STAND legacy mirror.
  auto clamped = legacy.withSlotConfig(
      kWalk, SlotConfig{true, false, 9999});
  auto low = legacy.withSlotConfig(
      kStand, SlotConfig{false, true, 1});
  bool clampOk =
      clamped &&
      clamped->slotConfigFor(kWalk)->cycleSeconds ==
          600 &&
      low && low->standCycleSeconds == 5 &&
      low->randomizeStands &&
      !low->slotConfigFor(kStand)->cycleEnabled;
  // Sit mode resolution + legacy sync.
  AoSet sits;
  sits.overrideSits = true;
  AoSet smart = sits.withSitOverrideMode(
      SitMode::kSmart);
  bool sitOk =
      sits.resolvedSitOverrideMode() ==
          SitMode::kAlways &&
      AoSet{}.resolvedSitOverrideMode() ==
          SitMode::kOff &&
      smart.resolvedSitOverrideMode() ==
          SitMode::kSmart &&
      !smart.overrideSits &&
      sitModeFromKey(" smart ") == SitMode::kSmart &&
      !sitModeFromKey("bogus") &&
      !sitModeFromKey("  ");
  // Reorder: real move + no-ops.
  AoSet ordered;
  ordered.animNames[kStand] = {"a", "b", "c"};
  AoSet moved =
      ordered.withAnimationMoved(kStand, 0, 2);
  bool moveOk =
      moved.animNames[kStand] ==
          std::vector<std::string>{"b", "c", "a"} &&
      ordered.withAnimationMoved(kStand, 1, 1)
              .animNames[kStand] ==
          ordered.animNames[kStand] &&
      ordered.withAnimationMoved(kStand, 0, 9)
              .animNames[kStand] ==
          ordered.animNames[kStand];
  // Codec round-trip with extension.
  AoSet set;
  set.id = "s1";
  set.name = "Main";
  set.standCycleSeconds = 45;
  set.yieldToHudAo = true;
  set.mouselookStandDisable = true;
  set = set.withSitOverrideMode(SitMode::kSmart);
  set = set
            .withSlotConfig(
                kWalk, SlotConfig{true, true, 12})
            .value_or(set);
  auto enc = p.encodeSet(set);
  bool encOk =
      enc.valid && enc.lines.size() == 2 &&
      enc.lines[0] ==
          "set|s1|Main|45|false|false|true|true|"
          "SMART" &&
      enc.lines[1] == "slotcfg|s1|WALK|true|true|12";
  auto dec = p.decodeSet(enc.lines);
  bool roundTripOk =
      dec.valid && dec.skippedLines == 0 &&
      dec.set.resolvedSitOverrideMode() ==
          SitMode::kSmart &&
      dec.set.yieldToHudAo &&
      dec.set.mouselookStandDisable &&
      dec.set.slotConfigFor(kWalk)->cycleSeconds ==
          12 &&
      dec.set.slotConfigFor(kWalk)->cycleEnabled;
  // Legacy decode + skipped slotcfg lines.
  auto legacyDec = p.decodeSet(
      {"slotcfg|s1|WALK|true|true|12",
       "set|s1|Main|45|true|true",
       "slotcfg|s1|FALL|true|true|12",
       "slotcfg|s1|WALK|yes|true|12",
       "slotcfg|other|WALK|true|true|12"});
  bool legacyOk =
      legacyDec.valid &&
      legacyDec.skippedLines == 4 &&
      legacyDec.set.resolvedSitOverrideMode() ==
          SitMode::kAlways &&
      !legacyDec.set.yieldToHudAo &&
      !legacyDec.set.slotConfigs[kWalk] &&
      legacyDec.set.slotConfigFor(kStand)
          ->randomize;
  // Unknown sit mode falls back to legacy.
  auto bogusMode = p.decodeSet(
      {"set|s2|Main|45|false|true|false|false|"
       "BOGUS"});
  bool bogusOk =
      bogusMode.valid &&
      bogusMode.set.resolvedSitOverrideMode() ==
          SitMode::kAlways;
  // c826 canonical round-trip: legacy
  // (absent mode) both booleans, explicit
  // OFF/ALWAYS canonicalize, SMART stays.
  bool canonicalOk = true;
  for (bool sitsFlag : {false, true}) {
    AoSet legacySet;
    legacySet.id = "s1";
    legacySet.name = "Main";
    legacySet.overrideSits = sitsFlag;
    Policy lp;
    auto le = lp.encodeSet(legacySet);
    auto ld = lp.decodeSet(le.lines);
    canonicalOk = canonicalOk && le.valid &&
        ld.valid && !ld.set.sitOverrideMode &&
        ld.set.overrideSits == sitsFlag &&
        ld.set.resolvedSitOverrideMode() ==
            legacySet.resolvedSitOverrideMode();
  }
  for (SitMode m :
       {SitMode::kOff, SitMode::kAlways}) {
    AoSet explicitSet;
    explicitSet.id = "s1";
    explicitSet.name = "Main";
    explicitSet =
        explicitSet.withSitOverrideMode(m);
    Policy ep;
    auto ee = ep.encodeSet(explicitSet);
    auto ed = ep.decodeSet(ee.lines);
    canonicalOk = canonicalOk && ee.valid &&
        ed.valid && !ed.set.sitOverrideMode &&
        ed.set.resolvedSitOverrideMode() == m &&
        ed.set.overrideSits ==
            (m == SitMode::kAlways);
  }
  canonicalOk = canonicalOk &&
      dec.set.sitOverrideMode ==
          std::optional<SitMode>(SitMode::kSmart) &&
      !legacyDec.set.sitOverrideMode &&
      !bogusMode.set.sitOverrideMode;
  int64_t encoded = p.encodedCount();
  p.teardown();
  auto after = p.encodeSet(set);
  return kCycle == 825 && kDecisions == 4 &&
         kSlotCount == 13 && deriveOk && clampOk &&
         sitOk && moveOk && encOk && roundTripOk &&
         legacyOk && bogusOk && canonicalOk &&
         encoded == 1 &&
         std::strcmp(kDialogName,
                     "ao_drawer_dialog") == 0 &&
         p.encodedCount() == 0 && !after.valid;
}

inline bool aoSitCanonicalOk826() {
  return aoPerSlotOk825();
}

}  // namespace linkpoint::aoperslot
