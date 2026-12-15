/* Mirror cycle 605: Apple PR #211 merge
 * d341522e (head 3c089f14, base 14d840cc,
 * 34 files +2192/-1755) "Enable unified
 * multiplatform macOS Metal and visionOS
 * RealityKit builds". Qt-free contract,
 * Linux desktop (C++ Qt6 keyboard/mouse,
 * resizable multi-window, XDG, Filament
 * Vulkan over linkpoint-base linuxX64/
 * linuxArm64 .so C ABI) -- translation,
 * never copy. Linux #776 ratchet remains
 * flag-blocked, not attempted. Qt/.so
 * proof pending U-66, contract-only.
 * Merged to Apple main; xcodebuild was
 * CI-pending at merge, not release-proven.
 * Policy hunks in #211 already mirrored
 * prior cycles; viewport host c604.
 *
 * Origin (exact): unified target builds
 * macOS 14+ Metal + visionOS 2.0+ windowed
 * Metal/RealityKit ImmersiveSpace; base
 * xros slices via staged idempotent patch;
 * WebRTC platformFilters (ios,macos),
 * search paths only to existing slices;
 * 16 a11y controls + movement pad/drawers
 * ungated from UIKit, clipboard via one
 * PlatformBridge; per-SDK Info.plist;
 * CI REQUIRE_ALL_SLICES=1, macos+visionos
 * in ci-gate, skip branches removed.
 *
 * D-C605-1 all slices required: linuxX64
 * AND linuxArm64 base .so + Filament
 * slices must be present in the pinned
 * base revision; a missing slice fails
 * the build closed naming the slice --
 * never a skip-to-green, never a staged
 * build-time patch mutating the base
 * checkout (defect not copied: upstream
 * pin bump is the only route).
 * D-C605-2 CI gate: both arch jobs are
 * gate needs; skipped/cancelled is not
 * success; gate passes only on both
 * success. No exit-0 skip branches.
 * D-C605-3 dependency slices: search/
 * link paths may name only slices that
 * exist for that arch; a nonexistent
 * slice path is a config error. WebRTC
 * absent for an arch => voice labelled
 * unavailable for that arch, never a
 * silent gap (defect not copied).
 * D-C605-4 controls ungated: a11y
 * controls, movement pad, drawers and
 * quick prefs compile on X11 and Wayland
 * alike (display server is not a feature
 * gate); headless test builds exclude
 * GUI mounts but keep logic tests.
 * Clipboard goes through the one Qt
 * bridge; duplicate fallback paths are
 * refused.
 * D-C605-5 per-arch metadata: .desktop/
 * AppStream metadata carries arch,
 * categories, icon, Exec; foreign-
 * platform keys (LSRequiresIPhoneOS
 * analogues) are omitted, minimum Qt/
 * glibc floors declared (c602 credited).
 * D-C605-6 XR honesty: immersive toggle
 * offered only with a live OpenXR
 * runtime + prim-update binding + head
 * pose; otherwise labelled unavailable,
 * never a black/fallback viewport
 * (c604 host credited). */
