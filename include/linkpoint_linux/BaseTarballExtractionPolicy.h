/* BaseTarballExtractionPolicy.h — mirror cycle 651 (Linux).
 *
 * Origin: Apple 4590c85a..bce6d88b is one SwiftFormat
 * indent fix (compound guard split, semantics unchanged)
 * — trivial, nothing to mirror. Queued fallback is the
 * Qt/.so U-66 advance: c645 gates the base release
 * identity + checksum/attestation verdicts, c646 gates
 * the EXTRACTED directory (ELF identity, arch, exact
 * canonical pair). Nothing gated the archive itself
 * before extraction: a tarball carrying ../ members,
 * absolute paths, symlinks/hardlinks/devices, duplicate
 * names, setuid modes or decompression-bomb sizes would
 * be written to disk before either gate saw it, and the
 * SHA256SUMS file was only checked one line at a time
 * (duplicate or malformed lines for the same tarball
 * unexamined). This cycle is the pre-extraction gate
 * between checksum verification and the c646 dir gate.
 * No tarball is downloaded or extracted here (disk below
 * floor; no base release fetched) — member metadata is
 * the input, exactly as a tar listing provides it.
 *
 * Contract:
 *  D-C651-1  Member list is exactly the canonical pair
 *            at archive root: liblinkpointbase.so +
 *            liblinkpointbase_api.h, one optional leading
 *            "./" normalised, nothing else. Absolute,
 *            "..", backslash, empty-segment ("//"),
 *            trailing-slash and nested paths are named
 *            defects; legacy names (c645) and duplicates
 *            refuse; a missing canonical member refuses.
 *  D-C651-2  Only regular files extract. Directory,
 *            symlink, hardlink, device, fifo and unknown
 *            member kinds refuse by name, as does any
 *            link target on a regular member. Modes:
 *            setuid/setgid/sticky and world-writable
 *            refuse on either member; an executable bit
 *            on the header refuses (the .so may carry
 *            one). Extraction never preserves owner or
 *            privileged bits.
 *  D-C651-3  Sizes are bounded before a byte is
 *            written: member size 0 refuses (c646 dir
 *            gate agrees), .so <= 512 MiB, header
 *            <= 32 MiB, total <= 544 MiB — a gzip bomb
 *            or truncated member is a named defect, not
 *            a filled disk (this VM runs below its disk
 *            floor; the cap is the point).
 *  D-C651-4  SHA256SUMS consumption is whole-file and
 *            fail-closed: exactly one well-formed line
 *            (c645 shape) naming the exact tarball, its
 *            digest equal (case-insensitively) to the
 *            computed digest; duplicate lines, a
 *            malformed line for this tarball, a missing
 *            entry and a digest mismatch are distinct
 *            named verdicts. Extraction plan: only after
 *            checksum + attestation verify, into a fresh
 *            empty non-symlink staging directory, never
 *            overwriting an existing destination; the
 *            c646 ELF/dir gate then runs on staging
 *            before anything is renamed into place.
 *            Qt6/moc + real base .so link (U-66) remain
 *            pending, labelled not faked.
 */
#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "linkpoint_linux/BaseReleaseArtifactPolicy.h"

