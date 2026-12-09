# C343 — Presence & Logs UI (PresenceAndLogsUi) — Linux Parameters

Mirror cycle 343 (Dec 9, 2026). Android source: `PresenceAndLogsUi.kt`,
NEW in commit a60b1d1c ("feat(viewer): add new UI layout packs and
movement preferences", v2.0.0.106), blob
71e9341289f48547fdc7451ec39af423a06b73b0 (32,749 B / 767 lines),
fetched fresh via the GitHub API and SHA-verified this cycle.
Presence core: `core/tools/PresenceAndAo.kt` blob 983ef37b (lines
1..96 — the AO half is cycle 339). Host verbs: `ViewerHost.kt`
blob a5451036 (the cycle-342 fetch). ImDialog numbers: trunk
`core/.../net/Messages.kt` blob d32489fc (100,567 B / 2,377 lines).
Call sites: `Root.kt` blob 18fa1635, `ChatScreen.kt` blob f69abc41,
`MoreScreens.kt` blob 4af3a131, `WorldScreen.kt` blob 005e1121,
`PeopleScreens.kt` blob 4f540701. Prefs keys: `Prefs.kt` blob
10a46f9e.

This is the UI half of cycle 340's ChatLogStore core: the chat-log
filter/export UI lives here, plus the presence chip/dialog and the
alt-account switcher. It does NOT redeclare the cycle-340
`lp_chatlog_*` verbs (append / load_all / clear / filter /
channels / formatPlainTextExport) or the cycle-341
`lp_savedaccount_*` file verbs — it consumes them.

## What Android landed

Four composables in one file, all reachable without digging into
Settings or More:

1. **PresenceStatusChip** — Online/Away/Busy pill in the Chat
   header (`ChatScreen.kt :112`) and the Top Bar. 48 dp min height,
   icon + label, per-status colours (ONLINE primaryContainer 0.55 /
   primary; AWAY tertiaryContainer 0.7 / onTertiaryContainer; BUSY
   errorContainer 0.75 / onErrorContainer), border
   `layout.borderWidth`, testTag `presence_status_chip`,
   onClickLabel "Presence status \<label\>. Tap to change."
   Icons: ONLINE CheckCircle, AWAY Schedule, BUSY DoNotDisturbOn.
2. **PresenceSettingsDialog** — status chips for all three statuses
   (testTag `presence_select_<lowercase name>`), Away and Busy
   auto-reply fields (maxLines 3, testTags
   `presence_away_message_input` / `presence_busy_message_input`),
   "Auto-decline teleports when Busy" switch (testTag
   `presence_busy_decline_tp_switch`), Save (testTag
   `presence_settings_save`) -> `host.updatePresenceSettings` +
   dismiss, Close. testTag `presence_settings_dialog`. Note text:
   "Away and Busy trigger simulator presence animations and
   auto-reply at most once every 10 minutes per resident."
3. **ChatLogHistorySheet** — searchable per-account chat & IM log
   sheet (`ChatScreen.kt :146`, opened by the "Logs" chip,
   testTag `chat_open_logs_chip`). Modal bottom sheet, height
   320..620 dp. Header "Chat & IM Logs" + "\<label\> · N stored
   lines". Save button (testTag `chat_logs_save_button`, enabled
   when the filtered list is non-empty) -> SAF CreateDocument
   `text/plain`, filename `linkpoint_chat_<safeName>.txt`. Share
   button (testTag `chat_logs_share_button`) -> ACTION_SEND
   `text/plain`, subject "Linkpoint Chat Log — \<label\>", chooser
   "Share chat logs", failure -> "Share unavailable on this
   device." Clear button (testTag `chat_logs_clear_button`,
   enabled when any records exist) -> confirm dialog "Clear Chat
   Logs?" / "Delete all stored local chat, IM, and group
   transcripts for \<label\>? This cannot be undone." -> confirm
   clears via `host.clearChatLogs`, status "Cleared saved logs."
   Enable switch (testTag `chat_logs_enable_switch`): "Record
   Local Chat, IMs & Group Chat" / "Saved privately on this device
   per resident account". Search field (testTag
   `chat_logs_search_input`, placeholder "Filter by resident,
   channel, or keyword…", clear button when non-empty). Channel
   chips row ONLY when `channels.size > 1`; "All (N)" for the all
   channel, testTag `chat_logs_filter_<key>`. Status line for
   save/share results. Loading state "Loading chat logs…". Empty
   states: "No saved chat transcripts yet for this account." /
   "No log entries match your current filter." List newest-first
   (`filtered.asReversed()`), key
   `"<timestamp>_<channelKey>_<sender>_<message.hashCode()>"`;
   row: sender name (outgoing -> primary colour), "\<channelLabel\>
   · \<SHORT date-time\>", message. Export uses
   `filtered.asReversed()` again = chronological order. Save
   success: "Saved N log lines." Save failure: "Export failed:
   \<message\>".
