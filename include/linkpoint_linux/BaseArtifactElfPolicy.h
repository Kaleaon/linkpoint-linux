/* BaseArtifactElfPolicy.h — mirror cycle 646 (Linux).
 *
 * Queued c645 catch-up: real base tarball consumption /
 * arm64 artifact policy. Cycle 645 aligned the shell to
 * the canonical liblinkpointbase.so +
 * liblinkpointbase_api.h pair and made CMake refuse a
 * LINKPOINT_BASE_DIR missing either file. Audit of that
 * guard: it checks EXISTENCE only. An arm64 .so extracted
 * on an x86_64 host (or the reverse), a truncated or
 * non-ELF file, a 32-bit / big-endian / ET_EXEC object,
 * a symlink or directory wearing the canonical name, an
 * empty header, and extra or legacy files sitting beside
 * the pair all pass configure and fail only at link or
 * load time — exactly the failure class D-C645-2/3 said
 * must be named before link. This cycle closes that gap
 * at configure time, from the ELF header bytes themselves.
 *
 * Contract:
 *  D-C646-1  ELF identity from the header bytes: magic
 *            7f 'E' 'L' 'F', EI_CLASS=2 (ELF64),
 *            EI_DATA=1 (little-endian — both linuxX64
 *            and linuxArm64 base targets are LE),
 *            EI_VERSION=1, e_type=3 (ET_DYN shared
 *            object), e_ehsize=64, at least 64 header
 *            bytes present. Anything else is a named
 *            defect, never a loader error.
 *  D-C646-2  Arch from e_machine, matched to the host:
 *            EM_X86_64=62 is the linuxX64 artifact,
 *            EM_AARCH64=183 is linuxArm64; any other
 *            machine is unknown and refused. Artifact
 *            arch != host arch is a named mismatch at
 *            configure time in BOTH directions — the
 *            arm64 tarball on an x64 host and the x64
 *            tarball on an arm64 host refuse equally.
 *  D-C646-3  Directory shape is exactly the canonical
 *            pair as real files: each entry a regular
 *            non-empty file, never a symlink, directory
 *            or other type; no extra entries, no legacy
 *            names beside the pair. CMake enforces this
 *            with IS_SYMLINK / IS_DIRECTORY / SIZE /
 *            GLOB checks naming the offending entry.
 *  D-C646-4  CMake reads the first 64 bytes as hex
 *            (file(READ ... HEX LIMIT 64)) and refuses
 *            by name before the Qt/app target is even
 *            considered, so the gate fires with or
 *            without Qt. Unknown host processor refuses
 *            rather than guessing an expected machine.
 *            Qt 6 / moc compile and a real downloaded
 *            base .so link (U-66) remain pending: no
 *            base release was fetched or linked here,
 *            and none is claimed. #776 untouched.
 */
#pragma once

#include <cstdint>
#include <string_view>

