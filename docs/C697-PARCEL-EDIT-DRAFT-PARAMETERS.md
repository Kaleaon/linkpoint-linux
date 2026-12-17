# C697 — Parcel edit draft (Linux parameters)

Mirror cycle 697. Source: Android PR #1558 (merge
`8f79082a`, in Android head `30631c3d`), `ParcelEditDraft.kt`
+ `ParcelUpdateFlags` (core `Models.kt`) +
`formatParcelPassHoursInput` (`ParcelAdminScreen.kt`).
Linux had only the c491 parcel admin gate; no dirty-tracked
draft, so a live `ParcelProperties` update could silently
overwrite active edits. Rest of the burst (GPU cache /
triplanar / localize presence / themed dropdown / lookbook)
stays queued.

## D-C697-1 — Fields + per-field dirty

Eleven tracked fields: name, description, music URL, media
URL, flags, landing type, landing location, landing
look-at, auto-return text, pass price text, pass hours
text. Each setter compares against the latest server
baseline: equal clears that field's dirty bit, different
sets it. Clearing the last dirty field also clears the
conflict flag, pending switch and dismissed id. Pass price
text is `max(0, passPrice)`; pass hours text is Android's
format (non-finite/≤0 → `0`, integral → integer, else
decimal).

## D-C697-2 — Reconcile

Same `localId`: clean fields sync to the incoming parcel,
dirty fields are preserved, and `serverChangedWhileDirty`
is set when the simulator changed a dirty field to a value
differing from the draft (sticky until acknowledged or all
dirty clears). Identical incoming with no pending/dismissed
is a no-op. Different `localId`: clean draft switches
immediately; dirty draft is preserved and the incoming
parcel is held as `pendingParcelSwitch` — unless the user
already dismissed switching to that exact id, in which
case no banner reappears.

## D-C697-3 — Banner actions

Keep-local-edits acknowledges the conflict banner, edits
preserved. Reload-server-values discards all edits from
the latest baseline. Discard-and-load-pending switches to
the held parcel (no-op without one). Keep-editing dismisses
the switch banner and remembers that parcel id.

## D-C697-4 — Confirmed clear, retry bounds, consumer

`clearDirtyForUpdateFlags` maps the `ParcelUpdateFlags`
bitmask (name 0x04, desc 0x08, music 0x10, media 0x20,
parcel flags 0x01, landing type 0x10000, user location
0x4000, user look-at 0x8000, pass price 0x200, pass hours
0x400; auto-return is NOT in the mask) to fields, snaps
cleared fields to the old baseline, then reconciles a
confirmed same-parcel snapshot when supplied.
`clearDirtyForAutoReturn` clears only auto-return (the
separate `ParcelSetOtherCleanTime` confirmation). When no
dirty fields remain, conflict/pending/dismissed clear.
Retry bounds: 4 m snapped cell around the avatar position,
clamped to the 256 m region; unavailable/non-finite
position falls back to the centre cell 124..128.
Consumer holds one draft with reconcile/conflict/pending/
clean-switch counters and teardown.

## Linux parameters

Qt 6 parcel admin dock (`parcel_admin_dock`, QFormLayout,
resizable multi-window, keyboard/mouse): dirty fields show
a modified marker; Ctrl+S saves; conflict and switch
banners are inline rows with Keep/Reload and
Discard-and-load/Keep-editing buttons, AT-SPI polite
announcement, focus never stolen. XDG config per account.

## Pending (honest)

Qt6/moc dock mount + base .so `ParcelProperties` feed
U-66 contract-only; arm64 full suite CI pending; #776
untouched. No protocol behaviour invented — field set,
flag bits and formats are Android's verbatim.
