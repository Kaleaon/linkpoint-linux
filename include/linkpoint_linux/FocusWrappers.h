/* Mirror cycle 606: Apple PR #195 shared focus wrappers
 * + CI guardrail. Newest Apple landing 887d1fcf..5ffabfca
 * was a trivial dual-import test fix touching the #776
 * ratchet test (flag-blocked, not touched); fallback
 * #195 used. Origin merge
 * 9506d7cfeec8f6120dedcffc1cdcb3a2291dcc95, head
 * cccd6ce9ce2e6dc08d23822d2159c4e03d919326, base
 * b027cb3a406650e908af84afbedd0709cb8c080e, 34 files
 * +892/-259 exact via PAT gh.py pulls/195+files
 * GH_LIMIT=10000000 uppercase + FocusRingPolicy.swift
 * at head. Qt-free contract, Linux desktop (keyboard/
 * mouse, multi-window, X11+Wayland, AT-SPI, Filament
 * Vulkan over base linuxX64/linuxArm64 .so C ABI) --
 * translation, never copy. Credits FocusRing.h (c510
 * pair/geometry/focus-visible) -- not re-landed.
 *
 * D-C606-1 widths: sanitizedWidths exact -- non-finite
 * -> default, finite floored at defaults (ring 2, halo
 * 1) and capped (ring 8, halo 4); totalStrokeWidth =
 * ring+2*halo (default 4, max 16); defaultCornerRadius
 * 8. Linux: scale by devicePixelRatio at paint time
 * (c510), never below the sanitised logical widths.
 * D-C606-2 header focus: resolved = keyboard OR
 * accessibility (AT-SPI) focus. Repair: provenance is
 * preserved (Keyboard/Accessibility/Both) -- Apple OR
 * conflates them, so a stuck a11y focus is invisible.
 * D-C606-3 F78: native/system focus effect may be
 * suppressed ONLY when the custom two-colour ring
 * renders in the same widget. Linux: Qt style focus
 * rect suppressed per-widget only with ring painter
 * installed, enabled and visible; never app-wide.
 * D-C606-4 wrappers: Button (custom QPushButton/QProxy
 * Style, replaces plain style), Surface (radar/minimap/
 * texture-preview QWidget, Qt::StrongFocus), Header
 * (tool-panel header, heading role). All: inset ring,
 * zero layout shift, focus-visible reasons only (c510:
 * Tab/Backtab/Shortcut/Programmatic, not mouse).
 * Repair: a focusable Surface must also declare an
 * accessible name AND keyboard activation (Enter/Space)
 * -- Apple surface is focusable with neither required.
 * D-C606-5 guardrail: bare focusable / suppressed
 * system effect outside the policy file is a violation
 * unless paired with the ring in the SAME widget scope.
 * Repair: Apple pairs within a 12-line window, so an
 * unrelated neighbour's ring credits a bare control;
 * its string stripper also misses multiline/raw
 * strings. Linux audit requires same-scope pairing on
 * comment/string-stripped source (incl. multiline).
 * Adoption kinds counted: ring/header/surface/button.
 * D-C606-6: WCAG 2.2 SC 2.4.7 / 1.4.11 / 2.4.13,
 * Techniques C40/G195, Failure F78. Qt6/AT-SPI/.so
 * proof pending U-66 -- contract-only, labelled. */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

