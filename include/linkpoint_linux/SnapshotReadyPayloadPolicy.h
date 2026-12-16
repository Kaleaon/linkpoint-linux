/* SnapshotReadyPayloadPolicy.h — mirror cycle 664.
 * Lifecycle follow-up to c663 SnapshotRendererConsumer:
 * a Ready payload was retained in memory only, with
 * no descriptor, no way to save the validated J2K
 * codestream out, no discard action, and no stated
 * persistence stance. This Qt-free policy owns that
 * lifecycle; src/main.cpp wires Inventory-menu save /
 * discard actions (QFileDialog save, QFile write) in
 * Linux desktop parameters. The base upload/quote
 * verb stays U-66-gated and is NOT faked — saving the
 * codestream locally is the honest pre-upload audit
 * path. Qt6/moc compile pending, labelled; arm64 CI
 * pending. Never invent protocol behaviour. */
#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "linkpoint_linux/SnapshotRendererConsumerPolicy.h"

namespace linkpoint::snapshotreadypayload {

namespace src = linkpoint::snapshotrendererconsumer;
namespace sr = linkpoint::snapshotrenderer;
namespace snap = linkpoint::snap;

inline constexpr int kCycle = 664;
inline constexpr int kDecisions = 4;
inline constexpr const char* kSaveActionObjectName =
    "inventory_save_prepared_image";
inline constexpr const char* kDiscardActionObjectName =
    "inventory_discard_prepared_image";
/* Ctrl+Shift+S is shape save-as (c136/c114 contract);
 * the prepared-image save takes Ctrl+Alt+S so the two
 * desktop save verbs never collide. Discard is
 * menu-only: a destructive verb gets no shortcut. */
inline constexpr const char* kSaveShortcut = "Ctrl+Alt+S";
inline constexpr const char* kSavedKey =
    "snapshot.ready_payload.saved";
inline constexpr const char* kSaveFailedKey =
    "snapshot.ready_payload.save_failed";
inline constexpr const char* kDiscardedKey =
    "snapshot.ready_payload.discarded";
inline constexpr const char* kNoReadyKey =
    "snapshot.ready_payload.no_ready";
inline constexpr const char* kWrongExtensionKey =
    "snapshot.ready_payload.wrong_extension";

/* D-C664-1 descriptor, Ready only. Derived solely
 * from the c663 terminal Ready job: upload dims,
 * source dims, byte count, origin (existing
 * codestream bypass vs platform encode), and an
 * FNV-1a 64 fingerprint of the exact retained bytes
 * (dedupe/audit identity, never a security claim).
 * No Ready job -> nullopt, never a fabricated 0x0
 * descriptor. The suggested file name is
 * deterministic from dims+fingerprint and carries no
 * user path or source file name. */
enum class Origin { ExistingCodestream, EncodedPlatform };

struct Descriptor {
  snap::Dims upload{0, 0};
  snap::Dims source{0, 0};
  std::size_t byteCount = 0;
  Origin origin = Origin::EncodedPlatform;
  uint64_t fingerprint = 0;
};

inline uint64_t fingerprintBytes(const uint8_t* data,
                                 std::size_t size) {
  uint64_t h = 14695981039346656037ull;  // FNV offset
  for (std::size_t i = 0; i < size; ++i) {
    h ^= data[i];
    h *= 1099511628211ull;  // FNV prime
  }
  return h;
}

inline std::optional<Descriptor> describe(
    const src::Consumer& consumer) {
  const src::Job* job = consumer.terminal();
  if (!consumer.ready() || !job || job->payload.empty())
    return std::nullopt;
  Descriptor d;
  d.upload = job->plan.upload;
  d.source = job->source;
  d.byteCount = job->payload.size();
  d.origin = job->existingCodestream
                 ? Origin::ExistingCodestream
                 : Origin::EncodedPlatform;
  d.fingerprint = fingerprintBytes(job->payload.data(),
                                   job->payload.size());
  return d;
}

inline std::string suggestedFileName(
    const Descriptor& d) {
  static constexpr char kHex[] = "0123456789abcdef";
  std::string name = "linkpoint-upload-" +
                     std::to_string(d.upload.w) + "x" +
                     std::to_string(d.upload.h) + "-";
  for (int shift = 28; shift >= 0; shift -= 4)
    name += kHex[(d.fingerprint >> shift) & 0xf];
  return name + ".j2c";
}

/* D-C664-2 save gate + outcome retention. Saving is
 * offered only for a Ready payload that still passes
 * the c662 SIZ gate at its own dims (re-validated at
 * save time, not trusted from prepare time). The
 * target name must end .j2c (case-insensitive) — the
 * retained bytes are a raw codestream, and writing
 * them under .jp2/.png would mislabel the container.
 * An empty target is a picker cancel, not an error.
 * IO failure keeps the Ready payload retained (the
 * user can retry another path); success also keeps
 * it — saving a copy never consumes the upload
 * payload. */
enum class SaveVerdict {
  ReadyToWrite,
  NoReadyPayload,
  InvalidPayload,
  WrongExtension,
  Cancelled
};

inline bool hasJ2cExtension(const std::string& path) {
  if (path.size() < 5) return false;
  const std::string tail = path.substr(path.size() - 4);
  auto lower = [](char c) {
    return (c >= 'A' && c <= 'Z')
               ? static_cast<char>(c - 'A' + 'a')
               : c;
  };
  return tail[0] == '.' && lower(tail[1]) == 'j' &&
         tail[2] == '2' && lower(tail[3]) == 'c';
}

inline SaveVerdict classifySave(
    const src::Consumer& consumer,
    const std::string& targetPath) {
  if (targetPath.empty()) return SaveVerdict::Cancelled;
  auto d = describe(consumer);
  if (!d) return SaveVerdict::NoReadyPayload;
  const src::Job* job = consumer.terminal();
  if (!sr::isValidJ2kPayload(job->payload.data(),
                             job->payload.size(),
                             d->upload.w, d->upload.h))
    return SaveVerdict::InvalidPayload;
  if (!hasJ2cExtension(targetPath))
    return SaveVerdict::WrongExtension;
  return SaveVerdict::ReadyToWrite;
}

/* D-C664-3 discard + presentation. Discard clears a
 * Ready payload exactly once and reports Discarded;
 * while a job is active it is refused (cancel is the
 * c663 verb for that, discard never kills work in
 * flight); with nothing ready it is a typed no-op.
 * Save/discard actions are enabled exactly when a
 * descriptor exists. The lifecycle notice (saved /
 * save-failed / discarded / wrong-extension) outranks
 * the c663 ready key until the next prepare begins,
 * which clears it — status never claims "saved" for
 * a payload prepared afterwards. */
enum class DiscardVerdict {
  Discarded,
  BusyRefused,
  NothingReady
};

class Lifecycle {
 public:
  bool actionsEnabled(
      const src::Consumer& consumer) const {
    return describe(consumer).has_value();
  }

