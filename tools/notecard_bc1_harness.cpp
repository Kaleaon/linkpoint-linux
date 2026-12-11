/*
 * notecard_bc1_harness — non-Qt check of the mirror-
 * cycle-425 BC-1 canonical notecard codec contract
 * (Dec 10, 2026: linkpoint-base ecf69357). Pure byte
 * functions computed FOR REAL by the stub; no session/
 * capability verb (D-C425-4). Base commonTest vectors
 * reproduced verbatim + differential vs c83 live encoder
 * and c354 superseded twin.
 */
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <string>
#include "linkpoint_base.h"
static int failures = 0, checks = 0;
static void ck(const char* n, long long got, long long want) {
    checks++; const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got %lld want %lld\n", got, want); failures++; }
}
static void cks(const char* n, const std::string& got,
                const std::string& want) {
    checks++; const int ok = got == want;
    std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", n);
    if (!ok) { std::printf("      got [%s] want [%s]\n",
        got.c_str(), want.c_str()); failures++; }
}
static std::string enc(const std::string& body, LpStatus* st=nullptr) {
    char buf[8192]; size_t w = 0;
    LpStatus s = lp_notecard_bc1_encode(body.data(), body.size(),
                                        buf, sizeof buf, &w);
    if (st) *st = s;
    return s == LP_OK ? std::string(buf, w) : std::string();
}
static std::string ext(const std::string& asset, LpStatus* st=nullptr) {
    char buf[8192]; size_t w = 0;
    LpStatus s = lp_notecard_bc1_extract(asset.data(), asset.size(),
                                         buf, sizeof buf, &w);
    if (st) *st = s;
    return s == LP_OK ? std::string(buf, w) : std::string();
}
static const char* kHead =
    "Linden text version 2\n{\nLLEmbeddedItems version 1\n"
    "{\ncount 0\n}\nText length ";