namespace linkpoint::focuswrap {

inline constexpr int kCycle = 606;
inline constexpr int kOriginFiles = 34;
inline constexpr int kOriginAdditions = 892;
inline constexpr int kOriginDeletions = 259;
inline constexpr const char* kOriginSha =
    "9506d7cfeec8f6120dedcffc1cdcb3a2291dcc95";
inline constexpr const char* kHeadSha =
    "cccd6ce9ce2e6dc08d23822d2159c4e03d919326";
inline constexpr const char* kBaseSha =
    "b027cb3a406650e908af84afbedd0709cb8c080e";
inline constexpr double kDefaultRingWidth = 2.0;
inline constexpr double kDefaultHaloWidth = 1.0;
inline constexpr double kMaxRingWidth = 8.0;
inline constexpr double kMaxHaloWidth = 4.0;
inline constexpr double kDefaultCornerRadius = 8.0;
inline constexpr int kAppleWindowRadius = 12;

struct Widths { double ring, halo; };
inline Widths sanitizedWidths(double ringWidth,
                              double haloWidth) {
  double ring = std::isfinite(ringWidth)
      ? std::min(std::max(ringWidth, kDefaultRingWidth),
                 kMaxRingWidth)
      : kDefaultRingWidth;
  double halo = std::isfinite(haloWidth)
      ? std::min(std::max(haloWidth, kDefaultHaloWidth),
                 kMaxHaloWidth)
      : kDefaultHaloWidth;
  return {ring, halo};
}
inline double totalStrokeWidth(
    double ringWidth = kDefaultRingWidth,
    double haloWidth = kDefaultHaloWidth) {
  Widths w = sanitizedWidths(ringWidth, haloWidth);
  return w.ring + 2 * w.halo;
}
inline double cornerRadius(double requested) {
  if (!std::isfinite(requested) || requested < 0)
    return kDefaultCornerRadius;
  return requested;
}

/* D-C606-2 */
enum class HeaderFocus : int32_t {
  None = 0, Keyboard = 1, Accessibility = 2, Both = 3,
};
inline HeaderFocus headerFocus(bool keyboard, bool a11y) {
  if (keyboard && a11y) return HeaderFocus::Both;
  if (keyboard) return HeaderFocus::Keyboard;
  if (a11y) return HeaderFocus::Accessibility;
  return HeaderFocus::None;
}
inline bool resolvedHeaderFocus(bool keyboard, bool a11y) {
  return keyboard || a11y;
}

/* D-C606-3 */
inline bool shouldSuppressSystemFocusEffect(
    bool rendersCustomRing) {
  return rendersCustomRing;
}
inline bool suppressNativeFocusRect(bool ringPainterInstalled,
                                    bool enabled, bool visible) {
  return ringPainterInstalled && enabled && visible;
}
inline bool appWideSuppressionAllowed() { return false; }

/* D-C606-4 */
enum class Wrapper : int32_t {
  Button = 0, Surface = 1, Header = 2, Bare = 3,
};
inline bool wrapperRendersRing(Wrapper w) {
  return w != Wrapper::Bare;
}
inline bool wrapperSuppressesNative(Wrapper w) {
  return shouldSuppressSystemFocusEffect(
      wrapperRendersRing(w));
}
struct SurfaceReq {
  bool strongFocus, accessibleName, keyboardActivation;
};
inline bool surfaceValid(SurfaceReq r) {
  return r.strongFocus && r.accessibleName &&
         r.keyboardActivation;
}
struct HeaderReq { bool focusable, headingRole, ring; };
inline bool headerValid(HeaderReq r) {
  return r.focusable && r.headingRole && r.ring;
}
inline bool zeroLayoutShift(bool inset, bool reservesSpace) {
  return inset && !reservesSpace;
}

/* D-C606-5 guardrail classifier. Input line is already
 * comment/string-stripped (incl. multiline/raw). */
enum class Audit : int32_t {
  Clean = 0, BareFocusable = 1, SuppressedNoRing = 2,
  Adoption = 3,
};
inline bool contains(const std::string& s, const char* t) {
  return s.find(t) != std::string::npos;
}
inline bool isAdoptionLine(const std::string& line) {
  return contains(line, "linkpointFocusRing(") ||
         contains(line, "linkpointFocusableHeader(") ||
         contains(line, "linkpointFocusableSurface(") ||
         contains(line, "LinkpointFocusableButtonStyle(") ||
         contains(line, "FocusRingWidget") ||
         contains(line, "installFocusRing(");
}
inline Audit auditLine(const std::string& line,
                       bool sameScopeHasRing,
                       bool inPolicyFile) {
  if (inPolicyFile) return Audit::Clean;
  bool bare = contains(line, ".focusable(") ||
              contains(line, "setFocusPolicy(");
  bool suppressed = contains(line, ".focusEffectDisabled(") ||
                    contains(line, "suppressNativeFocusRect(");
  if (isAdoptionLine(line)) return Audit::Adoption;
  if (bare && !sameScopeHasRing) return Audit::BareFocusable;
  if (suppressed && !sameScopeHasRing)
    return Audit::SuppressedNoRing;
  return Audit::Clean;
}
inline bool windowPairingAllowed() { return false; }

inline bool defectsNotCopied() {
  return !windowPairingAllowed() &&
         !appWideSuppressionAllowed() &&
         headerFocus(true, true) == HeaderFocus::Both &&
         !surfaceValid({true, false, false});
}
inline bool planOk(bool widths, bool header, bool f78,
                   bool wrappers, bool surface, bool audit,
                   bool wcag, bool qt, bool defects,
                   bool credits) {
  return widths && header && f78 && wrappers && surface &&
         audit && wcag && qt && defects && credits;
}

}  // namespace linkpoint::focuswrap
