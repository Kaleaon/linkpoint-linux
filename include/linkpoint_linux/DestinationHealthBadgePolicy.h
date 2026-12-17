/* DestinationHealthBadgePolicy.h -- mirror cycle
 * 711 (Linux). Newest Android 9235d34d..b8da91cc
 * is one commit sorting login_disconnect_
 * acknowledge into catalog order in 11 locales --
 * no genuine contract. Queued parity advanced:
 * Apple 09a704a1 "health badge at destination
 * rows" (G-692 catch-up). Linux c692 already has
 * the verdict + badgeShown, but no destination-
 * row host: proven verdicts badge Destination
 * Guide + Teleport History rows (icon + catalog
 * label, never colour alone); unknown held data
 * renders NO badge. Same held map data + 120 s
 * freshness bound as the dispatch pre-check;
 * capacity is never held, so Full is never
 * claimed from map data alone. Guide rows use
 * the parsed destination region; history rows
 * the entry region, visual only (row button
 * keeps its existing accessible label).
 * Landmark rows: no badge (no landmark region
 * data held -- Apple catch-up, not invented).
 *
 * Linux translation (Qt6 desktop, mouse+keyboard,
 * resizable, AT-SPI): badge is a non-focusable
 * QLabel chip in the row (objectName below),
 * icon + text, capsule padding 8x3, caption
 * size; history badge hidden from AT-SPI so the
 * row button label is unchanged. Qt6/moc mount
 * + base .so map-block feed pending U-66,
 * contract only; no protocol invented, no new
 * fetch -- held data only, never fabricated.
 *
 * D-C711-1 held-map verdict (never Full),
 * D-C711-2 badge plan (icon+label, tint, keys),
 * D-C711-3 row host (guide/history/landmark),
 * D-C711-4 consumer/counters/status/teardown.
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include "linkpoint_linux/TeleportRecoveryPolicy.h"

namespace linkpoint::desthealthbadge {

using Verdict = teleportrecovery::Verdict;
inline constexpr int kCycle = 711;
inline constexpr int kDecisions = 4;
inline constexpr int64_t kMaxAgeMs =
    teleportrecovery::kStaleAfterMs;  // 120000
inline constexpr const char* kStatusObjectName =
    "destination_health_badge_status";
inline constexpr const char* kStatusKey =
    "shell.teleport.destination_health_badge_status";
inline constexpr const char* kBadgeObjectName =
    "teleport-region-health-badge";
inline constexpr int kPaddingHPx = 8;
inline constexpr int kPaddingVPx = 3;

inline std::string trim(const std::string& s) {
  size_t b = s.find_first_not_of(" \t\n\r");
  if (b == std::string::npos) return "";
  size_t e = s.find_last_not_of(" \t\n\r");
  return s.substr(b, e - b + 1);
}
inline bool isBlank(const std::string& s) {
  return trim(s).empty();
}

/* ---- D-C711-1: held-map verdict ---- */
/* One held map block. Deliberately NO capacity
 * field: map data never holds capacity, so this
 * path can never produce Full (Apple verbatim). */
struct HeldMapBlock {
  std::string region;
  bool presenceKnown = false;
  bool regionOnline = false;
  int64_t ageMs = 0;
  int agentCount = -1;  // held, never sufficient
};
inline bool fresh(const HeldMapBlock& b) {
  return b.ageMs >= 0 && b.ageMs <= kMaxAgeMs;
}
/* Unknown for blank region, no block, region
 * mismatch, unknown presence, or stale data.
 * ClientOffline/Unreachable are dispatch states,
 * never destination verdicts -- not produced. */
inline Verdict healthFor(
    const std::string& region,
    const std::optional<HeldMapBlock>& block) {
  if (isBlank(region) || !block) return Verdict::Unknown;
  if (trim(block->region) != trim(region))
    return Verdict::Unknown;
  if (!block->presenceKnown || !fresh(*block))
    return Verdict::Unknown;
  return block->regionOnline ? Verdict::Online
                              : Verdict::Offline;
}
inline bool showsDestinationBadge(Verdict v) {
  return v == Verdict::Online || v == Verdict::Full ||
         v == Verdict::Offline;
}

/* ---- D-C711-2: badge plan ---- */
inline const char* labelKey(Verdict v) {
  switch (v) {
    case Verdict::Online:
      return "teleport.region.health.online";
    case Verdict::Full:
      return "teleport.region.health.full";
    case Verdict::Offline:
      return "teleport.region.health.offline";
    default: return "teleport.region.health.unknown";
  }
}
inline const char* tintName(Verdict v) {
  switch (v) {
    case Verdict::Online: return "green";
    case Verdict::Full: return "orange";
    case Verdict::Offline: return "red";
    default: return "secondary";
  }
}
struct BadgePlan {
  bool shown = false;
  Verdict verdict = Verdict::Unknown;
  std::string icon;      // empty when hidden
  std::string labelKey;  // empty when hidden
  std::string tint = "secondary";
  bool iconPlusLabel = false;   // never colour alone
  bool colourAlone = false;
  bool focusable = false;       // chip, not a control
  int paddingH = kPaddingHPx;
  int paddingV = kPaddingVPx;
};
inline BadgePlan badgePlan(Verdict v) {
  BadgePlan p;
  p.verdict = v;
  p.tint = tintName(v);
  if (!showsDestinationBadge(v)) return p;
  p.shown = true;
  p.icon = teleportrecovery::badgeIcon(v);
  p.labelKey = labelKey(v);
  p.iconPlusLabel = true;
  return p;
}

