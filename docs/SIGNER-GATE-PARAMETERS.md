# Signer-match gate parameters (mirror cycle 183, Dec 5, 2026)

The downloaded update must carry the installed app's signing key
before the installer ever sees it — TeleFlip parity — landed on
Linkpoint-Android remote main
[76a562ab](https://github.com/Kaleaon/Linkpoint-Android/commit/76a562ab0df46ced4bb3e2e26dba1c6e054aac75)
"feat(update): signer-match gate before install (TeleFlip parity)"
(2026-12-05T17:00:01Z; parent `24c0ee3d`, +204/-1, 3 files;
ancestor of remote head `591704cf`).

Trunk surface (commit object + full patches pinned via the GitHub
API, PAT route; saved in goal hidden_files
`scratch-c183-linux/commit-76a562ab.json`):

| File | Change |
| ---- | ------ |
| `update/UpdateSigner.kt` | new, +98 |
| `update/UpdateController.kt` | +15/-1 — the gate call |
| `update/UpdateSignerTest.kt` | new, +91, 7 tests |

## 1. The trunk model

- **Digest** (`UpdateSigner.sha256Hex`): lower-case hex SHA-256 of
  the raw signature bytes.
- **Comparison** (`UpdateSigner.signaturesMatch(installed, apk)`):
  true only when both sides carry at least one signature AND the
  SETS of SHA-256 digests of the raw signature bytes are equal.
  Order does not matter; an empty side never matches (not even
  both-empty); a subset or superset never matches; duplicate
  certificates collapse to the set.
- **Gate** (`UpdateSigner.apkMatchesInstalledSigner(ctx, apkFile)`):
  reads the installed app's signatures
  (`GET_SIGNING_CERTIFICATES`, API 28+, `SigningInfo.apkContentsSigners`;
  `GET_SIGNATURES` fallback for API 26/27 — minSdk is 26) and the
  downloaded APK's, and compares them with `signaturesMatch`.
  Fail-closed, never throws: any failure — unknown package,
  unreadable APK, missing signing info — returns false.
- **Controller** (`UpdateController`, right after download, before
  install): match → `installOrAskPermission`; mismatch →
  `file.delete()` + `UpdateUiState.Failed` with the plain-language
  message "The downloaded update isn't signed with Linkpoint's
  key, so it wasn't installed." — never an opaque installer
  refusal.
- **Tests** (`UpdateSignerTest`, 7): sha256 known vectors (empty
  `e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855`,
  `"abc"`
  `ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad`);
  identical matches; different does not; order-insensitive
  multi-signer; subset/superset does not; empty side never
  matches; duplicates collapse.

## 2. The C contract

`include/linkpoint_base.h` § SIGNER-MATCH GATE (freeze delta
PROPOSED-ONLY: +5 counted names):

| C name | Trunk source |
| ------ | ------------ |
| `lp_update_sha256_hex` | `UpdateSigner.sha256Hex` |
| `lp_update_signatures_match` | `UpdateSigner.signaturesMatch` |
| `lp_update_apk_matches_installed_signer` | `UpdateSigner.apkMatchesInstalledSigner` |
| `lp_update_signer_gate_failure_message` | the Failed message, verbatim |
| `lp_update_signer_gate_decision` | the controller's gate branch, as pure logic |

`LpSignatureBytes` carries one raw signature (`bytes` + `len`);
`LP_UPDATE_SIGNER_GATE_FAILURE_MSG` pins the exact
plain-language string. The digest functions fail honestly as
`LP_NOT_LINKED` — the stub has no SHA-256 (same standing as
the cycle-73 diagnostics fingerprint and the U76
download-verify SHA-256 half). The gate rule itself (message
+ proceed/delete decision) is pure and computed for real by
the stub. Vectors: `tools/signer_gate_harness.cpp` (41
checks: §A every contract call fails honestly vs the stub
for each of the 7 vectors' inputs + argument validation;
§B the 7 vectors' EXPECTED outcomes verified for real
against a harness-local SHA-256 oracle; §C the gate rule
computed for real). This doc is the Linux consumption spec.

## 3. Linux platform-equivalent — the signing-identity reader is future updater work

There is NO Android API split on Linux: no
`GET_SIGNING_CERTIFICATES` / `GET_SIGNATURES`, no
`PackageManager`, no `SigningInfo`. How the base reads the
installed app's signing identity and the downloaded
package's signatures on Linux is the future updater's work —
it is NOT decided here and NO verifier is invented here:

- **Do NOT invent a `.deb` / `.rpm` / AppImage verifier.**
  No Linux packaging format is decided (see the U76 doc §4:
  AppImage / .deb / .tar.gz are candidates, not a decision),
  and no Linux release exists yet. A verifier written
  against an undecided format would be fake parity.
- The future mechanism — package-signature / GPG verification
  of the downloaded package against the installed app's
  signing identity — is the updater's job, once the release
  pipeline format is decided. Until then
  `lp_update_apk_matches_installed_signer` is a contract the
  base-side export must satisfy, and the stub fails honestly.
- The gate RULE is pinned now and is platform-independent:
  verify before install; on mismatch delete the download and
  report Failed with the plain-language message
  (`lp_update_signer_gate_decision` + 
  `lp_update_signer_gate_failure_message`).

## 4. Linux consumption (Qt 6 shell, when it lands)

- The gate runs in the update controller right after the
  download verifies (size + SHA-256, U76) and before any
  install hand-off (`lp_update_install_handoff`, whose
  mechanism is still undecided — U76 doc §5). The order is
  fixed: check → download → verify → **signer gate** →
  hand-off.
- On a mismatch the shell deletes the download from
  `~/.cache/linkpoint/updates/` and shows Failed with the
  pinned message — keyboard-first dismiss (Tab/Enter/Esc),
  in the resizable desktop window, per Linux parameters.
- The signing-identity read never touches the network and
  never stores a password; the per-install device id stays
  hashed by the base, as ever.

## 5. What is NOT mirrored

- The Android API split (`GET_SIGNING_CERTIFICATES` vs
  `GET_SIGNATURES`) — Android-only, no Linux equivalent.
- `PackageManager` reads (`getPackageInfo` /
  `getPackageArchiveInfo`) — Android-only; the Linux
  reader is §3 future work.
- Any package-format verifier (see §3).
- The login screen, start-location control, animesh
  contract, and E-1 contract — untouched this cycle.

## 6. Base follow-up

The pure digest-set comparison could live in linkpoint-base
commonMain eventually — that is a coordinator decision, not
this cycle's. The self-update surface lives in the Android
trunk's `app/.../update/` package (app-side, not
`linkpoint-base` commonMain) — same standing as the U76
surface (see U76 doc §9). Base-seed untouched this cycle
(U-67 in flight there; Session 2 flag blocks base-seed
ops).

## 7. Live legs (wait on the `.so` + Qt 6 + a real release)

- **L-SG-1 (digest)**: the real `.so`'s
  `lp_update_sha256_hex` returns the two known vectors;
  `lp_update_signatures_match` returns the 7 vectors'
  expected outcomes (the harness §B checks, re-run live).
- **L-SG-2 (gate)**: a download signed with a different
  key is deleted + Failed with the pinned message; a
  download signed with Linkpoint's key proceeds.
  **Joe-gated: downloading + installing a real release is
  not attempted without his go-ahead.**
- **L-SG-3 (reader)**: the Linux signing-identity reader
  (§3) exists and the gate reads the installed app's
  identity from it — waits on the format decision + the
  updater.
- All three wait on the `.so` link (+ Qt 6 for the widget
  legs, + the first Linux release for L-SG-2).
