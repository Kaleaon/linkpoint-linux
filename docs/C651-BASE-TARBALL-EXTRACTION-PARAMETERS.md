# C651 — Base tarball pre-extraction gate (Linux)

Mirror cycle 651. Origin Apple `4590c85a..bce6d88b` is
one SwiftFormat indent fix (compound guard split,
semantics unchanged) — trivial, nothing to mirror.
Queued fallback: Qt/.so U-66 advance. c645 gates the
base release identity and checksum/attestation
verdicts; c646 gates the extracted directory (ELF
identity, arch, exact canonical pair). Nothing gated
the archive before extraction, so a hostile or
corrupted tarball would be written to disk before
either gate saw it. `BaseTarballExtractionPolicy.h`
is that missing pre-extraction gate, in Linux
parameters (tar member metadata in, named defect
out; no download, no extraction in this cycle).

## Decisions

- **D-C651-1 Exact root pair**: member list is exactly
  `liblinkpointbase.so` + `liblinkpointbase_api.h` at
  archive root, one optional leading `./` normalised.
  Absolute, `..`, backslash, `//`, trailing-slash and
  nested paths, legacy names, duplicates, unexpected
  entries and a missing canonical member each refuse
  by name.
- **D-C651-2 Regular files only**: directory, symlink,
  hardlink, device, fifo and unknown kinds refuse, as
  does a link target on a regular member. Setuid /
  setgid / sticky and world-writable modes refuse; an
  executable bit on the header refuses (the `.so` may
  carry one). Extraction never preserves owner or
  privileged bits.
- **D-C651-3 Bounded sizes**: empty members refuse;
  `.so` ≤ 512 MiB, header ≤ 32 MiB, total ≤ 544 MiB —
  a decompression bomb is a named defect before a
  byte is written, not a filled disk.
- **D-C651-4 Whole-file checksum + staging plan**:
  `SHA256SUMS.txt` must carry exactly one well-formed
  line (c645 shape) naming the exact tarball, digest
  equal case-insensitively to the computed digest;
  duplicate, malformed, missing and mismatch are
  distinct verdicts; CR endings and blank interior
  lines refuse. Extraction only after checksum +
  attestation verify, into a fresh empty non-symlink
  staging directory, never overwriting an existing
  destination; the c646 ELF/dir gate then runs on
  staging before rename into place.

## Pending (labelled, not faked)

No base release has been downloaded or extracted;
Qt6/moc compile and the real base `.so` link remain
U-66 pending. arm64 full suite CI pending; #776
untouched.
