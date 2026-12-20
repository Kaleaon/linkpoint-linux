# C796 — parcel-stream cleartext guard + avatar rebuild (Linux parameters)

Mirror cycle 796. Origin: Android `c5d75e2c`
"Fix GLES avatar silhouette blobs and cleartext parcel
streams" (exact commit read via PAT; 10 files).

## What Android did

Parcel music/media streams live on arbitrary
third-party hosts and are commonly plain HTTP, but the
network security config denied all cleartext, blocking
legitimate streams. Cleartext is now permitted at
platform level (the NSC cannot wildcard stream hosts),
Linden Lab grid hosts (`lindenlab.com`, `secondlife.com`,
subdomains included) stay cleartext-denied via
domain-config, and code scopes it:
`EndpointPolicy.isParcelMediaUrlAllowed` (http to a
trusted grid host denied; PUBLIC_ONLY host-literal
validation) joined in `ParcelMediaHttpGuard` with
`isPlayableHttpUrl`, plus redirect validation with no
https→http downgrade. Login, caps, splash, updater and
MCP keep HTTPS/wss enforcement.

Separately, the retained GLES draw cache was built with
`hasPendingTextures=false` hardcoded, so buckets built
during an avatar's loading-silhouette phase were retained
indefinitely and rigged attachments stayed gated. It now
keeps rebuilding while textures stream or any avatar is
LOADING/REVEALING (`hasLoadingOrRevealingAvatars`: any
phase != READY).

## Linux translation (Qt6 desktop parameters)

- Qt6 desktop, mouse + keyboard, multi-window, AT-SPI
  polite announcement, no focus steal. There is no
  Android NSC/manifest on Linux, so the scope is
  policy-level only: QNAM/Qt Multimedia stream clients
  consult this guard per request and per redirect hop
  and never enable blanket cleartext. Filament/Vulkan
  retained draw lists consult the rebuild predicate.
  EndpointPolicy (c469) parsing and public-only ranges
  are reused, never duplicated; resolved addresses
  still face PUBLIC_ONLY validation/pinning at connect.
- D-C796-1 allowed parcel URL: http/https only, strict
  parse (no userinfo, valid port); plain http to a
  public non-grid host plays; http to a grid domain or
  subdomain is denied, https to them is fine; loopback,
  localhost, IPv4-mapped and non-public IP literals are
  denied on either scheme.
- D-C796-2 redirect: allowed iff the target is an
  allowed parcel URL and not an https→http downgrade;
  http→http and http→https public hops are fine.
- D-C796-3 scope isolation: the parcel cleartext scope
  applies to parcel media only; login/caps/splash/
  updater keep requireHttpsOrLoopback, MCP keeps wss.
- D-C796-4 avatar rebuild + consumer: any tracked
  avatar not READY means loading-or-revealing; pending
  work iff textures streaming OR avatar loading/
  revealing; cache reuse only when neither holds.
  objectName + KEY only, reasons
  allowed/blocked/rebuild/reuse/invalid, per-reason
  counters, teardown clears and refuses; stream
  URL/host never announced.

## Defects not copied

Blanket cleartext for every surface; cleartext to grid
hosts; private/loopback stream targets; https downgrade
on redirect; suffix-spoofed grid matching
(`evillindenlab.com` and `lindenlab.com.evil.example`
are not grid); retained buckets freezing silhouette
blobs; hardcoded `hasPendingTextures=false`; English
literals in announcements.
