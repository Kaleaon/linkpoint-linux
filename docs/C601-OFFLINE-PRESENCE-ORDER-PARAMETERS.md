# C601 — Offline presence ordering (mirror cycle 601)

Target: Android `bb0fb41bab144d121a49981a892f5f262bb29df3`
fix(core-test): set Busy after connect in OfflineImTest
(1 file, +11/-2, SocialTest.kt), the single commit in
range eddd26e6..bb0fb41b after the c600 target. Fallback
PR #776 (CI source-scraping ratchet) not needed — the
behavioural residue is substantive. Qt6/.so proof pending
U-66; contract-only, labelled.

Origin: `connect()` resets presence to ONLINE
(resetPresenceState), so BUSY configured before connect
is lost and no busy auto-reply is sent (Publish
#582/#583 deterministic core failure). Fix: connect
first, apply Busy, gate the ReadOfflineMsgs fetch until
Busy is applied. Historical IM/lure are delivered but
suppress BUSY_AUTO_RESPONSE / DENY_LURE even under
Busy + busyAutoDeclineTp; live IM while Busy still
auto-replies with busyMessage verbatim.

Linux contract (`OfflinePresenceOrder.h`, D-C601-1..6):
connect starts a new generation at ONLINE and reports
lost pre-connect config; offline release requires
presence applied (explicit Online counts) for the
current generation, stale releases ignored fail-closed;
offline provenance suppresses reply/decline for every
presence; live Away/Busy reply and Busy-only lure
decline unchanged (blank message = no reply, group IM
never); reconnect re-resets and re-holds the gate;
Qt6 shell reapplies XDG-saved presence after connect,
status bar/tray show effective presence, AT-SPI
announced, historical marker localised, one gate for
all windows.

Credits: c343 presence config/policy, c518 snapshot.
Defects not copied: silent pre-connect loss, test-only
gate (production fetch race), delay(200) wall-clock,
implicit suppression provenance.
