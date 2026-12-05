/*
 * signer_gate_harness — non-Qt check of the signer-match gate
 * surface (mirror cycle 183, Dec 5, 2026).
 *
 * Sources pinned via the GitHub API (PAT route) at
 * Linkpoint-Android remote main, commit 76a562ab
 * "feat(update): signer-match gate before install (TeleFlip
 * parity)" (2026-12-05T17:00:01Z; parent 24c0ee3d, +204/-1,
 * 3 files; ancestor of remote head 591704cf):
 *   update/UpdateSigner.kt        (new, +98)
 *   update/UpdateController.kt    (+15/-1 — the gate call)
 *   update/UpdateSignerTest.kt    (new, +91, 7 tests)
 * The commit JSON (object + full patches) is saved in goal
 * hidden_files scratch-c183-linux/commit-76a562ab.json.
 * Every vector below is transcribed from those files;
 * nothing is invented.
 *
 * The stub has NO SHA-256 (same standing as the cycle-73
 * diagnostics fingerprint and the U76 download-verify
 * SHA-256 half), so the digest functions fail honestly as
 * LP_NOT_LINKED — section A verifies exactly that, for
 * every one of the 7 trunk vectors' inputs, plus the
 * argument-validation edges. The 7 vectors' EXPECTED
 * outcomes are verified for real in section B against a
 * harness-local SHA-256 oracle: the oracle lives ONLY in
 * this file (test-only — never in the stub, never in the
 * header); the real SHA-256 belongs to the base .so, and
 * when it lands, section A's calls return the section B
 * outcomes instead of LP_NOT_LINKED. The oracle itself is
 * pinned by the two public SHA-256 vectors (empty input
 * and "abc") before it is trusted for the set comparison.
 * The gate rule (failure message + proceed/delete
 * decision) is pure string/logic and is computed FOR REAL
 * by the stub — section C.
 *
 * Traps this harness pins (do not "fix" them):
 * - an empty side NEVER matches — not even both-empty;
 * - a subset or superset NEVER matches, only the equal
 *   SET of digests;
 * - order does not matter and duplicates collapse;
 * - the gate is fail-closed and never throws: any read
 *   failure is a mismatch (delete + Failed), never an
 *   exception and never an install;
 * - the failure message is the trunk's verbatim
 *   plain-language string, not an installer error code;
 * - there is NO Android API split here: no
 *   GET_SIGNING_CERTIFICATES / GET_SIGNATURES, no
 *   PackageManager — the Linux signing-identity reader
 *   is the future updater's work (see
 *   docs/SIGNER-GATE-PARAMETERS.md §3); no .deb / .rpm /
 *   AppImage verifier is invented.
 *
 * SPDX-License-Identifier: MIT
 */
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static void check_str(const char* name, const char* got, const char* want) {
    checks++;
    int ok = got != nullptr && want != nullptr && std::strcmp(got, want) == 0;
    std::printf("  [%s] %s (got \"%s\", want \"%s\")\n",
                ok ? "ok" : "FAIL", name,
                got != nullptr ? got : "<null>",
                want != nullptr ? want : "<null>");
    if (!ok) failures++;
}

/* ---- SHA-256 oracle (TEST ONLY) ---------------------------------- */
/* A straight FIPS 180-4 implementation used ONLY to verify the
 * expected outcomes of the trunk's 7 vectors inside this
 * harness. It is not the base's SHA-256 and it never leaves
 * this file. Pinned first by the two public known vectors
 * (empty input, "abc") in section B before any set
 * comparison trusts it. */
namespace oracle {

static const uint32_t k[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
    0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
    0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
    0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
    0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
    0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
    0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
    0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
    0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u,
};

static uint32_t rotr(uint32_t x, int n) {
    return (x >> n) | (x << (32 - n));
}

/* Lower-case hex SHA-256 of `data` (len bytes). */
static std::string sha256_hex(const uint8_t* data, size_t len) {
    uint32_t h[8] = { 0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
                      0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u };
    std::vector<uint8_t> msg(data, data + len);
    const uint64_t bit_len = static_cast<uint64_t>(len) * 8u;
    msg.push_back(0x80);
    while (msg.size() % 64 != 56) msg.push_back(0);
    for (int i = 7; i >= 0; i--)
        msg.push_back(static_cast<uint8_t>((bit_len >> (i * 8)) & 0xffu));
    for (size_t off = 0; off < msg.size(); off += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; i++)
            w[i] = (static_cast<uint32_t>(msg[off + i * 4]) << 24) |
                   (static_cast<uint32_t>(msg[off + i * 4 + 1]) << 16) |
                   (static_cast<uint32_t>(msg[off + i * 4 + 2]) << 8) |
                   static_cast<uint32_t>(msg[off + i * 4 + 3]);
        for (int i = 16; i < 64; i++) {
            const uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^
                                (w[i - 15] >> 3);
            const uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^
                                (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3];
        uint32_t e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; i++) {
            const uint32_t s1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            const uint32_t ch = (e & f) ^ (~e & g);
            const uint32_t t1 = hh + s1 + ch + k[i] + w[i];
            const uint32_t s0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            const uint32_t t2 = s0 + maj;
            hh = g; g = f; f = e; e = d + t1;
            d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d;
        h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }
    static const char hexd[] = "0123456789abcdef";
    std::string out;
    for (int i = 0; i < 8; i++)
        for (int s = 28; s >= 0; s -= 4)
            out += hexd[(h[i] >> s) & 0xfu];
    return out;
}

/* The trunk's signaturesMatch, over the oracle digest:
 * true only when both sides are non-empty and the SETS of
 * digests are equal. */
static bool signatures_match(const std::vector<std::string>& installed,
                             const std::vector<std::string>& apk) {
    if (installed.empty() || apk.empty()) return false;
    std::set<std::string> a, b;
    for (const auto& s : installed)
        a.insert(sha256_hex(reinterpret_cast<const uint8_t*>(s.data()),
                            s.size()));
    for (const auto& s : apk)
        b.insert(sha256_hex(reinterpret_cast<const uint8_t*>(s.data()),
                            s.size()));
    return a == b;
}

} /* namespace oracle */

