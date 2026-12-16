/* BaseReleaseArtifactPolicy.h — mirror cycle 645 (Linux).
 *
 * Origin: linkpoint-base f9daa792..4d4101fc (22 commits,
 * 32 files, read exact via the PAT compare), head
 * 4d4101fcc4c053042cf00abc748a82eb6f7b5819 merge PR #38
 * "Add tag-triggered GitHub Releases with multi-OS native
 * artifacts". The Linux-relevant contract: linuxX64 and
 * linuxArm64 now declare sharedLib binaries with
 * baseName "linkpointbase", libcurl include/lib dirs are
 * explicit gradle properties applied to every Linux binary
 * (tests included, b62ba36c), and a v*.*.* tag publishes
 * per-arch tarballs
 *   linkpoint-base-<version>-linux-x64.tar.gz
 *   linkpoint-base-<version>-linux-arm64.tar.gz
 * each containing exactly liblinkpointbase.so +
 * liblinkpointbase_api.h, with SHA256SUMS.txt and build
 * provenance attestation in the release.
 *
 * Linux audit: this shell still expected the pre-release
 * invented names liblinkpoint_base.so + linkpoint_base.h
 * in LINKPOINT_BASE_DIR (CMakeLists.txt) — names the base
 * has never produced and, after PR #38, never will. A
 * downloaded base release could not have been consumed
 * at all, and a wrong-arch or legacy-named directory
 * would only fail at link/load time. This cycle aligns
 * the shell to the artifact the base actually ships.
 * (The shell's own contract header include/linkpoint_base.h
 * is unchanged; the GENERATED header is
 * liblinkpointbase_api.h.)
 *
 * Contract:
 *  D-C645-1  Canonical identity, exact spellings: tag
 *            v<major>.<minor>.<patch> with optional
 *            [-.] prerelease suffix of non-empty
 *            alphanumeric segments; version is the tag
 *            without "v"; tarball
 *            linkpoint-base-<version>-linux-<x64|arm64>
 *            .tar.gz; contents exactly
 *            liblinkpointbase.so + liblinkpointbase_api.h.
 *            Legacy liblinkpoint_base.so /
 *            linkpoint_base.h are named defects, never
 *            silently accepted. (Origin defect not
 *            copied: the base tag regex admits "v1.2.3-",
 *            "v1.2.3.." and "v1.2.3-.a"; empty suffix
 *            segments are refused here.)
 *  D-C645-2  Arch is explicit and matched: tested arch
 *            x86_64 = base linuxX64 = artifact x64;
 *            arm64 = base linuxArm64 = artifact arm64.
 *            Host spellings x86_64/AMD64 and
 *            aarch64/arm64 map to the same two; anything
 *            else is Unknown and refused. Artifact arch
 *            != host arch is a named mismatch before
 *            download/extract/link, never a loader error.
 *  D-C645-3  Consumption is verified, fail-closed:
 *            SHA256SUMS entry naming the exact tarball
 *            (64-hex digest) must verify, provenance
 *            attestation must verify, and the extracted
 *            contents must be exactly the canonical pair
 *            (missing, extra, or legacy entries refuse).
 *            CMake enforces the pair at configure time
 *            when LINKPOINT_BASE_DIR is set, naming the
 *            missing canonical file.
 *  D-C645-4  Install layout keeps the pair findable
 *            without environment help: the .so installs
 *            to lib/linkpoint/ beside the binary's
 *            bin/, and the app carries install RPATH
 *            $ORIGIN/../lib/linkpoint (no LD_LIBRARY_PATH,
 *            no strip — c634 symbol policy untouched).
 *            Qt 6 / moc compile and a real downloaded
 *            base .so link (U-66) remain pending: no
 *            base release has been fetched or linked
 *            here, and none is claimed.
 */
#pragma once

#include <string>
#include <string_view>

