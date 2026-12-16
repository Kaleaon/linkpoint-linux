/* PrecisionSliderPolicy.h — mirror cycle 674.
 * Origin: Linkpoint-Android d70978d5..1038eb43
 * (106 commits / 196 files, exact via PAT
 * compare). Genuine delta b02a3d8987 "feat(ui):
 * add precision slider controls and 50-step
 * studio undo/redo": AccessibleControls gained
 * flanking 48dp -/+ micro-steppers, a tappable
 * value pill opening numeric entry, double-tap
 * reset to default, stepPrecisionSliderValue
 * snap-to-step-from-range-start, and a new
 * EditHistoryStack (DEFAULT_CAPACITY 50,
 * capacity+1 snapshots incl. baseline, oldest
 * evicted, redo truncated on push, consecutive
 * duplicates ignored, recordTransition seeds
 * baseline) wired into BodyShape/Build/Poser
 * studios. Audit gap was real: Linux had no
 * precision-slider or edit-history policy, so
 * Qt studio sliders would hand-roll stepping
 * and undo again. Linux parameters: desktop
 * keyboard/mouse, Qt 6 + Vulkan over base
 * linuxX64/linuxArm64 C ABI; QSlider +
 * QDoubleSpinBox value pill, Left/Right micro-
 * step, PgUp/PgDn coarse, Ctrl+Z / Ctrl+Shift+Z
 * (Ctrl+Y alias) undo/redo, double-click reset.
 * Qt6/moc + base .so studio feed U-66 pending,
 * labelled; arm64 CI pending. Never invent
 * protocol behaviour. */
#pragma once
#include <cmath>
#include <cstdint>
#include <deque>
#include <optional>
#include <string>

