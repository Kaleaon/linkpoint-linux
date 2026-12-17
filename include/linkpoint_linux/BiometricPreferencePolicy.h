/* BiometricPreferencePolicy.h -- mirror cycle 712
 * (Linux). Newest Android b8da91cc..0b99ce42 is
 * the destination health badge (Linux c711 already
 * landed it from Apple 09a704a1; layout spacing /
 * key aliases in that commit are Android-shell
 * trivia). Queued parity advanced instead: Apple
 * 3a725b59 biometric preference save seam (session
 * 1448) on top of the c709 gate. Apple/Android
 * contract: opt-in enabled flag (default off),
 * L$ threshold default 100 clamped 0..100000 on
 * BOTH read and write (0 gates every payment),
 * presets 0/50/100/250/500/1000, capability check
 * with clean fallback (transmit without prompting)
 * when nothing is enrolled, so an unenrolled device
 * is never dead-ended. Linux c709 landed only the
 * dismissal gate + generation guard; it had no
 * preference, no evaluate decision, and no
 * load/save seam (grep-verified).
 *
 * Linux translation (Qt6 desktop, mouse+keyboard,
 * resizable multi-window, AT-SPI, XDG): preference
 * persists via QSettings keys
 * commerce/biometricPaymentConfirmEnabled and
 * commerce/biometricPaymentThresholdLinden under
 * ~/.config/linkpoint/ (IniFormat); the settings
 * toggle + threshold picker (presets + free entry,
 * clamped on write) is the writer seam. Capability
 * is polkit/fprintd-shaped (available /
 * none-enrolled / no-hardware / unavailable), never
 * Face ID/Touch ID copy. Qt6/moc mount, the real
 * polkit/fprintd authenticator, and base .so
 * payment feed are pending U-66 -- contract only,
 * not claimed; no protocol behaviour invented
 * (gate decision only, c701/base owns the wire).
 * Gate still defaults off: behaviour unchanged
 * until the toggle lands.
 *
 * D-C712-1 threshold clamp/presets/default,
 * D-C712-2 evaluate decision (disabled/below ->
 *          allow, active+capable -> prompt,
 *          active+incapable -> fallback),
 * D-C712-3 preference load/save seam (unwritten
 *          defaults, roundtrip, clamp on write
 *          AND read, corrupt values fail safe),
 * D-C712-4 consumer/counters/status/teardown.
 */
#pragma once
#include <cstdint>
#include <optional>
#include <string>

