# C646 — Base artifact ELF/arch consumption gate (Linux parameters)

Queued c645 catch-up: real base tarball consumption / arm64 artifact
policy. Cycle 645 aligned the shell to the canonical
`liblinkpointbase.so` + `liblinkpointbase_api.h` pair from
linkpoint-base PR #38 and made CMake refuse a `LINKPOINT_BASE_DIR`
missing either file.

## Linux audit (the gap)

The c645 guard checked existence only. All of these passed configure
and failed only at link or load time:

- the arm64 tarball extracted on an x86_64 host (or the reverse);
- a truncated, non-ELF, 32-bit, big-endian, or `ET_EXEC` `.so`;
- a symlink, directory, or empty file wearing a canonical name;
- extra files, or legacy `liblinkpoint_base.so` / `linkpoint_base.h`,
  sitting beside the pair.

That is the failure class D-C645-2/3 said must be named before link.

## Contract D-C646-1..4

See `include/linkpoint_linux/BaseArtifactElfPolicy.h`.

1. ELF identity from the header bytes: magic, `EI_CLASS=2` (ELF64),
   `EI_DATA=1` (little-endian; both linuxX64 and linuxArm64 base
   targets are LE), `EI_VERSION=1`, `e_type=3` (`ET_DYN`),
   `e_ehsize=64`, at least 64 header bytes.
2. Arch from `e_machine`, matched to the host: `EM_X86_64=62` is the
   linuxX64 artifact, `EM_AARCH64=183` is linuxArm64; any other
   machine is unknown and refused. Mismatch refuses at configure
   time in both directions — arm64-on-x64 and x64-on-arm64 alike.
3. Directory shape is exactly the canonical pair as regular
   non-empty files: no symlinks, directories, extra entries, or
   legacy names beside the pair.
4. CMake reads the first 64 bytes as hex
   (`file(READ ... HEX LIMIT 64)`) and refuses by name before the
   Qt/app target is considered, so the gate fires with or without
   Qt. An unknown host processor refuses rather than guessing an
   expected `e_machine`.

## Honest scope

Qt 6 / moc compile and a real downloaded base `.so` link (U-66)
remain pending; arm64 full suite still unproven until CI runs it.
No base release was fetched or linked this cycle — the gate was
exercised against synthetic ELF headers and the labelled stub.
#776 untouched.
