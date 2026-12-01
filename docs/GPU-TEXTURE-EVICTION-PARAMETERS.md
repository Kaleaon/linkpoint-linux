# GPU texture memory eviction — Linux parameters

Mirror cycle 8 (Nov 30, 2026). Mirrors the Android trunk landing
(Kaleaon/Linkpoint-Android remote main `158606e0`, sessions
231/232/233): `core/image/TextureEviction.kt` +
`app/.../world/GpuTextures.kt`, verified field-for-field by direct
read of the local Android tree (local `1186656`). Design §6
treatment: `~/workspace/linkpoint-design-work/NEW-VERSION-DESIGN.md`
(spec-capture browser-task:`e1b3487a`, pinned official viewer
`cf58687`).

## What the viewer does (and what the trunk does instead)

The official viewer does **not** evict whole textures under
pressure. It raises discard levels — mip shedding via
`LLImageGL::scaleDown()`, driven by virtual size / on-screen state /
`sDesiredDiscardBias` (`llviewertexture.cpp:3035`,
`llviewertexturelist.cpp:901` at cf58687). Whole-texture deletion
exists only as a lazy flush (refs ≤ 3, `lastReferenced > 30 s`).
`llviewertexturemanager.cpp` does NOT exist at cf58687 (header-only
static interface in `llviewertexture.h:619`); `setCachedRawImage`
does not exist at cf58687. Last-used timestamps exist
(`LLImageGL::mLastBindTime`, `LLViewerTexture::mLastReferencedTimer`)
but **no** code path sorts by them to evict — discard is driven by
virtual size, boost level, on-screen state and the bias.

The trunk uploads each texture as one immutable Filament texture
with its full RGBA8 mip chain, so it has no re-upload-at-lower-
discard path. The trunk policy is therefore **whole-texture
eviction under a byte budget**, an explicit, recorded deviation —
not a parity miss to chase silently. This contract mirrors the
trunk policy. There is deliberately **no** discard-level /
mip-shedding symbol in `include/linkpoint_base.h`; do not add one
as if it were the same mechanism.

## The policy (C ABI: `include/linkpoint_base.h`, eviction section)

- **Budget default:** `LP_TEXTURE_EVICTION_DEFAULT_BUDGET_BYTES`
  = 256 MiB. A trunk choice, NOT a viewer value. The viewer
  formula is `RenderMaxVRAMBudget` 0 = autodetect,
  `budget = max(1024, VRAM / 2)` MB,
  `target = max(min(budget − 512, budget × 0.8), 768 MB)`
  (`llviewertexture.cpp:483`; `MIN_VRAM_BUDGET` = 768). The pure
  helpers `lp_texture_eviction_budget_for` /
  `lp_texture_eviction_target_for` implement that formula so the
  shell can show the viewer budget/target once VRAM is known; the
  eviction itself runs against the 256 MiB trunk default until a
  Prefs key makes the budget tunable (same follow-up as Android).
- **Byte accounting, exact:** a texture's GPU bytes are the sum of
  its RGBA8 mip-level byte sizes
  (`lp_texture_eviction_gpu_bytes`). The trunk's `TextureData.levels`
  are RGBA8, so this IS the viewer's `getMipBytes` sum, not the
  viewer's ×2 estimate.
- **Victim selection** (`lp_texture_eviction_select_victims`):
  oldest `lastUsedFrame` first; a texture used this frame is
  NEVER evicted; equal `lastUsedFrame` keeps insertion order
  (stable sort — deterministic); empty list when the projected
  total is already within budget; a single texture larger than
  the whole budget is still admitted after evicting every
  eligible entry (the viewer likewise never refuses a texture —
  it only sheds mips).
- **Store** (`lp_texture_eviction_begin_frame` /
  `lp_texture_eviction_note_upload` /
  `lp_texture_eviction_mark_used` /
  `lp_texture_eviction_evict_for_upload` /
  `lp_texture_count` / `lp_texture_bytes_used`): the per-frame
  counter (begin-frame clears the used-this-frame set and bumps
  the frame), lastUsed / bytes accounting per texture, evict-on-
  upload, and the two diagnostics. Uploads are gated at
  `LP_TEXTURE_EVICTION_MAX_UPLOADS_PER_FRAME` = 2 per frame
  (the Android `GpuTextures` gate — a burst of arrivals must
  not stall one frame).

## Qt 6 consumption (Linux shell — specified, not built)

No Qt 6 on this VM and no base `.so` yet; what follows is the
consumption contract for the Qt 6 shell, in Linux parameters.

