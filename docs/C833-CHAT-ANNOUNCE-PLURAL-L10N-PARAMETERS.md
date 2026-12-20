# C833 — Chat announcement plural l10n (Linux parameters)

Origin: Android `0f4fd62e..cf34364f` — `9802eb64` converts the 5
`social_chat_announce_new_*_latest` strings to CLDR plurals x11 and makes
announcement labels count-keyed; `cf34364f` (decodePickedImage extract) has
no Linux facet (c832 covered decode errors). Apple `0538675b..28ca9a9e`
(s1660) wires c832 labels — duplicate here. Linux gap grep-verified: no
`new_*_messages_latest` key or announcement-plural policy in this tree.

Linux translation (Qt6 desktop, mouse+keyboard, multi-window, Filament
Vulkan over base linuxX64/linuxArm64 C ABI): plurals are Qt numerus forms
selected by the locale CLDR category, announced once per batch through an
AT-SPI polite live region under the stable unlocalized objectName
`chat_announce_live_region`. No Android `getQuantityString` or Compose
label-function parameter is copied.

- D-C833-1: 5 plural keys x11 KEY-only sorted
  (`social_chat_announce_new_conference_messages_latest`, `..._latest_in`,
  `social_chat_announce_new_group_messages_latest`, `..._latest_in`,
  `social_chat_announce_new_messages_latest`). Plain variants carry
  `%1$d` count + `%2$s` sender + `%3$s` body; `_in` variants `%1$d` +
  `%2$s` group/conference + `%3$s` sender + `%4$s` body; each conversion
  exactly once, malformed template invalid, no English production default.
- D-C833-2: governing count is the pending-entry count alone; count < 1 is
  no announcement. Full CLDR sets: ar six, ru one/few/many/other,
  es/fr/it/pt-rBR one/many/other, ja/ko/zh-rCN other, en/de one/other.
  Category outside the locale set is invalid, never coerced to other.
- D-C833-3: sender/channel/body substituted verbatim single-pass (a body
  containing `%1$d` stays verbatim); sender non-blank; `_in` variants
  require a non-blank group/conference label, else invalid (caller falls
  back to the plain variant).
- D-C833-4: missing/blank template or unknown locale shows the KEY, never
  English; counters renders/refusals/key-shown; teardown refuses renders.

Policy: `include/linkpoint_linux/ChatAnnouncePluralL10nPolicy.h`;
ABI+stub `lp_c833_chatannounceplural_*`. Qt6/moc chat-dock mount + base
.so feed U-66 pending; arm64 CI pending; #776 untouched. Verified LIGHT
only (disk barely above 55 GB floor): strict ASan/UBSan replica + stub
syntax; build_manifest deferred (c798–c833 catch-up queued).