  DiscardVerdict discard(src::Consumer& consumer) {
    if (consumer.busy()) return DiscardVerdict::BusyRefused;
    if (!describe(consumer))
      return DiscardVerdict::NothingReady;
    consumer.reset();
    noticeKey_ = kDiscardedKey;
    return DiscardVerdict::Discarded;
  }

  /* Record a save attempt's outcome. Only a
   * ReadyToWrite classification may reach the write;
   * the caller reports the IO result here. Neither
   * outcome mutates the consumer (D-C664-2). */
  void recordSaveOutcome(SaveVerdict verdict,
                         bool writeSucceeded) {
    switch (verdict) {
      case SaveVerdict::ReadyToWrite:
        noticeKey_ =
            writeSucceeded ? kSavedKey : kSaveFailedKey;
        break;
      case SaveVerdict::WrongExtension:
        noticeKey_ = kWrongExtensionKey;
        break;
      case SaveVerdict::NoReadyPayload:
      case SaveVerdict::InvalidPayload:
        noticeKey_ = kNoReadyKey;
        break;
      case SaveVerdict::Cancelled:
        break;  // picker cancel changes no status
    }
  }

  /* A new prepare attempt clears any lifecycle
   * notice; the c663 status key takes over. */
  void onPrepareAttempt() { noticeKey_.clear(); }

  std::string statusKey(
      const src::Consumer& consumer) const {
    if (!noticeKey_.empty() && !consumer.busy())
      return noticeKey_;
    return consumer.statusKey();
  }
  const std::string& noticeKey() const {
    return noticeKey_;
  }

 private:
  std::string noticeKey_;
};

/* D-C664-4 no persistence. The payload bytes and
 * descriptor are never written to QSettings/XDG
 * config: a restart returns to Idle honestly rather
 * than resurrecting a stale upload candidate whose
 * source the user may no longer intend. The only
 * durable artefact is a codestream file the user
 * explicitly saved. */
inline constexpr bool kPersistsPayload = false;
inline constexpr bool kPersistsDescriptor = false;

/* Catalogue source text: lifecycle keys, delegating
 * to c663/c662 for consumer keys. Unknown keys are
 * empty, never echoed as prose. */
inline const char* sourceText(const std::string& key) {
  if (key == kSavedKey)
    return "Prepared image saved.";
  if (key == kSaveFailedKey)
    return "Could not save the prepared image.";
  if (key == kDiscardedKey)
    return "Prepared image discarded.";
  if (key == kNoReadyKey)
    return "No prepared image to save.";
  if (key == kWrongExtensionKey)
    return "Save the prepared image as a .j2c file.";
  return src::sourceText(key);
}

inline bool snapshotReadyPayloadOk664() {
  src::Consumer consumer;
  Lifecycle lifecycle;
  if (lifecycle.actionsEnabled(consumer) ||
      lifecycle.discard(consumer) !=
          DiscardVerdict::NothingReady ||
      classifySave(consumer, "x.j2c") !=
          SaveVerdict::NoReadyPayload ||
      classifySave(consumer, "") !=
          SaveVerdict::Cancelled)
    return false;
  if (consumer.beginPlatform(
          {512, 512}, snap::Resolution::Native,
          snap::Framing::Crop, true) !=
      src::BeginVerdict::Started)
    return false;
  if (lifecycle.discard(consumer) !=
      DiscardVerdict::BusyRefused)
    return false;
  return consumer.cancel(consumer.activeToken()) &&
         !describe(consumer).has_value();
}

}  // namespace linkpoint::snapshotreadypayload