4. **AltAccountSwitcherDialog** — Top Bar Account Hub (`Root.kt
   :894`; opened from "Manage saved accounts & instant
   switching", testTag `topbar_alt_switcher_button`) + presence
   picker. Title "Presence & Switch Alt", testTag
   `alt_account_switcher_dialog`. Presence chips (testTag
   `alt_dialog_presence_<name>`), "Auto-Reply" edit button
   (testTag `alt_dialog_edit_autoreply`) -> dismiss + open
   PresenceSettingsDialog. "Saved Accounts" section, max height
   460 dp. Empty text: "Sign in with Remember checked to add
   accounts here for quick switching." List key
   `"<gridKey>|<lowercase name>"`; active = gridKey AND
   residentName match case-insensitively; grid label via
   `Grid.byKey`; key icon when a password is saved; Switch button
   (non-active only, testTag
   `alt_switch_<grid>_<name>`) -> dismiss +
   `host.switchToSavedAccount`; Remove (testTag
   `alt_remove_<grid>_<name>`) -> `host.removeSavedAccount`.
   `SavedAccountRow`: active -> primaryContainer 0.45 + primary
   border, "\<gridLabel\> · Active"; otherwise
   surfaceContainerHigh 0.7 + outlineVariant 0.5 border.

Call-site map (a60b1d1c tree):

| Surface | PresenceAndLogsUi usage |
| --- | --- |
| Top Bar / Account Hub (`Root.kt`) | Alt switcher + presence settings dialog |
| Chat screen (`ChatScreen.kt`) | Status chip + "Logs" chip + settings dialog + log sheet |
| More screen (`MoreScreens.kt` :234, :298–359) | Profile-card presence dot (8 dp; ONLINE primary / AWAY tertiary / BUSY error) + status label, uppercased when `layout.uppercaseHeaders`; testTag `more_item_my_profile` |
| World screen (`WorldScreen.kt`) | No direct call site |
| People screens (`PeopleScreens.kt`) | No direct call site |

## Presence model (pinned values)

- `PresenceStatus`: ONLINE ("Online", "Online"), AWAY ("Away",
  "Away"), BUSY ("Busy (Do Not Disturb)", "Busy"). `fromKey`
  matches the enum NAME case-insensitively, default ONLINE.
- `AWAY_ANIM_ID` fd037134-85d4-f241-72c6-4f42164fedee
  (`ANIM_AGENT_AWAY`); `BUSY_ANIM_ID`
  efcf670c-2d18-8128-973a-034ebc806b67 (`ANIM_AGENT_BUSY`).
- `PresenceConfig` defaults: ONLINE,
  away "I am currently away from my device and will reply when I
  return.", busy "I am in Busy mode right now and cannot respond
  to messages.", busyAutoDeclineTp true.
- `activeAutoReplyText`: ONLINE -> null; AWAY/BUSY -> trimmed
  message, blank -> the default.
- `PresenceAutoReplyPolicy`: `DEFAULT_COOLDOWN_MS` 600,000 (10
  min), `MAX_TRACKED_SENDERS` 256 (oldest evicted).
  `evaluateReply` returns null when: no reply text (ONLINE), not
  a standard agent IM, from a group, sender is the zero UUID or
  self, or the sender replied within `[0, cooldown)` ms. A
  negative `(nowMs - prev)` (clock skew) is NOT inside the window
  and DOES reply.
- `ViewerSession.setPresence`: no-op when unchanged; ONLINE
  clears the auto-reply history; when CONNECTED it stops the
  previous status anim, starts the new one (one batched
  `AgentAnimation` via `sendAnimations`), and calls
  `sendAgentUpdate` (AgentControl.AWAY sync); then
  `system("Presence set to <label>")`. `updatePresenceConfig`
  replaces the config and, on a status change while CONNECTED,
  performs the same anim swap + `sendAgentUpdate`.
- IM auto-reply: `MESSAGE_FROM_AGENT`, non-group only ->
  `evaluateReply`; the reply is sent as `ImDialog.
  BUSY_AUTO_RESPONSE` (20) with `sessionIdForIm`, and echoed into
  chat as `"[Auto-Reply · <shortLabel>] <text>"` (outgoing).
  `LURE_USER`: BUSY + busyAutoDeclineTp + CONNECTED ->
  `DENY_LURE` (24) with `activeAutoReplyText` (or "").
- `ImDialog` numbers (trunk `Messages.kt`): MESSAGE_FROM_AGENT 0,
  BUSY_AUTO_RESPONSE 20, LURE_USER 22, DENY_LURE 24.
- `ViewerHost`: `setPresenceStatus` -> `session.setPresence`;
  `updatePresenceSettings(away, busy, decline)` -> prefs +
  `session.updatePresenceConfig(copy with the three fields)`;
  `activeAccountKey` = `"<grid>_<name>"` (blank grid -> "agni",
  blank name -> "resident"); `activeAccountLabel` = selfName or
  rememberedName or "Resident"; `setChatLogsEnabled`;
  `loadChatLogs` -> `chatLogStore.loadAll(activeAccountKey())`;
  `clearChatLogs` -> `chatLogStore.clear(activeAccountKey())`;
  `switchToSavedAccount`: logs out first when connected (clears
  beacons, stops the service, waits up to 40 x 100 ms for
  DISCONNECTED), sets prefs grid / rememberedName / startLocation
  / remember=true, and auto-logs in ONLY with a saved password AND
  accepted grid ToS; `removeSavedAccount(profile,
  alsoClearPassword=true)` -> `prefs.removeSavedAccount`.
- `Prefs` keys: `chat_logs_enabled` default true;
  `presence_away_message` / `presence_busy_message` default the
  DEFAULT_* texts, setters `take(500)`;
  `presence_busy_auto_decline_tp` default true.

## C ABI contract (include/linkpoint_base.h, cycle-343 section)

Pure helpers, computed FOR REAL by the stub
(`tools/linkpoint_base_stub.cpp`):

- `lp_presence_status_label` / `lp_presence_status_short_label`
- `lp_presence_status_from_key` (ASCII case fold, default ONLINE)
- `lp_presence_config_defaults`
- `lp_presence_active_auto_reply_text` (1 = text written, 0 =
  ONLINE / no reply, -1 = error)
- `lp_presence_auto_reply_echo_text`
- `lp_presence_anim_updates` (stop previous, then start new;
  0..2 written, truncated to capacity)
- `lp_presence_export_filename`, `lp_presence_share_subject`
- `lp_presence_account_key`, `lp_presence_account_label`
- `lp_presence_clear_confirm_text`,
  `lp_presence_saved_status_text`, `lp_presence_sheet_empty_text`
- `lp_presence_auto_reply_policy_create / destroy / clear`,
  `lp_presence_auto_reply_evaluate` (1 = reply, 0 = suppressed,
  -1 = error; 256-sender cap, oldest evicted)
- `lp_chatlog_reverse` (in-place; sheet displays newest-first,
  exports chronological)

Counted session verbs, failing honestly as `LP_NOT_LINKED`
(stub echoes defaults where Android has one: config defaults,
logs-enabled 1):

- `lp_presence_get_config`, `lp_presence_set_status`,
  `lp_presence_update_settings` (three host fields, not a full
  config — D-C343-5), `lp_presence_get_logs_enabled`,
  `lp_presence_set_logs_enabled`, `lp_presence_switch_account`,
  `lp_presence_remove_account`.

Constants: `LP_PRESENCE_AWAY_ANIM_ID`,
`LP_PRESENCE_BUSY_ANIM_ID`, `LP_PRESENCE_AUTO_REPLY_COOLDOWN_MS`
600000, `LP_PRESENCE_MAX_TRACKED_SENDERS` 256,
`LP_PRESENCE_MESSAGE_MAX` 512, `LP_PRESENCE_ACCOUNT_KEY_MAX` 256,
`LP_PRESENCE_ACCOUNT_LABEL_MAX` 128,
`LP_PRESENCE_EXPORT_FILENAME_MAX` 256, `LP_PRESENCE_UUID_MAX` 37,
`LP_PRESENCE_DEFAULT_AWAY_MESSAGE`,
`LP_PRESENCE_DEFAULT_BUSY_MESSAGE`. `LP_IM_DIALOG_BUSY_AUTO_
RESPONSE` 20 and `LP_IM_DIALOG_DENY_LURE` 24 were added to the
existing PR #5 ImDialog block (LURE_USER 22 and
MESSAGE_FROM_AGENT 0 were already there).

