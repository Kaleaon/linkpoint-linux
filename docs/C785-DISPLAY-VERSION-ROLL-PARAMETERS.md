# C785 — Display version roll (Linux parameters)

Mirror cycle 785. Origin: Android `2e47cf01` "ci: display
version rolls 2.0.999 -> 2.1.0" (newest genuine in Android
`fc7667de..709373c2` 6c/22f; MCP clipboard l10n `bb13eebb`
queued, soak/benchmark/style/fr-apostrophe trivial; Apple
`668eb445..a45d5341` Swift-layer/teleport-poll fixes, no
Linux contract). Android exact: `n = run - 102`, stamped
`2.(n/1000).(n%1000)` at both publish.yml sites, so run
1101 stamps 2.0.999 and run 1102 rolls to 2.1.0, never
2.0.1000; versionCode stays `1000 + run`, release tag stays
`v2.0.0.<run>` (updater parses run from tag), artifact
`Linkpoint-<display>.apk`; three-part display carries no
run, `installedRun` falls back to versionCode (boundary
vectors 1101/2101, 1102/2102). Linux gap grep-verified:
`lp_update_installed_run` (U76) exists, no display-roll
derivation or parse. Translated to Linux parameters: Qt6
desktop, mouse + keyboard, Filament on Vulkan over the base
linuxX64/linuxArm64 C ABI (`lp_c785_verroll_*`); shell
version still stamped from CMake `PROJECT_VERSION` (c452,
Version.h) — this policy derives/audits the publish display
form, never a second version literal. Qt6/moc About/update
mount + base .so release feed U-66 pending; arm64 full
suite CI pending; #776 untouched. Queued: MCP clipboard
l10n `bb13eebb`, Apple MCP modal `95451d90`,
AccessibleTextField `35e24c51`, Notecard CRLF `db9c8a25`,
stale-swimming `11fbea72`, PiP l10n `6313d525`,
shape-persisted `325a6ca6`, `ba431848` audit.

## Decisions

- **D-C785-1 formula.** Valid iff run >= 102 (n >= 0) and
  `1000 + run` fits int32; display `2.(n/1000).(n%1000)`,
  patch always 0..999, never 2.0.1000.
- **D-C785-2 invariants.** Tag `v2.0.0.<run>` and code
  `1000 + run` never roll; artifact stem
  `Linkpoint-<display>` (extension shell-owned); parse
  accepts only the exact stamped shape (major 2, patch
  <= 999, no leading zeros/signs/extra parts) and recovers
  n/run; installed-run recovery is Android-exact via code
  fallback, while `validateInstalled` audits display/code
  agreement instead of silently trusting a mismatch.
- **D-C785-3 ordering.** Compare by run/n, never
  lexicographically (2.0.999 < 2.1.0); update newer iff
  releaseRun > installedRun (asset/skipped-tag stay U76
  `lp_update_is_available`, not duplicated).
- **D-C785-4 consumer.** Qt objectName + KEY only, reason
  ok/invalid-run/invalid-display/code-mismatch; polite
  AT-SPI, no focus steal, no English literals; counters
  per reason; teardown clears counters and refuses until
  re-created.

Defects not copied: 2.0.1000; tag rolling with display;
code resetting at roll; string-order compare; leading-zero
or 4-part display parsed as rolled form; negative-n stamp;
int32 code overflow; mismatch silently trusted; English
literals.
