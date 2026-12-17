/* ParcelEditDraftPolicy.h -- mirror cycle 697 (Linux).
 * Target: Android PR #1558 (merge 8f79082a, in head
 * 30631c3d) "dirty-tracked ParcelEditDraft ... to
 * ParcelAdminScreen": per-field dirty tracking against the
 * latest server baseline so live ParcelProperties updates
 * never silently overwrite active edits; clean fields sync,
 * dirty fields are preserved, a server change to a dirty
 * field raises serverChangedWhileDirty, and crossing onto
 * another parcel with unsaved edits holds a pending switch
 * instead of discarding the draft. Linux had only the c491
 * parcel admin gate -- no draft policy.
 *
 * Linux translation (Qt6 desktop, keyboard/mouse, resizable
 * multi-window, XDG): parcel admin dock (QFormLayout);
 * dirty fields get a modified marker, Ctrl+S saves, Esc
 * reloads only after confirmation when dirty; conflict and
 * parcel-switch banners are inline QFrame rows with Keep /
 * Reload and Discard-and-load / Keep-editing buttons,
 * announced via AT-SPI polite live region, focus never
 * stolen. Qt6/moc + base .so parcel feed pending U-66 --
 * contract only, not claimed.
 *
 * D-C697-1 fields + per-field dirty vs baseline,
 * D-C697-2 reconcile (same parcel sync/preserve/conflict,
 *          different parcel clean-switch / pending hold),
 * D-C697-3 banner actions (keep local, reload server,
 *          discard-and-load pending, keep editing/dismiss),
 * D-C697-4 confirmed-clear by ParcelUpdateFlags bitmask /
 *          auto-return, retry bounds, consumer counters.
 * Defects not copied: Android compares passHours through
 * its formatted text (kept -- it is the input contract);
 * a confirmed parcel for a different localId is ignored
 * for reconcile (kept, but counted by the consumer);
 * clearing dirty fields snaps them to the OLD baseline
 * before reconciling the confirmed parcel (kept verbatim
 * -- the confirmed values then win via reconcile).
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>

namespace linkpoint::parceldraft {

inline constexpr int kCycle = 697;
inline constexpr int kDecisions = 4;
inline constexpr const char* kDockObjectName =
    "parcel_admin_dock";
inline constexpr const char* kLabelKey =
    "parcel.admin.title";
inline constexpr const char* kStatusKey =
    "shell.parcel.draft_status";
inline constexpr const char* kSaveShortcut = "Ctrl+S";

/* ParcelUpdateFlags (Android core Models.kt, verbatim). */
inline constexpr std::int64_t kUpdParcelFlags = 0x00000001;
inline constexpr std::int64_t kUpdName = 0x00000004;
inline constexpr std::int64_t kUpdDesc = 0x00000008;
inline constexpr std::int64_t kUpdMusicUrl = 0x00000010;
inline constexpr std::int64_t kUpdMediaUrl = 0x00000020;
inline constexpr std::int64_t kUpdPassPrice = 0x00000200;
inline constexpr std::int64_t kUpdPassHours = 0x00000400;
inline constexpr std::int64_t kUpdUserLocation = 0x00004000;
inline constexpr std::int64_t kUpdUserLookAt = 0x00008000;
inline constexpr std::int64_t kUpdLandingType = 0x00010000;

enum class Field : int {
  Name = 0, Description, MusicUrl, MediaUrl, Flags,
  LandingType, LandingLocation, LandingLookAt,
  AutoReturn, PassPrice, PassHours
};
inline constexpr int kFieldCount = 11;
inline constexpr std::uint32_t fieldBit(Field f) {
  return 1u << static_cast<int>(f);
}

struct Vec3 {
  float x = 0, y = 0, z = 0;
  bool operator==(const Vec3& o) const {
    return x == o.x && y == o.y && z == o.z;
  }
  bool operator!=(const Vec3& o) const { return !(*this == o); }
};

