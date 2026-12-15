# C612 — Teleport failure policy (Android PR #851)

Mirror cycle 612, Dec 15, 2026. Origin: Linkpoint-Android PR #851,
merge `ae14ae9f3225131ef8715be784af0881b995774b`, head
`09a79d41f9c5272a29e23fc41e9120feba540470`, base
`40f1cb951db4f053fb96374b327014c7af021cc3`, 16 files +327/-2
(exact via PAT `gh.py GET pulls/851+files`, GH_LIMIT=1000000).
Issue #850: landmark teleport Neverdol → Kenophobe completes, a
second landmark teleport receives `TeleportFailed` with the
canonical simulator token `invalid_tport`; previously the raw
token was shown and a NON_FATAL_ERROR auto-report was filed.

## Linux translation (C++ Qt6 desktop, keyboard-first, XDG)

- `include/linkpoint_linux/TeleportFailurePolicy.h` (Qt-free):
  D-C612-1 `classifyFailure` exact table (13 canonical codes;
  new: `invalid_tport`, `no_response`, `couldnt_start_teleport`,
  `too_many_requests`, `no_home`, all expected user errors with
  friendly messages, raw token never displayed); D-C612-2
  localization keys for all 13 codes plus the 5 new keys in all
  11 Android catalogs verbatim (en/ar/de/es/fr/it/ja/ko/pt_BR/
  ru/zh_CN), resolved exact → language prefix → English;
  D-C612-3 auto-report suppression (expected / transient /
  reconnecting-circuit); D-C612-4 completed-teleport dismiss
  attempt guard; D-C612-5 AgentUpdate snapshot-before-
  CompleteAgentMovement ordering plan (encode initial + child
  flags-0 before UseCircuitCode/Complete, send, recordSent,
  syncAlwaysRun, no post-Complete re-snapshot); D-C612-6
  post-crossing failure keeps connection + region.
- Qt entry (real, not contract-only): `SessionController::
  reportTeleportFailure(raw, localeTag, reconnecting,
  transientRecovery)` classifies/localizes and emits
  `teleportFailureNotice(message, reasonCode, expected,
  autoReport)`; `main.cpp` shows it in the status bar as plain
  text — no modal, keyboard focus never stolen.
- ABI: `lp_c612_teleportfailure_*` in `linkpoint_base.h` +
  labelled stub. Harness: `teleport_failure_policy_harness`.

## Honest pending (U-66)

Qt6 compile/AT-SPI proof and the base linux `.so` link remain
pending — no Qt6/base export on this VM. Nothing feeds
`reportTeleportFailure` from the wire yet, and no Linux bug
reporter exists: `autoReport` rides the signal, nothing is
filed. Linux `.ts` catalogs stay en/fr/ja, generated from the
base inventory (never hand-edited); the header table carries
the other locales until base inventory gains these keys.
Older 8 codes carry English source only here.

## Defects pinned, not drifted

Normalization folds only `-`/space (apostrophe/tab tokens fall
through); expected-prose substring matching can suppress
reporting inside internal-error sentences; unknown prose is
verbatim (contained by plain-text status rendering);
auto-report ignores disconnected state; legacy attempt 0==0
dismiss clears; child AgentUpdate reuses parent snapshot.