static LpSignatureBytes sig(const char* s) {
    LpSignatureBytes b;
    b.bytes = reinterpret_cast<const uint8_t*>(s);
    b.len = std::strlen(s);
    return b;
}

int main() {
    char hex[65];

    /* ---- A: every contract call fails honestly vs the stub. ---- */
    std::printf("A stub behaviour (LP_NOT_LINKED, no SHA-256 in stub)\n");
    check("A-1 sha256_hex(\"\") fails honestly",
          lp_update_sha256_hex(nullptr, 0, hex, sizeof(hex)) == LP_NOT_LINKED);
    check("A-1 sha256_hex(\"abc\") fails honestly",
          lp_update_sha256_hex(reinterpret_cast<const uint8_t*>("abc"), 3,
                               hex, sizeof(hex)) == LP_NOT_LINKED);
    {
        const LpSignatureBytes key_a[1] = { sig("linkpoint-key") };
        const LpSignatureBytes key_b[1] = { sig("someone-elses-key") };
        const LpSignatureBytes ab[2] = { sig("key-a"), sig("key-b") };
        const LpSignatureBytes ba[2] = { sig("key-b"), sig("key-a") };
        const LpSignatureBytes a_dup[2] = { sig("key-a"), sig("key-a") };
        int32_t out = -1;
        check("A-2 identical signer fails honestly",
              lp_update_signatures_match(key_a, 1, key_a, 1, &out) ==
                  LP_NOT_LINKED);
        check("A-3 different signer fails honestly",
              lp_update_signatures_match(key_a, 1, key_b, 1, &out) ==
                  LP_NOT_LINKED);
        check("A-4 order-insensitive multi-signer fails honestly",
              lp_update_signatures_match(ab, 2, ba, 2, &out) ==
                  LP_NOT_LINKED);
        check("A-5 subset fails honestly",
              lp_update_signatures_match(key_a, 1, ab, 2, &out) ==
                  LP_NOT_LINKED);
        check("A-5 superset fails honestly",
              lp_update_signatures_match(ab, 2, key_a, 1, &out) ==
                  LP_NOT_LINKED);
        check("A-6 empty installed fails honestly",
              lp_update_signatures_match(nullptr, 0, key_a, 1, &out) ==
                  LP_NOT_LINKED);
        check("A-6 empty apk fails honestly",
              lp_update_signatures_match(key_a, 1, nullptr, 0, &out) ==
                  LP_NOT_LINKED);
        check("A-6 both empty fails honestly",
              lp_update_signatures_match(nullptr, 0, nullptr, 0, &out) ==
                  LP_NOT_LINKED);
        check("A-7 duplicate certificates fail honestly",
              lp_update_signatures_match(a_dup, 2, key_a, 1, &out) ==
                  LP_NOT_LINKED);
    }
    {
        int32_t out = -1;
        check("A-8 apk gate fails honestly (no signing reader)",
              lp_update_apk_matches_installed_signer(
                  "/tmp/linkpoint-update.pkg", &out) == LP_NOT_LINKED);
        check("A-8 apk gate on empty path fails honestly",
              lp_update_apk_matches_installed_signer("", &out) ==
                  LP_NOT_LINKED);
    }
    /* ---- A-ERR: argument validation ---- */
    check("A-ERR-1 sha256 NULL bytes with len > 0 -> INVALID_ARGUMENT",
          lp_update_sha256_hex(nullptr, 3, hex, sizeof(hex)) ==
              LP_INVALID_ARGUMENT);
    check("A-ERR-1 sha256 NULL out -> INVALID_ARGUMENT",
          lp_update_sha256_hex(reinterpret_cast<const uint8_t*>("abc"), 3,
                               nullptr, sizeof(hex)) == LP_INVALID_ARGUMENT);
    check("A-ERR-1 sha256 out below 65 bytes -> INVALID_ARGUMENT",
          lp_update_sha256_hex(reinterpret_cast<const uint8_t*>("abc"), 3,
                               hex, 64) == LP_INVALID_ARGUMENT);
    {
        const LpSignatureBytes key_a[1] = { sig("key-a") };
        const LpSignatureBytes null_entry[1] = { { nullptr, 3 } };
        int32_t out = -1;
        check("A-ERR-2 NULL installed with count > 0 -> INVALID_ARGUMENT",
              lp_update_signatures_match(nullptr, 1, key_a, 1, &out) ==
                  LP_INVALID_ARGUMENT);
        check("A-ERR-2 NULL out -> INVALID_ARGUMENT",
              lp_update_signatures_match(key_a, 1, key_a, 1, nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("A-ERR-2 negative count -> INVALID_ARGUMENT",
              lp_update_signatures_match(key_a, -1, key_a, 1, &out) ==
                  LP_INVALID_ARGUMENT);
        check("A-ERR-2 NULL entry bytes with len > 0 -> INVALID_ARGUMENT",
              lp_update_signatures_match(null_entry, 1, key_a, 1, &out) ==
                  LP_INVALID_ARGUMENT);
        check("A-ERR-3 gate NULL path -> INVALID_ARGUMENT",
              lp_update_apk_matches_installed_signer(nullptr, &out) ==
                  LP_INVALID_ARGUMENT);
        check("A-ERR-3 gate NULL out -> INVALID_ARGUMENT",
              lp_update_apk_matches_installed_signer("/tmp/x.pkg", nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("A-ERR-4 failure message NULL out -> 0",
              lp_update_signer_gate_failure_message(nullptr, 64) == 0);
        check("A-ERR-4 gate decision NULL out -> -1",
              lp_update_signer_gate_decision(1, nullptr) == -1);
    }

    /* ---- B: the 7 trunk vectors' EXPECTED outcomes (oracle). ---- */
    std::printf("B trunk vectors, expected outcomes (harness oracle)\n");
    check_str("B-1 sha256 of empty input is the known vector",
              oracle::sha256_hex(nullptr, 0).c_str(),
              "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    check_str("B-1 sha256 of \"abc\" is the known vector",
              oracle::sha256_hex(
                  reinterpret_cast<const uint8_t*>("abc"), 3).c_str(),
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    check("B-2 identical signer matches",
          oracle::signatures_match({ "linkpoint-key" }, { "linkpoint-key" }));
    check("B-3 different signer does not match",
          !oracle::signatures_match({ "linkpoint-key" },
                                    { "someone-elses-key" }));
    check("B-4 match is order-insensitive across multiple signers",
          oracle::signatures_match({ "key-a", "key-b" },
                                   { "key-b", "key-a" }));
    check("B-5 subset of signers does not match",
          !oracle::signatures_match({ "key-a" }, { "key-a", "key-b" }));
    check("B-5 superset of signers does not match",
          !oracle::signatures_match({ "key-a", "key-b" }, { "key-a" }));
    check("B-6 empty installed never matches",
          !oracle::signatures_match({}, { "key-a" }));
    check("B-6 empty apk never matches",
          !oracle::signatures_match({ "key-a" }, {}));
    check("B-6 both empty never matches",
          !oracle::signatures_match({}, {}));
    check("B-7 duplicate certificates collapse to the same set",
          oracle::signatures_match({ "key-a", "key-a" }, { "key-a" }));

    /* ---- C: the gate rule, computed for real by the stub. ---- */
    std::printf("C gate rule (pure, computed for real)\n");
    char msg[128];
    check_str("C-1 failure message is the trunk's verbatim string",
              (lp_update_signer_gate_failure_message(msg, sizeof(msg)) == 1)
                  ? msg
                  : "<write failed>",
              "The downloaded update isn't signed with Linkpoint's key, so it wasn't installed.");
    {
        char small[10];
        check("C-1 failure message too-small buffer -> 0",
              lp_update_signer_gate_failure_message(small, sizeof(small)) == 0);
        char exact[sizeof(LP_UPDATE_SIGNER_GATE_FAILURE_MSG)];
        check("C-1 failure message exact-size buffer -> 1",
              lp_update_signer_gate_failure_message(exact, sizeof(exact)) == 1 &&
              std::strcmp(exact, LP_UPDATE_SIGNER_GATE_FAILURE_MSG) == 0);
    }
    {
        int32_t out = -1;
        check("C-2 signer match proceeds to install",
              lp_update_signer_gate_decision(1, &out) == 1 && out == 1);
        check("C-2 signer mismatch deletes + fails",
              lp_update_signer_gate_decision(0, &out) == 1 && out == 0);
        check("C-2 any other value is fail-closed (delete + fail)",
              lp_update_signer_gate_decision(-7, &out) == 1 && out == 0);
    }

    std::printf("signer_gate_harness: %s (%d checks, %d failures)\n",
                failures == 0 ? "all stub checks passed (cycle 183 signer-gate "
                                "vectors: expected outcomes verified by the "
                                "harness oracle, contract calls fail honestly "
                                "vs the stub; no live leg — see docs)"
                              : "FAILURES",
                checks, failures);
    return failures == 0 ? 0 : 1;
}