#pragma once
#include <cstdint>
#include <string>
namespace linkpoint::multibuild {
inline constexpr int kCycle = 605;
inline constexpr int kOriginFiles = 34;
inline constexpr int kOriginAdditions = 2192;
inline constexpr int kOriginDeletions = 1755;
inline constexpr const char* kOriginSha =
  "d341522eac95faf228ef9249df7072aa26ac130a";
inline constexpr const char* kHeadSha =
  "3c089f14275dc596f37a13029749633ff4c21261";
inline constexpr const char* kBaseSha =
  "14d840cc38c8f0849ac9e52d05bbf35ef519d156";
inline constexpr int kA11yControls = 16;
inline constexpr int kArchCount = 2;

enum class Arch { X64, Arm64, Unknown };
enum class SliceKind { Base, Filament, WebRtc };
struct Slice { Arch arch; SliceKind kind; bool present; };

inline bool archKnown(Arch a) { return a != Arch::Unknown; }
inline std::string sliceName(Arch a, SliceKind k) {
  std::string s = a == Arch::X64 ? "linuxX64"
    : a == Arch::Arm64 ? "linuxArm64" : "unknown";
  s += k == SliceKind::Base ? "/base"
    : k == SliceKind::Filament ? "/filament" : "/webrtc";
  return s;
}
/* D-1 required = base+filament both arches */
inline bool sliceRequired(SliceKind k) {
  return k == SliceKind::Base || k == SliceKind::Filament;
}
struct SliceVerdict { bool ok; std::string missing; };
inline SliceVerdict requireAllSlices(
    const Slice* s, int n, bool requireAll) {
  const Arch archs[2] = {Arch::X64, Arch::Arm64};
  const SliceKind kinds[2] = {SliceKind::Base,
                              SliceKind::Filament};
  for (Arch a : archs) for (SliceKind k : kinds) {
    bool found = false;
    for (int i = 0; i < n; i++)
      if (s[i].arch == a && s[i].kind == k && s[i].present)
        found = true;
    if (!found)
      return {false, sliceName(a, k)};
  }
  (void)requireAll; /* required set enforced regardless */
  return {true, ""};
}
inline bool stagedPatchAllowed() { return false; }
inline bool pinBumpRequired(const SliceVerdict& v) {
  return !v.ok;
}
/* D-2 CI gate */
enum class Job { Success, Failure, Skipped, Cancelled };
inline bool gatePasses(Job x64, Job arm64) {
  return x64 == Job::Success && arm64 == Job::Success;
}
inline bool skipBranchAllowed() { return false; }
/* D-3 paths + webrtc honesty */
inline bool searchPathValid(bool sliceExists) {
  return sliceExists;
}
enum class Voice { Available, LabelledUnavailable };
inline Voice voiceFor(bool webrtcPresent) {
  return webrtcPresent ? Voice::Available
                       : Voice::LabelledUnavailable;
}
inline bool voiceGapSilent(bool webrtcPresent,
                           bool labelled) {
  return !webrtcPresent && !labelled;
}
/* D-4 controls ungated */
enum class Display { X11, Wayland, HeadlessTest };
inline bool controlsCompiled(Display d) {
  return d == Display::X11 || d == Display::Wayland;
}
inline bool logicTestsCompiled(Display d) {
  (void)d; return true;
}
inline bool guiMountsCompiled(Display d) {
  return controlsCompiled(d);
}
enum class Clipboard { QtBridge, DuplicateFallback };
inline bool clipboardAllowed(Clipboard c) {
  return c == Clipboard::QtBridge;
}
/* D-5 metadata */
struct Metadata { Arch arch; bool categories; bool icon;
  bool exec; bool foreignKeys; bool floorsDeclared; };
inline bool metadataValid(const Metadata& m) {
  return archKnown(m.arch) && m.categories && m.icon &&
    m.exec && !m.foreignKeys && m.floorsDeclared;
}
/* D-6 XR honesty */
struct Xr { bool runtime; bool primBinding; bool headPose; };
inline bool immersiveOffered(const Xr& x) {
  return x.runtime && x.primBinding && x.headPose;
}
inline bool fallbackViewportAllowed() { return false; }

inline bool defectsNotCopied() {
  return !stagedPatchAllowed() && !skipBranchAllowed() &&
    !fallbackViewportAllowed() &&
    voiceGapSilent(false, true) == false &&
    !clipboardAllowed(Clipboard::DuplicateFallback);
}
inline bool planOk(bool a,bool b,bool c,bool d,bool e,
                   bool f,bool g,bool h,bool i,bool j) {
  return a&&b&&c&&d&&e&&f&&g&&h&&i&&j;
}
}  // namespace linkpoint::multibuild
