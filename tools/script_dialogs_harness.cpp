/*
 * script_dialogs_harness — non-Qt check of the linkpoint-base
 * C ABI script-dialog surface (design section 14; mirror cycle 37,
 * Dec 1, 2026: script dialogs, LANDED in Kaleaon/Linkpoint-Android
 * remote main da6e1b062 — ScriptDialog Low 190 decode +
 * ScriptDialogReply Low 191 builder, dialogs StateFlow queue cap 25
 * drop-oldest, !!llTextBox!! marker, 254-byte reply cap,
 * ScriptDialogCard in InfoScreens/Root).
 * F393.1 (mirror cycle 41): da6e1b062 pinned the WRONG numbers
 * (430/431); the official template says 190/191 (base
 * Wire.kt:126-127 agrees), corrected in the trunk at e4b7c70f.
 * This harness now asserts 190/191 — and that 430/431 stay
 * reserved as LargeGenericMessage / ObjectBypassModUpdate.
 *
 * SPDX-License-Identifier: MIT
 *
 * Calls every lp_script_dialog_* declaration in
 * include/linkpoint_base.h against the labelled stub and reports
 * what each returns. The mapping is pinned from the Android trunk
 * (read-only, do not modify it):
 *   core/.../net/Wire.kt — Msg.ScriptDialog = low(190),
 *     Msg.ScriptDialogReply = low(191); WireWriter / WireReader
 *     (little-endian ints, UUIDs 16 raw bytes MSB first, str1 =
 *     u8 length INCL. NUL + bytes, str2 = u16 LE length INCL.
 *     NUL + bytes). Low 430 is LargeGenericMessage, Low 431 is
 *     ObjectBypassModUpdate — never script-dialog numbers (F393.1).
 *   core/.../net/Messages.kt — Incoming.ScriptDialog decode
 *     (Data block, variable Buttons block, optional OwnerData
 *     block) + Messages.scriptDialogReply builder
 *   core/.../model/Models.kt — ScriptDialog model: TEXT_BOX_MARKER
 *     "!!llTextBox!!", MAX_REPLY_BYTES 254, textBoxIndex /
 *     isTextBox / visibleButtons
 *   core/.../ViewerSession.kt — dialogs queue (cap 25, oldest
 *     dropped, cleared on connect like offers), answerDialog /
 *     answerDialogText / dismissDialog
 *   core/.../ScriptDialogTest.kt — 9 tests, reproduced below with
 *     the same test names in the check labels (D1-D5 wire/model;
 *     the 4 fake-grid session tests are NOT reproducible here —
 *     they fail at the connect handshake in this VM sandbox, and
 *     this harness checks the queue verbs' honest stub behaviour
 *     instead)
 *
 * The PURE functions (decode, reply_build, the marker helpers)
 * are computed by the stub — wire bytes in, struct / wire bytes
 * out — so the harness checks the Android goldens against them.
 * The QUEUE verbs (count / at / answer / answer_text / dismiss)
 * are SESSION functions: every call fails honestly as
 * LP_NOT_LINKED (LP_INVALID_ARGUMENT for the argument errors the
 * stub can see without a queue: negative indices, NULL / empty /
 * overlong text). A caller that mistakes the stub's decode for a
 * live dialog is still wrong about every pixel: no simulator ever
 * sent anything, no queue ever holds a dialog, and no script ever
 * hears an answer through this surface.
 *
 * Against the real linkpoint-base.so (once the base exports the
 * ABI) the same binary shape exercises the real surface; run it
 * then after a login against the local OpenSim
 * (http://127.0.0.1:9000/) with a scripted object sending
 * llDialog / llTextBox:
 *   L1 decode leg: a two-button dialog and a text-box dialog
 *     arrive; the queue holds them in arrival order; OwnerData
 *     fills owner_id when the sim sends it.
 *   L2 answer leg: answering button 1 sends exactly one
 *     ScriptDialogReply (object, channel, index, label) and
 *     dequeues; a bad index answers nothing and keeps the dialog
 *     queued; no ChatFromViewer is ever sent.
 *   L3 text-box leg: empty text and 255-byte text are refused and
 *     stay queued; the typed text goes back as the marker button's
 *     label at the marker button's index.
 *   L4 dismiss + cap leg: dismissing sends nothing; 26 dialogs
 *     leave the 25 newest, oldest dropped.
 *
 * Traps this harness pins (do not "fix" them): the reply is
 * ScriptDialogReply ONLY — never ChatFromViewer; the label cap is
 * 254 UTF-8 BYTES (not chars, not 255); the queue cap is 25 with
 * the OLDEST dropped; the marker is a button label, not a flag —
 * a dialog with the marker among other buttons is still a text
 * box, and the marker is never offered as a choice; empty text is
 * not an answer; the owner name joins first + last with blank
 * parts dropped; a truncated body decodes as an error, never a
 * partial dialog; the wire ints are LITTLE-endian and the UUIDs
 * are MSB-first raw bytes.
 */
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;
static int checks = 0;

