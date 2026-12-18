/* NotecardDraftPolicy.h -- mirror
 * cycle 726 (Linux). Android
 * 28f2ea74..e4d53fec is refactor/CI
 * only (PR #1680 decompose oversized
 * composables, opt-in compose
 * metrics, 600-line CI ratchet, test
 * guardrails; no user contract), so
 * this leg advances queued parity:
 * notecard draft persistence +
 * guards, Android 937ba33d (PR
 * #1738, c724 origin spec; c725
 * Windows spec). Linux had no
 * notecard-draft policy anywhere
 * (grep-verified).
 *
 * Android contract: editor draft
 * (mode, title, body, attachments,
 * attach-picker, discard-confirm)
 * survives process death/rotation,
 * keyed create:<folderId> /
 * edit:<itemId>, compact ids/text
 * only, embedded items stride-8
 * flat encoding (malformed -> empty
 * list), item re-resolved by id on
 * restore (deleted -> null cleanly).
 * 65,536-byte UTF-8 body limit (SL
 * MAX_NOTECARD_TEXT_LENGTH) at
 * parser, session create+update
 * before upload, and UI counter
 * "n / 65536 bytes" with over-limit
 * error + polite status naming the
 * overage; save gated on
 * byteCount <= maxBytes. Bytes, not
 * chars. Save disabled while not
 * CONNECTED, reconnecting banner,
 * click-time connection re-check
 * with localized notice (state at
 * click, not render). Dirty check
 * compares against the localized
 * default title.
 *
 * Linux translation (Qt6 desktop):
 * no Bundle/rememberSaveable --
 * draft autosaves (debounced, on
 * edit + window deactivate/close
 * request) to per-account XDG state
 * via atomic temp+rename, keyed
 * create:/edit: + account
 * generation; restore on editor
 * open, item re-resolved by id
 * through the base .so (U-66),
 * deleted item offered as a
 * new-create copy, never silently
 * dropped. Ctrl+S saves only when
 * valid+connected; Esc on a dirty
 * draft asks discard-confirm
 * (default keep editing); second
 * window on the same draft key is
 * read-only with a banner (no
 * last-writer-wins clobber). Byte
 * counter + overage via AT-SPI
 * polite status; strings en/fr/ja.
 *
 * Defects not copied: D1 silent
 * truncation of initialText /
 * dropped rawInvItemBlock, restored
 * embedded block always null
 * (Linux: un-restorable parts are
 * named in a banner, never silent);
 * D2 unbounded body in saveable
 * state (Linux: file-backed,
 * bounded fields, size checked
 * before write, over-limit draft
 * still persisted flagged so work
 * is never lost, grid save gated);
 * D3 canSave defaults byteCount=0 /
 * isConnected=true (Linux: every
 * gate input is a required field
 * of one struct, no defaults that
 * bypass); D4 two connection truths
 * render vs click (Linux: one
 * session-state source feeds both);
 * D5 UI counts wire body, core
 * validates plain text (Linux: the
 * gate counts the exact serialized
 * wire payload, one count shared
 * by counter, gate, and upload).
 *
 * D-C726-1 draft identity, bounded
 *          persistence plan, restore
 *          re-resolve / quarantine,
 * D-C726-2 65,536 UTF-8 wire-byte
 *          limit, counter, overage,
 * D-C726-3 connection + save gate,
 *          click re-check, dirty /
 *          discard, multi-window,
 * D-C726-4 consumer counters,
 *          status, teardown.
 */
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::notecarddraft {

inline constexpr int kCycle = 726;
inline constexpr int kDecisions = 4;
inline constexpr int64_t kMaxBodyBytes = 65536;
inline constexpr int kEmbeddedStride = 8;
inline constexpr int kLocales = 3; /* en/fr/ja */
inline constexpr const char* kStatusObjectName =
    "notecard_draft_status";
inline constexpr const char* kStatusKey =
    "shell.notecard.notecard_draft_status";
inline constexpr const char* kOverLimitKey =
    "notecard_body_over_limit";
inline constexpr const char* kDisconnectedKey =
    "notecard_save_disconnected_notice";

/* D-C726-1. Draft identity. */
enum class DraftMode { Create, Edit };
inline std::string draftKey(DraftMode mode,
                            const std::string& id) {
  if (id.empty()) return "";
  return std::string(mode == DraftMode::Create
                         ? "create:"
                         : "edit:") +
         id;
}
struct Draft {
  DraftMode mode = DraftMode::Create;
  std::string targetId;      /* folder or item id */
  int64_t accountGeneration = 0;
  std::string title;
  std::string body;
  std::vector<std::string> attachmentIds;
  bool attachPickerOpen = false;
  bool discardConfirmOpen = false;
  bool overLimitFlag = false; /* persisted, gated */
};
inline std::string draftKey(const Draft& d) {
  return draftKey(d.mode, d.targetId);
}
/* Bounded by construction: title and
 * attachment count capped, body may
 * exceed the wire limit locally (flag)
 * but never an unbounded store. */
inline constexpr size_t kMaxTitleBytes = 255;
inline constexpr size_t kMaxAttachments = 64;
inline constexpr size_t kMaxLocalBodyBytes =
    4 * 65536;
enum class PersistPlan {
  WriteAtomic,        /* temp + rename */
  RefuseTitleTooLong,
  RefuseTooManyAttachments,
  RefuseBodyTooLargeLocally,
  RefuseNoKey
};
inline PersistPlan persistPlan(const Draft& d) {
  if (draftKey(d).empty())
    return PersistPlan::RefuseNoKey;
  if (d.title.size() > kMaxTitleBytes)
    return PersistPlan::RefuseTitleTooLong;
  if (d.attachmentIds.size() > kMaxAttachments)
    return PersistPlan::RefuseTooManyAttachments;
  if (d.body.size() > kMaxLocalBodyBytes)
    return PersistPlan::RefuseBodyTooLargeLocally;
  return PersistPlan::WriteAtomic;
}
/* Embedded items: stride-8 flat fields.
 * Malformed payload quarantines the
 * bad records and names them; it does
 * NOT silently empty the whole list. */
struct EmbeddedDecode {
  std::vector<std::vector<std::string>> items;
  int quarantined = 0;
  bool malformed = false;
};
inline EmbeddedDecode decodeEmbedded(
    const std::vector<std::string>& flat) {
  EmbeddedDecode r;
  const size_t whole =
      flat.size() / kEmbeddedStride;
  for (size_t i = 0; i < whole; ++i) {
    std::vector<std::string> rec(
        flat.begin() + i * kEmbeddedStride,
        flat.begin() + (i + 1) * kEmbeddedStride);
    if (rec[0].empty()) {
      ++r.quarantined; /* id-less record */
      r.malformed = true;
      continue;
    }
    r.items.push_back(rec);
  }
  if (flat.size() % kEmbeddedStride != 0) {
    ++r.quarantined; /* partial tail */
    r.malformed = true;
  }
  return r;
}
enum class RestoreOutcome {
  RestoredEdit,
  RestoredCreate,
  DeletedOfferCreate, /* never dropped */
  AccountMismatch,    /* other account gen */
  NoDraft
};
inline RestoreOutcome restoreOutcome(
    const Draft& d, bool draftPresent,
    bool itemStillExists,
    int64_t currentAccountGeneration) {
  if (!draftPresent) return RestoreOutcome::NoDraft;
  if (d.accountGeneration !=
      currentAccountGeneration)
    return RestoreOutcome::AccountMismatch;
  if (d.mode == DraftMode::Create)
    return RestoreOutcome::RestoredCreate;
  return itemStillExists
             ? RestoreOutcome::RestoredEdit
             : RestoreOutcome::DeletedOfferCreate;
}
/* Autosave triggers (Qt parameters). */
enum class AutosaveTrigger {
  EditDebounced, WindowDeactivate, CloseRequest
};
inline bool autosaveOn(AutosaveTrigger t,
                       bool dirty) {
  (void)t; /* all three, when dirty */
  return dirty;
}

/* D-C726-2. UTF-8 wire-byte limit.
 * Bytes, not chars; the counted
 * payload is the exact serialized
 * wire body (attachments included),
 * one count for counter/gate/upload. */
inline int64_t utf8ByteCount(
    const std::string& s) {
  return static_cast<int64_t>(s.size());
}
inline bool validUtf8(const std::string& s) {
  size_t i = 0;
  while (i < s.size()) {
    unsigned char c =
        static_cast<unsigned char>(s[i]);
    size_t extra = 0;
    uint32_t cp = 0;
    if (c < 0x80) { extra = 0; cp = c; }
    else if ((c & 0xE0) == 0xC0) {
      extra = 1; cp = c & 0x1F;
      if (cp < 2) return false; /* overlong */
    } else if ((c & 0xF0) == 0xE0) {
      extra = 2; cp = c & 0x0F;
    } else if ((c & 0xF8) == 0xF0) {
      extra = 3; cp = c & 0x07;
      if (cp > 4) return false;
    } else return false;
    if (i + extra >= s.size() && extra > 0)
      return false;
    for (size_t k = 1; k <= extra; ++k) {
      unsigned char cc =
          static_cast<unsigned char>(s[i + k]);
      if ((cc & 0xC0) != 0x80) return false;
      cp = (cp << 6) | (cc & 0x3F);
    }
    if (extra == 2 && cp < 0x800) return false;
    if (extra == 3 &&
        (cp < 0x10000 || cp > 0x10FFFF))
      return false;
    if (cp >= 0xD800 && cp <= 0xDFFF)
      return false; /* surrogate */
    i += extra + 1;
  }
  return true;
}
struct ByteGate {
  int64_t wireBytes = 0;
  int64_t overage = 0;
  bool withinLimit = false;
  std::string counterText; /* n / 65536 bytes */
};
inline ByteGate byteGate(
    const std::string& wirePayload) {
  ByteGate g;
  g.wireBytes = utf8ByteCount(wirePayload);
  g.withinLimit = g.wireBytes <= kMaxBodyBytes;
  g.overage = g.withinLimit
                  ? 0
                  : g.wireBytes - kMaxBodyBytes;
  g.counterText = std::to_string(g.wireBytes) +
                  " / 65536 bytes";
  return g;
}

/* D-C726-3. Connection + save gate.
 * Every input required (one struct,
 * no bypassing defaults); one
 * session-state source feeds the
 * render gate and the click re-check. */
enum class ConnectionState {
  Connected, Reconnecting, Disconnected
};
struct SaveGateInputs {
  int64_t wireBytes;
  ConnectionState connection;
  bool readOnlyWindow; /* second window */
};
enum class SaveDecision {
  Save,
  BlockedOverLimit,
  BlockedDisconnected,
  BlockedReadOnly
};
inline SaveDecision saveDecision(
    const SaveGateInputs& in) {
  if (in.readOnlyWindow)
    return SaveDecision::BlockedReadOnly;
  if (in.wireBytes > kMaxBodyBytes)
    return SaveDecision::BlockedOverLimit;
  if (in.connection != ConnectionState::Connected)
    return SaveDecision::BlockedDisconnected;
  return SaveDecision::Save;
}
inline bool saveEnabledAtRender(
    const SaveGateInputs& in) {
  return saveDecision(in) == SaveDecision::Save;
}
inline bool reconnectingBanner(
    ConnectionState c) {
  return c == ConnectionState::Reconnecting;
}
/* Click-time re-check: state at click,
 * not render. A drop between render
 * and click blocks with the notice
 * and keeps the draft. */
struct ClickResult {
  SaveDecision decision;
  bool showDisconnectedNotice = false;
  bool draftKept = true;
};
inline ClickResult clickSave(
    const SaveGateInputs& atClick) {
  ClickResult r;
  r.decision = saveDecision(atClick);
  r.showDisconnectedNotice =
      r.decision ==
      SaveDecision::BlockedDisconnected;
  r.draftKept =
      r.decision != SaveDecision::Save;
  return r;
}
/* Ctrl+S is gated exactly like the
 * button; no keyboard bypass. */
inline ClickResult ctrlSSave(
    const SaveGateInputs& atClick) {
  return clickSave(atClick);
}
/* Dirty vs the localized default
 * title: renaming back to default
 * (and body back to original) is
 * clean again. */
inline bool isDirty(const Draft& d,
                    const std::string& originalBody,
                    const std::string& localizedDefaultTitle,
                    const std::string& originalTitle) {
  const bool titleDirty =
      d.mode == DraftMode::Create
          ? d.title != localizedDefaultTitle
          : d.title != originalTitle;
  return titleDirty || d.body != originalBody ||
         !d.attachmentIds.empty();
}
enum class EscapeAction {
  CloseClean, ConfirmDiscard /* default: keep */
};
inline EscapeAction escapeAction(bool dirty) {
  return dirty ? EscapeAction::ConfirmDiscard
               : EscapeAction::CloseClean;
}
/* Same draft key in two windows: the
 * second is read-only, no clobber. */
inline bool secondWindowReadOnly(
    const std::string& openKey,
    const std::string& thisKey) {
  return !openKey.empty() && openKey == thisKey;
}

inline bool notecardDraftOk726() {
  Draft d;
  d.mode = DraftMode::Edit;
  d.targetId = "item-1";
  d.accountGeneration = 3;
  if (draftKey(d) != "edit:item-1") return false;
  if (persistPlan(d) != PersistPlan::WriteAtomic)
    return false;
  if (restoreOutcome(d, true, false, 3) !=
      RestoreOutcome::DeletedOfferCreate)
    return false;
  if (!byteGate(std::string(65536, 'a'))
           .withinLimit)
    return false;
  if (byteGate(std::string(65537, 'a')).overage != 1)
    return false;
  SaveGateInputs in{10, ConnectionState::Connected,
                    false};
  if (clickSave(in).decision != SaveDecision::Save)
    return false;
  in.connection = ConnectionState::Reconnecting;
  auto dropped = clickSave(in);
  if (dropped.decision !=
          SaveDecision::BlockedDisconnected ||
      !dropped.showDisconnectedNotice ||
      !dropped.draftKept)
    return false;
  return true;
}

/* D-C726-4. Consumer. */
class NotecardDraftConsumer {
 public:
  PersistPlan persist(const Draft& d) {
    if (tornDown_)
      return PersistPlan::RefuseNoKey;
    auto p = persistPlan(d);
    if (p == PersistPlan::WriteAtomic) ++persisted_;
    else ++persistRefused_;
    if (d.overLimitFlag) ++overLimitPersisted_;
    return p;
  }
  RestoreOutcome restore(
      const Draft& d, bool present, bool exists,
      int64_t gen) {
    if (tornDown_) return RestoreOutcome::NoDraft;
    auto o = restoreOutcome(d, present, exists, gen);
    if (o == RestoreOutcome::DeletedOfferCreate)
      ++deletedOffered_;
    else if (o == RestoreOutcome::AccountMismatch)
      ++accountMismatch_;
    else if (o != RestoreOutcome::NoDraft)
      ++restored_;
    return o;
  }
  ClickResult save(const SaveGateInputs& in) {
    if (tornDown_)
      return ClickResult{
          SaveDecision::BlockedDisconnected, true,
          true};
    auto r = clickSave(in);
    switch (r.decision) {
      case SaveDecision::Save: ++saved_; break;
      case SaveDecision::BlockedOverLimit:
        ++blockedOverLimit_; break;
      case SaveDecision::BlockedDisconnected:
        ++blockedDisconnected_; break;
      case SaveDecision::BlockedReadOnly:
        ++blockedReadOnly_; break;
    }
    return r;
  }
  int persisted() const { return persisted_; }
  int persistRefused() const {
    return persistRefused_;
  }
  int overLimitPersisted() const {
    return overLimitPersisted_;
  }
  int restored() const { return restored_; }
  int deletedOffered() const {
    return deletedOffered_;
  }
  int accountMismatch() const {
    return accountMismatch_;
  }
  int saved() const { return saved_; }
  int blockedOverLimit() const {
    return blockedOverLimit_;
  }
  int blockedDisconnected() const {
    return blockedDisconnected_;
  }
  int blockedReadOnly() const {
    return blockedReadOnly_;
  }
  bool tornDown() const { return tornDown_; }
  const char* status() const {
    return tornDown_ ? "torn_down" : "ready";
  }
  void teardown() {
    tornDown_ = true;
    persisted_ = persistRefused_ =
        overLimitPersisted_ = restored_ =
            deletedOffered_ = accountMismatch_ =
                saved_ = blockedOverLimit_ =
                    blockedDisconnected_ =
                        blockedReadOnly_ = 0;
  }
 private:
  bool tornDown_ = false;
  int persisted_ = 0, persistRefused_ = 0;
  int overLimitPersisted_ = 0, restored_ = 0;
  int deletedOffered_ = 0, accountMismatch_ = 0;
  int saved_ = 0, blockedOverLimit_ = 0;
  int blockedDisconnected_ = 0;
  int blockedReadOnly_ = 0;
};

inline bool planOk726(bool keyedDraft, bool bounded,
                      bool restoreResolves,
                      bool byteLimit, bool wireCount,
                      bool connectionGate,
                      bool clickRecheck, bool dirty,
                      bool qtMount,
                      bool teardownRefuses) {
  return keyedDraft && bounded && restoreResolves &&
         byteLimit && wireCount && connectionGate &&
         clickRecheck && dirty && qtMount &&
         teardownRefuses;
}

}  // namespace linkpoint::notecarddraft
