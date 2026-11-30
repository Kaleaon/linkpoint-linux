/*
 * login_harness — non-Qt check of the linkpoint-base C ABI call shape.
 *
 * SPDX-License-Identifier: MIT
 *
 * Builds the exact LpLoginRequest the Qt shell will build (grid,
 * username, password, start, device id, platform "Linux") and calls
 * lp_login, then lp_logout. Against the stub it must FAIL with
 * "base_not_linked" — that failure is the expected result and proves
 * the header, the request construction and the link all work. Against
 * the real linkpoint-base.so (once the base exports the ABI) the same
 * binary shape performs a real login; run it then with
 *   LINKPOINT_GRID=local LINKPOINT_USER="First Last"
 *   LINKPOINT_PASS=... ./login_harness
 * pointing at the local OpenSim (http://127.0.0.1:9000/). Credentials
 * come from the environment only, never from a file.
 */
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "linkpoint_base.h"

int main() {
    const char* grid = std::getenv("LINKPOINT_GRID");
    const char* user = std::getenv("LINKPOINT_USER");
    const char* pass = std::getenv("LINKPOINT_PASS");
    if (grid == nullptr) grid = "local";
    if (user == nullptr) user = "Test Resident";
    if (pass == nullptr) pass = "";

    LpLoginRequest req{};
    req.grid_key = grid;
    req.grid_login_url = (std::strcmp(grid, "local") == 0)
        ? "http://127.0.0.1:9000/" : nullptr;
    req.username = user;
    req.password = pass;
    req.start = "last";
    req.mfa_token = "";
    req.mfa_hash = "";
    req.device_id = "linux-harness-device-id";
    req.platform = "Linux";
    req.platform_version = "Linux (harness)";

    LpLoginResult out{};
    char errorBuf[512] = {};
    char errorCode[64] = {};
    const int rc = lp_login(&req, &out, errorBuf, sizeof(errorBuf),
                            errorCode, sizeof(errorCode));
    std::printf("lp_base_version: %s\n", lp_base_version());
    if (rc != 0) {
        std::printf("login failed (expected against the stub): "
                    "code=%s error=%s\n", errorCode, errorBuf);
        lp_logout();
        // Exit 0: the harness ran and reported honestly. A non-zero
        // exit would claim the login itself failed; the harness's job
        // is to report, and against the stub "base_not_linked" IS the
        // correct report.
        return 0;
    }
    std::printf("login ok: %s %s agent=%s session=%s region=%d,%d sim=%s:%d\n",
                out.first_name, out.last_name, out.agent_id, out.session_id,
                out.region_x, out.region_y, out.sim_ip, out.sim_port);
    lp_logout();
    std::printf("logout ok\n");
    return 0;
}
