/* ReleaseSymbolPolicy.h — mirror cycle 634 (Linux).
 *
 * Origin: Android ae14ae9f..7cfb4851, one commit 7cfb48518788
 * "fix(build): stop minifying the release app (Joe's directive)"
 * (2 files, +14/-3, read exact via the PAT compare). Joe's call
 * (Dec 15, 2026): release isMinifyEnabled and isShrinkResources
 * are false, because R8 kept stripping components the app needs
 * at startup (#577 lost Room's WorkDatabase_Impl constructor;
 * 2.0.484 died before splash because the ML Kit component
 * registrars' constructors were stripped) — "keep rules are not
 * the fix; minification stays off". Publish no longer fails on
 * the absent R8 mapping.txt: it ships a note in its place so the
 * mapping archive/checksum steps still hold.
 *
 * Linux translation (C++ + Qt 6, Filament on Vulkan, over the
 * base linuxX64/linuxArm64 .so C ABI — never a copy of the
 * Android parameters): the same failure class here is a release
 * binary that is stripped, section-garbage-collected, or
 * resource-shrunk. `strip` / `-s` removes the symbol table so
 * crash stack traces lose every function name; `--gc-sections`
 * discards unreferenced sections, which is exactly how static
 * registrars and Qt resource initializers (the ML Kit registrar
 * analogue) vanish before main; pruning the .qm catalogues or
 * the desktop entry is the shrinkResources analogue. Before
 * this cycle the Linux shell had NO release symbol policy at
 * all: nothing stopped `cmake --install --strip`, a `-s` in
 * CMAKE_EXE_LINKER_FLAGS, or a packaging strip step, and no
 * debug info was deliberately retained.
 *
 * Contract:
 *  D-C634-1  The shipped release policy is fixed, not a knob:
 *            no minify, no name obfuscation, no resource
 *            shrink, no symbol strip, no split-debug (symbols
 *            stay in the shipped binary, not a side file that
 *            can be lost), no discard of unreferenced sections.
 *            validateReleasePolicy() names the first violation
 *            in that order; the canonical policy validates Ok.
 *  D-C634-2  Forbidden release flags are recognised exactly,
 *            including comma-joined -Wl, segments, without
 *            false-positiving lookalikes (-std=, -shared,
 *            -Wl,-soname,...). CMakeLists.txt enforces the same
 *            set at configure time with a FATAL_ERROR, and the
 *            app target compiles with -g so names and line
 *            info survive into the shipped binary (the
 *            debugSymbolLevel=FULL analogue). Optimisation is
 *            untouched: -O2/-O3 are not minification.
 *  D-C634-3  Absent mapping is not a publish failure when the
 *            build is unminified: ship the note instead
 *            (packaging/SYMBOLS-NOTE.txt, installed to
 *            share/doc/linkpoint). A mapping that exists is
 *            archived; absent mapping WITH minification is an
 *            inconsistent build and fails — that combination
 *            means names were rewritten and the key was lost.
 *  D-C634-4  Stack traces from a shipped build carry real
 *            class/function/method names; no deobfuscation
 *            step, mapping archive, or keep-rule list is part
 *            of the Linux release path. Qt 6 / moc compile and
 *            the base linux .so (U-66) remain pending — this
 *            header is the pure policy the CMake guard and the
 *            harness check; no Qt build is claimed.
 */
#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace linkpoint::release {

struct ReleaseSymbolPolicy {
  bool minify = false;
  bool obfuscateNames = false;
  bool shrinkResources = false;
  bool stripSymbols = false;
  bool splitDebugSymbols = false;
  bool discardUnreferencedSections = false;
};

/* The one shipped policy (D-C634-1). Not user-configurable. */
inline constexpr ReleaseSymbolPolicy kReleaseSymbolPolicy{};