/* Server ParcelInfo subset the draft tracks. */
struct Parcel {
  int localId = 0;
  std::string name, description, musicUrl, mediaUrl;
  std::int64_t parcelFlags = 0;
  int landingType = 0;
  Vec3 userLocation, userLookAt;
  int otherCleanTime = 0;
  int passPrice = 0;
  float passHours = 0;
  bool operator==(const Parcel& o) const {
    return localId == o.localId && name == o.name &&
           description == o.description &&
           musicUrl == o.musicUrl && mediaUrl == o.mediaUrl &&
           parcelFlags == o.parcelFlags &&
           landingType == o.landingType &&
           userLocation == o.userLocation &&
           userLookAt == o.userLookAt &&
           otherCleanTime == o.otherCleanTime &&
           passPrice == o.passPrice &&
           passHours == o.passHours;
  }
  bool operator!=(const Parcel& o) const { return !(*this == o); }
};

/* Android formatParcelPassHoursInput verbatim: non-finite
 * or <=0 -> "0", integral -> integer text, else decimal. */
inline std::string formatPassHours(float h) {
  if (!std::isfinite(h) || h <= 0) return "0";
  if (std::fmod(h, 1.0f) == 0)
    return std::to_string(static_cast<int>(h));
  char buf[32];
  std::snprintf(buf, sizeof buf, "%g", static_cast<double>(h));
  return buf;
}
inline std::string passPriceTextOf(const Parcel& p) {
  return std::to_string(p.passPrice < 0 ? 0 : p.passPrice);
}

class Draft {
 public:
  explicit Draft(Parcel baseline) : baseline_(baseline) {
    loadFrom(baseline_);
  }
  static Draft fromParcel(const Parcel& p) { return Draft(p); }

  const Parcel& baseline() const { return baseline_; }
  int localId() const { return baseline_.localId; }
  const std::string& name() const { return name_; }
  const std::string& description() const { return description_; }
  const std::string& musicUrl() const { return musicUrl_; }
  const std::string& mediaUrl() const { return mediaUrl_; }
  std::int64_t flags() const { return flags_; }
  int landingType() const { return landingType_; }
  Vec3 landingLocation() const { return landingLocation_; }
  Vec3 landingLookAt() const { return landingLookAt_; }
  const std::string& autoReturnText() const {
    return autoReturnText_;
  }
  const std::string& passPriceText() const {
    return passPriceText_;
  }
  const std::string& passHoursText() const {
    return passHoursText_;
  }
  std::uint32_t dirtyMask() const { return dirty_; }
  bool hasDirtyFields() const { return dirty_ != 0; }
  bool isDirty(Field f) const {
    return (dirty_ & fieldBit(f)) != 0;
  }
  bool serverChangedWhileDirty() const {
    return serverChangedWhileDirty_;
  }
  const std::optional<Parcel>& pendingParcelSwitch() const {
    return pending_;
  }
  std::optional<int> dismissedSwitchLocalId() const {
    return dismissed_;
  }

  /* D-C697-1: editing back to the baseline value clears
   * that field's dirty bit; clearing the last dirty field
   * also clears conflict/pending/dismissed state. */
  void withName(std::string v) {
    name_ = v; mark(Field::Name, v == baseline_.name);
  }
  void withDescription(std::string v) {
    description_ = v;
    mark(Field::Description, v == baseline_.description);
  }
  void withMusicUrl(std::string v) {
    musicUrl_ = v; mark(Field::MusicUrl, v == baseline_.musicUrl);
  }
  void withMediaUrl(std::string v) {
    mediaUrl_ = v; mark(Field::MediaUrl, v == baseline_.mediaUrl);
  }
  void withFlags(std::int64_t v) {
    flags_ = v; mark(Field::Flags, v == baseline_.parcelFlags);
  }
  void withLandingType(int v) {
    landingType_ = v;
    mark(Field::LandingType, v == baseline_.landingType);
  }
  void withLandingLocation(Vec3 v) {
    landingLocation_ = v;
    mark(Field::LandingLocation, v == baseline_.userLocation);
  }
  void withLandingLookAt(Vec3 v) {
    landingLookAt_ = v;
    mark(Field::LandingLookAt, v == baseline_.userLookAt);
  }
  void withAutoReturnText(std::string v) {
    autoReturnText_ = v;
    mark(Field::AutoReturn,
         v == std::to_string(baseline_.otherCleanTime));
  }
  void withPassPriceText(std::string v) {
    passPriceText_ = v;
    mark(Field::PassPrice, v == passPriceTextOf(baseline_));
  }
  void withPassHoursText(std::string v) {
    passHoursText_ = v;
    mark(Field::PassHours, v == formatPassHours(baseline_.passHours));
  }

