/* PlacesSwitchRowPolicy.h — mirror cycle 673.
 * Origin: Linkpoint-Android 57444d6d..d70978d5
 * (37 commits / 102 files, exact via PAT
 * compare). The Places-drawer delta in that
 * range (788d323f "Adopt shared audio controls
 * and wire Theme Studio and voice bar cues")
 * replaced PlacesDrawer's two hand-rolled
 * switch rows — the favorites-bar visibility
 * toggle (places_favorites_bar_switch) and the
 * create-landmark pin-to-favorites toggle
 * (places_create_landmark_pin_switch), each a
 * Row.toggleable(role=Switch) wrapping a
 * ThemedSwitch(onCheckedChange=null) — with
 * the shared ThemedSwitchRow(title, checked,
 * onCheckedChange). Base 4e6fe177 is a
 * rigging/bounds helper extraction refactor
 * with no shell contract; nothing to mirror
 * from it. Audit gap was real: Linux had no
 * Places switch-row policy at all and no
 * shared switch-row owner, so a Qt Places
 * panel would hand-roll both rows again —
 * the exact duplication Android just removed,
 * with the double-activation risk (row click
 * AND switch click both toggling) that the
 * onCheckedChange=null dance existed to avoid.
 * Linux parameters: desktop keyboard/mouse
 * shell, Qt 6 + Vulkan over the base
 * linuxX64/linuxArm64 C ABI. One shared
 * switch-row policy owns both rows: a single
 * activation owner, 48px minimum row height,
 * AT-SPI switch role, keyboard Space/Enter
 * parity with mouse, toggle cue direction
 * from c667 (on = ToggleOn, off = ToggleOff,
 * exactly once per gesture). The favorites
 * row is host-owned (checked state flows in,
 * toggle emits intent); the pin row is a
 * dialog-local draft reset to its default on
 * every dialog open (Android pinDefault).
 * Favorites-bar visibility keeps Android's
 * rule: !zen && pref && (!rlva ||
 * canTeleportLandmark). Qt6/moc compile, the
 * Qt Places panel, and the base .so landmark
 * feed are U-66 pending, labelled; arm64 CI
 * pending. Never invent protocol behaviour. */
#pragma once
#include <cstdint>
#include <string>

namespace linkpoint::placesswitchrow {

inline constexpr int kCycle = 673;
inline constexpr int kDecisions = 4;
/* Android rows carried defaultMinSize(48.dp);
 * desktop keeps 48px so the row stays a
 * comfortable mouse + keyboard target. */
inline constexpr int kMinRowHeightPx = 48;
inline constexpr int kRowCount = 2;
inline constexpr const char* kFavoritesObjectName =
    "places_favorites_bar_switch";
inline constexpr const char* kPinObjectName =
    "places_create_landmark_pin_switch";
inline constexpr const char* kFavoritesLabelKey =
    "world.places.favorites_bar_toggle";
inline constexpr const char* kPinLabelKey =
    "world.map.bookmark_pin_to_favorites";
inline constexpr const char* kStatusTextKey =
    "world.places.switch_rows_status";

/* D-C673-1 row descriptors. Both Places
 * switches are instances of ONE shared row,
 * never hand-rolled per call site: same
 * height, same switch role, same activation
 * semantics; only the object name, label key,
 * and state ownership differ. An unknown row
 * kind never defaults to a real row. */
enum class RowKind { FavoritesBar, CreateLandmarkPin, Unknown };
enum class Ownership { HostOwned, DraftLocal };

struct RowDescriptor {
  RowKind kind = RowKind::Unknown;
  const char* objectName = "";
  const char* labelKey = "";
  Ownership ownership = Ownership::HostOwned;
  int minHeightPx = 0;
  bool valid = false;
};

inline RowDescriptor descriptorFor(RowKind kind) {
  switch (kind) {
    case RowKind::FavoritesBar:
      return {kind, kFavoritesObjectName,
              kFavoritesLabelKey, Ownership::HostOwned,
              kMinRowHeightPx, true};
    case RowKind::CreateLandmarkPin:
      return {kind, kPinObjectName, kPinLabelKey,
              Ownership::DraftLocal, kMinRowHeightPx,
              true};
    case RowKind::Unknown:
      return {};
  }
  return {};
}

/* Favorites-bar visibility, Android
 * PlacesUiLogic.shouldShowFavoritesBar
 * verbatim: hidden in zen, hidden when the
 * pref is off, and RLVa hides it unless
 * landmark teleport is allowed. The switch
 * row itself stays visible in the drawer —
 * this gates the bar, not the toggle. */
inline bool favoritesBarShown(bool isZen, bool pref,
                              bool rlvaEnabled,
                              bool canTeleportLandmark) {
  return !isZen && pref &&
         (!rlvaEnabled || canTeleportLandmark);
}

/* D-C673-2 single activation owner. Every
 * user source — row click, switch click,
 * Space, Enter — funnels through ONE toggle
 * path, so a click landing on the switch
 * inside the row can never toggle twice:
 * events carrying the same gesture token as
 * the last accepted gesture are the same
 * physical gesture seen by two widgets and
 * are suppressed. Programmatic sync (host
 * state flowing in, dialog draft reset) is
 * never a toggle and never cues. A disabled
 * row refuses user activation silently.
 * Cue direction follows c667: turning on is
 * ToggleOn, turning off is ToggleOff. */
enum class ActivationSource {
  RowClick,
  SwitchClick,
  KeyboardSpace,
  KeyboardEnter,
  ProgrammaticSync,
};
enum class Cue { None, ToggleOn, ToggleOff };
enum class Verdict {
  Toggled,
  Synced,
  SuppressedDuplicateGesture,
  RefusedDisabled,
  RefusedUnknownRow,
};

struct ActivationResult {
  Verdict verdict = Verdict::RefusedUnknownRow;
  bool checked = false;
  Cue cue = Cue::None;
  bool intentEmitted = false;
};

class SwitchRow {
 public:
  explicit SwitchRow(RowKind kind)
      : descriptor_(descriptorFor(kind)) {}

