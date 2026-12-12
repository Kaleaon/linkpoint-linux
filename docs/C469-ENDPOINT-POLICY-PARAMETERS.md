# C469 — Transport SSRF / login redirect / HTTPS hardening (PR #296), Linux parameters

Mirror cycle 469. Android PR #296 "Harden transport
SSRF, login redirects, and HTTPS security": merge
`1cf86c091fa79ee770cbce799b2a791463962d47`, head
`f6462b525372f51b88f9f5df0b00e3f950d13224`, 71 files
+1665/-371, read exact via PAT route (gh.py GET,
GH_LIMIT=1000000, uppercase). Credits cycle-455
`HttpResponseCap.h` (per-request byte caps unchanged,
not duplicated) and the prior URL-validation contract.
No Android/OkHttp code is copied here.

## Android semantics (exact)

- New core `EndpointPolicy`: `PUBLIC_ONLY` default,
  `ALLOW_LOCAL` explicit opt-in, `dynamic(provider)`
  re-read per check. `resolveAndValidate` resolves ALL
  records and rejects if ANY is non-public; callers
  connect to a returned address (pinning DNS in
  OkHttp, validated address in the raw-socket path,
  first record in `Circuit.to`) so a second unchecked
  lookup cannot rebind. Non-public = v4 0/8, 10/8,
  100.64/10 CGNAT, 127/8, 169.254/16, 172.16/12,
  192.168/16, 224/4, 240/4; v6 `::`, `::1`,
  `::ffff:0:0/96`, fc00::/7, fe80::/10, fec0::/10,
  ff00::/8. Loopback literals are exact-match only
  (`localhost`, `127.0.0.1`, `::1`,
  `0:0:0:0:0:0:0:1`, emulator `10.0.2.2`) — spoofed
  `127.0.0.1.attacker.example` never matches.
  `parseHttpUri`: http(s) only, non-blank host, no
  userinfo, port 1..65535. `requireHttpsOrLoopback`:
  cleartext only for exact loopback.
  `isExplicitLocalUrl` scopes local policy strictly
  from user-entered grid URL literals.
- Both HTTP transports disable automatic redirects
  and loop manually: statuses 301/302/303/307/308
  with non-blank Location, max 5 hops, each hop
  validated (no https→http downgrade, no cross-host
  or cross-scheme POST, target policy-checked),
  Authorization + Cookie stripped on cross-host hops,
  303 and 301/302-POST become GET with body dropped,
  307/308 preserve method/body. Raw-socket TLS sets
  endpoint identification `HTTPS`.
- Login: initial URL must pass
  `requireHttpsOrLoopback`; `indeterminate` `next_url`
  and `/get_grid_info` `<login>` overrides pass
  `validateLoginRedirectTarget` — same registrable
  domain (36-entry multi-label public-suffix table,
  e.g. co.uk), no downgrade/userinfo, no non-public
  target unless the initial URL already targets that
  local host, DNS any-non-public blocks, unknown DNS
  defers; failure is `LoginFailure("redirect_blocked")`
  with no credentials in the detail. Login loop stays
  `repeat(4)`. OSgrid + Kitely login/splash/grid-info
  URLs upgraded http→https; `Grid.LOCAL` stays
  `http://127.0.0.1:9000/`.
- Caps: seed URL validated (unresolved host deferred),
  returned capability URLs filtered by `isUrlAllowed`.
  Circuit: unresolved UDP address blocked, resolved
  address validated at construction; ViewerSession
  re-validates child/teleport IPs before switching.
- ViewerHost: policy is dynamic, set per grid at login
  (`Grid.LOCAL` or custom + explicitly-local login URL
  → ALLOW_LOCAL, else PUBLIC_ONLY); grid-info fetch
  and custom-grid probe build a transport scoped the
  same way from the (normalized) URL.
- Splash: first valid https candidate wins
  (`selectHttpsSplashUrl`), WebView navigation blocked
  unless https, mixed content NEVER_ALLOW.
  Manifest drops `usesCleartextTraffic=true` for a
  network-security-config with cleartext off; debug
  config re-allows only 127.0.0.1/localhost/10.0.2.2.

## Linux translation (D-C469-1..6)

- D-C469-1 policy: Qt-free
  `include/linkpoint_linux/EndpointPolicy.h` carries
  the exact ranges, literal rules, URI strictness,
  redirect-hop and login-redirect validation, caps
  filter, circuit check and splash selection. DNS is
  an injected resolver — the header never resolves
  and never opens a socket.
- D-C469-2 Qt wiring (when the HTTP surface lands):
  one `QNetworkAccessManager` per policy scope with
  `ManualRedirectPolicy`, hops re-validated through
  this header before following, Authorization/Cookie
  stripped cross-host, `QSslSocket` peer verification
  with hostname check (never `ignoreSslErrors`).
  QNAM resolves internally, so true pinning needs a
  validated-address connect (custom socket / base
  .so transport); until then resolve-validate-then-
  request is the honest interim and the rebinding
  window is recorded, not hidden.
- D-C469-3 desktop parameters: mouse+keyboard,
  multi-window; policy scope is per grid/session, not
  per window; custom-grid entry in the login dialog
  decides ALLOW_LOCAL from the typed URL exactly as
  `gridAllowsLocal`; a blocked redirect surfaces as a
  login error dialog naming the host, never the
  password. The existing `src/LoginDialog.cpp`
  default `http://127.0.0.1:9000/` stays valid
  (exact loopback).
- D-C469-4 login/caps/circuit: login POST redirects
  are the indeterminate loop above (same-site rule),
  distinct from transport 3xx; capability URLs from
  an untrusted seed are filtered before use; UDP
  circuit targets are validated before socket
  creation in the base .so / session layer.
- D-C469-5 cleartext: no Android manifest on Linux;
  the equivalent is policy-level — cleartext http
  only to exact loopback (release), debug builds may
  add 127.0.0.1/localhost; the emulator `10.0.2.2`
  exception is pinned in the contract for parity but
  has no desktop meaning and is not wired.
- D-C469-6 contract-only honestly: `src/` has only
  LoginDialog/SessionController/main — no Qt HTTP,
  WebView or circuit surface, no Qt6 on this VM, no
  Qt build claimed. Base untouched (U-67).

## Catch-up

Qt6 QNAM transport with manual-redirect validation +
validated-address pinning, login-dialog custom-grid
policy scoping, splash WebEngine https-only +
mixed-content block, base .so circuit/caps wiring,
live OpenSim login leg under ALLOW_LOCAL.
