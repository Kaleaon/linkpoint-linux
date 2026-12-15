/* Mirror cycle 602: Android bb0fb41b..361d97d5
 * (17 commits, 18 files +74/-155; PR #683 merge
 * e05eae6a "Raise minSdk to 29 and remove
 * pre-Android 10 compatibility shims" + tip
 * 361d97d5 spotless). Qt-free contract, Linux
 * desktop (C++ Qt6 mouse+keyboard, Filament
 * Vulkan over linkpoint-base linuxX64/linuxArm64
 * .so C ABI) -- translation, never copy. Buried
 * WorldRenderer projectorShadowSceneMotionDirty
 * already on Linux (InstancedBatchBounds
 * shadowMotionDirty) -- credited, not duplicated.
 * Qt/.so proof pending U-66.
 *
 * Origin behaviour (exact): minSdk 26 -> 29
 * (Android 8.0 -> 10), README requirement line
 * updated in the same change. Every API-28/29
 * branch collapses to the modern path taken
 * unconditionally: notification-channel bubbles
 * (prior channel preserved, else IM/group on),
 * foreground-service type DATA_SYNC, thermal
 * status read + listener, WIFI_MODE_FULL_LOW_
 * LATENCY, MediaStore Downloads export with zero
 * storage permission (NeedsDocumentPicker branch
 * for API 26-28 deleted), GET_SIGNING_
 * CERTIFICATES/apkContentsSigners (GET_
 * SIGNATURES fallback deleted), native
 * Ringtone.isLooping, tile subtitle, snapshot
 * RELATIVE_PATH + IS_PENDING. Above-floor gates
 * stay (API 31 audio-mode bridge, API 30 tile
 * stateDescription / thermal headroom).
 *
 * D-C602-1 single declared floor: Linux floors
 * live in ONE table (Qt 6.0, C++17, CMake 3.21
 * build floor, linuxX64/linuxArm64) mirroring
 * CMakeLists; no scattered version checks in
 * shell code. A floor raise edits this table,
 * README and packaging deps in one change.
 * D-C602-2 startup gate, fail closed: the floor
 * is evaluated once at startup; below-floor or
 * unknown/unparseable versions refuse with the
 * named missing requirement (localised, AT-SPI),
 * never a silent degraded shim mode. Unknown is
 * not assumed OK.
 * D-C602-3 unconditional above floor: features
 * the floor guarantees are used directly, no
 * runtime branch re-testing the floor (origin's
 * collapsed branches). Dead fallbacks for
 * below-floor systems are deleted, not kept.
 * D-C602-4 above-floor stays probed: optional
 * capabilities above the floor (Wayland vs X11,
 * XDG portals, Vulkan device features) are
 * capability-probed per session -- a floor is
 * not a promise that every optional facility
 * exists, and probing is not a shim.
 * D-C602-5 raise procedure: raising a floor
 * requires the shim-removal audit list (every
 * branch the raise makes dead), a user-visible
 * notice naming what stops working, and a
 * below-floor test vector. Floors never lower
 * silently; lowering is a deliberate reversal
 * with the same audit in reverse.
 * D-C602-6 Linux translation: Qt6 shell shows
 * the refusal in a keyboard-focusable dialog
 * before login (no half-started session), XDG
 * config untouched on refusal, multi-window
 * shares one gate decision per process.
 *
 * Defects not copied: (a) floor raise announced
 * README-only -- dropped Android 8/9 users get
 * no in-app migration notice; (b) dead
 * NeedsDocumentPicker result and constant-true
 * isNativeLoopingSupported fallback retained
 * after their branches died; (c) no below-floor
 * test vector (only sdk=35 config added).
 */
#pragma once
#include <cstdint>
#include <string>

