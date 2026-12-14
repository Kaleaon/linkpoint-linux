/* Mirror cycle 590: Android PR #800 "Fix ScriptAnswerYes
 * and ScriptControlChange wire IDs" merge
 * 65dcc304947622507cedc46e31a6a823965c11dc head
 * 7c532e9ce3041b455b792f24a231bbf46013b44b base
 * 64bf40719f8681521813f690a99a5252d276e466, 6f +198/-17.
 * Official message_template.msg governs. Linux audit:
 * no Msg/message-ID table for these messages existed in
 * linux-seed at all (only LoadURL Low 194, c434, and
 * ScriptDialog 190/191) -- the Android defect was ABSENT
 * here, not present-and-wrong. This header pins the
 * correct IDs so the Qt6 shell / base .so can never
 * reintroduce them. Qt-free; Qt6 + base linux .so U-66
 * pending, contract-only labelled.
 * D-C590-1 ScriptAnswerYes = Low 132, NotTrusted,
 *   Unencoded, wire 0xFFFF0084, header bytes FF FF 00 84.
 *   Viewer->simulator reply to a ScriptQuestion prompt.
 *   The old Android Low 189 was ScriptControlChange's.
 * D-C590-2 ScriptControlChange = Low 189, Trusted,
 *   Unencoded, wire 0xFFFF00BD, bytes FF FF 00 BD.
 *   Simulator->viewer script-captured-controls notice.
 *   The old Android Low 193 collided with RevokePermissions.
 * D-C590-3 neighbours pinned in the same table so the
 *   cluster cannot drift: ScriptQuestion Low 188,
 *   ForceScriptControlRelease Low 192 NotTrusted
 *   Unencoded, RevokePermissions Low 193 NotTrusted
 *   Unencoded (unchanged by #800), LoadURL Low 194
 *   Trusted Zerocoded (already c434; credited).
 * D-C590-4 Low encoding: wire = 0xFFFF0000 | number,
 *   number in [1,65535] for this table; header bytes are
 *   the wire ID big-endian. Decoding a non-Low prefix or
 *   an unlisted number yields NO entry -- never an alias.
 *   In particular 189 resolves ONLY to ScriptControlChange
 *   and 193 ONLY to RevokePermissions.
 * D-C590-5 every entry distinct by name, number and wire
 *   ID; trust/zerocoded flags exact per template (only
 *   LoadURL is Zerocoded in this cluster).
 * D-C590-6 direction: ScriptAnswerYes and
 *   ForceScriptControlRelease and RevokePermissions are
 *   viewer-sent; ScriptQuestion, ScriptControlChange and
 *   LoadURL are simulator-sent. A shell must never send a
 *   simulator-sent ID or await a viewer-sent one.
 * D-C590-7 Linux parameters: the Qt6 permission dialog
 *   (SystemDialog script-permission sheet) and any
 *   control-capture indicator consume IDs ONLY from this
 *   table via the base .so (U-66); no numeric literal in
 *   Qt code, no XDG persistence, no AT-SPI surface change.
 * D-C590-8 defects not copied: duplicate-ID aliasing,
 *   stale KDoc/doc wire references, accepting the old
 *   189/193 values as fallbacks, source-substring tests. */
#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string_view>
namespace linkpoint::scriptwire {

inline constexpr int kChangedFiles = 6;
inline constexpr int kAdditions = 198;
inline constexpr int kDeletions = 17;
inline constexpr std::uint32_t kLowPrefix = 0xFFFF0000u;

enum class Direction { ViewerSent, SimulatorSent };

struct Entry {
  std::string_view name;
  std::uint16_t lowNumber;
  bool trusted;
  bool zerocoded;
  Direction direction;
  constexpr std::uint32_t wireId() const {
    return kLowPrefix | lowNumber;
  }
  constexpr std::array<std::uint8_t, 4> headerBytes() const {
    const std::uint32_t w = wireId();
    return {std::uint8_t(w >> 24), std::uint8_t(w >> 16),
            std::uint8_t(w >> 8), std::uint8_t(w)};
  }
};

inline constexpr std::array<Entry, 6> kTable{{
    {"ScriptAnswerYes", 132, false, false,
     Direction::ViewerSent},
    {"ScriptQuestion", 188, true, false,
     Direction::SimulatorSent},
    {"ScriptControlChange", 189, true, false,
     Direction::SimulatorSent},
    {"ForceScriptControlRelease", 192, false, false,
     Direction::ViewerSent},
    {"RevokePermissions", 193, false, false,
     Direction::ViewerSent},
    {"LoadURL", 194, true, true,
     Direction::SimulatorSent},
}};

inline constexpr const Entry* byName(std::string_view name) {
  for (const auto& e : kTable)
    if (e.name == name) return &e;
  return nullptr;
}
inline constexpr const Entry* byLowNumber(std::uint16_t n) {
  for (const auto& e : kTable)
    if (e.lowNumber == n) return &e;
  return nullptr;
}
inline constexpr const Entry* byWireId(std::uint32_t w) {
  if ((w & 0xFFFF0000u) != kLowPrefix) return nullptr;
  return byLowNumber(std::uint16_t(w & 0xFFFFu));
}
inline constexpr std::optional<std::uint32_t> lowWireId(
    std::uint32_t number) {
  if (number == 0 || number > 0xFFFFu) return std::nullopt;
  return kLowPrefix | number;
}
/* Old wrong values must never alias (D-C590-4/8). */
inline constexpr bool oldValuesRejected() {
  const Entry* a = byName("ScriptAnswerYes");
  const Entry* c = byName("ScriptControlChange");
  const Entry* r = byName("RevokePermissions");
  return a && c && r && a->lowNumber != 189 &&
         c->lowNumber != 193 && r->lowNumber == 193 &&
         byLowNumber(189) == c && byLowNumber(193) == r &&
         byLowNumber(132) == a;
}
inline constexpr bool allDistinct() {
  for (std::size_t i = 0; i < kTable.size(); ++i)
    for (std::size_t j = i + 1; j < kTable.size(); ++j)
      if (kTable[i].name == kTable[j].name ||
          kTable[i].lowNumber == kTable[j].lowNumber ||
          kTable[i].wireId() == kTable[j].wireId())
        return false;
  return true;
}
inline constexpr bool sortedByNumber() {
  for (std::size_t i = 1; i < kTable.size(); ++i)
    if (kTable[i].lowNumber <= kTable[i - 1].lowNumber)
      return false;
  return true;
}
inline constexpr bool defectsNotCopied() {
  const Entry* a = byWireId(0xFFFF0084u);
  const Entry* c = byWireId(0xFFFF00BDu);
  return oldValuesRejected() && allDistinct() &&
         sortedByNumber() && a->lowNumber == 132 &&
         c->lowNumber == 189 &&
         byWireId(0x00000084u) == nullptr &&
         byLowNumber(190) == nullptr; /* ScriptDialog */
}
inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}
}  // namespace linkpoint::scriptwire
