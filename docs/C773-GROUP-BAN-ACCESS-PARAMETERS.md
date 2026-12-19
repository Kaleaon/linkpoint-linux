# C773 — Group ban access bit 51 (Linux parameters)

Mirror cycle 773. Origin: Android `2ad4c1c5` "fix(core):
GROUP_BAN_ACCESS is bit 51, not 47 (official
roles_constants.h)" — `GP_GROUP_BAN_ACCESS = 0x1LL << 51`
in the official viewer; bit 47 is
`GP_MEMBER_VISIBLE_IN_DIR`. With 47, real ban holders read
as cannot-ban and visible-in-directory-only roles read as
can-ban; Android pins 51-grants / 47-denies / NONE-denies /
ALL_POWERS-grants in `GroupAdminControllerTest`. Newest
heads this cycle are test-only (Android `a890df4b`
viewport pins past `8c27e147`, Apple `b98f368e` stale-API
repair past `5289e648`), so this queued parity item lands.
Linux gap: no group-ban power, bit 47 or bit 51 existed
anywhere in the tree (only the c771/c772 queued notes);
parcel `LandManageBanned` (`1<<27`, c491) is a parcel
power, never group ban access. Translated to Linux
parameters: Qt6 desktop, mouse + keyboard group-admin
dock over the base linuxX64/linuxArm64 C ABI
(`lp_c773_groupban_*`). No protocol behaviour invented:
the powers word arrives from base; this governs only
whether the group ban-list surface is enabled and how a
refusal is announced.

## Decisions

- **D-C773-1 official bits, exact and distinct.**
  `kGroupBanAccess = 1ULL<<51` (official
  `GP_GROUP_BAN_ACCESS`, `roles_constants.h`),
  `kMemberVisibleInDir = 1ULL<<47` (official
  `GP_MEMBER_VISIBLE_IN_DIR`). Neither aliases the other,
  the parcel ban bit (`1<<27`), or neighbouring bits
  (50/52); both fit the signed 64-bit powers word Android
  carries (Long), so no sign/width translation.
- **D-C773-2 grant test is the single bit.**
  `canManageGroupBan(powers)` iff bit 51 is set. Bit 51
  alone grants; bit 47 alone denies (visible-only is its
  own reason, never a grant); NONE (0) denies; ALL_POWERS
  grants; 47|51 grants because 51 is present; any other
  single power — including parcel `LandManageBanned`
  `1<<27` — denies. No implied-power inference from
  titles/ownership; only the powers word base supplies.
- **D-C773-3 presentation follows the bit.** The ban-list
  tab/menu item stays present but disabled when denied
  (desktop muscle memory, menu geometry), enabled only on
  grant; refusal reason KEY distinguishes visible-only
  from no-power. KEY only, no English literals; polite
  AT-SPI announce, no focus steal; keyboard ring skips the
  disabled item exactly as the mouse sees it disabled.
- **D-C773-4 consumer.** Qt objectName + KEY only;
  counters granted/visible-only/denied; teardown clears
  counters and refuses every grant until re-created.

Defects not copied: bit 47 read as ban access; bit 51
holders read as cannot-ban; visible-only conflated with
no-power or grant; parcel ban bit 27 conflated with group
ban access; removing the disabled item; English literals.

## Pending (honest labels)

Qt6/moc group-admin dock mount and base .so powers-word
feed are U-66 contract-only; arm64 full suite CI pending;
#776 untouched. Queued next: ground-sit teleport queue
`af0bbf05`, software-GLES post gate `403ffa68`.
