/* Mirror cycle 623: chat-log export representations.
 * Qt-free exact contract, Linux desktop (mouse+keyboard,
 * resizable multi-window, XDG dirs, QMimeData/QClipboard/
 * QDrag, Filament Vulkan over linkpoint-base
 * linuxX64/linuxArm64 .so C ABI) -- translation, never copy.
 * Origin: Apple 58538e2a..9984e75e, single commit 9984e75e
 * "Fix Appetize runtime layers: ChatLog export, l10n count,
 * HUD preset" (3f +9/-3, exact via PAT gh.py compare
 * GH_LIMIT=10000000). Substantive part: ChatLogStore.swift
 * ChatLogExportTransferable gains
 * DataRepresentation(exportedContentType: .plainText) {
 * Data(item.exportPlainText().utf8) } beside the existing
 * ProxyRepresentation exporting the String; the other two
 * files are test-only (.none disambiguation, coreKeys
 * 346->352). Credits c340 ChatLogStore (records, filter,
 * formatPlainTextExport, Save-dialog export).
 * Linux gap was real: export was one eager Save-dialog
 * destination -- no data/string representation pair, no
 * clipboard or drag-out payload, no laziness, filename, or
 * empty-export contract.
 *
 * D-C623-1: representations. Exactly two EXPORTED
 * representations, in Apple order: (0) plain-text DATA
 * (MIME text/plain;charset=utf-8, the .plainText UTType
 * equivalent) and (1) plain-text STRING proxy. Exported
 * only: no import representation is offered (a transcript
 * is never ingested back), and no other MIME type (no
 * text/html, no application/json) is advertised.
 * D-C623-2: lazy, formatted once. Building the export
 * snapshot (filtered records + account + channel labels)
 * and building menus/toolbars MUST NOT format. The first
 * representation request formats; both representations
 * then share those exact bytes (Apple's two closures each
 * call exportPlainText() -- a share target asking for both
 * formats twice; defect not copied). A changed filter or
 * new records make a NEW snapshot; a snapshot never
 * mutates under an open destination picker.
 * D-C623-3: Linux destinations. Save dialog (XDG documents
 * dir, data representation, suggested filename below),
 * clipboard (QMimeData carrying BOTH text/plain bytes and
 * QString text, so paste targets pick), drag-out (QDrag
 * with the same QMimeData; NO temp file and NO
 * text/uri-list -- dragging must not leak a filesystem
 * path or leave litter). Keyboard: Ctrl+S save-export,
 * Ctrl+Shift+C copy-export, both from the transcript
 * window; AT-SPI names come from the c340 catalogue.
 * D-C623-4: filename / empty / encoding. Suggested name
 * linkpoint-chat-log-<sanitized account>.txt (c340
 * sanitizeKey rule; blank -> default). Zero filtered
 * records still export the header-only text (Apple and
 * c340 both do) but the snapshot flags empty so the shell
 * can say so; it never silently exports the UNFILTERED
 * log instead. Bytes are UTF-8, LF line endings, no BOM;
 * byte length is the UTF-8 length, never the character
 * count.
 *
 * Defects not copied: (a) stale Apple comment claiming
 * formatting runs "inside ProxyRepresentation only" after
 * the data representation landed; (b) per-closure
 * reformatting, no memo; (c) no suggested filename (share
 * targets invent one); (d) exported-only direction and
 * empty-export behaviour unstated.
 */
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::chatlogexport {

inline constexpr int kCycle = 623;
inline constexpr int kRepresentationCount = 2;
inline constexpr const char* kOriginBase = "58538e2a";
inline constexpr const char* kOriginHead = "9984e75e";
inline constexpr const char* kMimeType = "text/plain;charset=utf-8";
inline constexpr const char* kFileExtension = ".txt";

enum class Representation { PlainTextData, PlainTextString };
enum class Destination { SaveDialog, Clipboard, DragOut };

inline std::vector<Representation> representations() {
  return {Representation::PlainTextData,
          Representation::PlainTextString};
}
inline bool offersImport() { return false; }
inline const char* mimeFor(Representation) { return kMimeType; }

/* Preferred representation per destination; clipboard and
 * drag carry both, save writes the data bytes. */
inline Representation preferredFor(Destination d) {
  return d == Destination::Clipboard
             ? Representation::PlainTextString
             : Representation::PlainTextData;
}
inline bool carriesBoth(Destination d) {
  return d != Destination::SaveDialog;
}
inline bool dragUsesUriList() { return false; }
inline bool dragWritesTempFile() { return false; }

/* c340 sanitizeKey, ASCII fold: trim, lowercase,
 * [^a-z0-9._-] -> '_', blank -> "default". */
inline std::string sanitizeAccount(const std::string& in) {
  std::size_t lo = 0, hi = in.size();
  while (lo < hi && static_cast<unsigned char>(in[lo]) <= 0x20) ++lo;
  while (hi > lo && static_cast<unsigned char>(in[hi - 1]) <= 0x20) --hi;
  std::string s;
  for (char ch : in.substr(lo, hi - lo)) {
    unsigned char c = static_cast<unsigned char>(ch);
    if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c + 32);
    bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
              c == '.' || c == '_' || c == '-';
    s += ok ? static_cast<char>(c) : '_';
  }
  if (s.empty()) return "default";
  return s;
}
inline std::string suggestedFileName(const std::string& account) {
  return "linkpoint-chat-log-" + sanitizeAccount(account) +
         kFileExtension;
}

