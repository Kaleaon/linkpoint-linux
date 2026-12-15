/* CiTestEnvironmentPolicy.h — mirror cycle 635 (Linux).
 *
 * Origin: Android 7cfb4851..8003e9d5, two commits (2 files,
 * +19/-21, read exact via the PAT compare):
 *  - 1420010c "fix(ci): set testedAbi on the managed device so
 *    Publish can run": the AGP 9.5 managed-device setup task
 *    queries the unset testedAbi provider and dies with
 *    MissingValueException before the emulator starts (Publish
 *    #588-#590). Fix: pin testedAbi = "x86_64" explicitly.
 *  - 8003e9d5 "fix(ci): stop caching the GMD system image; it
 *    breaks device setup": Publish #586 (cache miss, fresh
 *    sdkmanager install) passed instrumentation; #588-#591
 *    (cache hit) all died in :app:pixel6Api34AtdSetup. Fix:
 *    install the ATD image fresh via sdkmanager every run,
 *    never restore it from actions/cache; verify package.xml
 *    and source.properties; a symlinked image dir is removed.
 *
 * Linux translation (C++ + Qt 6, Filament on Vulkan, over the
 * base linuxX64/linuxArm64 .so C ABI — never a copy of the
 * Android parameters): before this cycle the Linux shell had
 * NO CI at all (no .github/), no explicit tested architecture
 * anywhere in the build (the base linuxX64/linuxArm64 split
 * was unnamed at configure time, so a wrong-arch .so or Qt
 * would only surface as a link/load failure), and no policy
 * stopping a cache-restored Qt/toolchain/base-.so tree from
 * being tested as if it were a fresh install — the exact
 * restored-image failure class Android just paid four Publish
 * runs for.
 *
 * Contract:
 *  D-C635-1  The tested architecture is explicit, never
 *            inferred: CI passes LINKPOINT_TESTED_ARCH
 *            (x86_64 for base linuxX64, arm64 for base
 *            linuxArm64). Unset/empty in CI is a named
 *            configure-time failure before any test runs —
 *            not an unset-provider crash mid-setup (the
 *            MissingValueException analogue). A tested arch
 *            that does not match the host/base arch is
 *            refused the same way; unknown spellings are
 *            refused, not normalised into a guess.
 *  D-C635-2  The test environment is never cache-restored:
 *            Qt, the toolchain, and the base .so are
 *            installed fresh on every CI run; actions/cache
 *            (or any restore) of those trees is forbidden.
 *            A cache hit on the environment is a policy
 *            violation, not a shortcut — restored trees are
 *            exactly what broke Android setup while fresh
 *            installs worked. (Source checkout is not the
 *            environment; this bans restored install trees.)
 *  D-C635-3  Fresh install is verified before tests, in
 *            order: install dir exists, is not a symlink,
 *            and its metadata files are present (Qt6 CMake
 *            package config + base .so — the package.xml /
 *            source.properties analogue). Any miss fails
 *            setup by name; tests never run against a
 *            half-installed environment.
 *  D-C635-4  Removal/install failure is never swallowed:
 *            if clearing a stale environment tree fails or
 *            leaves a partial tree, setup fails — it does
 *            not install over the remains. (Origin defect
 *            not copied: Android's `sudo rm -rf ... || true`
 *            fallback can leave a partial image and install
 *            over it silently.) Qt 6 / moc compile and the
 *            base linux .so (U-66) remain pending — the CI
 *            workflow builds the Qt-free harness leg only
 *            and labels the app leg pending; no Qt build is
 *            claimed from this policy.
 */
#pragma once

#include <string_view>

namespace linkpoint::ci {

enum class TestedArch { Unset, X86_64, Arm64, Unknown };

/* Exact spellings only (D-C635-1): "x86_64" (base linuxX64)
 * and "arm64" (base linuxArm64). Anything else non-empty is
 * Unknown — refused, never guessed ("amd64"/"aarch64" are
 * host spellings, not the tested-arch contract). */
inline TestedArch parseTestedArch(std::string_view s) {
  if (s.empty()) return TestedArch::Unset;
  if (s == "x86_64") return TestedArch::X86_64;
  if (s == "arm64") return TestedArch::Arm64;
  return TestedArch::Unknown;
}

/* Base target name for a tested arch; "" when not testable. */
inline const char* baseTargetFor(TestedArch a) {
  switch (a) {
    case TestedArch::X86_64: return "linuxX64";
    case TestedArch::Arm64: return "linuxArm64";
    default: return "";
  }
}

enum class CiVerdict {
  Ok,
  TestedArchUnset,
  TestedArchUnknown,
  TestedArchMismatch,
  EnvironmentCacheRestored,
  EnvironmentMissing,
  EnvironmentSymlink,
  EnvironmentMetadataMissing,
  StaleRemovalFailed,
};

struct CiEnvironment {
  TestedArch testedArch = TestedArch::Unset;
  TestedArch hostArch = TestedArch::Unset;
  bool environmentCacheRestored = false;
  bool installDirExists = false;
  bool installDirIsSymlink = false;
  bool metadataPresent = false;
  bool staleRemovalFailed = false;
};

/* Ordered verdict (D-C635-1..4): arch first (named, before
 * setup), then cache, then stale-removal, then the fresh
 * install verification. First violation wins. */
inline CiVerdict validateCiEnvironment(const CiEnvironment& e) {
  if (e.testedArch == TestedArch::Unset)
    return CiVerdict::TestedArchUnset;
  if (e.testedArch == TestedArch::Unknown)
    return CiVerdict::TestedArchUnknown;
  if (e.hostArch != TestedArch::Unset &&
      e.hostArch != TestedArch::Unknown &&
      e.testedArch != e.hostArch)
    return CiVerdict::TestedArchMismatch;
  if (e.environmentCacheRestored)
    return CiVerdict::EnvironmentCacheRestored;
  if (e.staleRemovalFailed) return CiVerdict::StaleRemovalFailed;
  if (!e.installDirExists) return CiVerdict::EnvironmentMissing;
  if (e.installDirIsSymlink) return CiVerdict::EnvironmentSymlink;
  if (!e.metadataPresent)
    return CiVerdict::EnvironmentMetadataMissing;
  return CiVerdict::Ok;
}

/* The canonical CI environment (x86_64 leg): explicit arch,
 * fresh install, verified metadata. */
inline constexpr CiEnvironment kCanonicalCiEnvironment{
    TestedArch::X86_64, TestedArch::X86_64, false,
    true, false, true, false};

inline bool ciEnvironmentOk635() {
  if (validateCiEnvironment(kCanonicalCiEnvironment) !=
      CiVerdict::Ok)
    return false;
  CiEnvironment e = kCanonicalCiEnvironment;
  e.testedArch = TestedArch::Unset;
  if (validateCiEnvironment(e) != CiVerdict::TestedArchUnset)
    return false;
  e = kCanonicalCiEnvironment;
  e.environmentCacheRestored = true;
  if (validateCiEnvironment(e) !=
      CiVerdict::EnvironmentCacheRestored)
    return false;
  e = kCanonicalCiEnvironment;
  e.installDirIsSymlink = true;
  if (validateCiEnvironment(e) != CiVerdict::EnvironmentSymlink)
    return false;
  return parseTestedArch("x86_64") == TestedArch::X86_64 &&
         parseTestedArch("arm64") == TestedArch::Arm64 &&
         parseTestedArch("") == TestedArch::Unset &&
         parseTestedArch("amd64") == TestedArch::Unknown;
}

}  // namespace linkpoint::ci