  /* D-C697-2 reconcile, Android verbatim. */
  void reconcile(const Parcel& incoming) {
    if (incoming.localId != localId()) {
      if (!hasDirtyFields()) {
        *this = Draft(incoming);
        return;
      }
      if (dismissed_ && incoming.localId == *dismissed_)
        pending_.reset();
      else
        pending_ = incoming;
      return;
    }
    if (incoming == baseline_ && !pending_ && !dismissed_)
      return;
    bool conflicted = false;
    for (int i = 0; i < kFieldCount; i++) {
      Field f = static_cast<Field>(i);
      if (isDirty(f) && serverFieldChanged(baseline_, incoming, f) &&
          !draftMatchesServer(incoming, f))
        conflicted = true;
    }
    Parcel old = baseline_;
    baseline_ = incoming;
    if (!isDirty(Field::Name)) name_ = incoming.name;
    if (!isDirty(Field::Description))
      description_ = incoming.description;
    if (!isDirty(Field::MusicUrl)) musicUrl_ = incoming.musicUrl;
    if (!isDirty(Field::MediaUrl)) mediaUrl_ = incoming.mediaUrl;
    if (!isDirty(Field::Flags)) flags_ = incoming.parcelFlags;
    if (!isDirty(Field::LandingType))
      landingType_ = incoming.landingType;
    if (!isDirty(Field::LandingLocation))
      landingLocation_ = incoming.userLocation;
    if (!isDirty(Field::LandingLookAt))
      landingLookAt_ = incoming.userLookAt;
    if (!isDirty(Field::AutoReturn))
      autoReturnText_ = std::to_string(incoming.otherCleanTime);
    if (!isDirty(Field::PassPrice))
      passPriceText_ = passPriceTextOf(incoming);
    if (!isDirty(Field::PassHours))
      passHoursText_ = formatPassHours(incoming.passHours);
    (void)old;
    serverChangedWhileDirty_ =
        serverChangedWhileDirty_ || conflicted;
    pending_.reset();
    dismissed_.reset();
  }

  /* D-C697-3 banner actions. */
  void keepLocalEdits() { serverChangedWhileDirty_ = false; }
  void reloadServerValues() { *this = Draft(baseline_); }
  bool discardAndLoadPendingParcel() {
    if (!pending_) return false;
    *this = Draft(*pending_);
    return true;
  }
  void keepEditingAfterParcelSwitch() {
    if (pending_) dismissed_ = pending_->localId;
    pending_.reset();
  }

  /* D-C697-4 confirmed clears. */
  static std::uint32_t fieldsForUpdateFlags(std::int64_t u) {
    std::uint32_t m = 0;
    if (u & kUpdName) m |= fieldBit(Field::Name);
    if (u & kUpdDesc) m |= fieldBit(Field::Description);
    if (u & kUpdMusicUrl) m |= fieldBit(Field::MusicUrl);
    if (u & kUpdMediaUrl) m |= fieldBit(Field::MediaUrl);
    if (u & kUpdParcelFlags) m |= fieldBit(Field::Flags);
    if (u & kUpdLandingType) m |= fieldBit(Field::LandingType);
    if (u & kUpdUserLocation)
      m |= fieldBit(Field::LandingLocation);
    if (u & kUpdUserLookAt) m |= fieldBit(Field::LandingLookAt);
    if (u & kUpdPassPrice) m |= fieldBit(Field::PassPrice);
    if (u & kUpdPassHours) m |= fieldBit(Field::PassHours);
    return m;
  }
  void clearDirtyForUpdateFlags(
      std::int64_t u,
      const std::optional<Parcel>& confirmed = std::nullopt) {
    clearDirtyFields(fieldsForUpdateFlags(u), confirmed);
  }
  void clearDirtyForAutoReturn(
      const std::optional<Parcel>& confirmed = std::nullopt) {
    clearDirtyFields(fieldBit(Field::AutoReturn), confirmed);
  }

