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

/* ---- Cycle 636: CI arm64 parity (matrix legs) ----
 * c635 landed the x86_64 leg only; arm64/linuxArm64 was
 * named in the policy and the CMake guard but never
 * exercised, and the workflow hardcoded the x86_64 Qt
 * multiarch triplet — an arm runner added naively would
 * verify wrong-arch (or absent) Qt metadata and fail, or
 * worse pass against a stray x86_64 tree.
 *  D-C636-1  Both legs are explicit matrix entries, each
 *            naming its tested arch (x86_64/linuxX64 and
 *            arm64/linuxArm64); neither leg is inferred
 *            from the other, and a single-leg run is not
 *            full-arch parity.
 *  D-C636-2  Each leg installs its environment fresh and
 *            never cache-restored (D-C635-2 per leg), and
 *            fail-fast is OFF: one arch failing must not
 *            cancel the other leg's evidence.
 *  D-C636-3  Per-arch verification paths: the Qt CMake
 *            dir carries the leg's own multiarch triplet
 *            (x86_64-linux-gnu / aarch64-linux-gnu) and
 *            the host uname spelling (x86_64 / aarch64)
 *            is checked before tests; a triplet or host
 *            from the other arch is a named mismatch,
 *            never silently accepted.
 *  D-C636-4  Runner must match the tested arch exactly
 *            (ubuntu-24.04 / ubuntu-24.04-arm); unknown
 *            or swapped runners are refused. Qt 6 / moc
 *            app compile and the base linux .so (U-66)
 *            remain pending on BOTH legs — the matrix
 *            builds the Qt-free harness leg only, and
 *            arm64 is not claimed proven until CI itself
 *            runs it; this policy is the contract. */
enum class CiMatrixVerdict {
  Ok,
  LegArchUnset,
  LegArchUnknown,
  RunnerMismatch,
  QtTripletMismatch,
  HostUnameMismatch,
  FailFastCancelsEvidence,
  EnvironmentCacheRestored,
};

struct CiMatrixLeg {
  TestedArch testedArch = TestedArch::Unset;
  std::string_view runner;
  std::string_view qtCMakeDir;
  std::string_view hostUname;
  bool failFast = false;
  bool environmentCacheRestored = false;
};

inline const char* runnerFor(TestedArch a) {
  switch (a) {
    case TestedArch::X86_64: return "ubuntu-24.04";
    case TestedArch::Arm64: return "ubuntu-24.04-arm";
    default: return "";
  }
}

inline const char* qtCMakeDirFor(TestedArch a) {
  switch (a) {
    case TestedArch::X86_64:
      return "/usr/lib/x86_64-linux-gnu/cmake/Qt6";
    case TestedArch::Arm64:
      return "/usr/lib/aarch64-linux-gnu/cmake/Qt6";
    default: return "";
  }
}

inline const char* hostUnameFor(TestedArch a) {
  switch (a) {
    case TestedArch::X86_64: return "x86_64";
    case TestedArch::Arm64: return "aarch64";
    default: return "";
  }
}

/* Ordered verdict (D-C636-1..4): arch, runner, triplet,
 * host, then matrix-wide evidence rules. */
inline CiMatrixVerdict validateCiMatrixLeg(
    const CiMatrixLeg& leg) {
  if (leg.testedArch == TestedArch::Unset)
    return CiMatrixVerdict::LegArchUnset;
  if (leg.testedArch == TestedArch::Unknown)
    return CiMatrixVerdict::LegArchUnknown;
  if (leg.runner != runnerFor(leg.testedArch))
    return CiMatrixVerdict::RunnerMismatch;
  if (leg.qtCMakeDir != qtCMakeDirFor(leg.testedArch))
    return CiMatrixVerdict::QtTripletMismatch;
  if (leg.hostUname != hostUnameFor(leg.testedArch))
    return CiMatrixVerdict::HostUnameMismatch;
  if (leg.failFast)
    return CiMatrixVerdict::FailFastCancelsEvidence;
  if (leg.environmentCacheRestored)
    return CiMatrixVerdict::EnvironmentCacheRestored;
  return CiMatrixVerdict::Ok;
}

inline constexpr CiMatrixLeg kCanonicalX64Leg{
    TestedArch::X86_64, "ubuntu-24.04",
    "/usr/lib/x86_64-linux-gnu/cmake/Qt6", "x86_64",
    false, false};
inline constexpr CiMatrixLeg kCanonicalArm64Leg{
    TestedArch::Arm64, "ubuntu-24.04-arm",
    "/usr/lib/aarch64-linux-gnu/cmake/Qt6", "aarch64",
    false, false};

/* Full parity needs BOTH legs ok (D-C636-1). */
inline bool ciMatrixParity636(const CiMatrixLeg& a,
                              const CiMatrixLeg& b) {
  return validateCiMatrixLeg(a) == CiMatrixVerdict::Ok &&
         validateCiMatrixLeg(b) == CiMatrixVerdict::Ok &&
         a.testedArch != b.testedArch;
}