Decisions: D-C343-1 (512-byte message buffers — Prefs
`take(500)` + NUL + margin; over-long truncates, D261
convention); D-C343-2 (ASCII-only case fold / trim — the
D-C340-1 class; Kotlin `equals(ignoreCase=true)` and `trim()`
are full Unicode); D-C343-3 (policy is shell-side state, 256
pairs in insertion order, oldest evicted; UUIDs as 37-char
strings; zero UUID `00000000-0000-0000-0000-000000000000`);
D-C343-4 (no ViewerNotice / SAF / share-intent / Qt widget
symbol — export/share/dialogs are Qt consumption of the pure
helpers); D-C343-5 (`update_settings` takes the three host
fields, mirroring `host.updatePresenceSettings` exactly);
D-C343-6 (switch NEVER auto-logs in on Linux — D-C341-2, no
password stored — lands pre-filled); D-C343-7 (sheet/dialog
geometry is Android layout, recorded here as Qt consumption, not
ABI constants; the 48 dp tap target is already the D276/B1
rule); D-C343-8 (More-screen dot + label reuse the status-label
helpers and the Qt theme palette); D-C343-9 (`lp_chatlog_reverse`
declared here, not in the cycle-340 section).

Deliberately NOT declared: no ChatScreen / WorldChatBar UI
symbol, no Prefs wiring symbol, no ViewerNotice symbol, no
per-message delete/edit symbol, no retention-policy setter, no
timestamp-format symbol, no D243 symbol, no AO-half symbol
(cycle 339), no `sendAnimations` symbol (D261 follow-up — base
`ViewerSession.sendOwnAnimations` is the batch surface), no
`AgentControl.AWAY` symbol (`sendAgentUpdate` is
session-internal), no group-IM auto-reply symbol (groups are
suppressed by the policy, never replied to).

