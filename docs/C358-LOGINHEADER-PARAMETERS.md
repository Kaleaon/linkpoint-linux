# C358 — LoginScreen NavChrome login headers + form containers + CRT mount

Mirror cycle 358 (Dec 9, 2026). Android a60b1d1c
("feat(viewer): add new UI layout packs and movement
preferences", v2.0.0.106 "Linkpoint 2.0.4", LIVE; remote
Android main d7557524; parent
cea65f1af32c09f2a428309244150adcc2b96224).

Scope: the LoginScreen.kt NavChrome header `when`
(:275-:417) + form-container `when` (:819-:916) + CRT
overlay mount (:1085-:1087) — the last unmirrored
a60b1d1c remainder (87 + 60 + 3 = 150 lines). All line
numbers are head-blob lines; blobs SHA-1-verified
locally this cycle: LoginScreen.kt head
1c75ea8fae77a5dd0171a593657753d2eeff7c86 (56,521 B,
1,219 lines) vs parent blob
68699d1aee00c4f686b38b6fef40ae5dcfc69e51 (46,412 B,
1,014 lines). Both re-fetched FRESH via gh_fetch.py
this cycle. The file diff is +205 / -0; the other +55
lines are the saved-accounts chip row (cycle 341) and
its imports — NOT re-landed here (D-C358-4). The
Android parity spec does NOT exist — this doc pins the
source directly, as cycles 347-357 did.

## 0. The gap this closes

Cycles 337-357 landed the chrome enum, the shell
dispatch, the radar scope, the More hub and the
activeContent dispatcher — but no login header or login
form-container symbol existed anywhere. Grep over the
header before this cycle found no LpLoginHeader /
LpLoginContainer / lp_login_header / lp_login_container
/ lp_login_crt symbol: the per-pack login header
(title / CRT badge / chevron strip / pill), the
per-pack form container (corner / border / padding)
and the Pip-Boy-only CRT mount had no contract symbol.
This section lands exactly those 150 lines — headers +
containers + CRT mount — nothing else on the login
screen.

## 1. Headers (LoginScreen.kt :275-:417)

The `when (layout.navChrome)` at :275. Four new arms,
+87 lines. The else arm (:417) is `else -> Unit` — the
8 legacy chromes keep their existing header; this
section does NOT restyle legacy (D-C358-1).

| Chrome | Shape | Title | Title role | Extra |
|---|---|---|---|---|
| PIP_BOY (:330) | Column, spacedBy 6 dp, testTag `login_header_pipboy` | `[ LINKPOINT OS // SIGN IN ]` | primary | SpaceBetween Row: title + `CRT:ON`/`CRT:OFF` badge (labelSmall, secondary, from `crtEnabled` :96); 1.5 dp HorizontalDivider, primary alpha 0.72 |
| STARGATE_COMMAND (:356) | Column, spacedBy 6 dp, testTag `login_header_stargate` | `SGC DIALING CONSOLE // GRID LINK` | primary | 7-chevron Row, spacedBy 4 dp: each box weight 1f, height 6 dp at idx 3 (centre) else 4 dp, 1 dp corner; primary at idx 0/3/6, secondary alpha 0.55 elsewhere |
| LIQUID_GLASS (:388) | Surface, 999 dp pill, testTag `login_header_liquid_glass` | `Liquid Glass · Grid Access` | onPrimaryContainer | primaryContainer alpha 0.52; 1 dp border onSurface alpha 0.18; text padding 12 dp h / 4 dp v |
| M3_EXPRESSIVE (:403) | Surface, 999 dp pill, testTag `login_header_m3_expressive` | `EXPRESSIVE VIEWER` | onPrimaryContainer | primaryContainer full (alpha 1.0); NO border; text padding 12 dp h / 4 dp v |

The CRT badge reads `crtEnabled` (`val crtEnabled =
LocalCrtEffectsEnabled.current`, :96). UNSET (-1) reads
as OFF (`CRT:OFF`) in the pure helpers, per the D-C353-4
convention; the host default stays 1
(`lp_designpackshells_crt_host_default`).

## 2. Containers (LoginScreen.kt :819-:916)

The `when (layout.navChrome)` at :819 wraps
`formContent` in a per-pack Surface. Four new arms,
+60 lines. Every arm's inner Column uses the arm's
padding with `verticalArrangement = Arrangement.spacedBy(12.dp)`
and `content = formContent`.