inline bool ciArm64ParityOk636() {
  if (!ciMatrixParity636(kCanonicalX64Leg, kCanonicalArm64Leg))
    return false;
  CiMatrixLeg leg = kCanonicalArm64Leg;
  leg.qtCMakeDir = qtCMakeDirFor(TestedArch::X86_64);
  if (validateCiMatrixLeg(leg) !=
      CiMatrixVerdict::QtTripletMismatch)
    return false;
  leg = kCanonicalArm64Leg;
  leg.runner = runnerFor(TestedArch::X86_64);
  if (validateCiMatrixLeg(leg) !=
      CiMatrixVerdict::RunnerMismatch)
    return false;
  leg = kCanonicalX64Leg;
  leg.failFast = true;
  if (validateCiMatrixLeg(leg) !=
      CiMatrixVerdict::FailFastCancelsEvidence)
    return false;
  return !ciMatrixParity636(kCanonicalX64Leg,
                            kCanonicalX64Leg);
}

/* ---- Cycle 637: CI full-suite step ----
 * c635/c636 CI built and ran ONE harness
 * (build_manifest_harness); the other 327 harness
 * targets had no CI evidence on either arch, and the
 * full-suite step was recorded owed both cycles.
 * Naively building all targets recompiles the labelled
 * stub TU (54k lines, ~47 s measured) once per harness
 * -- hours per leg -- so the stub compiles ONCE as a
 * shared OBJECT library every harness links.
 *  D-C637-1  Every *_harness target is registered as a
 *            ctest test (enable_testing + add_test over
 *            the buildsystem targets); registered count
 *            must equal harness target count -- a subset
 *            or an excluded harness is not full suite.
 *  D-C637-2  Tests run with WORKING_DIRECTORY = source
 *            root: file-reading harnesses resolve repo
 *            paths relative to it; ctest's default build
 *            dir would fail them for the wrong reason.
 *  D-C637-3  The stub compiles once (OBJECT library
 *            linkpoint_base_stub_obj) and harnesses link
 *            it; no harness lists the stub .cpp in its
 *            own sources (per-target recompile refused).
 *  D-C637-4  CI builds all harness targets and runs
 *            ctest --output-on-failure on BOTH matrix
 *            legs; no --exclude-regex, no || true, no
 *            continue-on-error -- a red harness fails
 *            its leg (fail-fast stays off across legs).
 *            Qt6/moc app + base linux .so U-66 pending;
 *            full suite is Qt-free harness evidence. */
enum class CiFullSuiteVerdict {
  Ok,
  NoHarnessTargets,
  SubsetRegistered,
  ExtraRegistered,
  WrongWorkingDirectory,
  StubRecompiledPerTarget,
  ExclusionFilter,
  FailureSwallowed,
};

struct CiFullSuitePlan {
  int harnessTargets = 0;
  int registeredTests = 0;
  bool workingDirectoryIsSourceRoot = false;
  bool stubCompiledOnce = false;
  bool exclusionFilter = false;
  bool failureSwallowed = false;
};

/* Ordered verdict (D-C637-1..4). */
inline CiFullSuiteVerdict validateCiFullSuitePlan(
    const CiFullSuitePlan& plan) {
  if (plan.harnessTargets <= 0)
    return CiFullSuiteVerdict::NoHarnessTargets;
  if (plan.registeredTests < plan.harnessTargets)
    return CiFullSuiteVerdict::SubsetRegistered;
  if (plan.registeredTests > plan.harnessTargets)
    return CiFullSuiteVerdict::ExtraRegistered;
  if (!plan.workingDirectoryIsSourceRoot)
    return CiFullSuiteVerdict::WrongWorkingDirectory;
  if (!plan.stubCompiledOnce)
    return CiFullSuiteVerdict::StubRecompiledPerTarget;
  if (plan.exclusionFilter)
    return CiFullSuiteVerdict::ExclusionFilter;
  if (plan.failureSwallowed)
    return CiFullSuiteVerdict::FailureSwallowed;
  return CiFullSuiteVerdict::Ok;
}

inline constexpr CiFullSuitePlan kCanonicalFullSuitePlan{
    328, 328, true, true, false, false};

inline bool ciFullSuiteOk637() {
  if (validateCiFullSuitePlan(kCanonicalFullSuitePlan) !=
      CiFullSuiteVerdict::Ok)
    return false;
  CiFullSuitePlan plan = kCanonicalFullSuitePlan;
  plan.registeredTests = 1;  // c635/c636 single harness
  if (validateCiFullSuitePlan(plan) !=
      CiFullSuiteVerdict::SubsetRegistered)
    return false;
  plan = kCanonicalFullSuitePlan;
  plan.workingDirectoryIsSourceRoot = false;
  if (validateCiFullSuitePlan(plan) !=
      CiFullSuiteVerdict::WrongWorkingDirectory)
    return false;
  plan = kCanonicalFullSuitePlan;
  plan.stubCompiledOnce = false;
  if (validateCiFullSuitePlan(plan) !=
      CiFullSuiteVerdict::StubRecompiledPerTarget)
    return false;
  plan = kCanonicalFullSuitePlan;
  plan.failureSwallowed = true;
  return validateCiFullSuitePlan(plan) ==
      CiFullSuiteVerdict::FailureSwallowed;
}

}  // namespace linkpoint::ci
