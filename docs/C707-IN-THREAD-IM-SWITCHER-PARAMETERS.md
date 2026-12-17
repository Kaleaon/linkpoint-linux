# C707 In-thread IM switcher parameters (Linux)

Mirror cycle 707. Android db400e9c..b7d4350c: 3c3e6094 test
ceiling (internal); b7d4350c shows the IM/conference switcher
strip inside open threads (Apple G-698-1 parity). Apple
0fe9bcfd..0eed4124 commerce Escape host: Linux c701 policy
exists, Qt host mount U-66.

Linux parameters (Qt6 desktop, keyboard-first, resizable
multi-window, AT-SPI): same strip above the open thread in the
IM dock / detached window; checkable QToolButton chips with tab
semantics (selected exposed to AT-SPI, never colour alone);
Tab order inline chips then overflow trigger, Left/Right within
strip, Esc closes overflow menu returning focus to trigger.
Routing, overflow menu, close-thread button and pending-TP
accent are existing list behaviour, unchanged; no new strings.

- D-C707-1 visibility: total>0 && (inThread ? total>1 :
  chipsLook). Lone open thread hides strip; chips look may hide
  list strip, never in-thread navigation.
- D-C707-2 active index: conferences-then-threads; open
  conference wins, missing conference yields none (no peer
  fallback); first duplicate wins; blank ids absent/never match.
- D-C707-3 strip plan: selected = open entry only, Role.Tab,
  pending-TP suffix/accent thread chips only, c698 partition
  (cap 6) keeps active inline; routing clears the other kind,
  blank id routes nowhere.
- D-C707-4 consumer counters/status/teardown (open identity
  cleared so no stale selected chip survives close).

Pending: Qt6/moc mount + base .so IM feed U-66 contract-only;
arm64 full suite CI; #776 untouched.
