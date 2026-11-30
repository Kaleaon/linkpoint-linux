# Verification record — Linkpoint Linux, mirror cycle 1 (Nov 30, 2026)

All checks below ran on this VM (Linux x86_64). Nothing is claimed
that did not run. Disk: 55 GB free at cycle start (the floor) and at
cycle end — nothing was downloaded, cloned or installed.

## 1. Login harness (C++ / C ABI call shape) — VERIFIED

Command (from the repo root):

```
g++ -std=c++17 -Iinclude tools/login_harness.cpp \
    tools/linkpoint_base_stub.cpp -o build/login_harness
./build/login_harness
```

Output:

```
lp_base_version: 0.1.0-stub
login failed (expected against the stub): code=base_not_linked error=linkpoint-base shared library not linked (stub)
```

Exit 0. This proves the header, the `LpLoginRequest` construction
(grid / username / password / start / device id / platform "Linux")
and the `lp_login` / `lp_logout` call shape compile, link and run.
It proves nothing about a real login — the stub never touches the
network, by design. The same harness binary shape performs the real
login once the base exports the ABI (see `docs/C-ABI-CONTRACT.md`).

CMake configure also ran clean (`cmake -S . -B build-cmake`):
the Qt app target is skipped with the honest message "Qt 6 not found
(Qt proof pending)" and the `login_harness` target is configured.

## 2. Base login hashing on linuxX64 (kotlinc-native) — VERIFIED

The base's own `Digests` implementation — the exact pure-Kotlin
MD5/SHA-256 the login password hash (`"$1$"` + MD5 hex) and the
`mac` / `id0` / `viewer_digest` fields use — compiled for linuxX64
with the local kotlinc-native 2.4.21 and ran green against the
published known-answer vectors copied from linkpoint-base
`DigestsTest` (RFC 1321 MD5 suite incl. the million-`a` case, FIPS
180-4 SHA-256 examples). Source: `tools/LoginLogicCheck.kt`.

Command:

```
kotlinc-native -produce program -target linux_x64 -o login_logic_check \
    tools/LoginLogicCheck.kt \
    <base-seed>/src/commonMain/kotlin/app/linkpoint/core/digest/Digests.kt
./login_logic_check.kexe
```

Result: 12/12 PASS, `ALL CHECKS PASSED`, including the login-hash
shape check `"$1$" + md5Hex("password")`, whose MD5 half was
independently cross-checked with system `md5sum`:
`5f4dcc3b5aa765d61d8327deb882cf99`.

Scope note: this verifies the hashing, not `LoginClient` itself.
`Login.kt` cannot compile standalone here — it needs the
kotlinx-datetime and kotlinx-coroutines klibs, which are not cached
on this VM and cannot be downloaded at the disk floor. The full
`LoginClient.login` path (XML-RPC against the local OpenSim) is
therefore verified only once the base linuxX64 library build exists;
the hashing it depends on is now proven on this target.

## 3. Local OpenSim reachability — grid answers

`curl http://127.0.0.1:9000/` returns HTTP 404. That is the expected
answer from a grid server on `/` (not a web page): something is
listening on the login port. No login was attempted — there is no
real `.so` to log in with yet.

## 4. Not verified (pending, labelled in code and docs)

- **Qt 6 build** of `src/main.cpp`, `LoginDialog.cpp`,
  `SessionController.cpp`: no Qt 6 on this VM; install from the
  distro on a dev machine. No Qt compile has been run.
- **Base `.so` link**: linkpoint-base exports no C ABI yet.
- **Live login** against the local OpenSim: waits on the `.so` link.
- **Filament / 3D view**: next milestone, not this cycle.