int main() {
    /* Constants / canonical rule */
    ck("asset type 7", LP_NOTECARD_BC1_ASSET_TYPE, 7);
    ck("asset type == c83", LP_NOTECARD_BC1_ASSET_TYPE,
       LP_INVENTORY_ASSET_NOTECARD);
    ck("version 2", LP_NOTECARD_BC1_VERSION, 2);
    cks("header prefix", LP_NOTECARD_BC1_HEADER_PREFIX,
        "Linden text version ");
    cks("embedded header", LP_NOTECARD_BC1_EMBEDDED_HEADER,
        "LLEmbeddedItems version 1");
    ck("encode no CR norm", LP_NOTECARD_BC1_ENCODE_NORMALIZES_CR, 0);
    ck("decode CRLF norm", LP_NOTECARD_BC1_DECODE_NORMALIZES_CRLF, 1);
    ck("dead twin superseded", LP_NOTECARD_BC1_DEAD_TWIN_SUPERSEDED, 1);
    cks("marker reused", LP_NOTECARD_TEXT_LENGTH_MARKER, "Text length ");
    cks("footer reused", LP_NOTECARD_FOOTER, "\n}\n");

    /* Encode byte shape */
    LpStatus st;
    cks("encode empty", enc("", &st),
        std::string(kHead) + "0\n\n}\n");
    ck("encode empty st", st, LP_OK);
    cks("encode ascii", enc("hello"),
        std::string(kHead) + "5\nhello\n}\n");
    cks("encode count 0 always", enc("x").substr(0, 62),
        "Linden text version 2\n{\nLLEmbeddedItems version 1\n{\ncount 0\n}\n");
    size_t sz = 0;
    ck("size st", lp_notecard_bc1_encoded_size(5, &sz), LP_OK);
    ck("size 5", (long long)sz, (long long)enc("hello").size());
    lp_notecard_bc1_encoded_size(0, &sz);
    ck("size 0", (long long)sz, (long long)enc("").size());
    lp_notecard_bc1_encoded_size(12345, &sz);
    ck("size digits", (long long)sz,
       (long long)(std::strlen(kHead) + 5 + 1 + 12345 + 3));
    ck("size null", lp_notecard_bc1_encoded_size(5, nullptr),
       LP_INVALID_ARGUMENT);
    /* CR pin (base test 5): encode does NOT normalize */
    const std::string cr = "Line A\r\nLine B\rLine C";
    cks("encode CR verbatim", enc(cr),
        std::string(kHead) + "21\n" + cr + "\n}\n");
    ck("CR body byte len", (long long)cr.size(), 21);
    cks("decode CRLF->LF lone CR kept", ext(enc(cr)),
        "Line A\nLine B\rLine C");
    /* Multi-byte: Text length is BYTE count (base test 1) */
    const std::string mb =
        "Caf\xc3\xa9 na\xc3\xafve \xe2\x80\x94 "
        "\xe6\x9d\xb1\xe4\xba\xac\xe3\x82\xbf\xe3\x83\xaf"
        "\xe3\x83\xbc \xe2\x80\x94 \xf0\x9f\x9a\x80\xe2\x9c\xa8\n"
        "Second line with } braces { inside body!";
    cks("multibyte roundtrip", ext(enc(mb)), mb);
    ck("multibyte textlen bytes",
       enc(mb).find("Text length " +
           std::to_string(mb.size()) + "\n") != std::string::npos, 1);
    ck("multibyte bytes > chars", mb.size() > 60, 1);
    /* NUL / braces in body: length-delimited */
    const std::string nul("a\0b}c{", 6);
    cks("NUL body roundtrip", ext(enc(nul)), nul);
    ck("NUL textlen 6",
       enc(nul).find("Text length 6\n") != std::string::npos, 1);
    cks("trailing NULs stripped on decode",
        ext(enc(std::string("ab\0\0", 4))), "ab");
    cks("body trailing LF kept", ext(enc("ab\n")), "ab\n");
    cks("body is footer lookalike", ext(enc("\n}\n")), "\n}\n");

    /* Differential: bc1 == c83 live encoder, byte-identical */
    const char* corpus[] = {"", "hello", "Line A\r\nLine B\rLine C",
        "caf\xc3\xa9", "} { }", "a\rb\nc\r\n"};
    for (int i = 0; i < 6; i++) {
        char buf[8192];
        ck("diff c83 rc", lp_notecard_encode_linden(
            corpus[i], std::strlen(corpus[i]), buf, sizeof buf), 0);
        char name[64]; std::snprintf(name, sizeof name,
                                     "diff c83 bytes %d", i);
        cks(name, enc(corpus[i]), buf);
    }
    /* Differential: bc1 != c354 dead twin exactly on CR */
    {
        char buf[8192]; size_t w = 0;
        ck("twin rc", lp_notecard_encode_linden_v2(
            cr.c_str(), buf, sizeof buf, &w), LP_OK);
        ck("twin differs on CR",
           std::string(buf, w) != enc(cr), 1);
        ck("twin normalized len 20",
           std::string(buf, w).find("Text length 20\n") !=
               std::string::npos, 1);
        ck("twin same without CR",
           lp_notecard_encode_linden_v2("plain\ntext", buf,
               sizeof buf, &w) == LP_OK &&
           std::string(buf, w) == enc("plain\ntext"), 1);
    }
    /* Differential extract vs c83/c354 on valid UTF-8 */
    {
        const std::string wire = enc(mb);
        char buf[8192]; size_t w = 0;
        ck("diff extract c83 rc", lp_notecard_extract_body_text(
            reinterpret_cast<const uint8_t*>(wire.data()),
            wire.size(), buf, sizeof buf), 0);
        cks("diff extract c83", ext(wire), buf);
        ck("diff extract c354 rc", lp_notecard_extract_linden_v2(
            wire.data(), wire.size(), buf, sizeof buf, &w), LP_OK);
        cks("diff extract c354", ext(wire), std::string(buf, w));
    }

    /* Base test 2: embedded items, nested braces */
    {
        const std::string body = "Rules of the region:\n1. Be kind.\n2. Have fun!";
        const std::string header =
            "Linden text version 2\n{\nLLEmbeddedItems version 1\n"
            "{\ncount 1\n{\next char index 0\ninv_item\t0\n\t{\n"
            "\titem_id\t11111111-2222-3333-4444-555555555555\n"
            "\tname\tEmbedded Landmark|\n\t}\n}\n}\nText length " +
            std::to_string(body.size()) + "\n";
        cks("embedded items", ext(header + body + "\n}\n"), body);
    }
    /* Embedded Text length at depth>=2 never matches */
    {
        const std::string wire =
            "Linden text version 2\n{\nLLEmbeddedItems version 1\n"
            "{\ncount 1\n{\nText length 3\nxyz\n}\n}\n"
            "Text length 4\nreal\n}\n";
        cks("depth2 marker ignored", ext(wire), "real");
    }
    /* Base test 3: CRLF wire + empty, version 1 */
    cks("empty v1 CRLF",
        ext("Linden text version 1\r\n{\r\nText length 0\r\n}\r\n"), "");
    {
        const std::string b = "Line A\r\nLine B";
        const std::string wire =
            "Linden text version 2\r\n{\r\nLLEmbeddedItems version 1\r\n"
            "{\r\ncount 0\r\n}\r\nText length " +
            std::to_string(b.size()) + "\r\n" + b + "\r\n}\r\n";
        cks("CRLF wire", ext(wire), "Line A\nLine B");
    }
    /* Base test 4: BOM + plain fallback */
    cks("BOM plain fallback",
        ext(std::string("\xef\xbb\xbf") +
            "Plain OpenSim text asset \xe2\x80\x94 "
            "\xd0\xbf\xd1\x80\xd0\xb8\xd0\xb2\xd0\xb5\xd1\x82!"),
        "Plain OpenSim text asset \xe2\x80\x94 "
        "\xd0\xbf\xd1\x80\xd0\xb8\xd0\xb2\xd0\xb5\xd1\x82!");
    cks("plain no header", ext("just text\r\nmore"), "just text\nmore");
    cks("empty asset", ext(""), "");
    cks("BOM only", ext("\xef\xbb\xbf"), "");
    cks("leading hws kept in fallback", ext("  plain"), "  plain");
    cks("leading hws before header",
        ext(" \t" + enc("body")), "body");
    cks("partial BOM not skipped",
        ext(std::string("\xef\xbb") + "x"),
        "\xef\xbf\xbdx");
    /* No Text length -> whole input cleaned, header incl. */
    {
        const std::string wire = "Linden text version 2\n{\ncount 0\n}\n";
        cks("no text length fallback", ext(wire), wire);
    }
    /* Clamp / negative / sign / trim / overflow (Kotlin) */
    cks("oversize clamp",
        ext(std::string(kHead) + "999\nabc"), "abc");
    cks("negative -> empty",
        ext(std::string(kHead) + "-5\nabc\n}\n"), "");
    cks("plus sign ok",
        ext(std::string(kHead) + "+3\nabc\n}\n"), "abc");
    cks("spaces trimmed",
        ext(std::string(kHead) + "  3  \nabc\n}\n"), "abc");
    cks("tab before marker",
        ext("Linden text version 2\n{\n\tText length 3\nabc\n}\n"),
        "abc");
    cks("junk length keeps scanning",
        ext("Linden text version 2\n{\nText length abc\n"
            "Text length 3\nxyz\n}\n"), "xyz");
    cks("overflow length keeps scanning",
        ext("Linden text version 2\n{\nText length 9999999999\n"
            "Text length 3\nxyz\n}\n"), "xyz");
    cks("int max clamp",
        ext(std::string(kHead) + "2147483647\nabc"), "abc");
    cks("length no trailing LF fallback",
        ext("Linden text version 2\n{\nText length 3"),
        "Linden text version 2\n{\nText length 3");
    cks("short body exact", ext(std::string(kHead) + "2\nabcd"), "ab");
    cks("zero length", ext(std::string(kHead) + "0\nabcd"), "");
    /* Malformed UTF-8 -> U+FFFD (D-C425-3) */
    cks("invalid 0xFF", ext(std::string("a\xff""b")),
        "a\xef\xbf\xbd""b");
    cks("lone continuation", ext(std::string("\x80")),
        "\xef\xbf\xbd");
    cks("truncated seq", ext(std::string("x\xc3")),
        "x\xef\xbf\xbd");
    cks("valid 4-byte kept", ext("\xf0\x9f\x9a\x80"),
        "\xf0\x9f\x9a\x80");
    /* Buffer contract */
    {
        char buf[16]; size_t w = 0;
        ck("encode too small", lp_notecard_bc1_encode(
            "hello", 5, buf, 16, &w), LP_INVALID_ARGUMENT);
        ck("encode required reported", (long long)w,
           (long long)enc("hello").size());
        const std::string wire = enc("hello");
        ck("extract too small", lp_notecard_bc1_extract(
            wire.data(), wire.size(), buf, 4, &w),
            LP_INVALID_ARGUMENT);
        ck("extract required reported", (long long)w, 5);
        ck("encode null body", lp_notecard_bc1_encode(
            nullptr, 3, buf, sizeof buf, &w), LP_INVALID_ARGUMENT);
        char big[256];
        ck("encode null empty ok", lp_notecard_bc1_encode(
            nullptr, 0, big, sizeof big, &w), LP_OK);
        ck("extract null empty ok", lp_notecard_bc1_extract(
            nullptr, 0, buf, sizeof buf, &w), LP_OK);
        ck("extract null nonempty", lp_notecard_bc1_extract(
            nullptr, 3, buf, sizeof buf, &w), LP_INVALID_ARGUMENT);
        ck("encode null out", lp_notecard_bc1_encode(
            "x", 1, nullptr, 8, &w), LP_INVALID_ARGUMENT);
        ck("extract null written", lp_notecard_bc1_extract(
            "x", 1, buf, sizeof buf, nullptr), LP_INVALID_ARGUMENT);
        ck("encode zero out_len", lp_notecard_bc1_encode(
            "x", 1, buf, 0, &w), LP_INVALID_ARGUMENT);
        /* exact fit: size+1 */
        char exact[256]; size_t need = 0;
        lp_notecard_bc1_encoded_size(5, &need);
        ck("exact fit ok", lp_notecard_bc1_encode(
            "hello", 5, exact, need + 1, &w), LP_OK);
        ck("exact fit written", (long long)w, (long long)need);
        ck("one short fails", lp_notecard_bc1_encode(
            "hello", 5, exact, need, &w), LP_INVALID_ARGUMENT);
    }
    std::printf("%s: %d checks, %d failures\n",
        failures ? "FAIL" : "PASS", checks, failures);
    return failures ? 1 : 0;
}