namespace linkpoint::basetarball {

inline constexpr int kCycle = 651;
inline constexpr int kDecisions = 4;
inline constexpr std::uint64_t kMaxSoBytes =
    512ull * 1024 * 1024;
inline constexpr std::uint64_t kMaxHeaderBytes =
    32ull * 1024 * 1024;
inline constexpr std::uint64_t kMaxTotalBytes =
    kMaxSoBytes + kMaxHeaderBytes;

enum class MemberKind {
  Regular,
  Directory,
  Symlink,
  Hardlink,
  Device,
  Fifo,
  Other,
};

struct Member {
  std::string name;
  MemberKind kind = MemberKind::Other;
  std::uint64_t size = 0;
  std::uint32_t mode = 0; /* permission + special bits */
  std::string linkTarget;
};

enum class Defect {
  None,
  EmptyArchive,
  TooManyMembers,
  UnsafePath,
  NestedPath,
  LegacyNames,
  UnexpectedEntry,
  DuplicateEntry,
  MissingCanonical,
  NonRegularMember,
  LinkTargetPresent,
  PrivilegedMode,
  WorldWritable,
  ExecutableHeader,
  EmptyMember,
  OversizeMember,
  OversizeTotal,
};
inline std::string_view defectName(Defect d) {
  switch (d) {
    case Defect::None: return "none";
    case Defect::EmptyArchive: return "empty-archive";
    case Defect::TooManyMembers: return "too-many-members";
    case Defect::UnsafePath: return "unsafe-path";
    case Defect::NestedPath: return "nested-path";
    case Defect::LegacyNames: return "legacy-names";
    case Defect::UnexpectedEntry: return "unexpected-entry";
    case Defect::DuplicateEntry: return "duplicate-entry";
    case Defect::MissingCanonical: return "missing-canonical";
    case Defect::NonRegularMember: return "non-regular-member";
    case Defect::LinkTargetPresent: return "link-target-present";
    case Defect::PrivilegedMode: return "privileged-mode";
    case Defect::WorldWritable: return "world-writable";
    case Defect::ExecutableHeader: return "executable-header";
    case Defect::EmptyMember: return "empty-member";
    case Defect::OversizeMember: return "oversize-member";
    case Defect::OversizeTotal: return "oversize-total";
  }
  return "unknown";
}

/* D-C651-1: one optional leading "./" is the only
 * normalisation; the result must be a bare filename. */
inline std::string_view normalisedName(std::string_view n) {
  if (n.size() > 2 && n[0] == '.' && n[1] == '/')
    return n.substr(2);
  return n;
}
inline bool unsafePath(std::string_view raw) {
  if (raw.empty()) return true;
  if (raw.front() == '/' || raw.back() == '/') return true;
  for (char c : raw)
    if (c == '\\' || c == '\0') return true;
  const std::string_view n = normalisedName(raw);
  if (n.empty() || n == "." || n == "..") return true;
  if (n.front() == '/') return true;
  if (raw.find("//") != std::string_view::npos) return true;
  if (n.rfind("../", 0) == 0 ||
      n.find("/../") != std::string_view::npos ||
      (n.size() > 3 && n.substr(n.size() - 3) == "/.."))
    return true;
  if (n.rfind("./", 0) == 0) return true; /* only one ./ */
  return false;
}

inline Defect validateMembers(const std::vector<Member>& ms) {
  if (ms.empty()) return Defect::EmptyArchive;
  if (ms.size() > 2) return Defect::TooManyMembers;
  bool seenSo = false, seenHeader = false;
  std::uint64_t total = 0;
  for (const Member& m : ms) {
    if (unsafePath(m.name)) return Defect::UnsafePath;
    const std::string_view n = normalisedName(m.name);
    if (n.find('/') != std::string_view::npos)
      return Defect::NestedPath;
    if (n == baserelease::kLegacySo ||
        n == baserelease::kLegacyHeader)
      return Defect::LegacyNames;
    const bool isSo = n == baserelease::kCanonicalSo;
    const bool isHeader = n == baserelease::kCanonicalHeader;
    if (!isSo && !isHeader) return Defect::UnexpectedEntry;
    if ((isSo && seenSo) || (isHeader && seenHeader))
      return Defect::DuplicateEntry;
    seenSo = seenSo || isSo;
    seenHeader = seenHeader || isHeader;
    if (m.kind != MemberKind::Regular)
      return Defect::NonRegularMember;
    if (!m.linkTarget.empty()) return Defect::LinkTargetPresent;
    if (m.mode & 07000u) return Defect::PrivilegedMode;
    if (m.mode & 0002u) return Defect::WorldWritable;
    if (isHeader && (m.mode & 0111u))
      return Defect::ExecutableHeader;
    if (m.size == 0) return Defect::EmptyMember;
    if (m.size > (isSo ? kMaxSoBytes : kMaxHeaderBytes))
      return Defect::OversizeMember;
    total += m.size;
    if (total > kMaxTotalBytes) return Defect::OversizeTotal;
  }
  if (!seenSo || !seenHeader) return Defect::MissingCanonical;
  return Defect::None;
}

/* D-C651-4: whole-file SHA256SUMS verdict. Lines for
 * other tarballs are ignored; a line naming this
 * tarball must be exactly the c645 shape. A trailing
 * newline ends the file; blank interior lines and CR
 * line endings refuse as malformed. */
enum class ChecksumVerdict {
  Ok,
  MissingEntry,
  DuplicateEntry,
  MalformedEntry,
  DigestMismatch,
  MalformedFile,
};
inline std::string_view checksumVerdictName(ChecksumVerdict v) {
  switch (v) {
    case ChecksumVerdict::Ok: return "ok";
    case ChecksumVerdict::MissingEntry: return "missing-entry";
    case ChecksumVerdict::DuplicateEntry:
      return "duplicate-entry";
    case ChecksumVerdict::MalformedEntry:
      return "malformed-entry";
    case ChecksumVerdict::DigestMismatch:
      return "digest-mismatch";
    case ChecksumVerdict::MalformedFile: return "malformed-file";
  }
  return "unknown";
}
inline bool digestEqual(std::string_view a, std::string_view b) {
  if (a.size() != 64 || b.size() != 64) return false;
  for (size_t i = 0; i < 64; i++) {
    char x = a[i], y = b[i];
    if (x >= 'A' && x <= 'F') x = char(x - 'A' + 'a');
    if (y >= 'A' && y <= 'F') y = char(y - 'A' + 'a');
    if (x != y) return false;
  }
  return true;
}
inline ChecksumVerdict verifyChecksumFile(
    std::string_view text, std::string_view tarball,
    std::string_view computedDigestHex) {
  if (tarball.empty() || computedDigestHex.size() != 64)
    return ChecksumVerdict::MalformedFile;
  if (text.find('\r') != std::string_view::npos)
    return ChecksumVerdict::MalformedFile;
  int matches = 0;
  std::string_view foundDigest;
  size_t start = 0;
  while (start < text.size()) {
    const size_t nl = text.find('\n', start);
    const std::string_view line = text.substr(
        start, nl == std::string_view::npos
                   ? std::string_view::npos
                   : nl - start);
    if (line.empty()) return ChecksumVerdict::MalformedFile;
    const bool namesTarball =
        line.size() > tarball.size() &&
        line.substr(line.size() - tarball.size()) == tarball;
    if (namesTarball) {
      if (!baserelease::checksumLineMatches(line, tarball))
        return ChecksumVerdict::MalformedEntry;
      matches++;
      foundDigest = line.substr(0, 64);
    }
    if (nl == std::string_view::npos) break;
    start = nl + 1;
  }
  if (matches == 0) return ChecksumVerdict::MissingEntry;
  if (matches > 1) return ChecksumVerdict::DuplicateEntry;
  if (!digestEqual(foundDigest, computedDigestHex))
    return ChecksumVerdict::DigestMismatch;
  return ChecksumVerdict::Ok;
}

/* D-C651-4: staging extraction plan. Every precondition
 * is explicit; the first broken one is named. */
enum class ExtractPlan {
  ExtractToStaging,
  ChecksumUnverified,
  AttestationUnverified,
  MembersRefused,
  StagingNotFresh,
  StagingNotEmpty,
  StagingIsSymlink,
  DestinationExists,
};
inline std::string_view extractPlanName(ExtractPlan p) {
  switch (p) {
    case ExtractPlan::ExtractToStaging:
      return "extract-to-staging";
    case ExtractPlan::ChecksumUnverified:
      return "checksum-unverified";
    case ExtractPlan::AttestationUnverified:
      return "attestation-unverified";
    case ExtractPlan::MembersRefused: return "members-refused";
    case ExtractPlan::StagingNotFresh: return "staging-not-fresh";
    case ExtractPlan::StagingNotEmpty: return "staging-not-empty";
    case ExtractPlan::StagingIsSymlink:
      return "staging-is-symlink";
    case ExtractPlan::DestinationExists:
      return "destination-exists";
  }
  return "unknown";
}
struct StagingState {
  bool checksumVerified = false;
  bool attestationVerified = false;
  bool stagingFresh = false;   /* created by this run */
  bool stagingEmpty = false;
  bool stagingSymlink = false;
  bool destinationExists = false;
};
inline ExtractPlan planExtraction(const std::vector<Member>& ms,
                                  const StagingState& s) {
  if (!s.checksumVerified) return ExtractPlan::ChecksumUnverified;
  if (!s.attestationVerified)
    return ExtractPlan::AttestationUnverified;
  if (validateMembers(ms) != Defect::None)
    return ExtractPlan::MembersRefused;
  if (s.stagingSymlink) return ExtractPlan::StagingIsSymlink;
  if (!s.stagingFresh) return ExtractPlan::StagingNotFresh;
  if (!s.stagingEmpty) return ExtractPlan::StagingNotEmpty;
  if (s.destinationExists) return ExtractPlan::DestinationExists;
  return ExtractPlan::ExtractToStaging;
}

inline bool baseTarballExtractionOk651() {
  const std::vector<Member> good = {
      {"liblinkpointbase.so", MemberKind::Regular, 1048576,
       0755, ""},
      {"./liblinkpointbase_api.h", MemberKind::Regular, 4096,
       0644, ""}};
  const std::string digest(64, 'a');
  const std::string sums =
      digest + "  linkpoint-base-0.1.0-linux-x64.tar.gz\n";
  const StagingState ready{true, true, true, true, false, false};
  return validateMembers(good) == Defect::None &&
         verifyChecksumFile(
             sums, "linkpoint-base-0.1.0-linux-x64.tar.gz",
             digest) == ChecksumVerdict::Ok &&
         planExtraction(good, ready) ==
             ExtractPlan::ExtractToStaging;
}

}  // namespace linkpoint::basetarball
