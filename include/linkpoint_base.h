/*
 * Linkpoint Viewer for Linux — C ABI contract for linkpoint-base.
 *
 * SPDX-License-Identifier: MIT
 *
 * This header is the CONTRACT the Linux shell calls. It declares the
 * login/session surface the shell needs, in the exact terms of the
 * shared core's commonMain login model
 * (linkpoint-base src/commonMain/kotlin/app/linkpoint/core/login/Login.kt):
 *
 *   - Grid: AGNI / ADITI / OSGRID / KITELY (+ local OpenSim, see below)
 *   - LoginRequest: grid, username ("First Last"), password, start,
 *     deviceId, platform = "Linux", platformVersion = distro string
 *   - LoginClient.hashPassword: "$1$" + MD5 hex; truncated to 16 chars
 *     ONLY for Second Life login servers, never for OpenSim grids
 *     (a >16-char OpenSim password hashed truncated is rejected "key")
 *   - LoginClient.parseName: first/last split on space, dot or underscore;
 *     a lone name gets last name "Resident"
 *   - LoginFailure codes: mfa_required, bad_credentials,
 *     already_logged_in, terms, update_required, critical_message,
 *     account_disabled, mfa_failed, login_failed
 *   - LoginResult: agentId, sessionId, secureSessionId, circuitCode,
 *     simIp, simPort, seedCapability, first/last name, regionX/Y,
 *     message, mfaHash, firstLogin
 *
 * STATUS (Nov 30, 2026): the base does NOT yet export these symbols.
 * linkpoint-base declares the linuxX64() target and its shared sources
 * were compile-verified for linuxX64 on Nov 28, 2026 (a self-checking
 * tester ran green), but no @CName exports exist yet, so there is no
 * generated C header and no linkpoint-base.so to link against. The
 * functions below are therefore a TARGET CONTRACT: the base-side export
 * (WORK-QUEUE, owned by the base sessions — NOT this repo, per the
 * repo rule) must provide exactly these signatures, and this shell's
 * SessionController calls exactly these signatures. Until the export
 * lands, the shell builds against tools/linkpoint_base_stub.cpp, a
 * labelled stub that exists ONLY so the harness link-checks; it never
 * performs a login and must never ship.
 *
 * Nothing in this header invents protocol behaviour: every field and
 * rule above is copied from Login.kt / the official-viewer-governed
 * login flow it implements.
 */

#ifndef LINKPOINT_BASE_H
#define LINKPOINT_BASE_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdint.h>

/* Version of the shared core this header was written against. */
#define LINKPOINT_BASE_ABI_VERSION "0.1.0"

/* ---- Grids ------------------------------------------------------- */
/* Keys match LoginClient.Grid.key. The local-OpenSim entry is the
 * development grid every platform uses for sandbox verification:
 * the local OpenSim ("Linkpoint Test") at http://127.0.0.1:9000/. */
#define LP_GRID_AGNI   "agni"    /* Second Life (Main Grid) */
#define LP_GRID_ADITI  "aditi"   /* Second Life Beta */
#define LP_GRID_OSGRID "osgrid"  /* OSgrid (OpenSim) */
#define LP_GRID_KITELY "kitely"  /* Kitely (OpenSim) */
#define LP_GRID_LOCAL  "local"   /* Local OpenSim, http://127.0.0.1:9000/ */

/* ---- Login -------------------------------------------------------- */

typedef struct LpLoginRequest {
    const char* grid_key;          /* one of LP_GRID_* above */
    const char* grid_login_url;    /* override; NULL = built-in URL for grid_key.
                                      Local OpenSim: "http://127.0.0.1:9000/" */
    const char* username;          /* "First Last", "first.last", or one name */
    const char* password;          /* plaintext; hashed inside the base */
    const char* start;             /* "last" (default), "home", or "uri:Region&x&y&z" */
    const char* mfa_token;         /* "" when none */
    const char* mfa_hash;          /* "" when none */
    const char* device_id;         /* random per-install id; hashed, never sent raw */
    const char* platform;          /* "Linux" on this shell */
    const char* platform_version;  /* distro string, e.g. "Ubuntu 24.04" */
} LpLoginRequest;

typedef struct LpLoginResult {
    char agent_id[64];
    char session_id[64];
    char secure_session_id[64];
    int32_t circuit_code;
    char sim_ip[64];
    int32_t sim_port;
    char seed_capability[512];
    char first_name[128];
    char last_name[128];
    int32_t region_x;
    int32_t region_y;
    char message[512];
    char mfa_hash[256];
    int32_t first_login; /* 1 / 0 / -1 when the grid does not send it */
    char inventory_root_id[64];
} LpLoginResult;

/*
 * lp_login — perform the XML-RPC login_to_simulator call and return the
 * parsed result. Blocks until the grid answers (call from a worker
 * thread; the Qt shell does). Returns 0 on success and fills `out`.
 * On failure returns non-zero, fills `error_buf` with a human-readable
 * message, and `error_code` (when non-NULL) with the LoginFailure code
 * ("bad_credentials", "mfa_required", ...). Never invents a result:
 * a transport failure is reported, not papered over.
 */
int lp_login(const LpLoginRequest* request, LpLoginResult* out,
             char* error_buf, size_t error_buf_len,
             char* error_code, size_t error_code_len);

/* lp_logout — end the session on the grid (best effort) and release
 * the session handle. Safe to call with NULL (no-op). */
void lp_logout(void);

/* lp_base_version — the shared core's version string ("0.1.0"). */
const char* lp_base_version(void);

#ifdef __cplusplus
}
#endif

#endif /* LINKPOINT_BASE_H */