enum class ReleaseVerdict {
  Ok,
  MinifyForbidden,
  ObfuscateForbidden,
  ShrinkResourcesForbidden,
  StripSymbolsForbidden,
  SplitDebugForbidden,
  DiscardSectionsForbidden,
};

inline ReleaseVerdict validateReleasePolicy(
    const ReleaseSymbolPolicy& p) {
  if (p.minify) return ReleaseVerdict::MinifyForbidden;
  if (p.obfuscateNames) return ReleaseVerdict::ObfuscateForbidden;
  if (p.shrinkResources)
    return ReleaseVerdict::ShrinkResourcesForbidden;
  if (p.stripSymbols) return ReleaseVerdict::StripSymbolsForbidden;
  if (p.splitDebugSymbols)
    return ReleaseVerdict::SplitDebugForbidden;
  if (p.discardUnreferencedSections)
    return ReleaseVerdict::DiscardSectionsForbidden;
  return ReleaseVerdict::Ok;
}

/* One linker/compiler flag token (D-C634-2). Exact segment
 * matching: "-s" alone, or a -Wl, segment equal to -s / -x /
 * --strip* / --gc-sections. Lookalikes such as -std=c++17,
 * -shared and -Wl,-soname,liblinkpoint_base.so pass. */
inline bool releaseFlagForbidden(std::string_view flag) {
  if (flag == "-s" || flag == "-x") return true;
  if (flag.rfind("--strip", 0) == 0) return true;
  if (flag == "--gc-sections") return true;
  if (flag.rfind("-Wl,", 0) == 0) {
    std::string_view rest = flag.substr(4);
    while (!rest.empty()) {
      std::size_t comma = rest.find(',');
      std::string_view seg = rest.substr(0, comma);
      if (seg == "-s" || seg == "-x" ||
          seg.rfind("--strip", 0) == 0 ||
          seg == "--gc-sections")
        return true;
      if (comma == std::string_view::npos) break;
      rest = rest.substr(comma + 1);
    }
  }
  return false;
}

/* Index of the first forbidden flag, or -1 when the list is
 * clean. Empty list is clean. */
inline int firstForbiddenReleaseFlag(
    const std::vector<std::string>& flags) {
  for (std::size_t i = 0; i < flags.size(); i++)
    if (releaseFlagForbidden(flags[i])) return (int)i;
  return -1;
}

enum class MappingArchive {
  ArchiveMapping,
  ShipNoteInstead,
  FailInconsistent,
};

/* D-C634-3: absent mapping + unminified ships the note;
 * absent mapping + minified fails; present mapping archives. */
inline MappingArchive mappingArchiveDecision(bool minify,
                                             bool mappingPresent) {
  if (mappingPresent) return MappingArchive::ArchiveMapping;
  return minify ? MappingArchive::FailInconsistent
                : MappingArchive::ShipNoteInstead;
}

/* The note shipped in place of a mapping (D-C634-3/4). The
 * first line of packaging/SYMBOLS-NOTE.txt is this text; the
 * harness pins the two together. */
inline constexpr const char* kNoMappingNote =
    "No symbol mapping: this release build is not minified or "
    "stripped, so class, function and method names in stack "
    "traces are unobfuscated.";

inline bool releaseSymbolsOk634() {
  if (validateReleasePolicy(kReleaseSymbolPolicy) !=
      ReleaseVerdict::Ok)
    return false;
  if (mappingArchiveDecision(false, false) !=
      MappingArchive::ShipNoteInstead)
    return false;
  if (mappingArchiveDecision(true, false) !=
      MappingArchive::FailInconsistent)
    return false;
  if (mappingArchiveDecision(false, true) !=
      MappingArchive::ArchiveMapping)
    return false;
  return firstForbiddenReleaseFlag(
             {"-O2", "-g", "-std=c++17", "-Wl,--as-needed"}) == -1 &&
         firstForbiddenReleaseFlag({"-O2", "-Wl,-s"}) == 1;
}

}  // namespace linkpoint::release
