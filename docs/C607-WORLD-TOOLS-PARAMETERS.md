# C607 — Capability-gated world tools (Apple PR #167)

Newest Apple landing 5ffabfca..3654c92f was a trivial
CommerceInventoryStore compile fix (1f +4/-3,
UNVERIFIED-ON-APPLE), so fallback PR #167 was mirrored
(not #195, done c606): merge 4a244ab3 (head ff8fbdc3,
base 14d840cc, 19f +3107/-124). Twelve runtime base
capabilities gating slice 1 (objects / area search /
inventory commerce), slice 2 (parcel admin), slice 3
(mute list / asset blacklist); unpack deletes the temp
box only on copy confirmation != 0.

Linux translation (C++ Qt6 desktop, keyboard/mouse,
multi-window docked panels, XDG per-account files,
AT-SPI, X11+Wayland, Filament Vulkan): capabilities
probed by dlsym exact versioned verb symbol on the
loaded base .so; absent cap = read-only/pending panel
state with the reason named, never fake success;
destructive verbs (delete, parcel return, unpack)
require cap + explicit confirmation dialog; area
search kind/for-sale/query over metadata; mute policy
types 0-4, 160-char names, no self-mute, deterministic
sort/dedup; blacklist in XDG config (c529 credited),
parcel gating via ParcelAdminGate (credited).
Defects not copied: any-of selector probing crediting
property presence as a verb, localAssetDerender
hardcoded true, saleType>0 invalid-is-for-sale,
reverse-substring kind matching, mute dedup ignoring
flags. Contract: include/linkpoint_linux/WorldTools.h
(D-C607-1..7), harness tools/world_tools_harness.cpp.
Qt6/AT-SPI/base .so proof pending U-66 — contract-only.
C609 verification repair: VerbState encodes ReadOnly /
Pending / NeedsConfirmation / Enabled; destructive verbs
name their own cap (delete/return/unpack, unpack needs
slice1 both); gated unpackOutcome requires caps +
confirmation + copy confirmation; self-mute refused
by-name and without UUID too. Harness 105 -> 121.
C610 adversarial re-probe: #167 halves hold — sale
1..3 only (invalid 4 refused by forSaleOnly), kind
words whole-token only (ava/avatars/obj/ani prefixes
and plurals do not match; kind filter still wins over
kind token), localAssetDerender defaults false and
turns on only via allLive/store-present. Same
saleType class was found and fixed outside WorldTools
in InventoryStreaming (SaleFields/parsers, C461 doc).