## Qt 6 consumption (Linux parameters)

- **Presence chip**: a status pill in the Chat header and the
  Top Bar — icon + label, 48 dp min touch height, per-status
  palette from the Qt theme (Online = primary, Away = tertiary,
  Busy = error), click opens the presence settings dialog.
  Keyboard-first: Tab to the chip, Enter opens.
- **Presence settings dialog**: modal dialog, status chips for
  all three statuses, Away/Busy message fields (3 lines max,
  500-char cap — Prefs `take(500)`), "Auto-decline teleports
  when Busy" switch, Save (persists via
  `lp_presence_update_settings`) / Close (Esc discards the
  drafts, like the D261 drawer). Drafts start from the live
  config; Save is the only write.
- **Chat log sheet**: resizable child window (Android sheet
  320..620 dp -> Qt minimum 320 dp, resizable), header with
  account label + stored-line count, Save via the Qt Save dialog
  (`text/plain`, filename from `lp_presence_export_filename`),
  Share via the Qt share path (subject from
  `lp_presence_share_subject`; no share target -> "Share
  unavailable on this device."), Clear with a confirm dialog
  (text from `lp_presence_clear_confirm_text`), enable switch
  (persisted via `lp_presence_set_logs_enabled`; default ON),
  search field (cycle-340 `lp_chatlog_filter`), channel chips
  ONLY when more than one channel exists (from
  `lp_chatlog_channels`), list newest-first
  (`lp_chatlog_reverse` over the filtered records), export
  chronological (reverse again before
  `lp_chatlog_format_plain_text_export`). Log file:
  `~/.config/linkpoint/chat_logs/<account>/transcript.log`
  (cycle 340); per-account key from `lp_presence_account_key`.
- **Alt switcher**: Top Bar Account Hub entry -> dialog with
  presence chips + "Auto-Reply" (opens the presence settings
  dialog) + saved-accounts list (cycle-341 profiles; active =
  `lp_savedaccount_is_selected`; grid label via
  `lp_savedaccount_*`). Switch -> `lp_presence_switch_account`
  (lands pre-filled on the login screen — never auto-logs in,
  D-C343-6). Remove -> `lp_presence_remove_account` (profile +
  saved password). Empty state text as pinned above.
- **More screen**: profile card presence dot (8 dp; theme
  primary / tertiary / error by status) + status label
  (`lp_presence_status_label`, uppercased per layout pack).
- XDG config: presence messages + decline flag + logs-enabled
  flag live in the per-account `~/.config/linkpoint/` layout
  alongside `saved_accounts` and `ao.conf`; message files are
  NOT created — the three presence prefs are single values in
  the account config, exactly like Android's SharedPreferences
  keys (`presence_away_message`, `presence_busy_message`,
  `presence_busy_auto_decline_tp`, `chat_logs_enabled`).

## Vectors (harness)

V1 labels + short labels + unknown/tiny/NULL; V2 fromKey
(case/blank/bogus/NULL); V3 config defaults verbatim; V4 active
reply (custom / blank->default / ONLINE none / unknown / tiny);
V5 echo text; V6 anim swap (all 9 transitions incl. same-status
no-op, capacity truncation, NULL/-1); V7 export filename
("Jürgen" -> one "_" per code point, blank/NULL -> linkpoint,
safe chars kept); V8 share subject; V9 account key/label
(blank/NULL/whitespace fallbacks); V10 sheet texts (clear
confirm, saved N, both empty states); V11 dialog constants
(20/24/22/0, cooldown 600000, cap 256); V12 policy (first
reply, inside-cooldown suppress, edge re-reply, group /
non-standard / self / zero / malformed suppress, clock-skew
re-reply, tiny-buffer no-record + retry, clear, 256-cap oldest
eviction with the second sender still tracked); V13 reverse
(3/1/0/NULL/negative); V14 counted verbs (all NOT_LINKED,
defaults echoed, NULL/invalid args rejected).

## BASE FOLLOW-UP (specified, not faked)

None of the presence verbs exist in linkpoint-base (read-only
check this cycle: base-seed `ViewerSession.kt` has no
`setPresence` / `updatePresenceConfig` / `presenceConfig`;
base `Messages.kt` `ImDialog` defines only
`MESSAGE_FROM_AGENT = 0`). The export must add presenceConfig
state + `setPresence` / `updatePresenceConfig` (anim swap +
`sendAgentUpdate`) + `PresenceAutoReplyPolicy.evaluateReply` +
the BUSY_AUTO_RESPONSE / DENY_LURE send paths, or the shell
keeps returning `LP_NOT_LINKED` for every counted verb above.
Whether the export reuses `sendOwnAnimations` for the batch
send is the base-side claim's call (O-D261-1, cycle 339).

## Pending (honest, not faked)

Qt 6 build (no Qt 6 on this VM); base .so link (no C ABI export
yet); live presence legs (status change -> AgentControl.AWAY +
built-in anims on a live session, 10-minute auto-reply throttle
vs a real IM, Busy TP auto-decline, log sheet save/share/clear
round-trip, alt switch landing pre-filled) wait on the .so +
Qt 6. QuickPrefsDrawer, login changes, WorldScreen rework, and
core ViewerSession changes remain queued for cycles 344+.