/* ---- D-C711-3: row host ---- */
enum class RowKind { Guide, History, Landmark };
struct Row {
  RowKind kind = RowKind::Guide;
  std::string parsedRegion;  // guide: parsed dest
  std::string entryRegion;   // history: entry name
  bool hasParsedDestination = false;
};
struct RowPlan {
  BadgePlan badge;
  std::string region;  // region actually consulted
  bool consulted = false;
  bool visualOnly = false;
  bool rowButtonLabelUnchanged = true;
  bool badgeExposedToAt = false;
};
inline RowPlan rowPlan(
    const Row& row,
    const std::optional<HeldMapBlock>& block) {
  RowPlan p;
  if (row.kind == RowKind::Landmark) return p;
  if (row.kind == RowKind::Guide) {
    if (!row.hasParsedDestination) return p;
    p.region = trim(row.parsedRegion);
  } else {
    p.region = trim(row.entryRegion);
    p.visualOnly = true;  // Apple: visual only there
  }
  if (p.region.empty()) return p;
  p.consulted = true;
  p.badge = badgePlan(healthFor(p.region, block));
  p.badgeExposedToAt =
      p.badge.shown && !p.visualOnly;
  return p;
}

/* ---- D-C711-4: consumer ---- */
class Consumer {
 public:
  /* Replace held map blocks (shell-fed). Duplicate
   * region: last wins. Blank-region blocks dropped. */
  void setHeldBlocks(std::vector<HeldMapBlock> blocks) {
    if (tornDown_) return;
    blocks_.clear();
    for (auto& b : blocks) {
      if (isBlank(b.region)) continue;
      bool replaced = false;
      for (auto& e : blocks_)
        if (trim(e.region) == trim(b.region)) {
          e = b; replaced = true; break;
        }
      if (!replaced) blocks_.push_back(b);
    }
  }
  std::optional<HeldMapBlock> blockFor(
      const std::string& region) const {
    for (const auto& b : blocks_)
      if (trim(b.region) == trim(region)) return b;
    return std::nullopt;
  }
  Verdict regionHealth(const std::string& region) {
    Verdict v = healthFor(region, blockFor(region));
    if (v == Verdict::Unknown) unknown_++;
    return v;
  }
  RowPlan badgeForRow(const Row& row) {
    std::string region =
        row.kind == RowKind::Guide
            ? row.parsedRegion : row.entryRegion;
    RowPlan p = rowPlan(row, blockFor(region));
    if (p.badge.shown) shown_++;
    else hidden_++;
    if (p.consulted &&
        p.badge.verdict == Verdict::Unknown)
      unknown_++;
    return p;
  }
  /* Grid/session boundary: held map data from the
   * old grid must never badge the new one. */
  void gridSwitched() { blocks_.clear(); }
  size_t heldCount() const { return blocks_.size(); }
  long long shown() const { return shown_; }
  long long hidden() const { return hidden_; }
  long long unknown() const { return unknown_; }
  std::string status() const {
    return std::string(kStatusKey) + " shown=" +
           std::to_string(shown_) + " hidden=" +
           std::to_string(hidden_) + " unknown=" +
           std::to_string(unknown_);
  }
  void teardown() {
    tornDown_ = true;
    blocks_.clear();
    shown_ = hidden_ = unknown_ = 0;
  }
  bool tornDown() const { return tornDown_; }

 private:
  std::vector<HeldMapBlock> blocks_;
  long long shown_ = 0, hidden_ = 0, unknown_ = 0;
  bool tornDown_ = false;
};

inline bool destinationHealthBadgeOk711() {
  Consumer c;
  if (c.regionHealth("Ahern") != Verdict::Unknown)
    return false;
  HeldMapBlock b;
  b.region = "Ahern"; b.presenceKnown = true;
  b.regionOnline = true; b.agentCount = 999;
  c.setHeldBlocks({b});
  Row guide;
  guide.hasParsedDestination = true;
  guide.parsedRegion = "Ahern";
  auto p = c.badgeForRow(guide);
  return p.badge.shown &&
         p.badge.verdict == Verdict::Online &&
         p.badge.iconPlusLabel && !p.badge.colourAlone;
}

}  // namespace linkpoint::desthealthbadge