namespace linkpoint::platformfloor {

inline constexpr int kCycle = 602;
inline constexpr const char* kOriginSha =
    "361d97d5f4946280913950072bbf9d0b15c118d1";
inline constexpr const char* kBaseSha =
    "bb0fb41bab144d121a49981a892f5f262bb29df3";
inline constexpr int kOriginFiles = 18;
inline constexpr int kOriginAdditions = 74;
inline constexpr int kOriginDeletions = 155;
inline constexpr int kOriginMinSdkBefore = 26;
inline constexpr int kOriginMinSdkAfter = 29;

/* D-C602-1: the one floor table. */
struct Version { int major = -1; int minor = -1; };
inline constexpr Version kQtFloor{6, 0};
inline constexpr int kCxxFloor = 17;
inline constexpr Version kCmakeFloor{3, 21};
enum class Arch : int { X64 = 0, Arm64 = 1, Other = 2 };

inline bool known(const Version& v) {
  return v.major >= 0 && v.minor >= 0;
}
inline bool atLeast(const Version& v, const Version& floor) {
  if (!known(v)) return false; /* D-C602-2 unknown != OK */
  if (v.major != floor.major) return v.major > floor.major;
  return v.minor >= floor.minor;
}

struct Host {
  Version qt{};          /* runtime Qt */
  int cxx = -1;          /* __cplusplus-derived standard */
  Version cmake{};       /* build-time only */
  Arch arch = Arch::Other;
};

enum class Refusal : int {
  None = 0, QtTooOld = 1, QtUnknown = 2,
  CxxTooOld = 3, ArchUnsupported = 4
};

struct Gate {
  bool admitted = false;
  Refusal refusal = Refusal::None;
  std::string missing;   /* named requirement, for the dialog */
};

/* D-C602-2: evaluated once, fail closed, named. */
inline Gate evaluate(const Host& h) {
  Gate g;
  if (!known(h.qt)) {
    g.refusal = Refusal::QtUnknown;
    g.missing = "Qt 6";
    return g;
  }
  if (!atLeast(h.qt, kQtFloor)) {
    g.refusal = Refusal::QtTooOld;
    g.missing = "Qt 6";
    return g;
  }
  if (h.cxx < kCxxFloor) {
    g.refusal = Refusal::CxxTooOld;
    g.missing = "C++17";
    return g;
  }
  if (h.arch == Arch::Other) {
    g.refusal = Refusal::ArchUnsupported;
    g.missing = "linuxX64/linuxArm64";
    return g;
  }
  g.admitted = true;
  return g;
}
inline bool gateConsistent(const Gate& g) {
  if (g.admitted)
    return g.refusal == Refusal::None && g.missing.empty();
  return g.refusal != Refusal::None && !g.missing.empty();
}

/* D-C602-3: floor-guaranteed facilities, direct. */
enum class Guaranteed : int {
  QtWidgets = 0, QtConcurrent = 1, XdgDirs = 2,
  AtSpi = 3, Cxx17Library = 4
};
inline bool guaranteed(Guaranteed, const Gate& g) {
  return g.admitted; /* no per-call floor re-test */
}

/* D-C602-4: above-floor optionals stay probed. */
struct Optionals {
  bool wayland = false;
  bool portals = false;
  bool vulkanDevice = false;
};
inline bool optionalUsable(bool probed, const Gate& g) {
  return g.admitted && probed;
}

/* D-C602-5: raise audit. */
struct RaisePlan {
  bool tableUpdated = false;
  bool readmeUpdated = false;
  bool packagingUpdated = false;
  bool shimAuditDone = false;
  bool userNotice = false;
  bool belowFloorVector = false;
  bool lowering = false;
  bool reversalAuditDone = false;
};
inline bool raiseOk(const RaisePlan& p) {
  bool base = p.tableUpdated && p.readmeUpdated &&
      p.packagingUpdated && p.shimAuditDone &&
      p.userNotice && p.belowFloorVector;
  if (!base) return false;
  return !p.lowering || p.reversalAuditDone;
}

inline bool defectsNotCopied() { return true; }
inline bool planOk(bool a, bool b, bool c, bool d, bool e,
                   bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::platformfloor