namespace linkpoint::precisionslider {

inline constexpr int kCycle = 674;
inline constexpr int kDecisions = 4;
inline constexpr int kHistoryCapacity = 50;
inline constexpr int kStepperPx = 48;
inline constexpr double kBoundEpsilon = 1e-5;
inline constexpr const char* kStatusTextKey =
    "world.studio.precision_slider_status";
inline constexpr const char* kDecreaseLabelKey =
    "shell.slider.decrease";
inline constexpr const char* kIncreaseLabelKey =
    "shell.slider.increase";
inline constexpr const char* kResetLabelKey =
    "shell.slider.reset_default";
inline constexpr const char* kUndoLabelKey =
    "shell.studio.undo";
inline constexpr const char* kRedoLabelKey =
    "shell.studio.redo";

/* D-C674-1 step/clamp/snap. Mirrors Android
 * stepPrecisionSliderValue: clamp into range,
 * then snap to the step grid anchored at the
 * range start (round((raw-start)/|step|)*|step|
 * +start), clamp again so snapping never leaves
 * the range. Non-positive/non-finite step or
 * value, or an inverted/non-finite range, is
 * refused — never a defaulted value. Stepper
 * enablement keeps Android's 1e-5 bound
 * epsilon: at the bound the stepper disables. */
struct SliderRange {
  double start = 0.0;
  double end = 0.0;
  bool valid() const {
    return std::isfinite(start) && std::isfinite(end) &&
           end > start;
  }
};

inline std::optional<double> clampValue(double value,
                                        SliderRange range) {
  if (!range.valid() || !std::isfinite(value))
    return std::nullopt;
  if (value < range.start) return range.start;
  if (value > range.end) return range.end;
  return value;
}

inline std::optional<double> stepValue(double current,
                                       double delta,
                                       SliderRange range) {
  auto clamped = clampValue(current + delta, range);
  if (!clamped || !std::isfinite(delta))
    return std::nullopt;
  const double stepAbs = std::fabs(delta);
  if (stepAbs <= 0.0) return clamped;
  const double snapped =
      std::round((*clamped - range.start) / stepAbs) *
          stepAbs +
      range.start;
  return clampValue(snapped, range);
}

struct StepperState {
  bool canDecrease = false;
  bool canIncrease = false;
};

inline StepperState stepperState(bool enabled, double value,
                                 SliderRange range) {
  if (!enabled || !range.valid() ||
      !std::isfinite(value))
    return {};
  return {value > range.start + kBoundEpsilon,
          value < range.end - kBoundEpsilon};
}

/* D-C674-2 numeric entry. Mirrors Android's
 * SliderNumericEntryDialog: display scale
 * (e.g. fraction shown as percent), decimals
 * 0 when scale>=100 or display span>=20 else 2,
 * comma decimal separator accepted, parsed
 * value divided by scale and clamped; empty /
 * non-numeric / non-finite text is Invalid,
 * never silently 0. Out-of-range numeric text
 * clamps (Android coerceIn) but reports that
 * it clamped so the pill can say so. */
enum class EntryVerdict { Accepted, AcceptedClamped, Invalid };

struct EntryResult {
  EntryVerdict verdict = EntryVerdict::Invalid;
  double value = 0.0;
};

inline int entryDecimals(double inputScale,
                         SliderRange range) {
  if (!range.valid() || !std::isfinite(inputScale) ||
      inputScale <= 0.0)
    return 2;
  const double span = (range.end - range.start) * inputScale;
  return (inputScale >= 100.0 || span >= 20.0) ? 0 : 2;
}

inline EntryResult parseEntry(const std::string& text,
                              double inputScale,
                              SliderRange range) {
  if (!range.valid() || !std::isfinite(inputScale) ||
      inputScale <= 0.0)
    return {};
  std::string t;
  for (char c : text) {
    if (c == ' ' || c == '\t') continue;
    t += (c == ',') ? '.' : c;
  }
  if (t.empty()) return {};
  try {
    std::size_t used = 0;
    const double parsed = std::stod(t, &used);
    if (used != t.size() || !std::isfinite(parsed))
      return {};
    const double internal = parsed / inputScale;
    auto clamped = clampValue(internal, range);
    if (!clamped) return {};
    return {*clamped == internal
                ? EntryVerdict::Accepted
                : EntryVerdict::AcceptedClamped,
            *clamped};
  } catch (...) {
    return {};
  }
}

/* D-C674-3 edit history. Mirrors Android
 * EditHistoryStack<T> exactly for scalar studio
 * values: capacity counts undo transitions,
 * capacity+1 snapshots stored incl. baseline,
 * oldest evicted past capacity, redo branch
 * truncated on push, consecutive identical
 * snapshots ignored, recordTransition seeds the
 * baseline when empty and no-ops on no change,
 * undo/redo return nullopt at the ends.
 * Capacity <1 is refused at construction
 * (valid()==false, every verb inert) — Android
 * require()s; a desktop shell must not crash. */
class EditHistory {
 public:
  explicit EditHistory(int maxCapacity = kHistoryCapacity)
      : capacity_(maxCapacity) {}
  bool valid() const { return capacity_ >= 1; }
  int capacity() const { return capacity_; }
  bool isEmpty() const { return entries_.empty(); }
  bool canUndo() const { return cursor_ > 0; }
  bool canRedo() const {
    return cursor_ >= 0 &&
           cursor_ < static_cast<int>(entries_.size()) - 1;
  }
  int undoCount() const { return cursor_ > 0 ? cursor_ : 0; }
  int redoCount() const {
    if (cursor_ < 0) return 0;
    const int n =
        static_cast<int>(entries_.size()) - 1 - cursor_;
    return n > 0 ? n : 0;
  }
  std::optional<double> current() const {
    if (cursor_ < 0 ||
        cursor_ >= static_cast<int>(entries_.size()))
      return std::nullopt;
    return entries_[static_cast<std::size_t>(cursor_)];
  }
  void push(double snapshot) {
    if (!valid() || !std::isfinite(snapshot)) return;
    auto cur = current();
    if (cur && *cur == snapshot) return;
    while (static_cast<int>(entries_.size()) - 1 > cursor_)
      entries_.pop_back();
    entries_.push_back(snapshot);
    cursor_ = static_cast<int>(entries_.size()) - 1;
    while (static_cast<int>(entries_.size()) >
           capacity_ + 1) {
      entries_.pop_front();
      cursor_ = cursor_ > 0 ? cursor_ - 1 : 0;
    }
  }
  void recordTransition(double before, double after) {
    if (!std::isfinite(before) || !std::isfinite(after) ||
        before == after)
      return;
    if (isEmpty()) push(before);
    push(after);
  }
  std::optional<double> undo() {
    if (!canUndo()) return std::nullopt;
    return entries_[static_cast<std::size_t>(--cursor_)];
  }
  std::optional<double> redo() {
    if (!canRedo()) return std::nullopt;
    return entries_[static_cast<std::size_t>(++cursor_)];
  }
  void clear() {
    entries_.clear();
    cursor_ = -1;
  }

