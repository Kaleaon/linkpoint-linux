/* ToggleSelectionSemanticsPolicy.h -- mirror cycle 704.
 * Target: newest Android 3139bdc7..dc4cfe77.
 * c72c68c5 exposes toggle/selection state in semantics
 * across 21 audited controls (22 findings): decorative
 * check icons in dropdown items, variant-swapped
 * buttons and a tint-swapped map legend icon conveyed
 * state only visually; each now passes selected= /
 * checked= through the themed wrappers. EstateSwitchRow
 * gains the row label as contentDescription, the sound
 * explorer row is clickable(role = Role.Button), and
 * the notecard Attach button keeps constant PRIMARY
 * emphasis since enabled= already conveys attachability.
 * dc4cfe77 is renderer source-guardrail test strings
 * only (no production change) -- nothing to mirror.
 * Apple c7091990..d6b242c1 is the G-695-1 IM/group
 * announcer host wiring; Linux c695 carries the
 * announcer policy, Qt host mount stays U-66 queued.
 *
 * Linux translation (Qt6 desktop, mouse+keyboard,
 * resizable multi-window, AT-SPI): a checkable QAction /
 * QAbstractButton exposes QAccessible State checkable +
 * checked; a selected menu/list row exposes selected;
 * a switch row's accessible name is its row label; a
 * clickable expander row carries the push-button role
 * plus expanded state; emphasis (palette/style) never
 * swaps to convey state that enabled/checked already
 * carries, and a decorative check glyph is hidden from
 * AT-SPI so it is never the sole state channel.
 * Qt6/moc mount + base .so feed pending U-66 --
 * contract only, not claimed.
 *
 * D-C704-1 control kinds + required state channel
 *          (menu/minimap/variant = selected, icon
 *          toggle/switch = checked, expander row =
 *          button role + expanded, attach = enabled
 *          only with constant emphasis),
 * D-C704-2 exposure plan (selected/checked/name/role/
 *          expanded/decorative-hidden) per kind+state,
 * D-C704-3 visual-only audit findings (check-icon-only,
 *          variant-swap-only, tint-only, unlabelled
 *          switch, role-less clickable row, emphasis
 *          swap duplicating enabled) + gesture-handler
 *          semantics audit window 90 back / 45 forward,
 * D-C704-4 consumer counters/status/teardown.
 * Defects not copied: state is never conveyed by
 * colour/emphasis/glyph alone (origin audit rule kept);
 * a blank switch label is a finding, never an empty
 * accessible name silently shipped.
 */
#pragma once
#include <cstdint>
#include <string>

