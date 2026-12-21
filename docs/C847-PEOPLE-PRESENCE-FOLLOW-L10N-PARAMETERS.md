# C847 — People presence + follow labels l10n (Linux parameters)

Origin: Android `9926675d` "feat(i18n): localized people
presence and follow labels" (iOS `880b3600` same contract).
Friend presence "Online"/"Offline"/"Status unknown", the
blocked suffix on friend-detail status, and the radar
"Follow" chip were hardcoded English in PeopleScreens.

Linux gap was grep-verified: none of the six keys in this
tree.

Policy: `include/linkpoint_linux/PeoplePresenceFollowL10nPolicy.h`,
`linkpoint::peoplepresencefollow`, decisions D-C847-1..4.
ABI + stub: `lp_c847_peoplepresencefollow_*`.

## D-C847-1 — Presence tri-state

Online/Offline/Unknown map to reused `presence_status_online`
/ `presence_status_offline` and new
`social_people_status_unknown` (x11, sorted, English seam
"Status unknown" byte-identical). Unknown is never collapsed
to Offline. Caller-resolved label.

## D-C847-2 — Detail status

Presence label plus, iff blocked, " · " + caller-resolved
reused `social_people_badge_blocked`. Unblocked detail never
consults the blocked label.

## D-C847-3 — Radar follow chip

Not following: new `social_people_follow` (x11, sorted,
English seam "Follow" byte-identical) with Walk icon.
Following: reused `social_people_stop` with Stop icon.
Label and icon switch together.

## D-C847-4 — Consumer / fallback

Qt6 people/friends list + friend detail dialog + radar
panel; stable objectNames `friend_presence` /
`friend_detail_status` / `radar_follow_chip`, AT-SPI polite
announcement. Blank/`%`-bearing label or unknown locale
shows the KEY itself, never English. Counters
online/offline/unknown/blocked/follow/stop/key-shown/
refusals; teardown refuses further work.

## Pending

Qt6/moc people/radar mount and base .so feed (U-66) remain
contract-only; arm64 CI pending; #776 untouched; parked
D774+ design chain untouched. Full ctest / build_manifest
deferred (c798-c847 manifest catch-up queued) — light
verification only.