namespace linkpoint::baseelf {

inline constexpr int kCycle = 646;
inline constexpr int kDecisions = 4;
inline constexpr int kElfHeaderBytes = 64;
inline constexpr int kMachineX64 = 62;    /* EM_X86_64 */
inline constexpr int kMachineArm64 = 183; /* EM_AARCH64 */
inline constexpr int kTypeDyn = 3;        /* ET_DYN */

enum class Arch { Unknown, X64, Arm64 };
enum class Defect {
  None,
  TooShort,
  BadMagic,
  Not64Bit,
  NotLittleEndian,
  BadVersion,
  NotSharedObject,
  BadHeaderSize,
  UnknownMachine,
  ArchMismatch,
  UnknownHost,
  NotRegularFile,
  EmptyFile,
  ExtraEntries,
  LegacyNames,
};

inline Arch archForMachine(int machine) {
  if (machine == kMachineX64) return Arch::X64;
  if (machine == kMachineArm64) return Arch::Arm64;
  return Arch::Unknown;
}
inline int machineForArch(Arch a) {
  switch (a) {
    case Arch::X64: return kMachineX64;
    case Arch::Arm64: return kMachineArm64;
    default: return 0;
  }
}
inline Arch parseHostArch(std::string_view s) {
  if (s == "x86_64" || s == "AMD64") return Arch::X64;
  if (s == "aarch64" || s == "arm64") return Arch::Arm64;
  return Arch::Unknown;
}
inline std::string_view archName(Arch a) {
  switch (a) {
    case Arch::X64: return "x64";
    case Arch::Arm64: return "arm64";
    default: return "unknown";
  }
}

struct ElfHeader {
  int size = 0;        /* bytes available */
  int magic0 = 0, magic1 = 0, magic2 = 0, magic3 = 0;
  int eiClass = 0, eiData = 0, eiVersion = 0;
  int type = 0;        /* e_type, LE u16 at 16 */
  int machine = 0;     /* e_machine, LE u16 at 18 */
  int ehsize = 0;      /* e_ehsize, LE u16 at 52 */
};

/* Parse the fixed-offset fields from raw header bytes.
 * Bytes past the end read as -1 so a short buffer can
 * never alias a valid field. */
inline ElfHeader parseHeader(const unsigned char* b, int n) {
  ElfHeader h;
  h.size = n;
  auto at = [&](int i) { return (b && i < n) ? (int)b[i] : -1; };
  auto u16le = [&](int i) {
    const int lo = at(i), hi = at(i + 1);
    return (lo < 0 || hi < 0) ? -1 : lo | (hi << 8);
  };
  h.magic0 = at(0); h.magic1 = at(1);
  h.magic2 = at(2); h.magic3 = at(3);
  h.eiClass = at(4); h.eiData = at(5); h.eiVersion = at(6);
  h.type = u16le(16);
  h.machine = u16le(18);
  h.ehsize = u16le(52);
  return h;
}

/* D-C646-1/2, checked in header order so the first
 * defect named is the earliest broken guarantee. */
inline Defect validateElf(const ElfHeader& h, Arch host) {
  if (h.size < kElfHeaderBytes) return Defect::TooShort;
  if (h.magic0 != 0x7f || h.magic1 != 'E' ||
      h.magic2 != 'L' || h.magic3 != 'F')
    return Defect::BadMagic;
  if (h.eiClass != 2) return Defect::Not64Bit;
  if (h.eiData != 1) return Defect::NotLittleEndian;
  if (h.eiVersion != 1) return Defect::BadVersion;
  if (h.type != kTypeDyn) return Defect::NotSharedObject;
  if (h.ehsize != kElfHeaderBytes) return Defect::BadHeaderSize;
  const Arch artifact = archForMachine(h.machine);
  if (artifact == Arch::Unknown) return Defect::UnknownMachine;
  if (host == Arch::Unknown) return Defect::UnknownHost;
  if (artifact != host) return Defect::ArchMismatch;
  return Defect::None;
}

/* D-C646-3: one directory entry's shape. */
struct Entry {
  bool regularFile = false;
  bool symlink = false;
  bool directory = false;
  long long size = 0;
};
inline Defect validateEntry(const Entry& e) {
  if (e.symlink || e.directory || !e.regularFile)
    return Defect::NotRegularFile;
  if (e.size <= 0) return Defect::EmptyFile;
  return Defect::None;
}
struct DirShape {
  Entry so;
  Entry header;
  int entries = 0;
  bool legacyPresent = false;
};
inline Defect validateDir(const DirShape& d) {
  if (d.legacyPresent) return Defect::LegacyNames;
  const Defect so = validateEntry(d.so);
  if (so != Defect::None) return so;
  const Defect hd = validateEntry(d.header);
  if (hd != Defect::None) return hd;
  if (d.entries != 2) return Defect::ExtraEntries;
  return Defect::None;
}

/* Full consume gate: dir shape first (cheap, names the
 * entry), then ELF identity/arch. */
inline Defect validateConsume(const DirShape& d,
                              const ElfHeader& h, Arch host) {
  const Defect dir = validateDir(d);
  if (dir != Defect::None) return dir;
  return validateElf(h, host);
}

inline std::string_view defectName(Defect d) {
  switch (d) {
    case Defect::None: return "none";
    case Defect::TooShort: return "too-short";
    case Defect::BadMagic: return "bad-magic";
    case Defect::Not64Bit: return "not-64-bit";
    case Defect::NotLittleEndian: return "not-little-endian";
    case Defect::BadVersion: return "bad-version";
    case Defect::NotSharedObject: return "not-shared-object";
    case Defect::BadHeaderSize: return "bad-header-size";
    case Defect::UnknownMachine: return "unknown-machine";
    case Defect::ArchMismatch: return "arch-mismatch";
    case Defect::UnknownHost: return "unknown-host";
    case Defect::NotRegularFile: return "not-regular-file";
    case Defect::EmptyFile: return "empty-file";
    case Defect::ExtraEntries: return "extra-entries";
    case Defect::LegacyNames: return "legacy-names";
  }
  return "unknown";
}

inline bool baseArtifactElfOk646() {
  unsigned char b[64] = {};
  b[0] = 0x7f; b[1] = 'E'; b[2] = 'L'; b[3] = 'F';
  b[4] = 2; b[5] = 1; b[6] = 1;
  b[16] = 3;                 /* ET_DYN */
  b[18] = 62;                /* EM_X86_64 */
  b[52] = 64;                /* e_ehsize */
  const ElfHeader x64 = parseHeader(b, 64);
  b[18] = 183;               /* EM_AARCH64 */
  const ElfHeader arm = parseHeader(b, 64);
  const DirShape good{{true, false, false, 4096},
                      {true, false, false, 512}, 2, false};
  return validateConsume(good, x64, Arch::X64) == Defect::None &&
         validateConsume(good, arm, Arch::Arm64) == Defect::None &&
         validateConsume(good, arm, Arch::X64) ==
             Defect::ArchMismatch &&
         validateConsume(good, x64, Arch::Arm64) ==
             Defect::ArchMismatch;
}

}  // namespace linkpoint::baseelf
