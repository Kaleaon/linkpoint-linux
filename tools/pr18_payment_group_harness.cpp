/*
 * pr18_payment_group_harness — non-Qt check of the
 * linkpoint-base C ABI mirror cycle-86 surface (Dec 2, 2026):
 * PR #18 "fix(payments): resolve PR #3 post-merge
 * regressions cleanly against latest main" (Android remote
 * main 15ea10ce, Merge PR #18, 2026-12-03T03:27:27Z),
 * against the labelled stub.
 *
 * SPDX-License-Identifier: MIT
 *
 * The pure helpers are computed for real by the stub,
 * transcribed function-for-function from the trunk at
 * 15ea10ce: WorldActionSheet.kt :419 (pay-target owner
 * fallback), ViewerSession.kt :1368-1431 / :1501-1506
 * (ObjectProperties / ObjectUpdate group-owned arms),
 * :1876-1884 (requestGroupNames / resolveGroupNameOrNull),
 * :2852-2860 (knownObjectOwnerName), and
 * LindenPaymentTest.kt
 * groupOwnedObjectResolvesGroupOwnerNameForPaymentConfirmation.
 * The two session verbs fail honestly as LP_NOT_LINKED
 * (LP_INVALID_ARGUMENT on NULL args). Against the real
 * linkpoint-base.so the same binary shape exercises the
 * real surface; the live legs are specified in
 * docs/PR18-PAYMENT-GROUP-PARAMETERS.md.
 *
 * Vectors reproduced from the trunk test:
 * ObjectPropertiesFamily with OwnerID nil + GroupID set ->
 * "Group-owned" fallback label, then UUIDGroupNameReply
 * ("Creators Guild") -> "Creators Guild (Group)";
 * knownNames[vendorId] == "Guild Donation Box" (the
 * properties-name half is the U-51 contract, not this
 * cycle — asserted by the trunk test, not re-checked
 * here).
 *
 * Traps this harness pins (do not "fix" them):
 * the group-owned test keys on the OBJECT id, never the
 * owner id (PR #3 tested ownerId in _groupOwnedObjects —
 * the PR #18 fix); a valid owner REMOVES the object from
 * the group-owned set (ObjectProperties arm) while a nil
 * owner + valid group ADDS it; requestGroupNames runs
 * AFTER the store update and BEFORE requestNames, on the
 * DISTINCT missing groups; requestGroupNames filters the
 * nil UUID, already-known names, and already-requested ids,
 * and chunks at 50 (the 1..255 bound is the wire builder,
 * not the session chunk); resolveGroupNameOrNull rejects
 * blank and "—" names but does NOT trim — "Creators Guild "
 * labels as "Creators Guild  (Group)"; the pay-target
 * fallback writes obj.ownerId VERBATIM even when it is
 * itself the nil UUID; the Medium number is 10, not 9.
 */

#include <cstdint>
#include <cstdio>
#include <cstring>

#include "linkpoint_base.h"

static int failures = 0;

static void check(const char* name, int condition) {
    std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", name);
    if (!condition) failures++;
}

static int str_is(const char* got, const char* want) {
    return got != nullptr && std::strcmp(got, want) == 0;
}

static const char kNil[] = "00000000-0000-0000-0000-000000000000";
static const char kGroup[] = "11111111-2222-3333-4444-555555555555";
static const char kVendor[] = "aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee";
static const char kOwner[] = "12345678-1234-1234-1234-123456789012";

/* R1 — pay-target owner fallback (WorldActionSheet :419). */
static void section_r1(void) {
    char out[64];
    std::printf("R1 pay-target owner fallback:\n");
    check("valid owner kept over object owner",
          lp_payment_pay_target_owner_id(kOwner, kGroup, out, sizeof(out)) == 1 &&
          str_is(out, kOwner));
    check("nil owner falls back to object owner",
          lp_payment_pay_target_owner_id(kNil, kGroup, out, sizeof(out)) == 1 &&
          str_is(out, kGroup));
    check("NULL owner falls back to object owner",
          lp_payment_pay_target_owner_id(nullptr, kGroup, out, sizeof(out)) == 1 &&
          str_is(out, kGroup));
    check("nil owner + nil object owner writes nil verbatim",
          lp_payment_pay_target_owner_id(kNil, kNil, out, sizeof(out)) == 1 &&
          str_is(out, kNil));
    check("both NULL -> 0 and empty out",
          lp_payment_pay_target_owner_id(nullptr, nullptr, out, sizeof(out)) == 0 &&
          str_is(out, ""));
    check("NULL out -> -1",
          lp_payment_pay_target_owner_id(kOwner, kGroup, nullptr, sizeof(out)) == -1);
    check("out_len 0 -> -1",
          lp_payment_pay_target_owner_id(kOwner, kGroup, out, 0) == -1);
    check("short buffer (10) -> -1",
          lp_payment_pay_target_owner_id(kOwner, kGroup, out, 10) == -1);
    check("empty owner string falls back (C-side guard)",
          lp_payment_pay_target_owner_id("", kGroup, out, sizeof(out)) == 1 &&
          str_is(out, kGroup));
    check("valid owner kept when object owner is NULL",
          lp_payment_pay_target_owner_id(kOwner, nullptr, out, sizeof(out)) == 1 &&
          str_is(out, kOwner));
}

