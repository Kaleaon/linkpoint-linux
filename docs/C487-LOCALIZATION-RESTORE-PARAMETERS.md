# C487 — Localization restore delta, PR #223 owed check (Linux)

Mirror cycle 487, Dec 12, 2026. Two tasks: (1) verify-already
PR #192 shape editor landed cycle 486 (feature `9866badc`,
record `0e5db449`); (2) owed PR #223 delta check — cycle 486
judged #223 already-mirrored (c457/c458) and fell through to
#192, while other legs found a real #223 gap.

## (1) #192 verify-already — intact, no duplicate work

Remote `linkpoint-linux` main re-read via PAT `gh.py`:
`0e5db44997832cb1b580c3786b85a5c2977ba485`, tree
`2ebe1c378d2f6567704f3d7a71fb2a1567356165`, parent
`9866badc…`. Recursive remote tree (489 entries, not
truncated) compared blob-for-blob against local HEAD:
480/480 blobs identical, including
`include/linkpoint_linux/ShapeEditor.h`
(blob `fa37133d…`). Android PR #192 file list re-read
(14f +2301/-13, merge `48c52345…`); Linux contract
semantics (9 categories, ≥80/83 sliders, IDX_EGG_HEAD
102/id 646, RLVa gate, Low333/334/266 routes) unchanged.
No new #192 commit — nothing to fix.

## (2) #223 delta — real gap, landed here

Android PR #223 merge `47ac9a4c…`, head `0b3f86ed`,
6f +286/-57, read exact via PAT `gh.py`
(`pulls/223/files`, `strings_social.xml` +
`strings_commerce.xml` at head, `GH_LIMIT=1000000`).
Linux before this cycle: c457 coverage guardrail
(≥0.95) present and credited, but zero hits for any
`commerce_object_buy_*` / `shell_update_*` /
`social_info_teleport` key, no contents plural, no
zero-literal surface list, no ≤488 wrapper ratchet.
Cycle 486's already-mirrored call was wrong for this
delta; recorded honestly, fixed now.

## Contract (D-C487-1..6, `LocalizationRestore.h`)

1. **Commerce keys.** 17 new `commerce_object_buy_*`
   strings + plural `commerce_object_buy_contents_count`
   (one/other), exact English. Contents header
   plural/unavailable/loading (loaded wins over error);
   empty-contents copy splits saleType 3; delivery
   1 original / 3 contents-folder / else Received
   Items, folder fallback props→display→"Purchased
   Contents"; feedback purchased/insufficient-short/
   disconnected/failed, InvalidSale reason passthrough
   recorded; confirm processing/confirm, commerce-domain
   cancel, close-preview a11y key.
2. **Shell update keys.** 20 `shell_update_*` strings,
   exact English. Available / Downloading
   (non-dismissible, determinate vs indeterminate) /
   NeedsInstallPermission / Failed + settings row.
   Linux: QDialog/QProgressBar/AT-SPI; Android
   install-permission body catalogued verbatim for
   parity, Linux surface maps that state to the distro
   package/AppImage prompt — no Android Settings copy
   shown on Linux.
3. **Teleport key domain.** Landmark-teleport confirm
   `commerce_grid_search_teleport` → `social_info_teleport`
   (both "Teleport"; domain ownership only).
4. **Guardrail widening.** Scan root ui/ → whole viewer
   tree, ≥55 files, coverage ≥0.95 (c457 algorithm);
   four zero-literal surfaces (InfoScreens,
   GridSplashPanel, ObjectBuySheet, UpdateGate) must
   use localized calls with zero non-exempt hardcoded
   Text literals. Qt `tr()` is the localized form.
5. **Wrapper ratchet.** Hardcoded non-exempt literals
   in ThemedSwitchRow/RadioRow (title/summary),
   ThemedSectionTitle (title), ThemedHudChip (label),
   showSnackbar (message/actionLabel), plus
   `contentDescription=`, counted tree-wide, ≤488.
   Scanner ports `extractCallArgs`/`splitTopLevelArgs`
   exactly. Ceiling + method adopted; Android's
   breakdown numbers are not Linux facts.
6. **Linux parameters.** QTranslator contexts
   commerce/shell, Qt %1/%2 + `.arg()`, numerus %n,
   English-source fallback, pseudo-locale debug-only,
   no invented translations. Contract-only: no buy/
   update Qt surface in `src/`, no Qt6 on VM — wiring
   pending, labelled. Base untouched (U-67).
