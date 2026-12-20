/* CacheOperationL10nPolicy - c813.
 * Origin: Android 18e78ee0 "i18n(settings):
 * localize cache operation status messages"
 * (ca8cd28e..18e78ee0 4c/32f; Apple
 * 50c28374..4dadd4d7 buy-land, already
 * mirrored c808). Cache move/clear/purge
 * and grid-removal running, success,
 * skipped and failure messages in
 * ViewerHost were hardcoded English while
 * cache settings UI is localized; fix adds
 * 20 settings_cache_operation_* keys x11
 * and reuses localized enum_cache_bucket_*
 * labels instead of English enum label.
 * Linux gap grep-verified: none existed.
 * Translated to Linux parameters: Qt6
 * desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; cache settings is a Qt
 * widget, KEY contract shared, no Compose
 * parameter copied, missing locale = KEY.
 * External/internal storage wording is the
 * shared contract (removable vs XDG data
 * dir on Linux), never a hardcoded path.
 *
 * D-C813-1 catalogue: 26 keys sorted,
 *   KEY-only; 20 new settings_cache_
 *   operation_* x11 + 6 reused
 *   enum_cache_bucket_*; clear_failed/
 *   clear_running/clear_skipped/
 *   clear_success/remove_failed/
 *   remove_running take %1$s exactly once,
 *   purged takes %1$d then %2$s each
 *   exactly once, the other thirteen new
 *   keys and all bucket labels take no
 *   conversion; a template missing,
 *   duplicating, or adding a conversion
 *   is invalid.
 * D-C813-2 move + bucket: effective
 *   external (requested && available, as
 *   Android) selects external vs internal
 *   running/moved/already keys distinctly,
 *   move failure is one destination-
 *   agnostic key; the six buckets map to
 *   distinct enum_cache_bucket_* keys,
 *   never the English enum label, and a
 *   missing bucket locale shows that
 *   bucket KEY as the %1$s argument.
 * D-C813-3 clear/remove: bucket clear and
 *   grid clear share clear_running/
 *   clear_failed/clear_success with the
 *   bucket/grid label verbatim (blank
 *   grid label invalid, padding kept);
 *   active-grid-changed skip is its own
 *   clear_skipped key (bucket only);
 *   clear-all running/failed/success are
 *   distinct label-free keys; grid removal
 *   running/failed share the grid label.
 * D-C813-4 purge + consumer: purge
 *   running/failed distinct; filesRemoved
 *   >0 -> purged with count then formatted
 *   bytes verbatim (blank bytes invalid),
 *   ==0 -> maintenance_complete alone,
 *   negative invalid; missing locale
 *   shows the KEY itself, never English;
 *   stable Qt objectNames never localized;
 *   polite AT-SPI announcement is the text
 *   alone; counters per surface plus
 *   unknown-key; teardown clears/refuses.
 * Defects not copied: hardcoded English,
 * English masking, English enum bucket
 * label, external/internal swap, running/
 * success/skipped/failed swap, clear-all
 * reusing labelled clear, purge count/
 * bytes swap or zero-count purged text,
 * arg drop/dup/reorder, localized
 * objectNames or storage paths.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::cacheoperation {

inline constexpr int kCycle = 813;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 26;
inline constexpr int kNewKeyCount = 20;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kBucketDownloadsKey =
    "enum_cache_bucket_downloads";
inline constexpr const char* kBucketGltfKey =
    "enum_cache_bucket_gltf_assets";
inline constexpr const char* kBucketMeshesKey =
    "enum_cache_bucket_meshes_assets";
inline constexpr const char* kBucketSoundsKey =
    "enum_cache_bucket_sounds";
inline constexpr const char* kBucketStreamingKey =
    "enum_cache_bucket_streaming";
inline constexpr const char* kBucketTexturesKey =
    "enum_cache_bucket_textures";
inline constexpr const char* kAlreadyExternalKey =
    "settings_cache_operation_already_external";
inline constexpr const char* kAlreadyInternalKey =
    "settings_cache_operation_already_internal";
inline constexpr const char* kClearAllFailedKey =
    "settings_cache_operation_clear_all_failed";
inline constexpr const char* kClearAllRunningKey =
    "settings_cache_operation_clear_all_running";
inline constexpr const char* kClearAllSuccessKey =
    "settings_cache_operation_clear_all_success";
inline constexpr const char* kClearFailedKey =
    "settings_cache_operation_clear_failed";
inline constexpr const char* kClearRunningKey =
    "settings_cache_operation_clear_running";
inline constexpr const char* kClearSkippedKey =
    "settings_cache_operation_clear_skipped";
inline constexpr const char* kClearSuccessKey =
    "settings_cache_operation_clear_success";
inline constexpr const char* kMaintenanceKey =
    "settings_cache_operation_maintenance_complete";
inline constexpr const char* kMoveFailedKey =
    "settings_cache_operation_move_failed";
inline constexpr const char* kMoveRunningExternalKey =
    "settings_cache_operation_move_running_external";
inline constexpr const char* kMoveRunningInternalKey =
    "settings_cache_operation_move_running_internal";
inline constexpr const char* kMovedExternalKey =
    "settings_cache_operation_moved_external";
inline constexpr const char* kMovedInternalKey =
    "settings_cache_operation_moved_internal";
inline constexpr const char* kPurgeFailedKey =
    "settings_cache_operation_purge_failed";
inline constexpr const char* kPurgeRunningKey =
    "settings_cache_operation_purge_running";
inline constexpr const char* kPurgedKey =
    "settings_cache_operation_purged";
inline constexpr const char* kRemoveFailedKey =
    "settings_cache_operation_remove_failed";
inline constexpr const char* kRemoveRunningKey =
    "settings_cache_operation_remove_running";
inline constexpr const char* kStatusObjectName =
    "cache_operation_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.cache_operation.l10n_status";
inline constexpr const char* kUnknownKey =
    "cache_operation_l10n_unknown_key";

inline const char* const* catalogue() {
  static const char* keys[] = {
      kBucketDownloadsKey, kBucketGltfKey,
      kBucketMeshesKey,    kBucketSoundsKey,
      kBucketStreamingKey, kBucketTexturesKey,
      kAlreadyExternalKey, kAlreadyInternalKey,
      kClearAllFailedKey,  kClearAllRunningKey,
      kClearAllSuccessKey, kClearFailedKey,
      kClearRunningKey,    kClearSkippedKey,
      kClearSuccessKey,    kMaintenanceKey,
      kMoveFailedKey,      kMoveRunningExternalKey,
      kMoveRunningInternalKey, kMovedExternalKey,
      kMovedInternalKey,   kPurgeFailedKey,
      kPurgeRunningKey,    kPurgedKey,
      kRemoveFailedKey,    kRemoveRunningKey};
  return keys;
}
inline bool isKnownKey(const char* key) {
  if (!key) return false;
  for (int i = 0; i < kKeyCount; ++i)
    if (std::strcmp(key, catalogue()[i]) == 0)
      return true;
  return false;
}
inline bool blank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\r' &&
        c != '\n' && c != '\f' && c != '\v')
      return false;
  return true;
}

struct Message {
  std::string text;
  const char* key = kUnknownKey;
  const char* objectName = kStatusObjectName;
  bool valid = false;
  bool keyShown = false;
  std::string announcement() const { return text; }
};

inline bool substitute(
    const std::string& tmpl,
    const std::vector<std::pair<std::string, std::string>>&
        args,
    std::string* out) {
  std::string probe = tmpl;
  for (const auto& [token, value] : args) {
    (void)value;
    std::size_t pos = probe.find(token);
    if (pos == std::string::npos) return false;
    if (probe.find(token, pos + token.size()) !=
        std::string::npos)
      return false;
    probe.erase(pos, token.size());
  }
  if (probe.find('%') != std::string::npos)
    return false;
  std::string result = tmpl;
  for (const auto& [token, value] : args)
    result.replace(result.find(token), token.size(),
                   value);
  *out = result;
  return true;
}

inline Message finish(
    const char* key, const char* objectName,
    const std::string& resolvedTemplate,
    const std::vector<std::pair<std::string, std::string>>&
        args) {
  Message out;
  out.key = key;
  out.objectName = objectName;
  if (blank(resolvedTemplate)) {
    out.text = key;
    out.keyShown = true;
    out.valid = true;
    return out;
  }
  out.valid = substitute(resolvedTemplate, args, &out.text);
  if (!out.valid) out.text.clear();
  return out;
}
inline Message invalid(const char* objectName) {
  Message out;
  out.objectName = objectName;
  return out;
}

enum class Bucket {
  Sounds,
  Textures,
  MeshesAssets,
  GltfAssets,
  Downloads,
  Streaming
};
inline const char* bucketKey(Bucket bucket) {
  switch (bucket) {
    case Bucket::Sounds: return kBucketSoundsKey;
    case Bucket::Textures: return kBucketTexturesKey;
    case Bucket::MeshesAssets: return kBucketMeshesKey;
    case Bucket::GltfAssets: return kBucketGltfKey;
    case Bucket::Downloads: return kBucketDownloadsKey;
    case Bucket::Streaming: return kBucketStreamingKey;
  }
  return kUnknownKey;
}
inline Message bucketLabel(
    Bucket bucket, const std::string& resolvedTemplate) {
  return finish(bucketKey(bucket), "cache_bucket_label",
                resolvedTemplate, {});
}

enum class MovePhase { Running, Moved, Already, Failed };
inline Message moveMessage(
    bool requestedExternal, bool hasExternalDir,
    MovePhase phase,
    const std::string& resolvedTemplate) {
  bool effective = requestedExternal && hasExternalDir;
  const char* key = kMoveFailedKey;
  if (phase == MovePhase::Running)
    key = effective ? kMoveRunningExternalKey
                    : kMoveRunningInternalKey;
  else if (phase == MovePhase::Moved)
    key = effective ? kMovedExternalKey
                    : kMovedInternalKey;
  else if (phase == MovePhase::Already)
    key = effective ? kAlreadyExternalKey
                    : kAlreadyInternalKey;
  return finish(key, "cache_operation_move",
                resolvedTemplate, {});
}

enum class ClearPhase { Running, Failed, Success, Skipped };
inline const char* clearKey(ClearPhase phase) {
  switch (phase) {
    case ClearPhase::Running: return kClearRunningKey;
    case ClearPhase::Failed: return kClearFailedKey;
    case ClearPhase::Success: return kClearSuccessKey;
    case ClearPhase::Skipped: return kClearSkippedKey;
  }
  return kUnknownKey;
}
inline Message clearBucketMessage(
    Bucket bucket, ClearPhase phase,
    const std::string& bucketTemplate,
    const std::string& resolvedTemplate) {
  std::string label = blank(bucketTemplate)
                          ? bucketKey(bucket)
                          : bucketTemplate;
  if (!blank(bucketTemplate) &&
      bucketTemplate.find('%') != std::string::npos)
    return invalid("cache_operation_clear");
  return finish(clearKey(phase), "cache_operation_clear",
                resolvedTemplate, {{"%1$s", label}});
}
inline Message clearGridMessage(
    const std::string& gridLabel, ClearPhase phase,
    const std::string& resolvedTemplate) {
  if (blank(gridLabel) || phase == ClearPhase::Skipped)
    return invalid("cache_operation_clear");
  return finish(clearKey(phase), "cache_operation_clear",
                resolvedTemplate, {{"%1$s", gridLabel}});
}
inline Message clearAllMessage(
    ClearPhase phase,
    const std::string& resolvedTemplate) {
  const char* key = nullptr;
  if (phase == ClearPhase::Running)
    key = kClearAllRunningKey;
  else if (phase == ClearPhase::Failed)
    key = kClearAllFailedKey;
  else if (phase == ClearPhase::Success)
    key = kClearAllSuccessKey;
  else
    return invalid("cache_operation_clear_all");
  return finish(key, "cache_operation_clear_all",
                resolvedTemplate, {});
}
inline Message removeGridMessage(
    const std::string& gridLabel, bool failed,
    const std::string& resolvedTemplate) {
  if (blank(gridLabel))
    return invalid("cache_operation_remove");
  return finish(failed ? kRemoveFailedKey
                       : kRemoveRunningKey,
                "cache_operation_remove", resolvedTemplate,
                {{"%1$s", gridLabel}});
}

enum class PurgePhase { Running, Failed, Done };
inline Message purgeMessage(
    PurgePhase phase, int filesRemoved,
    const std::string& bytesLabel,
    const std::string& resolvedTemplate,
    const std::string& maintenanceTemplate) {
  if (phase == PurgePhase::Running)
    return finish(kPurgeRunningKey, "cache_operation_purge",
                  resolvedTemplate, {});
  if (phase == PurgePhase::Failed)
    return finish(kPurgeFailedKey, "cache_operation_purge",
                  resolvedTemplate, {});
  if (filesRemoved < 0)
    return invalid("cache_operation_purge");
  if (filesRemoved == 0)
    return finish(kMaintenanceKey,
                  "cache_operation_purge",
                  maintenanceTemplate, {});
  if (blank(bytesLabel))
    return invalid("cache_operation_purge");
  return finish(kPurgedKey, "cache_operation_purge",
                resolvedTemplate,
                {{"%1$d", std::to_string(filesRemoved)},
                 {"%2$s", bytesLabel}});
}

class Policy {
 public:
  Message move(bool req, bool has, MovePhase phase,
               const std::string& tmpl) {
    if (tornDown_) return refused();
    ++move_;
    return moveMessage(req, has, phase, tmpl);
  }
  Message clearBucket(Bucket b, ClearPhase phase,
                      const std::string& bucketTmpl,
                      const std::string& tmpl) {
    if (tornDown_) return refused();
    ++clear_;
    return clearBucketMessage(b, phase, bucketTmpl, tmpl);
  }
  Message purge(PurgePhase phase, int files,
                const std::string& bytes,
                const std::string& tmpl,
                const std::string& maint) {
    if (tornDown_) return refused();
    ++purge_;
    return purgeMessage(phase, files, bytes, tmpl, maint);
  }
  Message label(const char* key,
                const std::string& resolvedTemplate) {
    if (tornDown_) return refused();
    if (!isKnownKey(key)) {
      ++unknown_;
      Message out;
      out.text = key ? key : kUnknownKey;
      out.keyShown = true;
      return out;
    }
    ++label_;
    return finish(key, kStatusObjectName,
                  resolvedTemplate, {});
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t moveCount() const { return move_; }
  int64_t clearCount() const { return clear_; }
  int64_t purgeCount() const { return purge_; }
  int64_t labelCount() const { return label_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    move_ = clear_ = purge_ = label_ = unknown_ = 0;
    tornDown_ = true;
  }

 private:
  Message refused() {
    Message out;
    out.text = kUnknownKey;
    out.keyShown = true;
    return out;
  }
  bool tornDown_ = false;
  int64_t move_ = 0, clear_ = 0, purge_ = 0, label_ = 0,
          unknown_ = 0;
};

inline bool cacheOperationOk813() {
  Policy p;
  auto runExt = p.move(true, true, MovePhase::Running,
                       "RUN-EXT-x");
  auto runNoDir = moveMessage(true, false,
                              MovePhase::Running,
                              "RUN-INT-x");
  auto movedInt = moveMessage(false, true,
                              MovePhase::Moved, "MOV-INT-x");
  auto alreadyExt = moveMessage(true, true,
                                MovePhase::Already,
                                "ALR-EXT-x");
  auto moveFail = moveMessage(true, true,
                              MovePhase::Failed,
                              "MOVE-FAIL-x");
  auto sounds = bucketLabel(Bucket::Sounds, "SOUNDS-x");
  auto gltf = bucketLabel(Bucket::GltfAssets, " ");
  auto clearRun = p.clearBucket(
      Bucket::Textures, ClearPhase::Running, "TEXTURES-x",
      "Clearing %1$s cache...");
  auto clearSkip = clearBucketMessage(
      Bucket::Streaming, ClearPhase::Skipped, " ",
      "Skipped %1$s cache clear (active grid changed).");
  auto clearGrid = clearGridMessage(
      "  My Grid  ", ClearPhase::Success,
      "Cleared %1$s cache.");
  auto clearGridBlank = clearGridMessage(
      " ", ClearPhase::Running, "Clearing %1$s cache...");
  auto clearGridSkip = clearGridMessage(
      "Grid", ClearPhase::Skipped, "Skipped %1$s.");
  auto clearAll = clearAllMessage(ClearPhase::Success,
                                  "CLEAR-ALL-x");
  auto clearAllSkip = clearAllMessage(ClearPhase::Skipped,
                                      "X-x");
  auto removeRun = removeGridMessage(
      "Grid", false, "Removing %1$s...");
  auto removeFail = removeGridMessage(
      "Grid", true, "Could not remove %1$s.");
  auto purgeRun = purgeMessage(PurgePhase::Running, 0, "",
                               "PURGE-RUN-x", "MAINT-x");
  auto purged = p.purge(PurgePhase::Done, 3, "1.5 MB",
                        "Purged %1$d older cached file(s) "
                        "(%2$s).",
                        "MAINT-x");
  auto maint = purgeMessage(PurgePhase::Done, 0, "",
                            "Purged %1$d (%2$s).",
                            "MAINT-x");
  auto purgeNeg = purgeMessage(PurgePhase::Done, -1, "x",
                               "P %1$d %2$s", "MAINT-x");
  auto purgeBlankBytes = purgeMessage(
      PurgePhase::Done, 2, " ", "P %1$d %2$s", "MAINT-x");
  auto dup = clearGridMessage("Grid", ClearPhase::Running,
                              "%1$s %1$s");
  auto stray = moveMessage(true, true, MovePhase::Running,
                           "R %1$s");
  auto missing = clearAllMessage(ClearPhase::Failed, " ");
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(catalogue()[i - 1],
                          catalogue()[i]) < 0 &&
              isKnownKey(catalogue()[i]);
  return kCycle == 813 && kDecisions == 4 &&
         kKeyCount == 26 && kNewKeyCount == 20 &&
         kLocaleCount == 11 && ordered &&
         !isKnownKey("settings_cache_operation_unknown") &&
         runExt.key == kMoveRunningExternalKey &&
         runExt.text == "RUN-EXT-x" &&
         runNoDir.key == kMoveRunningInternalKey &&
         movedInt.key == kMovedInternalKey &&
         alreadyExt.key == kAlreadyExternalKey &&
         moveFail.key == kMoveFailedKey &&
         sounds.key == kBucketSoundsKey &&
         sounds.text == "SOUNDS-x" && gltf.keyShown &&
         gltf.text == kBucketGltfKey &&
         clearRun.key == kClearRunningKey &&
         clearRun.text == "Clearing TEXTURES-x cache..." &&
         clearSkip.key == kClearSkippedKey &&
         clearSkip.text ==
             std::string("Skipped ") + kBucketStreamingKey +
                 " cache clear (active grid changed)." &&
         clearGrid.text == "Cleared   My Grid   cache." &&
         !clearGridBlank.valid && !clearGridSkip.valid &&
         clearAll.key == kClearAllSuccessKey &&
         !clearAllSkip.valid &&
         removeRun.key == kRemoveRunningKey &&
         removeRun.text == "Removing Grid..." &&
         removeFail.key == kRemoveFailedKey &&
         purgeRun.key == kPurgeRunningKey &&
         purged.key == kPurgedKey &&
         purged.text ==
             "Purged 3 older cached file(s) (1.5 MB)." &&
         maint.key == kMaintenanceKey &&
         maint.text == "MAINT-x" && !purgeNeg.valid &&
         !purgeBlankBytes.valid && !dup.valid &&
         !stray.valid && missing.keyShown &&
         missing.text == kClearAllFailedKey &&
         p.moveCount() == 1 && p.clearCount() == 1 &&
         p.purgeCount() == 1 && p.unknown() == 0;
}

}  // namespace linkpoint::cacheoperation
