/* BugReportUploadL10nPolicy - c810.
 * Origin: Android 8c29a9f7 "i18n(shell):
 * localize bug-report upload summaries"
 * (6d03a6f5..8c29a9f7 1c/13f; Apple
 * 7a5c1e03..f93ff111 dead-symbol wire/remove,
 * no Linux contract). Every AutoBugReporter
 * batch/single upload summary plus the
 * error-recovery capture-failed notice was
 * hardcoded English; fix adds 16
 * shell_bug_report_* keys x11 locales and
 * resolves them at the summary site (English
 * fallback only for context-free tests).
 * Linux gap grep-verified: none of the keys
 * existed. Translated to Linux parameters:
 * Qt6 desktop, mouse+keyboard, multi-window,
 * Filament Vulkan over base linuxX64/
 * linuxArm64 C ABI; diagnostics panel is a
 * Qt widget, KEY contract shared, no Compose
 * parameter copied, and no English fallback
 * is copied either (missing locale = KEY).
 *
 * D-C810-1 catalogue: 16 keys sorted,
 *   KEY-only, all new x11: capture_failed +
 *   15 upload_*; zero-arg keys take no
 *   conversion; sent_many/failed_many take
 *   %1$d count, sent_some_queued %1$d sent +
 *   %2$d queued, dropped_oversized/
 *   secret_rejected/sent_one take %1$s
 *   fingerprint, failed_one %1$s fingerprint
 *   + %2$s error, each exactly once.
 * D-C810-2 batch selection: prechecks are
 *   distinct keys (configure_endpoint shared
 *   with single, ingest_key_missing_many,
 *   offline_queued, all_sent); result:
 *   auth-rejected halt outranks counts,
 *   failed==0 -> sent_many, sent==0 ->
 *   failed_many, else sent_some_queued;
 *   negative counts and count/state mismatch
 *   are invalid, never relabelled.
 * D-C810-3 single selection: configure
 *   shares the batch key, but ingest/auth
 *   use the _one keys (never _many);
 *   report_unavailable, sent_one,
 *   secret_rejected, dropped_oversized,
 *   failed_one distinct; capture_failed is
 *   its own key; fingerprint/error verbatim
 *   (blank fingerprint/error where required
 *   is invalid); a template missing,
 *   duplicating, or adding a conversion is
 *   invalid.
 * D-C810-4 consumer: missing locale shows
 *   the KEY itself, never English; stable Qt
 *   objectNames never localized; polite
 *   AT-SPI announcement is the summary alone;
 *   counters per surface plus unknown-key;
 *   teardown clears and refuses.
 * Defects not copied: hardcoded English,
 * English fallback masking a missing locale,
 * many/one key swap, auth halt masked by
 * counts, fingerprint/error localized or
 * trimmed, arg drop/dup, localized
 * objectNames.
 */
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint::bugreportupload {

inline constexpr int kCycle = 810;
inline constexpr int kDecisions = 4;
inline constexpr int kKeyCount = 16;
inline constexpr int kNewKeyCount = 16;
inline constexpr int kLocaleCount = 11;
inline constexpr const char* kCaptureFailedKey =
    "shell_bug_report_capture_failed";
inline constexpr const char* kAllSentKey =
    "shell_bug_report_upload_all_sent";
inline constexpr const char* kAuthRejectedManyKey =
    "shell_bug_report_upload_auth_rejected_many";
inline constexpr const char* kAuthRejectedOneKey =
    "shell_bug_report_upload_auth_rejected_one";
inline constexpr const char* kConfigureEndpointKey =
    "shell_bug_report_upload_configure_endpoint";
inline constexpr const char* kDroppedOversizedKey =
    "shell_bug_report_upload_dropped_oversized";
inline constexpr const char* kFailedManyKey =
    "shell_bug_report_upload_failed_many";
inline constexpr const char* kFailedOneKey =
    "shell_bug_report_upload_failed_one";
inline constexpr const char* kIngestMissingManyKey =
    "shell_bug_report_upload_ingest_key_missing_many";
inline constexpr const char* kIngestMissingOneKey =
    "shell_bug_report_upload_ingest_key_missing_one";
inline constexpr const char* kOfflineQueuedKey =
    "shell_bug_report_upload_offline_queued";
inline constexpr const char* kReportUnavailableKey =
    "shell_bug_report_upload_report_unavailable";
inline constexpr const char* kSecretRejectedKey =
    "shell_bug_report_upload_secret_rejected";
inline constexpr const char* kSentManyKey =
    "shell_bug_report_upload_sent_many";
inline constexpr const char* kSentOneKey =
    "shell_bug_report_upload_sent_one";
inline constexpr const char* kSentSomeQueuedKey =
    "shell_bug_report_upload_sent_some_queued";
inline constexpr const char* kStatusObjectName =
    "bug_report_upload_l10n_status";
inline constexpr const char* kStatusKey =
    "shell.bug_report_upload.l10n_status";
inline constexpr const char* kUnknownKey =
    "bug_report_upload_l10n_unknown_key";

inline const char* const* catalogue() {
  static const char* keys[] = {
      kCaptureFailedKey,      kAllSentKey,
      kAuthRejectedManyKey,   kAuthRejectedOneKey,
      kConfigureEndpointKey,  kDroppedOversizedKey,
      kFailedManyKey,         kFailedOneKey,
      kIngestMissingManyKey,  kIngestMissingOneKey,
      kOfflineQueuedKey,      kReportUnavailableKey,
      kSecretRejectedKey,     kSentManyKey,
      kSentOneKey,            kSentSomeQueuedKey};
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

/* Substitute each token exactly once; reject
 * missing, duplicated, or stray conversions.
 * Validate the template first so a verbatim
 * arg containing '%' stays legal. */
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

enum class BatchState : int {
  ConfigureEndpoint = 0,
  IngestKeyMissing = 1,
  OfflineQueued = 2,
  AllSent = 3,
  AuthRejected = 4,
  Sent = 5,
  Failed = 6,
  Partial = 7
};

inline Message batchSummary(
    BatchState state, int sent, int failed,
    const std::string& resolvedTemplate) {
  const char* obj = "bug_report_upload_batch_summary";
  if (sent < 0 || failed < 0) {
    Message out;
    out.objectName = obj;
    return out;
  }
  switch (state) {
    case BatchState::ConfigureEndpoint:
      return finish(kConfigureEndpointKey, obj,
                    resolvedTemplate, {});
    case BatchState::IngestKeyMissing:
      return finish(kIngestMissingManyKey, obj,
                    resolvedTemplate, {});
    case BatchState::OfflineQueued:
      return finish(kOfflineQueuedKey, obj,
                    resolvedTemplate, {});
    case BatchState::AllSent:
      return finish(kAllSentKey, obj, resolvedTemplate,
                    {});
    case BatchState::AuthRejected:
      return finish(kAuthRejectedManyKey, obj,
                    resolvedTemplate, {});
    case BatchState::Sent:
      if (sent == 0 || failed != 0) break;
      return finish(kSentManyKey, obj, resolvedTemplate,
                    {{"%1$d", std::to_string(sent)}});
    case BatchState::Failed:
      if (sent != 0 || failed == 0) break;
      return finish(kFailedManyKey, obj, resolvedTemplate,
                    {{"%1$d", std::to_string(failed)}});
    case BatchState::Partial:
      if (sent == 0 || failed == 0) break;
      return finish(kSentSomeQueuedKey, obj,
                    resolvedTemplate,
                    {{"%1$d", std::to_string(sent)},
                     {"%2$d", std::to_string(failed)}});
  }
  Message out;
  out.objectName = obj;
  return out;
}

/* Android result order: auth halt first, then
 * all-sent, all-failed, partial. */
inline Message batchResult(
    int sent, int failed, bool haltedOnAuth,
    const std::string& resolvedTemplate) {
  if (haltedOnAuth)
    return batchSummary(BatchState::AuthRejected, sent,
                        failed, resolvedTemplate);
  if (failed == 0)
    return batchSummary(BatchState::Sent, sent, failed,
                        resolvedTemplate);
  if (sent == 0)
    return batchSummary(BatchState::Failed, sent, failed,
                        resolvedTemplate);
  return batchSummary(BatchState::Partial, sent, failed,
                      resolvedTemplate);
}
inline Message batchSummaryCode(
    int code, int sent, int failed,
    const std::string& resolvedTemplate) {
  if (code < 0 || code > 7) {
    Message out;
    out.objectName = "bug_report_upload_batch_summary";
    return out;
  }
  return batchSummary(static_cast<BatchState>(code), sent,
                      failed, resolvedTemplate);
}

enum class SingleState : int {
  ConfigureEndpoint = 0,
  IngestKeyMissing = 1,
  ReportUnavailable = 2,
  Sent = 3,
  AuthRejected = 4,
  SecretRejected = 5,
  DroppedOversized = 6,
  Failed = 7,
  CaptureFailed = 8
};

inline Message singleSummary(
    SingleState state, const std::string& fingerprint,
    const std::string& error,
    const std::string& resolvedTemplate) {
  const char* obj = "bug_report_upload_single_summary";
  auto needsFingerprint = [&]() {
    return !blank(fingerprint);
  };
  switch (state) {
    case SingleState::ConfigureEndpoint:
      return finish(kConfigureEndpointKey, obj,
                    resolvedTemplate, {});
    case SingleState::IngestKeyMissing:
      return finish(kIngestMissingOneKey, obj,
                    resolvedTemplate, {});
    case SingleState::ReportUnavailable:
      return finish(kReportUnavailableKey, obj,
                    resolvedTemplate, {});
    case SingleState::AuthRejected:
      return finish(kAuthRejectedOneKey, obj,
                    resolvedTemplate, {});
    case SingleState::CaptureFailed:
      return finish(kCaptureFailedKey, obj,
                    resolvedTemplate, {});
    case SingleState::Sent:
      if (!needsFingerprint()) break;
      return finish(kSentOneKey, obj, resolvedTemplate,
                    {{"%1$s", fingerprint}});
    case SingleState::SecretRejected:
      if (!needsFingerprint()) break;
      return finish(kSecretRejectedKey, obj,
                    resolvedTemplate,
                    {{"%1$s", fingerprint}});
    case SingleState::DroppedOversized:
      if (!needsFingerprint()) break;
      return finish(kDroppedOversizedKey, obj,
                    resolvedTemplate,
                    {{"%1$s", fingerprint}});
    case SingleState::Failed:
      if (!needsFingerprint() || blank(error)) break;
      return finish(kFailedOneKey, obj, resolvedTemplate,
                    {{"%1$s", fingerprint},
                     {"%2$s", error}});
  }
  Message out;
  out.objectName = obj;
  return out;
}
inline Message singleSummaryCode(
    int code, const std::string& fingerprint,
    const std::string& error,
    const std::string& resolvedTemplate) {
  if (code < 0 || code > 8) {
    Message out;
    out.objectName = "bug_report_upload_single_summary";
    return out;
  }
  return singleSummary(static_cast<SingleState>(code),
                       fingerprint, error,
                       resolvedTemplate);
}

class Policy {
 public:
  Message batch(BatchState state, int sent, int failed,
                const std::string& resolvedTemplate) {
    if (tornDown_) return refused();
    ++batch_;
    return batchSummary(state, sent, failed,
                        resolvedTemplate);
  }
  Message single(SingleState state,
                 const std::string& fingerprint,
                 const std::string& error,
                 const std::string& resolvedTemplate) {
    if (tornDown_) return refused();
    ++single_;
    return singleSummary(state, fingerprint, error,
                         resolvedTemplate);
  }
  const char* resolveKey(const char* key) {
    if (tornDown_ || !isKnownKey(key)) {
      if (!tornDown_) ++unknown_;
      return key ? key : kUnknownKey;
    }
    return key;
  }
  int64_t batchCount() const { return batch_; }
  int64_t singleCount() const { return single_; }
  int64_t unknown() const { return unknown_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    batch_ = single_ = unknown_ = 0;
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
  int64_t batch_ = 0, single_ = 0, unknown_ = 0;
};

inline bool bugReportUploadOk810() {
  Policy p;
  auto configure = p.batch(BatchState::ConfigureEndpoint,
                           0, 0, "CFG-x");
  auto ingestMany = batchSummary(
      BatchState::IngestKeyMissing, 0, 0, "IM-x");
  auto offline = batchSummary(BatchState::OfflineQueued,
                              0, 0, "OFF-x");
  auto allSent =
      batchSummary(BatchState::AllSent, 0, 0, "ALL-x");
  auto authHalt = batchResult(2, 1, true, "AUTH-x");
  auto sent = batchResult(3, 0, false, "Sent %1$d.");
  auto failed = batchResult(0, 2, false, "Failed %1$d.");
  auto partial =
      batchResult(2, 1, false, "Sent %1$d; %2$d queued.");
  auto mismatch =
      batchSummary(BatchState::Sent, 0, 0, "Sent %1$d.");
  auto negative = batchResult(-1, 0, false, "x");
  auto singleConfigure = singleSummary(
      SingleState::ConfigureEndpoint, "", "", "CFG-x");
  auto ingestOne = p.single(SingleState::IngestKeyMissing,
                            "", "", "IO-x");
  auto unavailable = singleSummary(
      SingleState::ReportUnavailable, "", "", "UN-x");
  auto sentOne = singleSummary(SingleState::Sent, "fp-1",
                               "", "Sent %1$s.");
  auto authOne = singleSummary(SingleState::AuthRejected,
                               "fp-1", "", "AO-x");
  auto secret = singleSummary(SingleState::SecretRejected,
                              "fp-2", "", "Secret %1$s.");
  auto dropped = singleSummary(
      SingleState::DroppedOversized, "fp-3", "",
      "Dropped %1$s.");
  auto failedOne = singleSummary(
      SingleState::Failed, "fp-4", "HTTP 500",
      "Failed %1$s (%2$s).");
  auto capture = singleSummary(SingleState::CaptureFailed,
                               "", "", "CAP-x");
  auto blankFp =
      singleSummary(SingleState::Sent, " ", "", "S %1$s");
  auto dup = batchResult(1, 0, false, "%1$d %1$d");
  auto stray = singleSummary(SingleState::Sent, "fp", "",
                             "Sent %1$s %2$s");
  auto missing =
      batchSummary(BatchState::OfflineQueued, 0, 0, " ");
  auto unknown = singleSummaryCode(99, "", "", "x");
  bool ordered = true;
  for (int i = 1; i < kKeyCount; ++i)
    ordered = ordered &&
              std::strcmp(catalogue()[i - 1],
                          catalogue()[i]) < 0 &&
              isKnownKey(catalogue()[i]);
  return kCycle == 810 && kDecisions == 4 &&
         kKeyCount == 16 && kNewKeyCount == 16 &&
         kLocaleCount == 11 && ordered &&
         !isKnownKey("shell_bug_report_upload_unknown") &&
         configure.key == kConfigureEndpointKey &&
         configure.text == "CFG-x" &&
         ingestMany.key == kIngestMissingManyKey &&
         offline.key == kOfflineQueuedKey &&
         allSent.key == kAllSentKey &&
         authHalt.key == kAuthRejectedManyKey &&
         sent.text == "Sent 3." && sent.key == kSentManyKey &&
         failed.text == "Failed 2." &&
         failed.key == kFailedManyKey &&
         partial.text == "Sent 2; 1 queued." &&
         partial.key == kSentSomeQueuedKey &&
         !mismatch.valid && !negative.valid &&
         singleConfigure.key == kConfigureEndpointKey &&
         ingestOne.key == kIngestMissingOneKey &&
         unavailable.key == kReportUnavailableKey &&
         sentOne.text == "Sent fp-1." &&
         sentOne.key == kSentOneKey &&
         authOne.key == kAuthRejectedOneKey &&
         secret.text == "Secret fp-2." &&
         dropped.text == "Dropped fp-3." &&
         failedOne.text == "Failed fp-4 (HTTP 500)." &&
         capture.key == kCaptureFailedKey && !blankFp.valid &&
         !dup.valid && !stray.valid && missing.keyShown &&
         missing.text == kOfflineQueuedKey &&
         !unknown.valid && p.batchCount() == 1 &&
         p.singleCount() == 1 && p.unknown() == 0;
}

}  // namespace linkpoint::bugreportupload