 private:
  void loadFrom(const Parcel& p) {
    name_ = p.name; description_ = p.description;
    musicUrl_ = p.musicUrl; mediaUrl_ = p.mediaUrl;
    flags_ = p.parcelFlags; landingType_ = p.landingType;
    landingLocation_ = p.userLocation;
    landingLookAt_ = p.userLookAt;
    autoReturnText_ = std::to_string(p.otherCleanTime);
    passPriceText_ = passPriceTextOf(p);
    passHoursText_ = formatPassHours(p.passHours);
  }
  void mark(Field f, bool matchesBaseline) {
    if (matchesBaseline) dirty_ &= ~fieldBit(f);
    else dirty_ |= fieldBit(f);
    if (dirty_ == 0) {
      serverChangedWhileDirty_ = false;
      pending_.reset();
      dismissed_.reset();
    }
  }
  bool draftMatchesServer(const Parcel& s, Field f) const {
    switch (f) {
      case Field::Name: return name_ == s.name;
      case Field::Description: return description_ == s.description;
      case Field::MusicUrl: return musicUrl_ == s.musicUrl;
      case Field::MediaUrl: return mediaUrl_ == s.mediaUrl;
      case Field::Flags: return flags_ == s.parcelFlags;
      case Field::LandingType: return landingType_ == s.landingType;
      case Field::LandingLocation:
        return landingLocation_ == s.userLocation;
      case Field::LandingLookAt:
        return landingLookAt_ == s.userLookAt;
      case Field::AutoReturn:
        return autoReturnText_ ==
               std::to_string(s.otherCleanTime);
      case Field::PassPrice:
        return passPriceText_ == passPriceTextOf(s);
      case Field::PassHours:
        return passHoursText_ == formatPassHours(s.passHours);
    }
    return false;
  }
  static bool serverFieldChanged(const Parcel& a,
                                 const Parcel& b, Field f) {
    switch (f) {
      case Field::Name: return a.name != b.name;
      case Field::Description: return a.description != b.description;
      case Field::MusicUrl: return a.musicUrl != b.musicUrl;
      case Field::MediaUrl: return a.mediaUrl != b.mediaUrl;
      case Field::Flags: return a.parcelFlags != b.parcelFlags;
      case Field::LandingType: return a.landingType != b.landingType;
      case Field::LandingLocation:
        return a.userLocation != b.userLocation;
      case Field::LandingLookAt:
        return a.userLookAt != b.userLookAt;
      case Field::AutoReturn:
        return a.otherCleanTime != b.otherCleanTime;
      case Field::PassPrice: return a.passPrice != b.passPrice;
      case Field::PassHours:
        return formatPassHours(a.passHours) !=
               formatPassHours(b.passHours);
    }
    return false;
  }
  void clearDirtyFields(
      std::uint32_t toClear,
      const std::optional<Parcel>& confirmed) {
    /* Snap cleared fields to the OLD baseline first. */
    if (toClear & fieldBit(Field::Name)) name_ = baseline_.name;
    if (toClear & fieldBit(Field::Description))
      description_ = baseline_.description;
    if (toClear & fieldBit(Field::MusicUrl))
      musicUrl_ = baseline_.musicUrl;
    if (toClear & fieldBit(Field::MediaUrl))
      mediaUrl_ = baseline_.mediaUrl;
    if (toClear & fieldBit(Field::Flags))
      flags_ = baseline_.parcelFlags;
    if (toClear & fieldBit(Field::LandingType))
      landingType_ = baseline_.landingType;
    if (toClear & fieldBit(Field::LandingLocation))
      landingLocation_ = baseline_.userLocation;
    if (toClear & fieldBit(Field::LandingLookAt))
      landingLookAt_ = baseline_.userLookAt;
    if (toClear & fieldBit(Field::AutoReturn))
      autoReturnText_ = std::to_string(baseline_.otherCleanTime);
    if (toClear & fieldBit(Field::PassPrice))
      passPriceText_ = passPriceTextOf(baseline_);
    if (toClear & fieldBit(Field::PassHours))
      passHoursText_ = formatPassHours(baseline_.passHours);
    dirty_ &= ~toClear;
    if (dirty_ == 0) {
      serverChangedWhileDirty_ = false;
      pending_.reset();
      dismissed_.reset();
    }
    if (confirmed && confirmed->localId == localId() &&
        *confirmed != baseline_)
      reconcile(*confirmed);
  }

