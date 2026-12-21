# C848 — Script-caution announcement + group-notice fallback l10n (Linux parameters)

Origin: Android `190ba614` "feat(i18n): localized
script-caution announcement and group notice fallback"
(iOS s1671 same contract, verified-already). The
script-caution modal's assertive screen-reader
announcement used a hardcoded English template around
localized title/warning, and the group-notice handler
fell back to hardcoded "Group Notice" on a blank title.

Linux gap was grep-verified: neither key in this tree.
Newest Android a2812c4c..d609245e / Apple
29cb7fc7..b6f51d66 not enumerated locally (stale
checkouts); this advances the queued script-caution
parity item instead of guessing at that range.

Policy: `include/linkpoint_linux/ScriptCautionGroupNoticeL10nPolicy.h`,
`linkpoint::scriptcautiongroupnotice`, decisions
D-C848-1..4. ABI + stub: `lp_c848_scriptcautiongroupnotice_*`.

## D-C848-1 — Announcement

New `social_script_caution_announcement` (x11, sorted,
English seam `"%1$s from %2$s, owner %3$s. %4$s"`
byte-identical). Caller-resolved template must carry
%1$s..%4$s each exactly once; single-pass verbatim
substitution of title/object/owner/warning (values
bearing % never re-expanded). Blank field = no
announcement; invalid template or unknown locale
shows the KEY itself.

## D-C848-2 — Group-notice source label

Non-blank title (trimmed) wins; blank title resolves
reused `social_info_group_notice_fallback` (English
seam "Group Notice"). Blank/%-bearing fallback label
or unknown locale shows the KEY.

## D-C848-3 — Priority / consumer

Qt6 desktop script-caution dialog + group-notice link
(mouse+keyboard, resizable); announcement is AT-SPI
assertive, never downgraded to polite; stable
objectNames `script_caution_announcement` /
`group_notice_source`.

## D-C848-4 — Fallback / counters

English seams are test seams only, never production
fallback. Counters announcements/groupTitles/
groupFallbacks/key-shown/refusals; teardown refuses
further work.

## Pending

Qt6/moc script-caution/group-notice mount and base .so
feed (U-66) remain contract-only; arm64 CI pending;
#776 untouched; parked D774+ design chain untouched.
Full ctest / build_manifest deferred (c798-c848
manifest catch-up queued) — light verification only.