namespace linkpoint::togglesemantics {

inline constexpr int kCycle = 704;
inline constexpr int kDecisions = 4;
inline constexpr int kAuditedControls = 21;
inline constexpr int kFindings = 22;
inline constexpr int kAuditWindowBack = 90;
inline constexpr int kAuditWindowForward = 45;
inline constexpr const char* kStatusObjectName =
    "toggle_selection_semantics_status";
inline constexpr const char* kStatusKey =
    "shell.a11y.toggle_selection_status";

enum class Kind {
  MenuToggle,       // dropdown item, decorative check
  MinimapToggle,    // minimap menu toggle
  VariantButton,    // emphasis-swapped button
  IconToggle,       // tint-swapped icon button
  SwitchRow,        // labelled switch
  ExpanderRow,      // clickable expand/collapse row
  AttachButton,     // enabled conveys attachability
};
enum class Channel { Selected, Checked, Expanded,
                     EnabledOnly };
enum class Role { MenuItem, Button, Switch, None };

inline Channel requiredChannel(Kind k) {
  switch (k) {
    case Kind::MenuToggle:
    case Kind::MinimapToggle:
    case Kind::VariantButton: return Channel::Selected;
    case Kind::IconToggle:
    case Kind::SwitchRow: return Channel::Checked;
    case Kind::ExpanderRow: return Channel::Expanded;
    case Kind::AttachButton: return Channel::EnabledOnly;
  }
  return Channel::EnabledOnly;
}
inline Role requiredRole(Kind k) {
  switch (k) {
    case Kind::MenuToggle:
    case Kind::MinimapToggle: return Role::MenuItem;
    case Kind::VariantButton:
    case Kind::IconToggle:
    case Kind::ExpanderRow:
    case Kind::AttachButton: return Role::Button;
    case Kind::SwitchRow: return Role::Switch;
  }
  return Role::None;
}
inline const char* kindKey(Kind k) {
  switch (k) {
    case Kind::MenuToggle: return "a11y.toggle.menu";
    case Kind::MinimapToggle:
      return "a11y.toggle.minimap";
    case Kind::VariantButton:
      return "a11y.toggle.variant_button";
    case Kind::IconToggle: return "a11y.toggle.icon";
    case Kind::SwitchRow: return "a11y.toggle.switch";
    case Kind::ExpanderRow: return "a11y.toggle.expander";
    case Kind::AttachButton: return "a11y.toggle.attach";
  }
  return "a11y.toggle.attach";
}

struct Control {
  Kind kind = Kind::MenuToggle;
  bool on = false;        // selected/checked/expanded
  bool enabled = true;
  std::string label;      // row label (switch name)
  bool decorativeCheck = false;  // glyph shown when on
  bool emphasisSwapsWithState = false;
};

/* D-C704-2: what AT-SPI must see for this control. */
struct Exposure {
  bool exposeSelected = false;
  bool selected = false;
  bool exposeChecked = false;
  bool checked = false;
  bool exposeExpanded = false;
  bool expanded = false;
  Role role = Role::None;
  std::string accessibleName;
  bool decorativeGlyphHidden = true;
  bool constantEmphasis = true;
};
inline bool blank(const std::string& s) {
  for (char c : s)
    if (c != ' ' && c != '\t' && c != '\n' && c != '\r')
      return false;
  return true;
}
inline Exposure exposurePlan(const Control& c) {
  Exposure e;
  e.role = requiredRole(c.kind);
  switch (requiredChannel(c.kind)) {
    case Channel::Selected:
      e.exposeSelected = true; e.selected = c.on; break;
    case Channel::Checked:
      e.exposeChecked = true; e.checked = c.on; break;
    case Channel::Expanded:
      e.exposeExpanded = true; e.expanded = c.on; break;
    case Channel::EnabledOnly: break;
  }
  if (c.kind == Kind::SwitchRow && !blank(c.label))
    e.accessibleName = c.label;
  // Emphasis never swaps to duplicate a state channel
  // AT-SPI already carries (attach enabled=, selected=).
  e.constantEmphasis = true;
  e.decorativeGlyphHidden = true;
  return e;
}

/* D-C704-3: visual-only audit. A control as built
 * (before the plan is applied) is described by which
 * channels it actually exposes. */
struct AsBuilt {
  Kind kind = Kind::MenuToggle;
  bool exposesSelected = false;
  bool exposesChecked = false;
  bool exposesExpanded = false;
  bool hasRole = false;
  bool hasAccessibleName = false;
  bool checkGlyphOnly = false;
  bool variantSwapOnly = false;
  bool tintSwapOnly = false;
  bool emphasisSwapsWithEnabled = false;
};
struct Findings {
  bool visualOnlyState = false;
  bool unlabelledSwitch = false;
  bool rolelessClickable = false;
  bool emphasisDuplicatesEnabled = false;
  int count() const {
    return (visualOnlyState ? 1 : 0) +
           (unlabelledSwitch ? 1 : 0) +
           (rolelessClickable ? 1 : 0) +
           (emphasisDuplicatesEnabled ? 1 : 0);
  }
  bool clean() const { return count() == 0; }
};
inline Findings audit(const AsBuilt& b) {
  Findings f;
  bool channelExposed =
      (requiredChannel(b.kind) == Channel::Selected &&
       b.exposesSelected) ||
      (requiredChannel(b.kind) == Channel::Checked &&
       b.exposesChecked) ||
      (requiredChannel(b.kind) == Channel::Expanded &&
       b.exposesExpanded) ||
      requiredChannel(b.kind) == Channel::EnabledOnly;
  f.visualOnlyState =
      !channelExposed &&
      (b.checkGlyphOnly || b.variantSwapOnly ||
       b.tintSwapOnly || !channelExposed);
  f.unlabelledSwitch =
      b.kind == Kind::SwitchRow && !b.hasAccessibleName;
  f.rolelessClickable =
      b.kind == Kind::ExpanderRow && !b.hasRole;
  f.emphasisDuplicatesEnabled =
      b.kind == Kind::AttachButton &&
      b.emphasisSwapsWithEnabled;
  return f;
}
/* Gesture-handler semantics audit window: a semantics
 * block on the same element may sit up to 90 lines
 * above the handler (full modifier chain) or 45 below;
 * outside that, the handler is a finding. */
inline bool semanticsWithinAuditWindow(int linesAbove,
                                       int linesBelow) {
  return (linesAbove >= 0 &&
          linesAbove <= kAuditWindowBack) ||
         (linesBelow >= 0 &&
          linesBelow <= kAuditWindowForward);
}

/* D-C704-4: consumer. */
class Consumer {
 public:
  Findings onAudit(const AsBuilt& b) {
    Findings f = audit(b);
    ++audited_;
    findings_ += f.count();
    lastKey_ = kindKey(b.kind);
    return f;
  }
  Exposure onExpose(const Control& c) {
    ++exposed_;
    lastKey_ = kindKey(c.kind);
    return exposurePlan(c);
  }
  int audited() const { return audited_; }
  int findings() const { return findings_; }
  int exposed() const { return exposed_; }
  std::string status() const {
    return std::string(kStatusKey) +
           " audited=" + std::to_string(audited_) +
           " findings=" + std::to_string(findings_) +
           " exposed=" + std::to_string(exposed_) +
           " last=" + lastKey_;
  }
  void teardown() {
    audited_ = findings_ = exposed_ = 0;
    lastKey_ = "a11y.toggle.menu";
  }
 private:
  int audited_ = 0, findings_ = 0, exposed_ = 0;
  std::string lastKey_ = "a11y.toggle.menu";
};

inline bool toggleSemanticsOk704() {
  Control menu{Kind::MenuToggle, true, true, "", true,
               false};
  Control sw{Kind::SwitchRow, true, true, "Run", false,
             false};
  Control attach{Kind::AttachButton, false, false, "",
                 false, true};
  Exposure m = exposurePlan(menu);
  Exposure s = exposurePlan(sw);
  Exposure a = exposurePlan(attach);
  AsBuilt bad;
  bad.checkGlyphOnly = true;
  return m.exposeSelected && m.selected &&
         m.decorativeGlyphHidden && s.exposeChecked &&
         s.checked && s.accessibleName == "Run" &&
         !a.exposeSelected && !a.exposeChecked &&
         a.constantEmphasis && audit(bad).visualOnlyState &&
         semanticsWithinAuditWindow(75, -1) &&
         !semanticsWithinAuditWindow(91, 46);
}

}  // namespace linkpoint::togglesemantics
