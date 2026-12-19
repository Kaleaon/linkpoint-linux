/* GroupBanAccessPolicy — mirror cycle 773.
 * Origin: Android 2ad4c1c5 "fix(core):
 * GROUP_BAN_ACCESS is bit 51, not 47
 * (official roles_constants.h)" — GP_GROUP_
 * BAN_ACCESS = 0x1LL << 51 in the official
 * viewer; bit 47 is GP_MEMBER_VISIBLE_IN_DIR.
 * With 47, real ban holders read as cannot-
 * ban and visible-in-directory-only roles
 * read as can-ban. Android pins 51-grants /
 * 47-denies / NONE-denies / ALL_POWERS-grants
 * in GroupAdminControllerTest. Newest heads
 * this cycle are test-only (Android a890df4b
 * viewport pins, Apple b98f368e stale-API
 * repair), so this queued parity item lands.
 * Linux gap: no group-ban power, bit 47 or
 * bit 51 existed anywhere in the tree (only
 * the c771/c772 queued notes); parcel
 * LandManageBanned (1<<27, c491) is a parcel
 * power, never group ban access. Translated
 * to Linux parameters: Qt6 desktop, mouse+
 * keyboard group-admin dock over the base
 * linuxX64/linuxArm64 C ABI. No protocol
 * behaviour invented: the powers word arrives
 * from base; this governs only whether the
 * group ban-list surface is enabled and how
 * a refusal is announced. Queued next:
 * ground-sit teleport queue af0bbf05,
 * software-GLES post gate 403ffa68.
 *
 * D-C773-1 official bits, exact and distinct:
 *   kGroupBanAccess = 1ULL<<51 (official
 *   GP_GROUP_BAN_ACCESS, roles_constants.h),
 *   kMemberVisibleInDir = 1ULL<<47 (official
 *   GP_MEMBER_VISIBLE_IN_DIR). Neither aliases
 *   the other, the parcel ban bit (1<<27), or
 *   any neighbouring bit (50/52); both fit the
 *   signed 64-bit powers word Android carries
 *   (Long), so no sign/width translation.
 * D-C773-2 grant test is the single bit:
 *   canManageGroupBan(powers) iff bit 51 is
 *   set. Bit 51 alone grants; bit 47 alone
 *   denies (visible-only is its own reason,
 *   never a grant); NONE (0) denies;
 *   ALL_POWERS (all bits) grants; 47|51
 *   grants because 51 is present, not because
 *   47 helps; any other single power —
 *   including parcel LandManageBanned 1<<27 —
 *   denies. No implied-power inference: group
 *   ownership/admin titles are not read here,
 *   only the powers word base supplies.
 * D-C773-3 presentation follows the bit: the
 *   ban-list tab/menu item stays present but
 *   disabled when denied (desktop muscle
 *   memory, menu geometry), enabled only on
 *   grant; refusal reason KEY distinguishes
 *   visible-only from no-power so the shell
 *   can explain, never just disable. KEY only,
 *   no English literals; polite AT-SPI
 *   announce, no focus steal; keyboard ring
 *   skips the disabled item exactly as the
 *   mouse sees it disabled.
 * D-C773-4 consumer: Qt objectName + KEY
 *   only; counters granted/visible-only/
 *   denied; teardown clears counters and
 *   refuses every grant (reason denied, item
 *   disabled) until re-created.
 * Defects not copied: bit 47 read as ban
 * access; bit 51 holders read as cannot-ban;
 * visible-only conflated with no-power or
 * with grant; parcel ban bit 27 conflated
 * with group ban access; removing the
 * disabled item; English literals.
 */
#pragma once
#include <cstdint>
#include <string>

namespace linkpoint::groupbanaccess {

inline constexpr int kCycle = 773;
inline constexpr int kDecisions = 4;
inline constexpr int kBanAccessBit = 51;
inline constexpr int kVisibleInDirBit = 47;
inline constexpr uint64_t kGroupBanAccess =
    1ULL << 51;
inline constexpr uint64_t kMemberVisibleInDir =
    1ULL << 47;
inline constexpr uint64_t kParcelManageBanned =
    1ULL << 27; /* c491 parcel power, distinct */
inline constexpr uint64_t kNoPowers = 0;
inline constexpr uint64_t kAllPowers = ~0ULL;
inline constexpr const char* kStatusObjectName =
    "group_ban_access_status";
inline constexpr const char* kStatusKey =
    "shell.social.group_ban_access_status";
inline constexpr const char* kGrantedKey =
    "group_ban_access_granted";
inline constexpr const char* kVisibleOnlyKey =
    "group_ban_access_visible_only";
inline constexpr const char* kDeniedKey =
    "group_ban_access_denied";

enum class Reason : int {
  kGranted = 0, kVisibleOnly = 1, kDenied = 2
};

/* D-C773-2: the single official bit decides. */
inline bool canManageGroupBan(uint64_t powers) {
  return (powers & kGroupBanAccess) != 0;
}

inline bool isVisibleInDir(uint64_t powers) {
  return (powers & kMemberVisibleInDir) != 0;
}

inline Reason reasonFor(uint64_t powers) {
  if (canManageGroupBan(powers))
    return Reason::kGranted;
  if (isVisibleInDir(powers))
    return Reason::kVisibleOnly;
  return Reason::kDenied;
}

inline const char* reasonKey(Reason r) {
  switch (r) {
    case Reason::kGranted: return kGrantedKey;
    case Reason::kVisibleOnly:
      return kVisibleOnlyKey;
    case Reason::kDenied: return kDeniedKey;
  }
  return kDeniedKey;
}

struct Plan {
  bool present = true;   /* never removed */
  bool enabled = false;  /* iff granted */
  const char* key = kDeniedKey;
  Reason reason = Reason::kDenied;
};

/* D-C773-3: present always, enabled on grant. */
inline Plan plan(uint64_t powers) {
  Plan p;
  p.reason = reasonFor(powers);
  p.enabled = p.reason == Reason::kGranted;
  p.key = reasonKey(p.reason);
  return p;
}

inline bool groupBanAccessOk773() {
  return kCycle == 773 && kDecisions == 4 &&
         kGroupBanAccess == (1ULL << 51) &&
         kMemberVisibleInDir == (1ULL << 47) &&
         canManageGroupBan(kGroupBanAccess) &&
         !canManageGroupBan(kMemberVisibleInDir) &&
         !canManageGroupBan(kNoPowers) &&
         canManageGroupBan(kAllPowers);
}

class Policy {
 public:
  Plan resolve(uint64_t powers) {
    if (tornDown_) {
      Plan p;
      p.reason = Reason::kDenied;
      p.key = kDeniedKey;
      return p;
    }
    Plan p = plan(powers);
    if (p.reason == Reason::kGranted) ++granted_;
    else if (p.reason == Reason::kVisibleOnly)
      ++visibleOnly_;
    else ++denied_;
    return p;
  }
  int64_t granted() const { return granted_; }
  int64_t visibleOnly() const {
    return visibleOnly_;
  }
  int64_t denied() const { return denied_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    return tornDown_ ? "torn_down" : kStatusKey;
  }
  void teardown() {
    granted_ = visibleOnly_ = denied_ = 0;
    tornDown_ = true;
  }
 private:
  bool tornDown_ = false;
  int64_t granted_ = 0, visibleOnly_ = 0;
  int64_t denied_ = 0;
};

}  // namespace linkpoint::groupbanaccess