- **Filament texture store.** The shell's 3D view keeps one
  Filament `Texture` per uploaded asset with its full RGBA8 mip
  chain (same shape as Android's `GpuTextures`: one immutable
  texture, `levels` = mip count). On first use of a texture id
  the shell calls `lp_texture_eviction_evict_for_upload(bytes)`
  BEFORE creating the Filament texture, then
  `lp_texture_eviction_note_upload(id, bytes)` after the upload
  succeeds. On a cache hit it calls
  `lp_texture_eviction_mark_used(id)`. At the top of each frame
  the render loop calls `lp_texture_eviction_begin_frame()`.
  Evicted textures are destroyed with
  `engine->destroyTexture()` and removed from the shell's map
  (the base evicts the accounting entry; the shell owns the
  Filament object — same split as Android's
  `engine.destroyTexture(it.texture)`).
- **Upload budget.** At most 2 texture uploads per frame. A
  burst of arrivals queues behind the gate; the shell must not
  widen the gate to clear a backlog in one frame (the Android
  stress run's stall was the reason for the gate).
- **Memory-pressure handling.** The shell reads
  `lp_texture_bytes_used()` / `lp_texture_count()` once per
  second (not per frame — the diagnostics are for the status
  bar and the memory-pressure path, not the hot loop). When the
  desktop reports memory pressure (systemd / cgroup pressure,
  or the shell's own VRAM estimate crossing the viewer target
  from `lp_texture_eviction_target_for`), the shell does NOT
  force extra evictions beyond the upload-time policy — the
  trunk policy evicts only on upload. A pressure-independent
  eviction (the viewer's 30 s lazy flush) is a recorded
  follow-up with its own call, not this chunk.
- **Diagnostics in the status bar.** The status bar shows
  `Textures: <count> · <MiB>` from `lp_texture_count()` /
  `lp_texture_bytes_used()` (MiB = bytes / 1024 / 1024, one
  decimal). When the base is not linked the fields show "—"
  (repo `FAKE_DATA_POLICY`: unknown values are shown as "—",
  never invented).
- **Preferences.** Graphics → Textures page (Qt 6, when the
  3D view lands): a read-only line showing the current budget
  (256 MiB trunk default) and the viewer budget/target computed
  from detected VRAM, once VRAM detection exists. No editable
  budget control in this chunk — the tunable Prefs key is the
  Android-recorded follow-up.

## Linux parameters

- **Window:** resizable desktop window; the texture store is
  per-window (one Filament engine per window). A second window
  gets its own store — eviction budgets do not share across
  windows, same as the viewer's per-viewer budget.
- **Input:** keyboard-first. No eviction keybinding in this
  chunk; a future "Purge texture cache" debug action (if added)
  goes on Ctrl+Shift+T and must call the eviction path, not a
  raw `destroyTexture` loop.
- **Config:** XDG config dir `~/.config/linkpoint/` (same as
  the macro settings file). When the budget becomes tunable,
  the key lives in the per-account settings file, not in a
  global file — the budget is a viewer setting, and viewer
  settings are per account in this shell.
- **Filament / Vulkan:** the store runs on the Vulkan backend.
  VRAM for the viewer formula comes from the Vulkan physical
  device memory properties (`VkPhysicalDeviceMemoryProperties`,
  device-local heaps) once the 3D view exists — NOT from
  `/proc/meminfo` (that is system RAM, and the viewer formula
  takes GPU VRAM). Until VRAM detection exists,
  `lp_texture_eviction_budget_for` is called with `vram_mb = 0`
  (autodetect floor 1024 MB) for display only.

## Deliberately NOT in this chunk

- No discard-level / mip-shedding symbol (see above).
- No LOD symbol (`selectMeshLod`, `getDetailFromTan`
  thresholds {0.03, 0.06, 0.24, 3.0}, `RenderVolumeLODFactor`
  1.0): the LOD-policy chunk, next, not this one. Rigged
  volumes are NOT excluded from culling (dynamic
  LastAnimExtents bounds instead) — recorded, not copied as an
  exclusion.
- No lazy-flush symbol (30 s unreferenced eviction): follow-up
  with its own call; it re-fetches on re-entry.
- No fetch-priority-by-virtual-size symbol: the trunk fetcher
  has no per-face pixel area; the 2-concurrent FIFO gate
  stands.
- No generic object-count cap: the viewer has none; do not
  invent one.

## Verification

`tools/eviction_harness.cpp` (non-Qt, g++ `-std=c++17 -Wall
-Wextra`): all 12 Android `TextureEvictionTest` vectors are
reproduced as stub expectations (every call fails honestly vs
the stub, `-1` / rc 1 / count `-1`), with the real `.so`
expectation stated per vector so the live leg reuses the same
binary. See `docs/VERIFICATION.md`, cycle-8 record. The live
leg (eviction under a scripted texture flood vs the local
OpenSim, diagnostics in the status bar, upload gate of 2 per
frame) waits on the base `.so` link + the Filament 3D view.