  const RowDescriptor& descriptor() const {
    return descriptor_;
  }
  bool checked() const { return checked_; }
  bool enabled() const { return enabled_; }
  void setEnabled(bool enabled) { enabled_ = enabled; }
  int toggleCount() const { return toggleCount_; }
  int syncCount() const { return syncCount_; }
  int suppressedCount() const { return suppressedCount_; }
  int refusedCount() const { return refusedCount_; }

  /* Host/draft state flowing in: sets checked
   * without toggling, cueing, or emitting
   * intent, even on a disabled row (sync is
   * not user activation). */
  ActivationResult sync(bool value) {
    if (!descriptor_.valid) return refuseUnknown();
    checked_ = value;
    ++syncCount_;
    return {Verdict::Synced, checked_, Cue::None, false};
  }

  ActivationResult activate(ActivationSource source,
                            std::uint64_t gestureToken) {
    if (!descriptor_.valid) return refuseUnknown();
    if (source == ActivationSource::ProgrammaticSync)
      return sync(checked_);
    if (!enabled_) {
      ++refusedCount_;
      return {Verdict::RefusedDisabled, checked_,
              Cue::None, false};
    }
    if (gestureToken != 0 &&
        gestureToken == lastGestureToken_) {
      ++suppressedCount_;
      return {Verdict::SuppressedDuplicateGesture,
              checked_, Cue::None, false};
    }
    lastGestureToken_ = gestureToken;
    checked_ = !checked_;
    ++toggleCount_;
    return {Verdict::Toggled, checked_,
            checked_ ? Cue::ToggleOn : Cue::ToggleOff,
            descriptor_.ownership ==
                Ownership::HostOwned};
  }

  void teardown() {
    checked_ = false;
    enabled_ = true;
    lastGestureToken_ = 0;
    toggleCount_ = syncCount_ = suppressedCount_ =
        refusedCount_ = 0;
  }