static void check(const char* name, int condition) {
    checks++;
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int near_double(double a, double b, double tol) {
    double d = a - b;
    if (d < 0) d = -d;
    return d <= tol;
}

/* ---- test-side wire writer (mirrors WireWriter, little-endian) ---- */
static uint8_t wbuf[4096];
static size_t wpos = 0;

static void w_reset(void) { wpos = 0; }

static int hex_val(char ch) {
    if (ch >= '0' && ch <= '9') return ch - '0';
    if (ch >= 'a' && ch <= 'f') return ch - 'a' + 10;
    if (ch >= 'A' && ch <= 'F') return ch - 'A' + 10;
    return -1;
}

/* Parse a 36-char hyphenated UUID into 16 raw bytes, MSB first. */
static int w_uuid_str(const char* s, uint8_t out16[16]) {
    if (std::strlen(s) != 36) return 0;
    int o = 0;
    for (int i = 0; i < 36; i++) {
        if (s[i] == '-') continue;
        int v = hex_val(s[i]);
        if (v < 0) return 0;
        if ((o & 1) == 0) out16[o / 2] = static_cast<uint8_t>(v << 4);
        else out16[o / 2] |= static_cast<uint8_t>(v);
        o++;
    }
    return o == 32;
}

static void w_uuid(const char* s) {
    uint8_t b[16];
    if (!w_uuid_str(s, b)) return;
    std::memcpy(wbuf + wpos, b, 16); wpos += 16;
}

static void w_u8(int v) { wbuf[wpos++] = static_cast<uint8_t>(v & 0xFF); }

static void w_u16le(int v) {
    wbuf[wpos++] = static_cast<uint8_t>(v & 0xFF);
    wbuf[wpos++] = static_cast<uint8_t>((v >> 8) & 0xFF);
}

static void w_s32le(int32_t v) {
    uint32_t u = static_cast<uint32_t>(v);
    for (int s = 0; s < 32; s += 8)
        wbuf[wpos++] = static_cast<uint8_t>((u >> s) & 0xFF);
}

/* str1: u8 length INCL. NUL + bytes + NUL. */
static void w_str1(const char* s) {
    size_t n = std::strlen(s);
    w_u8(static_cast<int>(n + 1));
    std::memcpy(wbuf + wpos, s, n); wpos += n;
    wbuf[wpos++] = 0;
}

/* str2: u16 LE length INCL. NUL + bytes + NUL. */
static void w_str2(const char* s) {
    size_t n = std::strlen(s);
    w_u16le(static_cast<int>(n + 1));
    std::memcpy(wbuf + wpos, s, n); wpos += n;
    wbuf[wpos++] = 0;
}

/* ---- test-side wire reader (mirrors WireReader, little-endian) ---- */
static const uint8_t* rbuf = nullptr;
static size_t rpos = 0;
static size_t rlen = 0;

static void r_reset(const uint8_t* b, size_t n) {
    rbuf = b; rpos = 0; rlen = n;
}

static int32_t r_s32le(void) {
    uint32_t v = static_cast<uint32_t>(rbuf[rpos]) |
                 (static_cast<uint32_t>(rbuf[rpos + 1]) << 8) |
                 (static_cast<uint32_t>(rbuf[rpos + 2]) << 16) |
                 (static_cast<uint32_t>(rbuf[rpos + 3]) << 24);
    rpos += 4;
    return static_cast<int32_t>(v);
}

static void r_uuid_str(char out37[37]) {
    static const char* hex = "0123456789abcdef";
    int o = 0;
    for (int i = 0; i < 16; i++) {
        if (i == 4 || i == 6 || i == 8 || i == 10) out37[o++] = '-';
        out37[o++] = hex[(rbuf[rpos + i] >> 4) & 0xF];
        out37[o++] = hex[rbuf[rpos + i] & 0xF];
    }
    out37[o] = '\0';
    rpos += 16;
}

static void r_str1(char* dest, size_t cap) {
    uint8_t n = rbuf[rpos++];
    size_t content = n > 0 ? n - 1 : 0;
    size_t keep = content < cap - 1 ? content : cap - 1;
    if (content > 0) std::memcpy(dest, rbuf + rpos, keep);
    dest[keep] = '\0';
    rpos += n;
}

static const char* OBJ_ID = "0b0b0b0b-0000-4000-8000-000000000002";
static const char* IMG_ID = "11111111-2222-4333-8444-555555555555";
static const char* OWNER_ID = "0c0c0c0c-0000-4000-8000-000000000003";
static const char* AGENT_ID = "aaaaaaaa-1111-4222-8333-444444444444";
static const char* SESSION_ID = "bbbbbbbb-2222-4333-8444-555555555555";

/* A ScriptDialog body in template order (the trunk test's dialogBody):
 * Data block, Buttons block, optional OwnerData block. */
static void build_dialog_body(const char** buttons, int nbuttons,
                              int channel, int with_owner,
                              const char* object_name,
                              const char* message) {
    w_reset();
    w_uuid(OBJ_ID);
    w_str1("Object"); w_str1("Owner");
    w_str1(object_name); w_str2(message);
    w_s32le(channel);
    w_uuid(IMG_ID);
    w_u8(nbuttons);
    for (int i = 0; i < nbuttons; i++) w_str1(buttons[i]);
    if (with_owner) {
        w_u8(1);
        w_uuid(OWNER_ID);
    }
}

int main() {
    /* ---- Pinned constants (F393.1: 190/191, NOT 430/431) ---- */
    check("ScriptDialog message number is 190",
          LP_SCRIPT_DIALOG_MSG == 190);
    check("ScriptDialogReply message number is 191",
          LP_SCRIPT_DIALOG_REPLY_MSG == 191);
    check("Low 430 is LargeGenericMessage, not a dialog",
          LP_LARGE_GENERIC_MESSAGE_MSG == 430);
    check("Low 431 is ObjectBypassModUpdate, not a dialog",
          LP_OBJECT_BYPASS_MOD_UPDATE_MSG == 431);
    check("max pending dialogs is 25",
          LP_SCRIPT_DIALOG_MAX_PENDING == 25);
    check("max reply bytes is 254",
          LP_SCRIPT_DIALOG_MAX_REPLY_BYTES == 254);
    check("text-box marker is \"!!llTextBox!!\"",
          std::strcmp(LP_SCRIPT_DIALOG_TEXT_BOX_MARKER,
                      "!!llTextBox!!") == 0);
    check("max buttons is 12 (LSL llDialog limit)",
          LP_SCRIPT_DIALOG_MAX_BUTTONS == 12);
    check("message max is 511 bytes (LSL: fewer than 512)",
          LP_SCRIPT_DIALOG_MESSAGE_MAX == 511);

    /* ---- D1 scriptDialogParses ---- */
    {
        const char* buttons[] = {"Open", "Close"};
        build_dialog_body(buttons, 2, -1234, 0, "Vendor Door", "Pick one");
        LpScriptDialog d;
        std::memset(&d, 0, sizeof(d));
        check("decode returns 0 for a well-formed body",
              lp_script_dialog_decode(wbuf, wpos, &d) == 0);
        check("object id decodes", std::strcmp(d.object_id, OBJ_ID) == 0);
        check("object name decodes",
              std::strcmp(d.object_name, "Vendor Door") == 0);
        check("owner name joins first + last",
              std::strcmp(d.owner_name, "Object Owner") == 0);
        check("message decodes", std::strcmp(d.message, "Pick one") == 0);
        check("channel decodes (-1234)", d.channel == -1234);
        check("image id decodes", std::strcmp(d.image_id, IMG_ID) == 0);
        check("button count is 2", d.button_count == 2);
        check("button 0 is \"Open\"",
              std::strcmp(d.buttons[0], "Open") == 0);
        check("button 1 is \"Close\"",
              std::strcmp(d.buttons[1], "Close") == 0);
        check("no owner id without the OwnerData block",
              d.owner_id[0] == '\0');
        check("no truncation flags on a well-formed body",
              d.buttons_truncated == 0 && d.message_truncated == 0);
        check("decode stamps received_at_ms = 0 (D-DLG-L3)",
              d.received_at_ms == 0);
    }

    /* ---- D2 scriptDialogParsesTheOwnerDataBlock ---- */
    {
        const char* buttons[] = {"OK"};
        build_dialog_body(buttons, 1, -1234, 1, "Vendor Door", "Pick one");
        LpScriptDialog d;
        std::memset(&d, 0, sizeof(d));
        check("decode with OwnerData returns 0",
              lp_script_dialog_decode(wbuf, wpos, &d) == 0);
        check("owner id decodes from the OwnerData block",
              std::strcmp(d.owner_id, OWNER_ID) == 0);
        check("buttons still decode with OwnerData",
              d.button_count == 1 &&
                  std::strcmp(d.buttons[0], "OK") == 0);
    }

    /* ---- D3 truncatedScriptDialogIsUnhandledNotACrash ---- */
    {
        uint8_t tiny[10];
        std::memset(tiny, 0, sizeof(tiny));
        LpScriptDialog d;
        check("10-byte body decodes as an error (truncated)",
              lp_script_dialog_decode(tiny, sizeof(tiny), &d) == 1);
        const char* buttons[] = {"Open", "Close"};
        build_dialog_body(buttons, 2, -1234, 0, "Vendor Door", "Pick one");
        check("body minus the last button label decodes as an error",
              lp_script_dialog_decode(wbuf, wpos - 2, &d) == 1);
        check("decode NULL body returns 1",
              lp_script_dialog_decode(nullptr, 10, &d) == 1);
        check("decode NULL out returns 1",
              lp_script_dialog_decode(wbuf, wpos, nullptr) == 1);
    }

    /* ---- D4 replyCarriesObjectChannelIndexAndLabel ---- */
    {
        uint8_t out[128];
        size_t written = 0;
        check("reply build returns 0",
              lp_script_dialog_reply_build(AGENT_ID, SESSION_ID, OBJ_ID,
                                           -1234, 1, "Close",
                                           out, sizeof(out),
                                           &written) == 0);
        check("reply body is 58 + 5 label bytes = 63",
              written == 63);
        r_reset(out, written);
        char agent[37], session[37], obj[37], label[256];
        r_uuid_str(agent); r_uuid_str(session); r_uuid_str(obj);
        int32_t channel = r_s32le();
        int32_t index = r_s32le();
        r_str1(label, sizeof(label));
        check("reply carries the agent id",
              std::strcmp(agent, AGENT_ID) == 0);
        check("reply carries the session id",
              std::strcmp(session, SESSION_ID) == 0);
        check("reply carries the object id",
              std::strcmp(obj, OBJ_ID) == 0);
        check("reply carries the channel (-1234)", channel == -1234);
        check("reply carries the button index (1)", index == 1);
        check("reply carries the label (\"Close\")",
              std::strcmp(label, "Close") == 0);
        check("reply body is fully consumed (remaining 0)",
              rpos == rlen);
    }

    /* ---- reply build guards ---- */
    {
        uint8_t out[128];
        size_t written = 0;
        char long_label[256];
        std::memset(long_label, 'x', 255);
        long_label[255] = '\0';
        check("reply build refuses a 255-byte label (> 254)",
              lp_script_dialog_reply_build(AGENT_ID, SESSION_ID, OBJ_ID,
                                           -1234, 0, long_label,
                                           out, sizeof(out),
                                           &written) == 1);
        char max_label[255];
        std::memset(max_label, 'x', 254);
        max_label[254] = '\0';
        /* A 254-byte label needs 58 + 254 = 312 bytes of out — the
         * 128-byte buffer above is too small, so this check uses a
         * roomy one (the too-small-buffer refusal is already
         * covered by the check below it). */
        uint8_t big_out[512];
        size_t big_written = 0;
        check("reply build accepts a 254-byte label",
              lp_script_dialog_reply_build(AGENT_ID, SESSION_ID, OBJ_ID,
                                           -1234, 0, max_label,
                                           big_out, sizeof(big_out),
                                           &big_written) == 0);
        check("254-byte label body is 58 + 254 = 312",
              big_written == 312);
        check("reply build refuses a malformed agent id",
              lp_script_dialog_reply_build("not-a-uuid", SESSION_ID, OBJ_ID,
                                           -1234, 0, "Close",
                                           out, sizeof(out),
                                           &written) == 1);
        check("reply build refuses a NULL label",
              lp_script_dialog_reply_build(AGENT_ID, SESSION_ID, OBJ_ID,
                                           -1234, 0, nullptr,
                                           out, sizeof(out),
                                           &written) == 1);
        uint8_t small[10];
        check("reply build refuses an out buffer that is too small",
              lp_script_dialog_reply_build(AGENT_ID, SESSION_ID, OBJ_ID,
                                           -1234, 0, "Close",
                                           small, sizeof(small),
                                           &written) == 1);
    }

    /* ---- D5 theMarkerMakesItATextBoxAndIsNotAChoice ---- */
    {
        const char* buttons[] = {"!!llTextBox!!"};
        build_dialog_body(buttons, 1, -5, 0, "Door", "Say the word");
        LpScriptDialog d;
        std::memset(&d, 0, sizeof(d));
        check("marker dialog decodes",
              lp_script_dialog_decode(wbuf, wpos, &d) == 0);
        check("marker dialog is a text box",
              lp_script_dialog_is_text_box(&d) == 1);
        check("marker index is 0",
              lp_script_dialog_text_box_index(&d) == 0);
        check("marker dialog shows no buttons",
              lp_script_dialog_visible_button_count(&d) == 0);
        const char* plain[] = {"A", "B"};
        build_dialog_body(plain, 2, -5, 0, "Door", "Pick");
        LpScriptDialog p;
        std::memset(&p, 0, sizeof(p));
        check("plain dialog decodes",
              lp_script_dialog_decode(wbuf, wpos, &p) == 0);
        check("plain dialog is not a text box",
              lp_script_dialog_is_text_box(&p) == 0);
        check("plain dialog text-box index is -1",
              lp_script_dialog_text_box_index(&p) == -1);
        check("plain dialog shows both buttons",
              lp_script_dialog_visible_button_count(&p) == 2);
        check("NULL dialog is not a text box",
              lp_script_dialog_is_text_box(nullptr) == 0);
        check("NULL dialog text-box index is -1",
              lp_script_dialog_text_box_index(nullptr) == -1);
        check("NULL dialog visible count is -1",
              lp_script_dialog_visible_button_count(nullptr) == -1);
    }

    /* ---- marker among other buttons ---- */
    {
        const char* buttons[] = {"A", "!!llTextBox!!", "B"};
        build_dialog_body(buttons, 3, -5, 0, "Door", "Say the word");
        LpScriptDialog d;
        std::memset(&d, 0, sizeof(d));
        check("mixed dialog decodes",
              lp_script_dialog_decode(wbuf, wpos, &d) == 0);
        check("mixed dialog is a text box",
              lp_script_dialog_is_text_box(&d) == 1);
        check("marker index is 1 in a mixed dialog",
              lp_script_dialog_text_box_index(&d) == 1);
        check("mixed dialog shows two visible buttons",
              lp_script_dialog_visible_button_count(&d) == 2);
    }

    /* ---- D9 carrier bounds (D-DLG-L2): 12 buttons, 511 message bytes ---- */
    {
        const char* buttons[] = {"b0", "b1", "b2", "b3", "b4", "b5",
                                 "b6", "b7", "b8", "b9", "b10", "b11",
                                 "b12"};
        build_dialog_body(buttons, 13, -5, 1, "Door", "Pick");
        LpScriptDialog d;
        std::memset(&d, 0, sizeof(d));
        check("13-button body decodes",
              lp_script_dialog_decode(wbuf, wpos, &d) == 0);
        check("carrier keeps the first 12 buttons",
              d.button_count == 12);
        check("13th button is dropped",
              std::strcmp(d.buttons[11], "b11") == 0);
        check("buttons_truncated is set",
              d.buttons_truncated == 1);
        check("OwnerData still parses past dropped buttons",
              std::strcmp(d.owner_id, OWNER_ID) == 0);
        char long_msg[601];
        std::memset(long_msg, 'm', 600);
        long_msg[600] = '\0';
        const char* one[] = {"OK"};
        build_dialog_body(one, 1, -5, 0, "Door", long_msg);
        LpScriptDialog m;
        std::memset(&m, 0, sizeof(m));
        check("600-byte message decodes",
              lp_script_dialog_decode(wbuf, wpos, &m) == 0);
        check("message keeps the first 511 bytes",
              std::strlen(m.message) == 511);
        check("message_truncated is set", m.message_truncated == 1);
    }

    /* ---- queue verbs: honest stub behaviour (no session) ---- */
    {
        int32_t count = -1;
        check("count returns LP_NOT_LINKED",
              lp_script_dialog_count(&count) == LP_NOT_LINKED);
        check("count echoes 0 (no session, nothing queued)",
              count == 0);
        check("count NULL out returns LP_INVALID_ARGUMENT",
              lp_script_dialog_count(nullptr) == LP_INVALID_ARGUMENT);
        LpScriptDialog d;
        std::memset(&d, 0xAB, sizeof(d));
        check("at returns LP_NOT_LINKED",
              lp_script_dialog_at(0, &d) == LP_NOT_LINKED);
        check("at zeroes the struct (no session to read)",
              d.object_id[0] == '\0' && d.button_count == 0);
        check("at negative index returns LP_INVALID_ARGUMENT",
              lp_script_dialog_at(-1, &d) == LP_INVALID_ARGUMENT);
        check("at NULL out returns LP_INVALID_ARGUMENT",
              lp_script_dialog_at(0, nullptr) == LP_INVALID_ARGUMENT);
        check("answer returns LP_NOT_LINKED",
              lp_script_dialog_answer(0, 1) == LP_NOT_LINKED);
        check("answer negative index returns LP_INVALID_ARGUMENT",
              lp_script_dialog_answer(-1, 0) == LP_INVALID_ARGUMENT);
        check("answer negative button returns LP_INVALID_ARGUMENT",
              lp_script_dialog_answer(0, -1) == LP_INVALID_ARGUMENT);
        check("answer_text returns LP_NOT_LINKED",
              lp_script_dialog_answer_text(0, "Kilroy was here") ==
                  LP_NOT_LINKED);
        check("answer_text empty text returns LP_INVALID_ARGUMENT",
              lp_script_dialog_answer_text(0, "") ==
                  LP_INVALID_ARGUMENT);
        check("answer_text NULL text returns LP_INVALID_ARGUMENT",
              lp_script_dialog_answer_text(0, nullptr) ==
                  LP_INVALID_ARGUMENT);
        check("answer_text negative index returns LP_INVALID_ARGUMENT",
              lp_script_dialog_answer_text(-1, "hi") ==
                  LP_INVALID_ARGUMENT);
        char overlong[256];
        std::memset(overlong, 'x', 255);
        overlong[255] = '\0';
        check("answer_text 255-byte text returns LP_INVALID_ARGUMENT",
              lp_script_dialog_answer_text(0, overlong) ==
                  LP_INVALID_ARGUMENT);
        char max_text[255];
        std::memset(max_text, 'x', 254);
        max_text[254] = '\0';
        check("answer_text 254-byte text returns LP_NOT_LINKED",
              lp_script_dialog_answer_text(0, max_text) == LP_NOT_LINKED);
        check("dismiss returns LP_NOT_LINKED",
              lp_script_dialog_dismiss(0) == LP_NOT_LINKED);
        check("dismiss negative index returns LP_INVALID_ARGUMENT",
              lp_script_dialog_dismiss(-1) == LP_INVALID_ARGUMENT);
    }

    (void)near_double;
    std::printf("script_dialogs_harness: %d checks, %d failures\n",
                checks, failures);
    return failures ? 1 : 0;
}
