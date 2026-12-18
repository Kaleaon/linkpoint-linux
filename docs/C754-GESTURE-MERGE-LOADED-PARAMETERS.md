# C754 — Gesture merge-loaded guard (Linux parameters)

Mirror cycle 754. Origin: Android `4e5eec5d`
(`c94e8482..4e5eec5d` 8c/45f: l10n, Wear
feedback, GlesSurfaceScale all tiers, merges,
and this head): guard batch gesture loads by
asset as well as item. The single loader
already required itemId+assetId to still match
the active entry; the batch loader replaced by
itemId alone, so a gesture replaced (same item,
new asset) while its batch fetch was in flight
was overwritten by the stale load. Linux had
gesture play over the base C ABI but no
merge-loaded policy. Translated, not copied:
Qt6 desktop mouse+keyboard, multi-window panes
over the base linuxX64/linuxArm64 C ABI; ids
arrive as UUID text and compare normalised
(case/hyphens/braces ignored). No protocol
behaviour invented. Apple
`aa6e06e8..cc114c4b` merge train (#403/#399/
#394/#364 etc.) queued.

## Decisions

- **D-C754-1 item+asset guard.** A loaded
  gesture replaces an active entry only when
  both itemId and assetId still match. Replaced
  in flight = stale, never overwrites;
  deactivated in flight = never resurrected.
  Single and batch loads share one merge.
- **D-C754-2 no-change identity.** Empty inputs
  or a batch with no match returns the existing
  list unchanged, `changed=false` — no spurious
  Qt model reset. Order/unmatched preserved;
  duplicate active item+asset entries all merge.
- **D-C754-3 explicit-play return.** A parsed
  gesture may be played explicitly even when no
  longer active; return is not proof of active.
  `classify()` separates merged / stale-asset /
  not-active / invalid-id. Null/empty ids never
  merge, never explicitly playable.
- **D-C754-4 consumer.** Qt objectName + KEY
  only (`gesture_merge_loaded_status` /
  `shell.gesture.merge_loaded_status`), polite
  AT-SPI, no focus steal; counters
  merged/stale/notActive/invalid/unchanged;
  teardown refuses.

## Defects not copied

Batch replace by itemId alone; resurrecting a
deactivated gesture; `associateBy` last-wins
letting a stale duplicate shadow a valid loaded
entry (any item+asset match merges); null-id
matching; English literal labels.

## Pending (U-66)

Qt6/moc gesture-list mount, base .so
active-gesture feed and catalogue keys are
contract-only until the base C ABI exports
them. arm64 full suite CI pending. #776
untouched. Queued: Apple merge train, Wear/
GlesSurfaceScale/l10n remainders, contributor /
filamat / fingerprint+breadcrumbs / @recvim=n.