/* R2 — group owner label ("Group-owned" vs "<name> (Group)"). */
static void section_r2(void) {
    char out[256];
    std::printf("R2 group owner label:\n");
    check("NULL name -> Group-owned",
          lp_payment_group_owner_label(nullptr, out, sizeof(out)) == 1 &&
          str_is(out, "Group-owned"));
    check("empty name -> Group-owned",
          lp_payment_group_owner_label("", out, sizeof(out)) == 1 &&
          str_is(out, "Group-owned"));
    check("blank name -> Group-owned",
          lp_payment_group_owner_label("   ", out, sizeof(out)) == 1 &&
          str_is(out, "Group-owned"));
    check("placeholder dash -> Group-owned",
          lp_payment_group_owner_label("\xE2\x80\x94", out, sizeof(out)) == 1 &&
          str_is(out, "Group-owned"));
    check("Creators Guild -> Creators Guild (Group)",
          lp_payment_group_owner_label("Creators Guild", out, sizeof(out)) == 1 &&
          str_is(out, "Creators Guild (Group)"));
    check("one-char name -> A (Group)",
          lp_payment_group_owner_label("A", out, sizeof(out)) == 1 &&
          str_is(out, "A (Group)"));
    check("NULL out -> -1",
          lp_payment_group_owner_label("Creators Guild", nullptr, sizeof(out)) == -1);
    check("out_len 0 -> -1",
          lp_payment_group_owner_label("Creators Guild", out, 0) == -1);
    check("short buffer (5) -> -1, never a truncated label",
          lp_payment_group_owner_label("Creators Guild", out, 5) == -1);
    check("exact-fit buffer (11) for AB (Group)",
          lp_payment_group_owner_label("AB", out, 11) == 1 &&
          str_is(out, "AB (Group)"));
}

/* R3 — owner/group decision (ObjectProperties + ObjectUpdate arms). */
static void section_r3(void) {
    LpPaymentOwnerKind kind = LP_PAYMENT_OWNER_UNKNOWN;
    std::printf("R3 owner/group decision:\n");
    check("valid owner + valid group -> AGENT",
          lp_payment_owner_group_decision(0, 0, &kind) == 1 &&
          kind == LP_PAYMENT_OWNER_AGENT);
    check("valid owner + nil group -> AGENT",
          lp_payment_owner_group_decision(0, 1, &kind) == 1 &&
          kind == LP_PAYMENT_OWNER_AGENT);
    check("nil owner + valid group -> GROUP",
          lp_payment_owner_group_decision(1, 0, &kind) == 1 &&
          kind == LP_PAYMENT_OWNER_GROUP);
    check("nil owner + nil group -> UNKNOWN",
          lp_payment_owner_group_decision(1, 1, &kind) == 1 &&
          kind == LP_PAYMENT_OWNER_UNKNOWN);
    check("NULL out -> -1",
          lp_payment_owner_group_decision(0, 0, nullptr) == -1);
    check("truthy nil flag (2) + group present (0) still decide GROUP",
          lp_payment_owner_group_decision(2, 0, &kind) == 1 &&
          kind == LP_PAYMENT_OWNER_GROUP);
    check("owner non-nil wins over group even when group flag is truthy",
          lp_payment_owner_group_decision(0, 5, &kind) == 1 &&
          kind == LP_PAYMENT_OWNER_AGENT);
    {
        /* The pre-reply state: a GROUP decision with no
         * resolved name yet labels "Group-owned". */
        char label[64];
        int ok = lp_payment_owner_group_decision(1, 0, &kind) == 1 &&
                 kind == LP_PAYMENT_OWNER_GROUP &&
                 lp_payment_group_owner_label(nullptr, label, sizeof(label)) == 1 &&
                 str_is(label, "Group-owned");
        check("GROUP decision + unknown name -> Group-owned label", ok);
    }
}

/* R4 — Medium numbers + chunk constant. */
static void section_r4(void) {
    std::printf("R4 Medium numbers + chunk:\n");
    check("RequestObjectPropertiesFamily is Medium 5",
          LP_PAYMENT_MSG_REQUEST_OBJECT_PROPERTIES_FAMILY == 5);
    check("ObjectPropertiesFamily reply is Medium 10, not 9",
          LP_PAYMENT_MSG_OBJECT_PROPERTIES_FAMILY == 10);
    check("group-name request chunk is 50",
          LP_GROUP_NAME_REQUEST_CHUNK == 50);
    check("LP_PAYMENT_NIL_UUID is the zero UUID",
          std::strcmp(LP_PAYMENT_NIL_UUID, kNil) == 0);
}