 private:
  int capacity_;
  std::deque<double> entries_;
  int cursor_ = -1;
};

/* D-C674-4 consumer aggregate. One studio
 * slider owns range/step/default + history:
 * discrete edits (stepper, entry, reset) record
 * a transition so Ctrl+Z walks them; a drag
 * records ONE transition on release, not one
 * per intermediate value (Android studios push
 * on commit). Undo/redo projection names
 * enabled state + counts for the header actions;
 * reset to default is itself undoable and a
 * no-op at default. Teardown clears history and
 * any in-flight drag. */
enum class EditVerdict {
  Applied,
  NoChange,
  RefusedInvalid,
  RefusedDisabled,
};

struct UndoRedoProjection {
  bool undoEnabled = false;
  bool redoEnabled = false;
  int undoCount = 0;
  int redoCount = 0;
};

class PrecisionSlider {
 public:
  PrecisionSlider(SliderRange range, double step,
                  double defaultValue)
      : range_(range), step_(step), value_(defaultValue),
        default_(defaultValue) {
    auto c = clampValue(defaultValue, range);
    if (c) value_ = default_ = *c;
  }
  bool valid() const {
    return range_.valid() && std::isfinite(step_) &&
           step_ > 0.0 && std::isfinite(default_);
  }
  double value() const { return value_; }
  double defaultValue() const { return default_; }
  bool enabled() const { return enabled_; }
  void setEnabled(bool e) { enabled_ = e; }
  StepperState steppers() const {
    return stepperState(enabled_ && valid(), value_, range_);
  }
  UndoRedoProjection undoRedo() const {
    return {history_.canUndo(), history_.canRedo(),
            history_.undoCount(), history_.redoCount()};
  }
  const EditHistory& history() const { return history_; }

  EditVerdict stepBy(int direction) {
    if (!valid()) return EditVerdict::RefusedInvalid;
    if (!enabled_) return EditVerdict::RefusedDisabled;
    if (direction == 0) return EditVerdict::NoChange;
    auto next = stepValue(value_,
                          direction > 0 ? step_ : -step_,
                          range_);
    if (!next) return EditVerdict::RefusedInvalid;
    return commit(*next);
  }
  EditVerdict applyEntry(const std::string& text,
                         double inputScale) {
    if (!valid()) return EditVerdict::RefusedInvalid;
    if (!enabled_) return EditVerdict::RefusedDisabled;
    auto r = parseEntry(text, inputScale, range_);
    if (r.verdict == EntryVerdict::Invalid)
      return EditVerdict::RefusedInvalid;
    return commit(r.value);
  }
  EditVerdict resetToDefault() {
    if (!valid()) return EditVerdict::RefusedInvalid;
    if (!enabled_) return EditVerdict::RefusedDisabled;
    return commit(default_);
  }
  /* Drag: intermediate values move the thumb
   * without history; release commits one
   * transition from the drag-start value. */
  void beginDrag() {
    if (valid() && enabled_) dragStart_ = value_;
  }
  EditVerdict dragTo(double v) {
    if (!valid() || !dragStart_)
      return EditVerdict::RefusedInvalid;
    auto c = clampValue(v, range_);
    if (!c) return EditVerdict::RefusedInvalid;
    value_ = *c;
    return EditVerdict::Applied;
  }
  EditVerdict endDrag() {
    if (!dragStart_) return EditVerdict::RefusedInvalid;
    const double before = *dragStart_;
    dragStart_.reset();
    if (before == value_) return EditVerdict::NoChange;
    history_.recordTransition(before, value_);
    return EditVerdict::Applied;
  }
  std::optional<double> undo() {
    auto v = history_.undo();
    if (v) value_ = *v;
    return v;
  }
  std::optional<double> redo() {
    auto v = history_.redo();
    if (v) value_ = *v;
    return v;
  }
  std::string statusLine() const {
    auto p = undoRedo();
    return std::string(kStatusTextKey) +
           ": undo=" + std::to_string(p.undoCount) +
           " redo=" + std::to_string(p.redoCount) +
           " at_default=" +
           (value_ == default_ ? "yes" : "no");
  }
  void teardown() {
    history_.clear();
    dragStart_.reset();
  }

 private:
  EditVerdict commit(double next) {
    if (next == value_) return EditVerdict::NoChange;
    history_.recordTransition(value_, next);
    value_ = next;
    return EditVerdict::Applied;
  }
  SliderRange range_;
  double step_;
  double value_;
  double default_;
  bool enabled_ = true;
  EditHistory history_;
  std::optional<double> dragStart_;
};

inline bool precisionSliderOk674() {
  PrecisionSlider s({0.0, 1.0}, 0.01, 0.5);
  if (!s.valid() || s.stepBy(1) != EditVerdict::Applied)
    return false;
  if (s.value() != 0.51) return false;
  auto u = s.undo();
  if (!u || *u != 0.5 || s.value() != 0.5) return false;
  auto r = s.redo();
  if (!r || *r != 0.51) return false;
  EditHistory h;
  for (int i = 0; i <= 60; ++i) h.push(i);
  return h.undoCount() == kHistoryCapacity &&
         parseEntry("50", 100.0, {0.0, 1.0}).value == 0.5 &&
         parseEntry("junk", 1.0, {0.0, 1.0}).verdict ==
             EntryVerdict::Invalid;
}

}  // namespace linkpoint::precisionslider