 private:
  ActivationResult refuseUnknown() {
    ++refusedCount_;
    return {Verdict::RefusedUnknownRow, checked_,
            Cue::None, false};
  }
  RowDescriptor descriptor_;
  bool checked_ = false;
  bool enabled_ = true;
  std::uint64_t lastGestureToken_ = 0;
  int toggleCount_ = 0;
  int syncCount_ = 0;
  int suppressedCount_ = 0;
  int refusedCount_ = 0;
};

/* D-C673-3 dialog draft lifecycle. The pin
 * row is dialog-local: opening the create-
 * landmark dialog resets the draft to the
 * caller's pin default (Android assigns
 * createPinToFavorites = pinDefault on every
 * open), toggling edits only the draft, and
 * the value is read once at create time.
 * Cancelling discards the draft; the next
 * open resets again — a stale pin choice
 * never leaks into the next landmark. */
class PinDraft {
 public:
  void openDialog(bool pinDefault) {
    open_ = true;
    row_.sync(pinDefault);
  }
  ActivationResult toggle(ActivationSource source,
                          std::uint64_t gestureToken) {
    if (!open_)
      return {Verdict::RefusedDisabled, row_.checked(),
              Cue::None, false};
    return row_.activate(source, gestureToken);
  }
  bool pinToFavorites() const { return row_.checked(); }
  bool isOpen() const { return open_; }
  /* Create reads the draft and closes;
   * cancel closes without reading. Either
   * way the draft is spent. */
  bool consumeForCreate() {
    const bool value = row_.checked();
    open_ = false;
    return value;
  }
  void cancel() { open_ = false; }
  SwitchRow& row() { return row_; }
  const SwitchRow& row() const { return row_; }

 private:
  SwitchRow row_{RowKind::CreateLandmarkPin};
  bool open_ = false;
};

/* D-C673-4 consumer aggregate. The Places
 * panel owns both rows through this one
 * consumer: favorites intent goes to the
 * host (persisted pref), pin edits stay in
 * the draft, counters name what happened for
 * the status line, and teardown silences
 * both rows. Presentation is empty for an
 * unknown row — never a defaulted label. */
struct RowPresentation {
  bool shown = false;
  const char* objectName = "";
  const char* labelKey = "";
  int minHeightPx = 0;
  bool checked = false;
  bool enabled = false;
};

inline RowPresentation presentationFor(const SwitchRow& row) {
  const RowDescriptor& d = row.descriptor();
  if (!d.valid) return {};
  return {true, d.objectName, d.labelKey, d.minHeightPx,
          row.checked(), row.enabled()};
}

class PlacesSwitchRows {
 public:
  SwitchRow& favorites() { return favorites_; }
  const SwitchRow& favorites() const { return favorites_; }
  PinDraft& pinDraft() { return pinDraft_; }
  const PinDraft& pinDraft() const { return pinDraft_; }

  int totalToggles() const {
    return favorites_.toggleCount() +
           pinDraft_.row().toggleCount();
  }
  int totalSuppressed() const {
    return favorites_.suppressedCount() +
           pinDraft_.row().suppressedCount();
  }
  std::string statusLine() const {
    return std::string(kStatusTextKey) +
           ": toggles=" + std::to_string(totalToggles()) +
           " suppressed=" +
           std::to_string(totalSuppressed()) +
           " favorites=" +
           (favorites_.checked() ? "on" : "off") +
           " pin=" +
           (pinDraft_.pinToFavorites() ? "on" : "off");
  }
  void teardown() {
    favorites_.teardown();
    pinDraft_.cancel();
    pinDraft_.row().teardown();
  }

 private:
  SwitchRow favorites_{RowKind::FavoritesBar};
  PinDraft pinDraft_;
};

inline bool placesSwitchRowOk673() {
  PlacesSwitchRows rows;
  rows.favorites().sync(true);
  auto a = rows.favorites().activate(
      ActivationSource::SwitchClick, 7);
  auto dup = rows.favorites().activate(
      ActivationSource::RowClick, 7);
  rows.pinDraft().openDialog(true);
  auto pin = rows.pinDraft().toggle(
      ActivationSource::KeyboardSpace, 9);
  return a.verdict == Verdict::Toggled && !a.checked &&
         a.cue == Cue::ToggleOff && a.intentEmitted &&
         dup.verdict ==
             Verdict::SuppressedDuplicateGesture &&
         pin.verdict == Verdict::Toggled && !pin.checked &&
         !pin.intentEmitted &&
         favoritesBarShown(false, true, true, false) ==
             false &&
         favoritesBarShown(false, true, true, true) &&
         descriptorFor(RowKind::Unknown).valid == false;
}

}  // namespace linkpoint::placesswitchrow
