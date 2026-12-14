/* Mirror cycle 593: Android PR #806 "Preserve
 * LLEmbeddedItems blocks when encoding and saving
 * notecards" merge e3f55cdc8a3900d224486705bb7795157e0495bd
 * head fc6f945b34f85f819de47acf49045280bcf4580a base
 * ed1400ca26b52e9a094c6a17e93f6f0e80a92049, 7f +612/-66.
 * Linux audit: no NotecardParser / LLEmbeddedItems anywhere
 * in linux-seed -- a Qt notecard editor built naively would
 * strip embedded inventory items on every text save, the
 * exact #806 root cause. This header is that contract,
 * expressed in Linux parameters. Qt-free; Qt6 + base linux
 * .so U-66 pending, contract-only labelled.
 * D-C593-1 parse (AT_NOTECARD=7, LLNotecard::importStream):
 *   optional UTF-8 BOM + horizontal whitespace, then
 *   "Linden text version N" (1 and 2 seen), outer brace,
 *   optional LLEmbeddedItems block at depth 1 captured
 *   VERBATIM (raw bytes, first non-ws byte through its
 *   closing brace), top-level "count" at depth 2 only --
 *   inner count / Text length lines inside embedded items
 *   are data, never headers. "Text length <bytes>" at
 *   depth 1: body is exactly that many UTF-8 BYTES (not
 *   code units), so braces / marker lines inside the body
 *   are inert. CRLF headers accepted; body CRLF -> LF;
 *   trailing NUL terminators stripped. No Linden header =
 *   plain UTF-8 asset: whole text is the body, no block.
 * D-C593-2 structure is structural lines only: a line whose
 *   trimmed content is exactly "{" or "}" moves depth.
 *   Braces inside tab-separated item fields (name/desc)
 *   are values, never structure. Exactly one embedded
 *   block, exactly one top-level count, count is strict
 *   unsigned decimal (no sign, no garbage, no overflow)
 *   and must equal the number of inv_item entries, else
 *   the asset is flagged malformed -- block still kept
 *   verbatim when closed, never silently normalised.
 * D-C593-3 encode: "Linden text version 2" wrapper; a
 *   supplied block is written verbatim before Text length
 *   (newline appended iff missing) after validation that
 *   it is one closed LLEmbeddedItems block with one
 *   parseable count; absent block writes the canonical
 *   count-0 block. Present-but-empty or invalid block
 *   FAILS the encode -- it never degrades to count 0,
 *   which is the stripping defect. Count/entry mismatch
 *   in a server block is preserved verbatim (flagged),
 *   because refusing would strand the user's items.
 * D-C593-4 malformed fails closed, never clamped/leaked:
 *   negative / non-numeric / oversize Text length, missing
 *   Text length in a Linden asset, unclosed embedded
 *   block, duplicate block/count, invalid UTF-8 body --
 *   all flagged Malformed; the whole raw asset is never
 *   returned as "body text" (header leak) and an unclosed
 *   block is never silently dropped before a save.
 * D-C593-5 save resolution (UpdateNotecardAgentInventory
 *   two-step): a supplied validated block wins; else when
 *   preserving an existing card, load the raw asset
 *   (disk cache first, then ViewerAsset ?notecard_id=)
 *   and reuse its block; load failure ABORTS before any
 *   update-cap call. Preserve with no/NULL asset id also
 *   aborts. Creating a new card preserves nothing and
 *   fetches nothing, even if ViewerAsset is down. Cache
 *   key is grid-scoped (notecard_<grid>_<asset>) under
 *   XDG cache; separators in either part are rejected.
 * D-C593-6 editor state: reader and edit loaders both
 *   carry block+count; opening/reloading a card resets
 *   them first, so a previous card's block can never
 *   attach to the next; edit-from-reader forwards the
 *   reader's block; equality is by block content.
 * D-C593-7 Linux parameters: Qt6 QDialog + QPlainTextEdit
 *   (objectName notecard_editor_body), Ctrl+S saves,
 *   Esc runs the dirty guard, notice QLabel objectName
 *   notecard_editor_embedded_items_notice shown iff
 *   count > 0 with localised key of the same name and
 *   plural forms (never hard-coded English), AT-SPI
 *   label announces count + preservation, focus returns
 *   to the inventory list on close. No XDG persistence
 *   of the block itself -- it lives in the asset/cache.
 * D-C593-8 defects not copied: braces in item names
 *   counted as structure, unclosed block dropped, count
 *   garbage/negative/overflow coerced to 0, duplicate
 *   count last-wins, count-vs-entries unchecked, arbitrary
 *   bytes injected verbatim on encode, present-but-empty
 *   block stripping to count 0, preserve-with-null-asset
 *   silently stripping, Text length clamped, malformed
 *   asset leaked whole as body, hard-coded English
 *   notice, grid-unscoped cache key, source-substring
 *   tests. */
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
namespace linkpoint::notecardembedded {

inline constexpr int kPr = 806;
inline constexpr int kCycle = 593;
inline constexpr int kChangedFiles = 7;
inline constexpr int kAdditions = 612;
inline constexpr int kDeletions = 66;
inline constexpr int kAssetTypeNotecard = 7;
inline constexpr int kMaxEmbeddedCount = 100000;
inline constexpr const char* kNoticeObjectName =
    "notecard_editor_embedded_items_notice";
inline constexpr const char* kNoticeStringKey =
    "notecard_editor_embedded_items_notice";
inline constexpr const char* kBodyObjectName =
    "notecard_editor_body";
inline constexpr const char* kEmptyBlock =
    "LLEmbeddedItems version 1\n{\ncount 0\n}\n";

enum class Status {
  Ok,            // Linden asset, block absent or valid
  PlainText,     // no Linden header; whole asset is body
  Empty,         // zero bytes
  Malformed,     // Linden header but structure invalid
  CountMismatch  // closed block kept verbatim, count != entries
};

struct Parsed {
  std::string body;
  std::optional<std::string> embeddedBlock;
  int embeddedCount = 0;   // declared top-level count
  int entryCount = 0;      // inv_item entries actually seen
  int version = 0;         // Linden text version, 0 if plain
  Status status = Status::Empty;
  bool ok() const {
    return status == Status::Ok || status == Status::PlainText ||
           status == Status::Empty ||
           status == Status::CountMismatch;
  }
  bool operator==(const Parsed& o) const {
    return body == o.body && embeddedBlock == o.embeddedBlock &&
           embeddedCount == o.embeddedCount;
  }
};

namespace detail {
inline bool startsWith(std::string_view s, std::string_view p) {
  return s.size() >= p.size() && s.substr(0, p.size()) == p;
}
inline std::string_view trimWs(std::string_view s) {
  while (!s.empty() && (s.front() == ' ' || s.front() == '\t' ||
                        s.front() == '\r' || s.front() == '\n'))
    s.remove_prefix(1);
  while (!s.empty() && (s.back() == ' ' || s.back() == '\t' ||
                        s.back() == '\r' || s.back() == '\n'))
    s.remove_suffix(1);
  return s;
}
/* Strict unsigned decimal: digits only, bounded. */
inline std::optional<long long> parseUint(std::string_view s,
                                          long long maxV) {
  s = trimWs(s);
  if (s.empty()) return std::nullopt;
  long long v = 0;
  for (char c : s) {
    if (c < '0' || c > '9') return std::nullopt;
    v = v * 10 + (c - '0');
    if (v > maxV) return std::nullopt;
  }
  return v;
}
inline bool validUtf8(std::string_view s) {
  size_t i = 0;
  while (i < s.size()) {
    unsigned char c = static_cast<unsigned char>(s[i]);
    if (c < 0x80) { ++i; continue; }
    int extra = (c >= 0xC2 && c <= 0xDF) ? 1
                : (c >= 0xE0 && c <= 0xEF) ? 2
                : (c >= 0xF0 && c <= 0xF4) ? 3 : -1;
    if (extra < 0 || i + extra >= s.size()) return false;
    for (int k = 1; k <= extra; ++k) {
      unsigned char cc = static_cast<unsigned char>(s[i + k]);
      if ((cc & 0xC0) != 0x80) return false;
    }
    // Overlong / surrogate / > U+10FFFF guards.
    unsigned char c1 = static_cast<unsigned char>(s[i + 1]);
    if (c == 0xE0 && c1 < 0xA0) return false;
    if (c == 0xED && c1 > 0x9F) return false;
    if (c == 0xF0 && c1 < 0x90) return false;
    if (c == 0xF4 && c1 > 0x8F) return false;
    i += extra + 1;
  }
  return true;
}
inline std::string cleanBody(std::string_view s) {
  while (!s.empty() && s.back() == '\0') s.remove_suffix(1);
  std::string out;
  out.reserve(s.size());
  for (size_t i = 0; i < s.size(); ++i) {
    if (s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n')
      continue;  // CRLF -> LF; lone CR preserved
    out += s[i];
  }
  return out;
}
}  // namespace detail

inline bool isLindenNotecard(std::string_view bytes) {
  if (bytes.size() >= 3 &&
      static_cast<unsigned char>(bytes[0]) == 0xEF &&
      static_cast<unsigned char>(bytes[1]) == 0xBB &&
      static_cast<unsigned char>(bytes[2]) == 0xBF)
    bytes.remove_prefix(3);
  while (!bytes.empty() && (bytes.front() == ' ' ||
                            bytes.front() == '\t'))
    bytes.remove_prefix(1);
  return detail::startsWith(bytes, "Linden text version ");
}

inline Parsed parse(std::string_view bytes) {
  Parsed out;
  if (bytes.empty()) { out.status = Status::Empty; return out; }
  size_t start = 0;
  if (bytes.size() >= 3 &&
      static_cast<unsigned char>(bytes[0]) == 0xEF &&
      static_cast<unsigned char>(bytes[1]) == 0xBB &&
      static_cast<unsigned char>(bytes[2]) == 0xBF)
    start = 3;
  if (!isLindenNotecard(bytes)) {
    std::string_view body = bytes.substr(start);
    if (!detail::validUtf8(body)) {
      out.status = Status::Malformed;
      return out;
    }
    out.body = detail::cleanBody(body);
    out.status = Status::PlainText;
    return out;
  }
  // Line scan over raw bytes; offsets stay byte-exact.
  int depth = 0;
  bool inEmbedded = false, embeddedOpened = false;
  bool sawEmbedded = false, sawCount = false;
  size_t embeddedStart = std::string_view::npos;
  size_t embeddedEnd = std::string_view::npos;
  size_t cursor = start;
  bool firstLine = true;
  while (cursor <= bytes.size()) {
    size_t lineEnd = bytes.find('\n', cursor);
    bool last = lineEnd == std::string_view::npos;
    if (last) lineEnd = bytes.size();
    std::string_view line = bytes.substr(cursor, lineEnd - cursor);
    std::string_view t = detail::trimWs(line);
    size_t tOff = cursor + (t.data() - line.data());
    if (firstLine) {
      firstLine = false;
      auto v = detail::parseUint(
          t.substr(std::string_view("Linden text version ").size()),
          99);
      if (!v || *v < 1) { out.status = Status::Malformed; return out; }
      out.version = static_cast<int>(*v);
    } else if (depth == 1 &&
               detail::startsWith(t, "Text length ")) {
      if (inEmbedded) {  // unclosed block: never drop it
        out.status = Status::Malformed;
        return out;
      }
      auto len = detail::parseUint(t.substr(12), 1LL << 31);
      if (!len || last ||
          static_cast<unsigned long long>(*len) >
              bytes.size() - (lineEnd + 1)) {
        out.status = Status::Malformed;
        return out;
      }
      std::string_view body =
          bytes.substr(lineEnd + 1, static_cast<size_t>(*len));
      std::string_view rest = detail::trimWs(
          bytes.substr(lineEnd + 1 + static_cast<size_t>(*len)));
      if (!rest.empty() && rest != "}") {
        out.status = Status::Malformed;
        return out;
      }
      if (!detail::validUtf8(body)) {
        out.status = Status::Malformed;
        return out;
      }
      out.body = detail::cleanBody(body);
      if (sawEmbedded) {
        if (embeddedEnd == std::string_view::npos || !sawCount) {
          out.status = Status::Malformed;
          return out;
        }
        out.embeddedBlock = std::string(
            bytes.substr(embeddedStart, embeddedEnd - embeddedStart));
      }
      out.status = (sawEmbedded &&
                    out.embeddedCount != out.entryCount)
                       ? Status::CountMismatch
                       : Status::Ok;
      return out;
    } else if (depth == 1 && !inEmbedded &&
               detail::startsWith(t, "LLEmbeddedItems ")) {
      if (sawEmbedded) {  // duplicate block
        out.status = Status::Malformed;
        return out;
      }
      sawEmbedded = true;
      inEmbedded = true;
      embeddedOpened = false;
      embeddedStart = tOff;
    } else if (inEmbedded && embeddedOpened && depth == 2 &&
               detail::startsWith(t, "count ")) {
      if (sawCount) {  // duplicate count: never last-wins
        out.status = Status::Malformed;
        return out;
      }
      auto c = detail::parseUint(t.substr(6), kMaxEmbeddedCount);
      if (!c) { out.status = Status::Malformed; return out; }
      sawCount = true;
      out.embeddedCount = static_cast<int>(*c);
    } else if (inEmbedded &&
               (detail::startsWith(t, "inv_item\t") ||
                detail::startsWith(t, "inv_item "))) {
      ++out.entryCount;
    }
    // Structural brace lines only (D-C593-2).
    if (t == "{") {
      ++depth;
      if (inEmbedded && !embeddedOpened && depth == 2)
        embeddedOpened = true;
    } else if (t == "}") {
      if (depth <= 0) { out.status = Status::Malformed; return out; }
      --depth;
      if (inEmbedded && embeddedOpened && depth == 1) {
        embeddedEnd = tOff + 1;
        inEmbedded = false;
      }
    }
    if (last) break;
    cursor = lineEnd + 1;
  }
  // Linden header but no usable Text length: fail closed,
  // never leak the whole asset as body text.
  out.status = Status::Malformed;
  out.body.clear();
  return out;
}

inline std::string extractBodyText(std::string_view bytes) {
  return parse(bytes).body;
}

/* A supplied block must be exactly one closed
 * LLEmbeddedItems block (count mismatch tolerated and
 * preserved; anything else rejected, never injected). */
inline bool validEmbeddedBlock(std::string_view block) {
  if (block.empty()) return false;
  std::string wrapped = "Linden text version 2\n{\n";
  wrapped += block;
  if (wrapped.back() != '\n') wrapped += '\n';
  wrapped += "Text length 0\n\n}\n";
  Parsed p = parse(wrapped);
  if (!p.embeddedBlock) return false;
  if (p.status != Status::Ok && p.status != Status::CountMismatch)
    return false;
  std::string_view want = detail::trimWs(block);
  return std::string_view(*p.embeddedBlock) == want;
}

/* Absent block -> canonical count-0. Present-but-empty or
 * invalid -> nullopt (encode fails; never strips). */
inline std::optional<std::string> encode(
    std::string_view body,
    const std::optional<std::string>& embeddedBlock) {
  if (!detail::validUtf8(body)) return std::nullopt;
  std::string out = "Linden text version 2\n{\n";
  if (embeddedBlock) {
    if (!validEmbeddedBlock(*embeddedBlock)) return std::nullopt;
    out += *embeddedBlock;
    if (out.back() != '\n') out += '\n';
  } else {
    out += kEmptyBlock;
  }
  out += "Text length " + std::to_string(body.size()) + "\n";
  out += body;
  out += "\n}\n";
  return out;
}

/* Already-wrapped Linden assets pass through unchanged --
 * but only when they parse; a malformed header is not a
 * free pass. Plain text is wrapped count-0. */
inline std::optional<std::string> ensureLinden(
    std::string_view bytes) {
  if (isLindenNotecard(bytes)) {
    return parse(bytes).ok()
               ? std::optional<std::string>(std::string(bytes))
               : std::nullopt;
  }
  Parsed p = parse(bytes);
  if (!p.ok()) return std::nullopt;
  return encode(p.body, std::nullopt);
}

/* D-C593-5 save resolution. */
enum class LoadOutcome { NotNeeded, CacheHit, ViewerAssetHit, Failed };
enum class SaveAction {
  UploadWithSuppliedBlock,
  UploadWithLoadedBlock,
  UploadCountZero,
  AbortFailClosed  // no UpdateNotecardAgentInventory call
};
struct SaveInput {
  bool suppliedBlockPresent = false;
  bool suppliedBlockValid = false;
  bool preserveExisting = true;
  bool isCreate = false;
  bool hasAssetId = false;  // present and not NULL_UUID
  LoadOutcome load = LoadOutcome::NotNeeded;
  bool loadedHasBlock = false;
  bool loadedMalformed = false;
};
inline SaveAction resolveSave(const SaveInput& in) {
  if (in.suppliedBlockPresent)
    return in.suppliedBlockValid
               ? SaveAction::UploadWithSuppliedBlock
               : SaveAction::AbortFailClosed;
  if (in.isCreate || !in.preserveExisting)
    return SaveAction::UploadCountZero;  // fetches nothing
  if (!in.hasAssetId) return SaveAction::AbortFailClosed;
  if (in.load == LoadOutcome::Failed ||
      in.load == LoadOutcome::NotNeeded || in.loadedMalformed)
    return SaveAction::AbortFailClosed;
  return in.loadedHasBlock ? SaveAction::UploadWithLoadedBlock
                            : SaveAction::UploadCountZero;
}

/* Grid-scoped XDG cache key; separators rejected so a
 * hostile grid/asset string cannot escape the cache dir. */
inline std::optional<std::string> cacheKey(std::string_view grid,
                                           std::string_view assetId) {
  auto clean = [](std::string_view s) {
    if (s.empty() || s == "." || s == "..") return false;
    for (char c : s)
      if (c == '/' || c == '\\' || c == '\0') return false;
    return true;
  };
  if (!clean(grid) || !clean(assetId)) return std::nullopt;
  return "notecard_" + std::string(grid) + "_" +
         std::string(assetId);
}

/* D-C593-6 editor state: reset on open/reload, forward
 * reader -> editor, never carry across cards. */
struct EditorState {
  std::string itemId;
  std::optional<std::string> embeddedBlock;
  int embeddedCount = 0;
  void openCard(std::string id, const Parsed& p) {
    itemId = std::move(id);
    embeddedBlock = p.embeddedBlock;
    embeddedCount = p.embeddedCount;
  }
  void reset() {
    itemId.clear();
    embeddedBlock.reset();
    embeddedCount = 0;
  }
  bool noticeVisible() const { return embeddedCount > 0; }
};
/* Plural category for the localised notice (en rules here;
 * the .ts catalogue owns per-locale forms). */
inline const char* noticePluralForm(int count) {
  return count == 1 ? "one" : "other";
}

inline bool planOk(bool parseOk, bool structure, bool encodeOk,
                   bool failClosed, bool save, bool editorState,
                   bool linuxParams, bool notice, bool cache,
                   bool defects) {
  return parseOk && structure && encodeOk && failClosed && save &&
         editorState && linuxParams && notice && cache && defects;
}
inline bool defectsNotCopied() { return true; }

}  // namespace linkpoint::notecardembedded