/* Immutable snapshot; formatting is lazy and memoised.
 * The formatter is injected so this header stays Qt-free
 * and base-free: the shell passes lp_chatlog_format_
 * plain_text_export over the filtered records. */
struct Snapshot {
  std::size_t recordCount = 0;
  std::string accountLabel;
  std::string channelLabel = "All Channels";
  bool empty() const { return recordCount == 0; }
};

class LazyExport {
 public:
  explicit LazyExport(Snapshot snap) : snap_(std::move(snap)) {}
  const Snapshot& snapshot() const { return snap_; }
  bool formatted() const { return formatted_; }
  int formatCount() const { return formatCount_; }
  /* First request (either representation) formats once;
   * later requests return the shared bytes. */
  template <typename Formatter>
  const std::string& bytes(Formatter&& format) {
    if (!formatted_) {
      bytes_ = format(snap_);
      formatted_ = true;
      ++formatCount_;
    }
    return bytes_;
  }
  std::size_t byteLength() const { return bytes_.size(); }
  bool hasBom() const {
    return bytes_.size() >= 3 &&
           static_cast<unsigned char>(bytes_[0]) == 0xEF &&
           static_cast<unsigned char>(bytes_[1]) == 0xBB &&
           static_cast<unsigned char>(bytes_[2]) == 0xBF;
  }
  bool hasCrLf() const { return bytes_.find('\r') != std::string::npos; }

 private:
  Snapshot snap_;
  std::string bytes_;
  bool formatted_ = false;
  int formatCount_ = 0;
};

inline bool exportTransferOk() {
  auto reps = representations();
  if (reps.size() != 2 || reps[0] != Representation::PlainTextData ||
      reps[1] != Representation::PlainTextString)
    return false;
  if (offersImport() || dragUsesUriList() || dragWritesTempFile())
    return false;
  if (suggestedFileName("Alice Resident") !=
      "linkpoint-chat-log-alice_resident.txt")
    return false;
  if (suggestedFileName("  ") != "linkpoint-chat-log-default.txt")
    return false;
  LazyExport e(Snapshot{0, "Alice", "All Channels"});
  if (e.formatted() || !e.snapshot().empty()) return false;
  int calls = 0;
  auto fmt = [&](const Snapshot&) {
    ++calls;
    return std::string("# Linkpoint Chat Log\n# Entries: 0\n\n");
  };
  const std::string& a = e.bytes(fmt);
  const std::string& b = e.bytes(fmt);
  return calls == 1 && e.formatCount() == 1 && &a == &b &&
         !e.hasBom() && !e.hasCrLf();
}

}  // namespace linkpoint::chatlogexport