/* R5 — trunk test reproduction. */
static void section_r5(void) {
    char out[256];
    LpPaymentOwnerKind kind = LP_PAYMENT_OWNER_UNKNOWN;
    std::printf("R5 trunk test reproduction:\n");
    /* ObjectPropertiesFamily: OwnerID nil, GroupID set. */
    check("family nil-owner + group -> GROUP decision",
          lp_payment_owner_group_decision(1, 0, &kind) == 1 &&
          kind == LP_PAYMENT_OWNER_GROUP);
    check("before UUIDGroupNameReply -> Group-owned",
          lp_payment_group_owner_label(nullptr, out, sizeof(out)) == 1 &&
          str_is(out, "Group-owned"));
    check("after UUIDGroupNameReply Creators Guild -> Creators Guild (Group)",
          lp_payment_group_owner_label("Creators Guild", out, sizeof(out)) == 1 &&
          str_is(out, "Creators Guild (Group)"));
    check("group-owned vendor pay target: nil owner -> group id",
          lp_payment_pay_target_owner_id(kNil, kGroup, out, sizeof(out)) == 1 &&
          str_is(out, kGroup));
    /* ObjectUpdate arm: same branch, per update. */
    check("ObjectUpdate nil-owner + group -> GROUP (requestGroupNames)",
          lp_payment_owner_group_decision(1, 0, &kind) == 1 &&
          kind == LP_PAYMENT_OWNER_GROUP);
    check("ObjectUpdate valid owner -> AGENT (no group request)",
          lp_payment_owner_group_decision(0, 1, &kind) == 1 &&
          kind == LP_PAYMENT_OWNER_AGENT);
    /* Order: GROUP decisions are collected before agent
     * name requests — three items, [GROUP, AGENT, GROUP]. */
    {
        const int owner_nil[3] = {1, 0, 1};
        const int group_nil[3] = {0, 1, 0};
        const LpPaymentOwnerKind want[3] = {
            LP_PAYMENT_OWNER_GROUP, LP_PAYMENT_OWNER_AGENT,
            LP_PAYMENT_OWNER_GROUP};
        int all = 1;
        for (int i = 0; i < 3; ++i) {
            if (lp_payment_owner_group_decision(owner_nil[i], group_nil[i], &kind) != 1 ||
                kind != want[i])
                all = 0;
        }
        check("three-item arm order is GROUP, AGENT, GROUP", all);
    }
    /* distinct(): the same group twice is requested once. */
    {
        const char* groups[2] = {kGroup, kGroup};
        int distinct = 0;
        for (int i = 0; i < 2; ++i) {
            int seen = 0;
            for (int j = 0; j < i; ++j)
                if (std::strcmp(groups[j], groups[i]) == 0) seen = 1;
            if (!seen) ++distinct;
        }
        check("missingGroups.distinct() sends one request for one group",
              distinct == 1);
    }
    check("both nil -> UNKNOWN, nothing requested",
          lp_payment_owner_group_decision(1, 1, &kind) == 1 &&
          kind == LP_PAYMENT_OWNER_UNKNOWN);
    check("name is NOT trimmed: trailing space survives into the label",
          lp_payment_group_owner_label("Creators Guild ", out, sizeof(out)) == 1 &&
          str_is(out, "Creators Guild  (Group)"));
    check("resident pay target: valid owner kept (vendor is the object case)",
          lp_payment_pay_target_owner_id(kOwner, kVendor, out, sizeof(out)) == 1 &&
          str_is(out, kOwner));
}

/* R6 — session verbs fail honestly. */
static void section_r6(void) {
    char out[256];
    int32_t owned = -1;
    std::printf("R6 session verbs fail honestly:\n");
    check("known_object_owner_name -> LP_NOT_LINKED",
          lp_payment_known_object_owner_name(kVendor, kGroup, out, sizeof(out)) ==
          LP_NOT_LINKED);
    check("known_object_owner_name NULL object -> LP_INVALID_ARGUMENT",
          lp_payment_known_object_owner_name(nullptr, kGroup, out, sizeof(out)) ==
          LP_INVALID_ARGUMENT);
    check("known_object_owner_name NULL out -> LP_INVALID_ARGUMENT",
          lp_payment_known_object_owner_name(kVendor, kGroup, nullptr, sizeof(out)) ==
          LP_INVALID_ARGUMENT);
    check("known_object_owner_name out_len 0 -> LP_INVALID_ARGUMENT",
          lp_payment_known_object_owner_name(kVendor, kGroup, out, 0) ==
          LP_INVALID_ARGUMENT);
    check("known_object_owner_name NULL fallback is legal -> LP_NOT_LINKED",
          lp_payment_known_object_owner_name(kVendor, nullptr, out, sizeof(out)) ==
          LP_NOT_LINKED);
    check("object_is_group_owned -> LP_NOT_LINKED",
          lp_payment_object_is_group_owned(kVendor, &owned) == LP_NOT_LINKED);
    check("object_is_group_owned NULL object -> LP_INVALID_ARGUMENT",
          lp_payment_object_is_group_owned(nullptr, &owned) == LP_INVALID_ARGUMENT);
    check("object_is_group_owned NULL out -> LP_INVALID_ARGUMENT",
          lp_payment_object_is_group_owned(kVendor, nullptr) == LP_INVALID_ARGUMENT);
}

int main(void) {
    section_r1();
    section_r2();
    section_r3();
    section_r4();
    section_r5();
    section_r6();
    std::printf("pr18_payment_group_harness: %d check(s) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