namespace linkpoint::biometricpref {

inline constexpr int kCycle = 712;
inline constexpr int kDecisions = 4;
inline constexpr const char* kStatusObjectName =
    "biometric_preference_status";
inline constexpr const char* kStatusKey =
    "shell.commerce.biometric_preference_status";
inline constexpr const char* kToggleObjectName =
    "biometric_payment_confirm_toggle";
inline constexpr const char* kPickerObjectName =
    "biometric_payment_threshold_picker";
inline constexpr const char* kEnabledKey =
    "commerce/biometricPaymentConfirmEnabled";
inline constexpr const char* kThresholdKey =
    "commerce/biometricPaymentThresholdLinden";
inline constexpr int64_t kDefaultThresholdLinden = 100;
inline constexpr int64_t kMinThresholdLinden = 0;
inline constexpr int64_t kMaxThresholdLinden = 100000;
inline constexpr int64_t kThresholdPresetsLinden[] = {
    0, 50, 100, 250, 500, 1000};
inline constexpr int kThresholdPresetCount = 6;

/* ---- D-C712-1: clamp / presets ---- */
inline int64_t clampThreshold(int64_t value) {
  if (value < kMinThresholdLinden)
    return kMinThresholdLinden;
  if (value > kMaxThresholdLinden)
    return kMaxThresholdLinden;
  return value;
}
inline bool isPreset(int64_t value) {
  for (int i = 0; i < kThresholdPresetCount; ++i)
    if (kThresholdPresetsLinden[i] == value) return true;
  return false;
}
/* Picker selection: exact preset, else custom (-1);
 * a custom value is kept verbatim (clamped), never
 * snapped to the nearest preset. */
inline int presetIndex(int64_t value) {
  for (int i = 0; i < kThresholdPresetCount; ++i)
    if (kThresholdPresetsLinden[i] == value) return i;
  return -1;
}

/* ---- D-C712-2: evaluate decision ---- */
enum class Capability {
  Available,
  NoneEnrolled,
  NoHardware,
  Unavailable
};
inline bool capabilityAvailable(Capability c) {
  return c == Capability::Available;
}
enum class Decision {
  AllowDirectly,
  RequirePrompt,
  FallbackUnavailable
};
struct Evaluation {
  Decision decision = Decision::AllowDirectly;
  Capability capability = Capability::Unavailable;
  int64_t effectiveThreshold = kDefaultThresholdLinden;
  bool gatesEveryPayment = false;
};
/* Android evaluatePaymentGate verbatim: disabled
 * allows; amount below clamped threshold allows
 * (threshold 0 gates every payment, incl. L$0);
 * active + capable prompts; active + incapable
 * falls back cleanly carrying the capability. */
inline Evaluation evaluate(bool enabled, int64_t amountLinden,
                           int64_t thresholdLinden,
                           Capability capability) {
  Evaluation e;
  e.capability = capability;
  e.effectiveThreshold = clampThreshold(thresholdLinden);
  e.gatesEveryPayment = e.effectiveThreshold == 0;
  if (!enabled) return e;
  if (amountLinden < e.effectiveThreshold) return e;
  e.decision = capabilityAvailable(capability)
      ? Decision::RequirePrompt
      : Decision::FallbackUnavailable;
  return e;
}

/* ---- D-C712-3: preference load/save seam ---- */
/* QSettings-shaped store seam: the Qt host adapts
 * QSettings (IniFormat, XDG) to this; tests use an
 * isolated in-memory store (Apple suite analog). */
struct Store {
  std::optional<bool> enabled;
  std::optional<int64_t> thresholdLinden;
  bool corruptEnabled = false;
  bool corruptThreshold = false;
};
struct Preference {
  bool enabled = false;  // opt-in, default off
  int64_t thresholdLinden = kDefaultThresholdLinden;
  bool operator==(const Preference& o) const {
    return enabled == o.enabled &&
           thresholdLinden == o.thresholdLinden;
  }
};
/* Load: unwritten keys keep opt-in-off defaults;
 * threshold clamps on read; corrupt values fail
 * safe to the defaults, never to enabled. */
inline Preference load(const Store& store) {
  Preference p;
  p.enabled = (!store.corruptEnabled && store.enabled)
      ? *store.enabled : false;
  p.thresholdLinden =
      (!store.corruptThreshold && store.thresholdLinden)
          ? clampThreshold(*store.thresholdLinden)
          : kDefaultThresholdLinden;
  return p;
}
/* Save (Apple 3a725b59 seam): threshold clamps on
 * write as well as read, so the picker can never
 * persist an out-of-range value the gate would
 * silently reinterpret. Returns what persisted. */
inline Preference save(const Preference& pref, Store& store) {
  Preference persisted;
  persisted.enabled = pref.enabled;
  persisted.thresholdLinden =
      clampThreshold(pref.thresholdLinden);
  store.enabled = persisted.enabled;
  store.thresholdLinden = persisted.thresholdLinden;
  store.corruptEnabled = false;
  store.corruptThreshold = false;
  return persisted;
}

/* ---- D-C712-4: consumer ---- */
class Consumer {
 public:
  Preference loadFrom(const Store& store) {
    pref_ = load(store);
    ++loads_;
    return pref_;
  }
  Preference saveTo(Store& store) {
    pref_ = save(pref_, store);
    ++saves_;
    return pref_;
  }
  /* Settings toggle/picker writers: the only
   * mutation path; picker value clamps at once. */
  void setEnabled(bool enabled) {
    pref_.enabled = enabled;
    ++toggles_;
  }
  void setThreshold(int64_t value) {
    pref_.thresholdLinden = clampThreshold(value);
    ++pickerWrites_;
  }
  Evaluation evaluatePayment(int64_t amountLinden,
                             Capability capability) {
    Evaluation e = evaluate(pref_.enabled, amountLinden,
                            pref_.thresholdLinden,
                            capability);
    switch (e.decision) {
      case Decision::AllowDirectly: ++allowed_; break;
      case Decision::RequirePrompt: ++prompted_; break;
      case Decision::FallbackUnavailable:
        ++fallbacks_; break;
    }
    return e;
  }
  const Preference& preference() const { return pref_; }
  int loads() const { return loads_; }
  int saves() const { return saves_; }
  int toggles() const { return toggles_; }
  int pickerWrites() const { return pickerWrites_; }
  int allowed() const { return allowed_; }
  int prompted() const { return prompted_; }
  int fallbacks() const { return fallbacks_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return std::string(kStatusKey) + ":" +
           (pref_.enabled ? "on" : "off") + "/" +
           std::to_string(pref_.thresholdLinden) + "/" +
           std::to_string(prompted_) + "/" +
           std::to_string(fallbacks_);
  }
  void teardown() {
    pref_ = Preference{};
    loads_ = saves_ = toggles_ = pickerWrites_ = 0;
    allowed_ = prompted_ = fallbacks_ = 0;
    tornDown_ = true;
  }

 private:
  Preference pref_;
  int loads_ = 0, saves_ = 0, toggles_ = 0;
  int pickerWrites_ = 0;
  int allowed_ = 0, prompted_ = 0, fallbacks_ = 0;
  bool tornDown_ = false;
};

inline bool biometricPreferenceOk712() {
  // Apple session-1448 vectors: unwritten defaults,
  // enabled/250 roundtrip, 999999 clamps to max.
  Store store;
  const Preference initial = load(store);
  if (initial.enabled ||
      initial.thresholdLinden != kDefaultThresholdLinden)
    return false;
  save(Preference{true, 250}, store);
  const Preference saved = load(store);
  if (!saved.enabled || saved.thresholdLinden != 250)
    return false;
  save(Preference{true, 999999}, store);
  if (load(store).thresholdLinden != kMaxThresholdLinden)
    return false;
  // Evaluate: disabled/below allow, 0 gates all,
  // incapable falls back instead of dead-ending.
  if (evaluate(false, 999999, 0, Capability::Available)
          .decision != Decision::AllowDirectly)
    return false;
  if (evaluate(true, 99, 100, Capability::Available)
          .decision != Decision::AllowDirectly)
    return false;
  if (evaluate(true, 0, 0, Capability::Available)
          .decision != Decision::RequirePrompt)
    return false;
  const Evaluation fb =
      evaluate(true, 100, 100, Capability::NoneEnrolled);
  return fb.decision == Decision::FallbackUnavailable &&
         fb.capability == Capability::NoneEnrolled;
}

}  // namespace linkpoint::biometricpref
