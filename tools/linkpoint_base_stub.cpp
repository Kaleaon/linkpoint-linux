/*
 * linkpoint_base STUB — for the login_harness link-check ONLY.
 *
 * SPDX-License-Identifier: MIT
 *
 * Implements include/linkpoint_base.h with functions that always fail
 * honestly (lp_login returns 1, "base not linked"). This exists so the
 * harness proves the ABI signatures compile, link and run — it NEVER
 * performs a login, never touches the network, and MUST NEVER SHIP.
 * The real implementation is the linkpoint-base linuxX64 shared
 * library, once the base exports this ABI (base-side work, not this
 * repo). Any test that passes against this stub proves the harness,
 * not the login.
 */
#include "linkpoint_base.h"

#include <cstring>

extern "C" {

int lp_login(const LpLoginRequest* request, LpLoginResult* out,
             char* error_buf, size_t error_buf_len,
             char* error_code, size_t error_code_len) {
    (void)request;
    (void)out;
    if (error_buf != nullptr && error_buf_len > 0) {
        const char* msg = "linkpoint-base shared library not linked (stub)";
        std::strncpy(error_buf, msg, error_buf_len - 1);
        error_buf[error_buf_len - 1] = '\0';
    }
    if (error_code != nullptr && error_code_len > 0) {
        const char* code = "base_not_linked";
        std::strncpy(error_code, code, error_code_len - 1);
        error_code[error_code_len - 1] = '\0';
    }
    return 1;
}

void lp_logout(void) {
    /* Stub: no session exists. */
}

const char* lp_base_version(void) {
    return LINKPOINT_BASE_ABI_VERSION "-stub";
}

} // extern "C"