  Parcel baseline_;
  std::string name_, description_, musicUrl_, mediaUrl_;
  std::int64_t flags_ = 0;
  int landingType_ = 0;
  Vec3 landingLocation_, landingLookAt_;
  std::string autoReturnText_, passPriceText_, passHoursText_;
  std::uint32_t dirty_ = 0;
  bool serverChangedWhileDirty_ = false;
  std::optional<Parcel> pending_;
  std::optional<int> dismissed_;
};

/* D-C697-4 retry bounds: 4 m cell around position, region
 * centre 124..128 fallback when unavailable/non-finite. */
struct Bounds { float west, south, east, north; };
inline constexpr float kGridStepMeters = 4.0f;
inline constexpr float kRegionSizeMeters = 256.0f;
inline Bounds retryBoundsForPosition(
    const std::optional<Vec3>& pos) {
  const float step = kGridStepMeters;
  const float maxOrigin = kRegionSizeMeters - step;
  if (!pos || !std::isfinite(pos->x) || !std::isfinite(pos->y))
    return {124, 124, 128, 128};
  auto clamp = [](float v, float hi) {
    return v < 0 ? 0 : (v > hi ? hi : v);
  };
  float west = clamp(std::floor(clamp(pos->x, maxOrigin) / step) *
                         step,
                     maxOrigin);
  float south = clamp(std::floor(clamp(pos->y, maxOrigin) / step) *
                          step,
                      maxOrigin);
  return {west, south, west + step, south + step};
}

/* D-C697-4 consumer: one draft, counters, teardown. */
class Consumer {
 public:
  void feed(const Parcel& p) {
    if (!draft_) { draft_ = Draft(p); return; }
    bool wasConflict = draft_->serverChangedWhileDirty();
    bool hadPending = draft_->pendingParcelSwitch().has_value();
    int beforeId = draft_->localId();
    draft_->reconcile(p);
    reconciles_++;
    if (!wasConflict && draft_->serverChangedWhileDirty())
      conflicts_++;
    if (!hadPending && draft_->pendingParcelSwitch())
      pendingSwitches_++;
    if (p.localId != beforeId && draft_->localId() == p.localId)
      cleanSwitches_++;
  }
  Draft* draft() { return draft_ ? &*draft_ : nullptr; }
  const Draft* draft() const {
    return draft_ ? &*draft_ : nullptr;
  }
  int reconciles() const { return reconciles_; }
  int conflicts() const { return conflicts_; }
  int pendingSwitches() const { return pendingSwitches_; }
  int cleanSwitches() const { return cleanSwitches_; }
  std::string status() const {
    return std::string(kStatusKey) + ": " +
           (!draft_ ? "none"
                    : draft_->hasDirtyFields() ? "dirty"
                                               : "clean");
  }
  void teardown() {
    draft_.reset();
    reconciles_ = conflicts_ = pendingSwitches_ = 0;
    cleanSwitches_ = 0;
  }

 private:
  std::optional<Draft> draft_;
  int reconciles_ = 0, conflicts_ = 0;
  int pendingSwitches_ = 0, cleanSwitches_ = 0;
};

inline bool parcelDraftOk697() {
  Parcel p; p.localId = 7; p.name = "Home";
  p.description = "d"; p.passPrice = -5; p.passHours = 1.5f;
  Draft d(p);
  if (d.hasDirtyFields() || d.passPriceText() != "0" ||
      d.passHoursText() != "1.5")
    return false;
  d.withName("Mine");
  Parcel inc = p; inc.name = "Theirs"; inc.description = "d2";
  d.reconcile(inc);
  if (d.name() != "Mine" || d.description() != "d2" ||
      !d.serverChangedWhileDirty())
    return false;
  Parcel other; other.localId = 8; other.name = "Next";
  d.reconcile(other);
  if (!d.pendingParcelSwitch() || d.localId() != 7)
    return false;
  return d.discardAndLoadPendingParcel() &&
         d.localId() == 8 && !d.hasDirtyFields();
}

}  // namespace linkpoint::parceldraft
