# C723 — RLVa HUD visibility/touch gates (Linux parameters)

Mirror cycle 723. Android `e1ec2cc6..9992110a` is a
67-commit Stitch burst; the genuine contract mirrored is
`5232f7ab` / PR #1662 "Enforce RLVa HUD visibility
(@showhud) and touch (@touchhud/@touchall) gates", with
`52c742e7` (durable revision preserved) and `7e6dbafe`
(slots restore after release). Apple `aba67c7e..b0212fb2`
is the c722 cartographic-palette sync, already mirrored.
Queued from the burst: palette/semantic tokens, AT_LINK
unification, incremental DM merge, texture-anim stepper,
Telecom hold/resume, LSL editor/SLua upload, Poser .anim.

## What changed upstream

`RlvaEngine.canShowHud()` is false iff RLVa is enabled
and any object holds bare `showhud`. `canTouchHud(uuid)`
is false while hidden, or while `touchhud`/`touchall`
is restricted without a `touchhud:<uuid>=add` exception;
a null id is never excepted. Effective visible HUD ids
are empty while hidden, but durable `MultiHudState`
(visible set + revision) is not mutated, so HUD slots
restore when the restriction lifts. Restriction sync
cancels layout-edit mode and any active HUD grab when
hidden, and cancels the grab when its HUD becomes
untouchable. The worn-HUD panel disables/refuses
show-all, hide-all, per-HUD toggles and adjust while
hidden; media open additionally needs touch permission;
the shown badge reads `canShow && durable`; the hidden
notice outranks the touch-locked notice.

## Linux translation (Qt 6 desktop parameters)

- Touch surfaces are mouse click/drag grab and keyboard
  activation of the focused HUD prim — both route
  through `mutationAllowed(Activate/OpenMedia)`.
- The worn-HUD dock (QWidget mount, U-66) reads
  `dockEnablement` for button/switch enablement and the
  notice key; the notice is an AT-SPI polite status,
  exposed shell-wide via `rlva_hud_gate_status`, not
  only inside the dock.
- `touchRestricted()` (generic) is separate from
  `canTouchHud(id)` (per-HUD, exception-aware) so the
  dock notice never conflates the two.
- Refusals are counted by gate (hidden vs touch) in the
  consumer; nothing refuses silently. Durable visible
  set and revision are never touched by gating.
- Base `.so` RLVa feed and Qt/moc mount remain U-66
  contract-only; arm64 full suite CI pending.
