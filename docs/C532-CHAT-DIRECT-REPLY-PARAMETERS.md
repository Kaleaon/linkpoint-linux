# C532 — Chat notification inline direct reply (mirror cycle 532, Linux)

Target: Android PR #381 "Add Android RemoteInput inline direct-reply
to IM and group chat notifications", merge
3bb6ed93c20416397c8834dbabe09b0ec6b39301, head
d7ea1814a718ac1943ca930adb0bd6e2c1177542, base
5486102b2ab66db7e2cfcf6103d881f7788db06b (7 files +1170/-26,
exact via PAT gh.py pulls/381 + files, GH_LIMIT=1000000 uppercase).
Note: PR body names files absent from the diff
(BackgroundChatNotificationManager/UnreadNotificationTracker/
ChatNotificationDeepLink/MainActivity/strings wiring beyond the
4 strings) — diff governs. Credits c512 background notifications
(channels/keys/deep links), c518 presence. Base untouched (U-67).
Remainder: stray VoiceController `detachActiveSession` slice
(+27/-7, bundled untitled) recorded unmirrored.

## Contract (`include/linkpoint_linux/ChatDirectReply.h`, D-C532-1..7)

- **Targets/sanitize:** PrivateIm (peerId and/or sessionId) and
  GroupChat (groupId), title fallbacks Resident/Group via
  `notify.fallback_*` keys, conversation keys `im:<id>` /
  `group:<id>`, channels `private_im` / `group_chat`. Reply text
  trimmed, control-stripped, capped 1024 with truncation reported;
  title capped 128 flattened; blank reply rejected. Reply
  eligibility requires channel AND destination AND target agree
  for both kinds.
- **Extras codec:** origin extra keys + target types
  `private_im`/`group_chat`, deep-link `EXTRA_RECONNECT` round
  trip; blank channel/group default canonical, mismatched values
  reject; present-but-malformed UUIDs reject (NULL_UUID too);
  non-positive notification id falls back to
  2100 + FNV-1a(conversationKey) % 100000; optional nonce for
  redelivery dedupe. Request codes 200000 + FNV-1a % 100000 with a
  collision-probing registry (distinctness enforced, not assumed).
- **Dispatcher:** disconnected -> Disconnected + callback;
  session-only IM resolves peer from session, unresolved ->
  Unresolved + callback (spinner always cleared); any send
  failure/exception (not only IllegalState) -> Disconnected;
  missing hooks never report Sent; repeated nonce -> Duplicate,
  not resent. Exactly one terminal callback per dispatch.
- **Thread store:** incoming increments unread, outgoing reply
  appends without inflating unread, unknown conversation / blank
  returns nullopt for standalone fallback; lines capped 5 / 512
  chars, sender fallback "You", display timestamps monotonic;
  snapshot inbox lines prefix outgoing `Sender: text`, latest
  line/timestamp from last line.
- **Presentation:** sent update re-posts the whole tracked thread
  when available (standalone single-message fallback otherwise),
  only-alert-once, reply action re-attached; disconnected plan
  preserves reply text for retry, error category, failure/
  reconnect string keys, reconnect deep link to the conversation.
- **Reconnect:** deep-link reconnect retries active recovery while
  Reconnecting; while Disconnected sets userWantsConnected,
  resets exhausted auto-reconnect, schedules it; other states
  no-op.
- **Linux/Qt6 translation:** freedesktop Notifications inline
  reply is capability-gated — attach `inline-reply` action (KDE
  placeholder/submit hints) only when the server advertises
  `inline-reply` and the channel is eligible; otherwise the
  `default` action opens the conversation and the docked Qt6 chat
  panel (keyboard-first, AT-SPI labelled) takes the reply.
  Generated/suggested replies OFF, shows-user-interface false, no
  new XDG keys; 4 string keys (`notif_action_reply`,
  `notif_direct_reply_you`, disconnected text/action).

## Defects in origin not copied

Unbounded/control-bearing reply text and titles; malformed peer id
silently dropped when session id parsed; arbitrary channel/group
key accepted from extras; hashCode request codes assumed distinct
in a 100k span; unresolved session Ignored with no callback
(spinner stuck); only IllegalStateException caught; null-host
send lambdas no-op yet outcome Sent; no redelivery dedupe;
group-chat eligibility skipped destination check; standalone
sent-update and disconnected error both dropped the tracked
thread, disconnected also lost the reply text and unread state;
generated replies enabled; reconnect request code
notificationId+1 collision-prone.

## Pending (U-66, contract-only labelled)

Qt6 + D-Bus org.freedesktop.Notifications capability/action wiring
(KDE/GNOME daemon differences unverified), base linux .so C ABI
beyond the labelled stub, live grid IM/group send. Remainder:
VoiceController detach slice above.