| Chrome | Radius | Surface / content | Border | Padding |
|---|---|---|---|---|
| PIP_BOY (:843) | 3 dp | background / onBackground | 1.5 dp, primary alpha 0.78 | 20 dp |
| STARGATE_COMMAND (:858) | 4 dp | surfaceContainerLow / onSurface | 1.5 dp, primary alpha 0.60 | 20 dp |
| LIQUID_GLASS (:873) | 28 dp | surface alpha 0.86 / onSurface | 1 dp, onSurface alpha 0.22 | 22 dp |
| M3_EXPRESSIVE (:888) | 24 dp | surfaceContainerLow / onSurface | 1 dp, outlineVariant alpha 0.75 | 22 dp |

The else arm (:903) is the pre-existing legacy Surface
— its geometry is NOT pinned by this diff and is NOT
re-landed (D-C358-1).

## 3. CRT mount (LoginScreen.kt :1085-:1087)

```kotlin
if (layout.navChrome == NavChrome.PIP_BOY) {
    CrtScanlineOverlay(enabled = crtEnabled)
}
```

Pip-Boy ONLY, per the cycle-353 CRT reconciliation
(one rule, default TRUE at every layer, Pip-Boy only,
D-C353-4). `lp_login_crt_overlay_enabled` is the same
one-rule predicate as
`lp_designpackshells_crt_overlay_active` applied at
the LoginScreen mount point; the harness cross-checks
the two agree for every chrome x crt state in
{-1, 0, 1}.

## 4. Qt 6 consumption (Linux parameters)

- The login dialog (src/LoginDialog.cpp) reads the
  header + container for the active pack's navChrome
  (from the same `LpLayoutNavChrome` the shell already
  holds) and builds the header row / form frame from
  the pinned geometry — dp converts by
  device-pixel-ratio (D-C353-2). Colours are roles:
  the Qt side resolves each `LpLoginColorRole` through
  the pack's palette, never a hardcoded ARGB.
- The CRT badge is a read-only label bound to the
  `crt_effects_enabled` preference (default true);
  the CRT overlay itself mounts only when
  `lp_login_crt_overlay_enabled` returns 1.
- The legacy kind (NONE) means "build the existing
  header / container" — the Qt side keeps its current
  login layout for the 8 legacy chromes, unchanged.
- No behaviour change: headers / containers / CRT
  mount only. The login button, MFA flow, checkboxes,
  footer, error handling and start-location control
  are untouched (D-C358-7).

## 5. Traps

- The Stargate HEADER chevron strip (7 boxes, 6 dp
  centre / 4 dp others, primary mask 0b1001001 = 73)
  is NOT the R5 shell chevron strip
  (`lp_designpackshells_chevron_strip`: count 7,
  height 10 dp, gap 6 dp, tip 4 dp) — different
  geometry, different surface (D-C358-10).
- The saved-accounts chip row (:439-:489) is cycle
  341's piece, NOT this cycle's — do not re-land it
  from this diff (D-C358-4).
- The Liquid Glass container surface alpha is 0.86,
  but the Liquid Glass HEADER pill fill alpha is 0.52
  — two different alphas on two different surfaces;
  do not copy one onto the other.
- M3 Expressive has NO pill border in the header and
  NO surface alpha in the container (both read as 0 /
  1.0 in the struct, not as inherited values).
- The Pip-Boy divider is 1.5 dp at alpha 0.72; the
  Pip-Boy container border is 1.5 dp at alpha 0.78 —
  same thickness, different alpha; do not merge them.

## 6. Verification

`tools/loginheader_harness.cpp` (204 checks, 0
failures): pack-kind table for all 13 chromes +
out-of-range; all four headers field-for-field
(title / roles / badge CRT:ON/OFF incl. UNSET /
divider / chevrons / pill geometry / testTags);
legacy headers returning kind NONE with empty
fields; header error paths (NULL out, unknown
chrome); all four containers field-for-field
(radius / border / surface / content / padding /
inner spacing 12 dp); legacy containers zeroed;
container error paths; CRT mount for every chrome
x crt state {-1, 0, 1} plus the cross-check against
`lp_designpackshells_crt_overlay_active` (39/39
agree) and the host-default re-pin (1);
forward/back untouched (LpMovementInput fwd/turn
separate, struct assignment only); V-910.1
non-regression (LCARS chat-bar input 20/10/20/10 +
feed 16/8/8/8).

## 7. Pending (honest, not faked)

Qt 6 build (no Qt 6 on VM); base .so link (no C ABI
export yet — this section is pure header/container
geometry, so nothing here waits on the export except
the eventual Qt widgets consuming it); live legs
(header / container / CRT mount rendered in the real
Qt login dialog vs a live session) wait on Qt 6 +
the future shell UI. D-C353-12 (R2 predicate UNSET
divergence) is still queued for the R2 contract,
untouched by this piece.
