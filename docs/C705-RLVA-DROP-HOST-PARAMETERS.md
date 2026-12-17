# C705 — RLVa state into drop hosts (Linux parameters)

Mirror cycle 705. Android `dc4cfe77..b3fb4308` is one
renderer-guardrail commit keeping source-scraping test
ceilings in bounds (2 test files, no production change —
nothing to mirror). Apple `4768984d..2ffeeeb0` (session
1439, G-702-1) wired live RLVa state into the chat drop
host. Linux c703 already routed world/chat drops against
a `Restrictions` struct, but nothing fed it; this chunk
is the feed, expressed in Linux parameters. Contract
only — Qt6/moc drop mount and the base .so
inventory/RLVa feed stay U-66 pending, not claimed.

## Linux translation

Qt6 desktop, mouse+keyboard, resizable multi-window,
AT-SPI: the chat dock, detached IM windows and the world
viewport are drop targets of one session and route
through one `rlvadrophost::Host`, so every surface reads
the same live `rlva::Engine` at drop time — never a
snapshot cached at window-open. The share confirmation
dialog re-reads the engine at confirm time. A disabled
engine is allow-all (every engine query guards on
`enabled`), so hosts pass it unconditionally.

## Decisions

- **D-C705-1 mapping**: `restrictionsFromEngine` —
  `rez`/`edit`/`share`/`addattach` via `isRestricted`,
  outfit via `!canAddOutfit()` (bare gate;
  layer-scoped records stay a per-layer wear-time check). `addattach` reads the generic restriction
  record; no `canAddAttach` gate exists yet (same as
  iOS). Disabled engine maps to allow-all.
- **D-C705-2 chat host**: restrictions read live at
  drop, so `@share=n` rejects before any confirmation
  exists. Landmark-link insertion is unaffected by share
  state. Pending share is held only on `ConfirmShare`.
- **D-C705-3 confirm re-check**: a share restriction
  arriving while the dialog is up refuses the send
  (`RefusedRestricted`) and clears pending — a refused
  share is never left armed. No-pending confirm is a
  no-op; cancel and session boundary
  (disconnect/logout/account switch) clear pending. The
  give verb's own permission guards still run at send;
  this policy refuses earlier, never permits more.
- **D-C705-4 world host + counters**: rez/edit/wear
  verbs consume the same live mapping; counters, status
  key `shell.cockpit.rlva_drop_host_status`, teardown.

## Pending / catch-up

Qt6/moc `QDrag`/`QMimeData` mount on chat dock, IM
windows and viewport; base .so inventory + RLVa feed
(U-66); landmark insertion still needs landmark target
data on the payload (not invented); arm64 full-suite CI
pending; #776 untouched.
