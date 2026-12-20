# C821 — BoM picker generation guard (Linux parameters)

Origin: queued Android `b6db794e` "fix(core,ui):
skirt bake drain, mic progress deadlock, BoM
picker races, timeout plurals" —
WardrobeLayerPickerSheet facet only (mic facet
was Linux c820, skirt drain still queued,
timeout plurals already Linux c817). Newest
Apple `aaed2adf..8bc0c57e` is visionOS vtool
platform names (`xros`/`xrsimulator`) only — no
Linux facet, not mirrored. Android: the
wardrobe/BoM layer picker re-filters candidates
off the main thread whenever inventory, worn or
attached ids, slot, category, query or locale
changes. Now the effect claims a generation up
front (`incrementAndGet`, before the query
debounce), runs the filter to completion
`NonCancellable` even if a fresh emission
restarts the effect, and publishes candidates +
`hasLoadedCandidates` only if its generation is
still current.
Linux gap grep-verified: no
WardrobeLayerPicker/filterGeneration/
collectWardrobeCandidates/bom_wardrobe_picker
contract in tree.

Linux translation: Qt6 desktop, mouse+keyboard,
resizable multi-window, Filament on Vulkan over
linkpoint-base linuxX64/linuxArm64 C ABI. The
candidate filter runs on a worker (QThreadPool)
and delivers queued to the GUI thread; a restart
never cancels a running filter, it only
supersedes its generation. No Android/Compose
parameter is copied.

## Decisions

- D-C821-1 claim up front: every filter request
  (inventory/worn/attached/slot/category/query/
  locale change) claims the next monotonic
  generation BEFORE any debounce wait, so an
  older in-flight filter can never publish after
  a newer request has started, even while the
  newer one still waits out its query-coalescing
  debounce. Generations are never reused; at the
  int64 ceiling a new request is refused rather
  than wrapping onto a live generation.
- D-C821-2 run to completion: once the debounce
  elapses the filter itself is non-cancellable —
  a fresh emission during the run supersedes the
  generation but does not cancel, restart or
  re-queue the running filter, so a busy
  inventory crawl cannot starve the first result
  indefinitely. Cancellation is only possible
  during the debounce wait, before the filter
  starts; a generation superseded during its
  debounce never starts a filter.
- D-C821-3 publish guard: a finished filter
  publishes its candidate list and flips
  hasLoaded true together, atomically, only if
  its generation is still the current one at
  delivery on the GUI thread. A superseded
  result is dropped whole: it neither overwrites
  candidates nor flips hasLoaded, and the last
  published list stays visible meanwhile.
- D-C821-4 consumer: stable unlocalized
  objectNames (`bom_open_wardrobe_button`,
  `bom_wardrobe_picker_dialog`,
  `bom_wardrobe_candidate_list`); the picker
  opens only when the open button is enabled at
  click delivery (never on a still-disabled
  button during an outfit mutation); a result
  for an unknown/never-claimed generation is
  invalid; counters begun/published/droppedStale/
  debounceCancelled/invalid/opened/openRefused;
  teardown invalidates the current generation,
  clears candidates/hasLoaded/counters and
  refuses further begins, publishes and opens.

Defects not copied: cancel-and-requeue on every
emission (starvation), older result publishing
over a newer one, generation claimed after the
debounce, stale result flipping hasLoaded,
candidates cleared while refiltering, opening
from a disabled button, generation wrap/reuse,
localized objectNames.

Pending: Qt6/moc wardrobe-picker mount and base
.so feed are U-66 contract-only; arm64 full
suite CI pending; #776 untouched. Verification
light only this cycle (disk 56G, barely above
the 55 GB floor): strict ASan+UBSan policy
replica + stub syntax; full ctest and
build_manifest/count catch-up deferred
(c798-c821). Queued: skirt bake drain
(b6db794e remainder), capture/local-texture
l10n, login-failure, voice-radar, Experiences,
object-detail, NoCapability, GGX, MCP
l10n/modal, plurals call-site atomicity.