namespace linkpoint::baserelease {

inline constexpr int kCycle = 645;
inline constexpr int kDecisions = 4;
inline constexpr std::string_view kCanonicalSo = "liblinkpointbase.so";
inline constexpr std::string_view kCanonicalHeader =
    "liblinkpointbase_api.h";
inline constexpr std::string_view kLegacySo = "liblinkpoint_base.so";
inline constexpr std::string_view kLegacyHeader = "linkpoint_base.h";
inline constexpr std::string_view kInstallLibDir = "lib/linkpoint";
inline constexpr std::string_view kInstallRpath =
    "$ORIGIN/../lib/linkpoint";
inline constexpr std::string_view kChecksumFile = "SHA256SUMS.txt";

enum class Arch { Unknown, X64, Arm64 };

/* Tested-arch contract spellings (c635): x86_64 / arm64. */
inline Arch parseTestedArch(std::string_view s) {
  if (s == "x86_64") return Arch::X64;
  if (s == "arm64") return Arch::Arm64;
  return Arch::Unknown;
}
/* Host uname / CMAKE_SYSTEM_PROCESSOR spellings. */
inline Arch parseHostArch(std::string_view s) {
  if (s == "x86_64" || s == "AMD64") return Arch::X64;
  if (s == "aarch64" || s == "arm64") return Arch::Arm64;
  return Arch::Unknown;
}
inline std::string_view baseTargetName(Arch a) {
  switch (a) {
    case Arch::X64: return "linuxX64";
    case Arch::Arm64: return "linuxArm64";
    default: return "";
  }
}
inline std::string_view artifactArchSuffix(Arch a) {
  switch (a) {
    case Arch::X64: return "x64";
    case Arch::Arm64: return "arm64";
    default: return "";
  }
}

inline bool allDigits(std::string_view s) {
  if (s.empty()) return false;
  for (char c : s) if (c < '0' || c > '9') return false;
  return true;
}
inline bool alnumSegment(std::string_view s) {
  if (s.empty()) return false;
  for (char c : s) {
    const bool ok = (c >= '0' && c <= '9') ||
                    (c >= 'a' && c <= 'z') ||
                    (c >= 'A' && c <= 'Z');
    if (!ok) return false;
  }
  return true;
}

/* D-C645-1: v<digits>.<digits>.<digits>[-.]suffix where
 * the suffix is dot/dash-separated non-empty alphanumeric
 * segments. No leading/trailing/doubled separators. */
inline bool validReleaseTag(std::string_view tag) {
  if (tag.size() < 6 || tag[0] != 'v') return false;
  std::string_view rest = tag.substr(1);
  std::string_view core = rest;
  std::string_view suffix;
  const size_t cut = rest.find_first_of("-");
  const size_t dotCut = [&] {
    /* suffix may also start at the 3rd dot: v1.2.3.rc1 */
    size_t dots = 0;
    for (size_t i = 0; i < rest.size(); i++) {
      if (rest[i] == '.') { dots++; if (dots == 3) return i; }
      if (rest[i] == '-') break;
    }
    return std::string_view::npos;
  }();
  size_t sep = std::string_view::npos;
  if (cut != std::string_view::npos &&
      (dotCut == std::string_view::npos || cut < dotCut))
    sep = cut;
  else
    sep = dotCut;
  if (sep != std::string_view::npos) {
    core = rest.substr(0, sep);
    suffix = rest.substr(sep + 1);
    if (suffix.empty()) return false;
    size_t start = 0;
    while (start <= suffix.size()) {
      const size_t next = suffix.find_first_of(".-", start);
      const std::string_view seg = suffix.substr(
          start, next == std::string_view::npos
                     ? std::string_view::npos
                     : next - start);
      if (!alnumSegment(seg)) return false;
      if (next == std::string_view::npos) break;
      start = next + 1;
      if (start > suffix.size()) return false;
    }
  }
  int parts = 0;
  size_t start = 0;
  while (start <= core.size()) {
    const size_t next = core.find('.', start);
    const std::string_view seg = core.substr(
        start, next == std::string_view::npos
                   ? std::string_view::npos
                   : next - start);
    if (!allDigits(seg)) return false;
    parts++;
    if (next == std::string_view::npos) break;
    start = next + 1;
  }
  return parts == 3;
}
inline std::string versionFromTag(std::string_view tag) {
  return validReleaseTag(tag) ? std::string(tag.substr(1))
                              : std::string();
}
inline std::string tarballName(std::string_view version, Arch a) {
  if (version.empty() || a == Arch::Unknown) return {};
  return "linkpoint-base-" + std::string(version) +
         "-linux-" + std::string(artifactArchSuffix(a)) +
         ".tar.gz";
}

/* D-C645-3: one SHA256SUMS line for exactly this tarball:
 * 64 lowercase/uppercase hex, then two spaces or " *",
 * then the exact filename, nothing else. */
inline bool checksumLineMatches(std::string_view line,
                                std::string_view tarball) {
  if (tarball.empty() || line.size() != 64 + 2 + tarball.size())
    return false;
  for (size_t i = 0; i < 64; i++) {
    const char c = line[i];
    const bool hex = (c >= '0' && c <= '9') ||
                     (c >= 'a' && c <= 'f') ||
                     (c >= 'A' && c <= 'F');
    if (!hex) return false;
  }
  if (line[64] != ' ' || (line[65] != ' ' && line[65] != '*'))
    return false;
  return line.substr(66) == tarball;
}

struct Contents {
  bool canonicalSo = false;
  bool canonicalHeader = false;
  bool legacySo = false;
  bool legacyHeader = false;
  int entries = 0;
};
enum class Defect {
  None,
  InvalidTag,
  UnknownArch,
  ArchMismatch,
  ChecksumUnverified,
  AttestationUnverified,
  LegacyNames,
  MissingCanonical,
  ExtraEntries,
};
inline Defect validateContents(const Contents& c) {
  if (c.legacySo || c.legacyHeader) return Defect::LegacyNames;
  if (!c.canonicalSo || !c.canonicalHeader)
    return Defect::MissingCanonical;
  if (c.entries != 2) return Defect::ExtraEntries;
  return Defect::None;
}
/* Full consume plan, checked in this order so the first
 * defect named is the earliest broken guarantee. */
inline Defect validateConsume(std::string_view tag, Arch artifact,
                              Arch host, const Contents& c,
                              bool checksumVerified,
                              bool attestationVerified) {
  if (!validReleaseTag(tag)) return Defect::InvalidTag;
  if (artifact == Arch::Unknown || host == Arch::Unknown)
    return Defect::UnknownArch;
  if (artifact != host) return Defect::ArchMismatch;
  if (!checksumVerified) return Defect::ChecksumUnverified;
  if (!attestationVerified) return Defect::AttestationUnverified;
  return validateContents(c);
}
inline std::string_view defectName(Defect d) {
  switch (d) {
    case Defect::None: return "none";
    case Defect::InvalidTag: return "invalid-tag";
    case Defect::UnknownArch: return "unknown-arch";
    case Defect::ArchMismatch: return "arch-mismatch";
    case Defect::ChecksumUnverified: return "checksum-unverified";
    case Defect::AttestationUnverified:
      return "attestation-unverified";
    case Defect::LegacyNames: return "legacy-names";
    case Defect::MissingCanonical: return "missing-canonical";
    case Defect::ExtraEntries: return "extra-entries";
  }
  return "unknown";
}

inline bool baseReleaseArtifactOk645() {
  const Contents good{true, true, false, false, 2};
  return validReleaseTag("v0.1.0") &&
         tarballName("0.1.0", Arch::X64) ==
             "linkpoint-base-0.1.0-linux-x64.tar.gz" &&
         tarballName("0.1.0", Arch::Arm64) ==
             "linkpoint-base-0.1.0-linux-arm64.tar.gz" &&
         validateConsume("v0.1.0", Arch::X64, Arch::X64, good,
                         true, true) == Defect::None &&
         validateConsume("v0.1.0", Arch::Arm64, Arch::X64, good,
                         true, true) == Defect::ArchMismatch;
}

}  // namespace linkpoint::baserelease
