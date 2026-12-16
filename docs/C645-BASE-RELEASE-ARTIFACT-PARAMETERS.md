# C645 — Base release artifact alignment (Linux parameters)

Origin: linkpoint-base `f9daa792..4d4101fc` (22 commits, 32 files,
exact via PAT compare), head `4d4101fcc4c053042cf00abc748a82eb6f7b5819`
merge PR #38 "Add tag-triggered GitHub Releases with multi-OS native
artifacts", plus session-recovery coordination, CapabilityAssetCache
single-flight, shared BaseHttp, and unused-import removal. This cycle
mirrors the Linux-consumable contract: the native release artifacts.
The session/cache/http work is base-internal commonMain behaviour the
shell consumes through the `.so`; it is not reimplemented in the shell.

## What the base now ships

- `linuxX64` / `linuxArm64` declare `sharedLib` binaries,
  `baseName = "linkpointbase"`; libcurl include/lib dirs are explicit
  gradle properties applied to every Linux binary including tests.
- A `v*.*.*` tag publishes
  `linkpoint-base-<version>-linux-x64.tar.gz` and
  `linkpoint-base-<version>-linux-arm64.tar.gz`, each containing
  exactly `liblinkpointbase.so` + `liblinkpointbase_api.h`, plus
  `SHA256SUMS.txt` and build-provenance attestation.

## Linux audit (the gap)

CMake expected `liblinkpoint_base.so` + `linkpoint_base.h` in
`LINKPOINT_BASE_DIR` — invented pre-release names the base never
produced. A downloaded release could not be consumed; wrong-arch or
legacy directories would fail only at link/load time.

## Contract D-C645-1..4

See `include/linkpoint_linux/BaseReleaseArtifactPolicy.h`.

1. Canonical identity, exact spellings; legacy names are named
   defects. Tag suffix segments must be non-empty (the base regex
   admits `v1.2.3-` / `v1.2.3..`; not copied).
2. Arch explicit and matched (x86_64=linuxX64=x64,
   arm64=linuxArm64=arm64; host spellings mapped, unknown refused).
3. Consumption verified fail-closed: exact-tarball SHA256SUMS entry,
   attestation, exactly the canonical pair. CMake refuses a set but
   incomplete/legacy `LINKPOINT_BASE_DIR` at configure time, naming
   the missing canonical file.
4. Install layout: `.so` to `lib/linkpoint/`, `$ORIGIN/../lib/linkpoint`
   RPATH, no `LD_LIBRARY_PATH`, no strip (c634 untouched).

## Honest scope

Qt 6 / moc compile and a real downloaded base `.so` link (U-66)
remain pending. No base release was fetched or linked this cycle;
the harness suite runs against the labelled stub. #776 untouched.
