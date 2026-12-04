# Asset upload workflow — the Local Asset Upload Studio

Mirror cycle 120 (Dec 3, 2026): the asset-upload half of
Android trunk commit 6bb511b51f42fd10102e328293bf009ccfee7010
("feat: add asset upload workflow and render settings").
The render-settings half was mirrored in cycle 116;
preset groups in cycle 115; LinkpointHaptics, WorldChatBar
and the misc UI touches in the same commit are NOT this
cycle (later-cycle candidates).

## 1. Trunk provenance (verified this cycle)

- Commit 6bb511b51f42fd10102e328293bf009ccfee7010, parent
  d7fb4747 — fetched via the GitHub API (gh_commit.py +
  blob fetch with SHA-1 recomputation in the git blob
  frame, PAT route), NOT from the stale local Android
  tree. All 18 in-scope blobs MATCH.
- Files in 6bb511b5 (51, +11292/−1058); the upload half:
  `app/.../ui/AssetUploadLogic.kt` +526 (new),
  `AssetUploadPreviewCards.kt` +715 (new),
  `MeshUploadDialog.kt` +692/−176,
  `core/.../scene/ColladaToGltfConverter.kt` +771 (new),
  `core/.../cache/BackgroundAssetCache.kt` +460 (new),
  `core/.../scene/PredictiveTexturePreloader.kt` +568 (new),
  `MeshUploadEncoder.kt` +36/−5, `ViewerSession.kt` +151/−10
  upload hunks, `DiskByteCache.kt` +298/−33,
  `TextureData.kt` +237/−35, `AvatarAppearance.kt` +49/−1,
  `AvatarRig.kt` +55/−5, `SceneStore.kt` +30/−6; tests
  `AssetUploadLogicTest` +155, `ColladaToGltfConverterTest`
  +213, `PredictiveTexturePreloaderTest` +360,
  `AvatarSystemTest` +207, `CacheAndCredentialsTest` +244.
  Only the upload hunks of the shared files were taken.
- Trunk verification: AssetUploadLogicTest,
  ColladaToGltfConverterTest, PredictiveTexturePreloaderTest,
  AvatarSystemTest, CacheAndCredentialsTest (all run in the
  trunk's verify plan for this commit).
- Saved in the goal
  hidden_files/scratch-c120-linux/ (commit.json + diff.txt +
  diffs/ + trunk/ + blobs.json + fetch.py).

## 2. The model

`LpUploadKind` + `lp_upload_kind_detect` (pure) +
`lp_upload_next_owner_mask` (pure) +
`lp_upload_is_ready` (pure) + the five inspectors (pure) +
the Collada→glTF helpers (pure) + the mesh encoder helpers
(pure) + the cache bucket/policy/purge helpers (pure) + the
preloader planner helpers (pure) + the avatar-system support
helpers (pure) + twenty session verbs (PROPOSED-ONLY,
`LP_NOT_LINKED` from the stub).

- **Six kinds.** MESH "3D Mesh" .dae/.glb/.gltf, L$10,
  folder 49; IMAGE "Image" .png/.jpg/.webp/.tga/.j2k, L$10,
  folder 0; ANIMATION "Animation" .anim/.bvh, L$10, folder
  20; SOUND "Sound" .wav/.ogg, L$10, folder 1; MATERIAL
  "Material" .gltf/.json, L$0, folder 57; TEXT
  "Notecard / LSL" .txt/.lsl, L$0, folder 7. A script asset
  uploads with inventory type "script" and folder 10, NOT
  the TEXT kind's 7.
- **Kind detection** (extension first, then magic, then the
  fallback): Collada source (.dae ext, or "<COLLADA" in the
  first 512 bytes, case-insensitive, payload ≥ 16 bytes) →
  MESH; .glb ext or "glTF" magic → MESH; .gltf with
  "\"meshes\"" in the first 4096 bytes → MESH, without →
  MATERIAL; .json with "pbrMetallicRoughness" or
  "\"materials\"" in the first 2048 bytes → MATERIAL; image
  exts → IMAGE; .anim/.bvh → ANIMATION; .wav/.ogg → SOUND;
  .lsl/.txt → TEXT; magic fallback (size ≥ 4): the full
  4-byte PNG signature (89 50 4E 47) or the 3-byte JPEG
  prefix (FF D8 FF) → IMAGE, RIFF/OggS → SOUND, leading
  "HIERARCHY" (first 64 bytes, trimmed) → ANIMATION; else
  the fallback kind.
- **Permissions.** `nextOwnerPermissionsMask(modify, copy,
  transfer)`: base PERM_MOVE (0x80000); OR PERM_MODIFY
  (0x4000), PERM_COPY (0x8000), PERM_TRANSFER (0x2000) per
  toggle. SL enforces at least Copy OR Transfer: if BOTH
  copy and transfer are off, transfer is forced ON (modify
  is NOT forced). All-on mask = 0x8E000 = 581632, also the
  ViewerSession default `nextOwnerMask`. The dialog keeps
  the same invariant in the UI.
- **Readiness gate.** Any parse error blocks everything.
  MESH needs a Mesh inspection first (no Mesh inspection,
  no upload, whatever the stage); from Collada it then
  needs stage GLTF_READY + non-null glbBytes + non-empty
  llMeshBytes; direct .glb/.gltf needs DIRECT_GLTF_READY +
  non-empty llMeshBytes. MATERIAL needs a Material
  inspection + non-empty raw bytes. IMAGE / ANIMATION /
  SOUND / TEXT need non-empty raw bytes only. A pending or
  in-progress conversion MUST block the upload.
- **Upload flow (two-step, via the region's
  NewFileAgentInventory cap).** (1) POST LLSD metadata to
  obtain an `uploader` URL; (2) POST raw asset bytes. LLSD
  metadata: name (dialog caps 63 chars), description
  (session caps 127 chars, default "Uploaded from
  Linkpoint"), everyone_mask 0, group_mask 0,
  next_owner_mask (default 581632), expected_upload_cost
  (10 mesh/image/animation/sound, 0 material/text). Target
  folder: the explicit folder id when given, else the first
  inventory folder whose typeDefault matches the kind, else
  the inventory root, else UUID(0,0). Upload cap:
  CONNECTED and the cap string non-blank
  (`hasUploadCapability`). Typed verbs: texture
  (texture/0, 10), mesh (mesh/49, 10), sound (sound/1, 10),
  animation (animation/20, 10), material (material/57, 0),
  notecard (notecard/7, 0), script (lsltext/script/10, 0).
  Each success posts a system message and the studio keeps
  the last 10 receipts (newest first).
- **The dialog ("Local Asset Upload Studio").** Kind chips
  (testTag `upload_kind_<name>`), file pickers
  (zero-permission Android Photo Picker for images, SAF
  Document Picker otherwise; .glb export via CreateDocument
  "model/gltf-binary"), name/desc fields (63/127 caps),
  permission chips (defaults all ON), folder choice
  (Current Folder vs Default when an initial folder id is
  given), capability pill ("Grid Ready" vs "Connected
  region does not advertise NewFileAgentInventory" vs "Not
  connected to a grid — you can still convert .dae → glTF
  2.0 and save .glb locally"), submit enabled only when
  the payload is ready AND not uploading AND the cap is
  present. Wide layout at ≥ 820 dp (two panes, panel max
  1160 dp); narrow stacks (max 720 dp).
- **Conversion pipeline card.** 3-step pill (1 Collada .dae
  / glTF Source, 2 glTF 2.0 .glb, 3 Grid LLMesh), Y-up +
  unit-scale toggles (changing them re-arms
  PENDING_CONVERSION with "tap Convert .dae → glTF 2.0
  before uploading"), Convert / Reconvert / Save .glb
  actions, diagnostics banner, glTF JSON inspector toggle.
  The converted .glb is cached under "gltf_conv_" +
  SHA-256(salt + 0x00 + payload) (salt = options string)
  and round-tripped through `MeshUploadEncoder.parseGlb`
  before LLMesh encoding, so a converted payload is proven
  valid before it is offered for upload.
- **Collada → glTF 2.0** (pure Kotlin, no platform code).
  Parses `<asset>` (up_axis, default Y_UP when blank;
  `<unit meter>`, default 1.0; authoring_tool, default
  "Unknown"), `<library_effects>` (phong/blinn/lambert/
  constant, diffuse, emission, shininess) +
  `<library_materials>`, `<library_geometries>`
  (`<triangles>` + `<polylist>`). XML hardening: doctype
  declarations disallowed, external entities off, entity
  expansion off. Throws IllegalArgumentException on an
  empty payload, malformed XML, or no triangulated
  geometry. Axis: Z_UP → (x, z, −y); X_UP → (−y, x, z);
  Y_UP unchanged; applied only when convertToYUp is true.
  Unit scale multiplies positions by the `<unit meter>`
  factor when applyUnitScale is true. Materials:
  baseColorFactor from diffuse (default 1,1,1,1, clamped
  0..1), metallic always 0, roughness from shininess s in
  0..128 as `1 − (s/128)*0.85` clamped to [0.15, 1]
  (default 0.85 when absent), emissive from emission
  (default 0,0,0). Geometry: `<vertices>` POSITION/NORMAL/
  TEXCOORD inputs resolve through the vertices map;
  `<triangles>` corners as-is; `<polylist>` fan
  triangulated (vcount k → (0,k,k+1) for k in 1..vc−2).
  Vertices dedup by "posIndex/normIndex/uvIndex" key.
  Missing normals → face-normal accumulation, then
  normalize (zero-length → (0,1,0)); missing UVs → zeros.
  GLB packing: magic "glTF" 0x46546C67, version 2, JSON
  chunk "JSON" padded with 0x20, BIN chunk "BIN\0" padded
  with 0x00, 4-byte aligned; one scene/node/mesh, generator
  "Linkpoint Collada-to-glTF Converter", asset version
  "2.0", POSITION/NORMAL/TEXCOORD_0 accessors, indices
  UNSIGNED_SHORT (≤ 65535 verts) else UNSIGNED_INT, mode 4
  (TRIANGLES), POSITION min/max bounds, emissiveFactor only
  when some component > 0.001.
- **Mesh encoder** (pre-existing file, +36/−5 this commit).
  `parseModel` routes by magic + extension: "glTF" magic
  or .glb → `parseGlb`; .gltf or first non-whitespace byte
  '{' → `parseGltfJson`; else `parseCollada`.
  `parseGltfJson` accepts ONLY embedded base64 data: URIs
  ("data:...;base64,..."); an external .bin URI throws
  ("Export as binary .glb or embedded .gltf.").
  `parseGltfDocument` honours the buffer INDEX of each
  bufferView (new this commit — the old code read only
  buffer 0). Missing indices → sequential 0..n−1; missing
  NORMAL → computed face normals; missing TEXCOORD_0 →
  zeros. Index component types 5121/5123/5125.
  `encodeToLlMesh`: per submesh, vertex count 1..65535
  (else IllegalArgumentException), ≥ 1 triangle;
  positions/normals/UVs quantized to u16 against the
  submesh domain (degenerate position span widened by
  1e-4, UV span widened by 1.0 when degenerate; normals
  quantized against [−1,1], missing normal defaults
  (0,0,1)); indices clamped to [0, vertCount−1] and
  truncated to a multiple of 3. LLSD map keys:
  PositionDomain{Min,Max}, Position, Normal,
  TexCoord0Domain{Min,Max}, TexCoord0, TriangleList.
  Header LLSD: version 1, creator "Linkpoint Mesh
  Uploader", high_lod {offset 0, size <deflated size>};
  the high-LOD block is the deflated LLSD of the submesh
  maps.
- **Inspectors** (pure, JVM-testable).
  Image: PNG (89 50, size ≥ 4), JPEG (FF D8, size ≥ 3),
  WebP (RIFF....WEBP, size ≥ 12), JPEG 2000 (FF 4F, size ≥
  4), else .tga/.j2k/.jp2 by extension, else the extension
  uppercased ("IMAGE" when dot-less). Power-of-two = both
  dimensions > 0 and (v & (v−1)) == 0.
  Sound: OggS MAGIC ONLY (size ≥ 4; a .ogg extension with
  non-OggS bytes is NOT Ogg) → "Ogg Vorbis (.ogg)",
  everything null, no warning. RIFF/WAVE needs size ≥ 44
  and the RIFF/WAVE fourccs: walk chunks from offset 12
  (fmt "fmt " ≥ 16 bytes: format/channels/rate/byteRate/
  bits; "data": dataBytes clamped to the bytes actually
  present; chunk step = dataStart + chunkSize +
  (chunkSize & 1); a negative chunk size breaks the walk);
  duration = dataBytes / byteRate, only when byteRate > 0
  AND dataBytes > 0. Format label "RIFF WAVE (.wav)".
  Warnings in order: a fmt chunk WAS found and format != 1
  → not uncompressed PCM (a missing fmt chunk warns
  NOTHING); duration > 30.05 s → over 30 s; rate != 44100
  → not 44.1 kHz. Else: extension uppercased ("AUDIO" when
  dot-less) + "Unrecognized audio header" warning.
  Animation: BVH when .bvh or the first 4096 bytes,
  trimmed, start with "HIERARCHY": joints = count of
  whole-word ROOT/JOINT (jointCount null when 0), frames =
  "Frames: N" (case-insensitive), frameTime = "Frame Time:
  f" (case-insensitive), duration = frames × frameTime;
  format label "Biovision Hierarchy (.bvh)". Warnings: 0
  joints → no hierarchy; duration > 60.5 s → over 60 s.
  Binary .anim (≥ 12 bytes, LE, any extension): version
  u16, subVersion u16, priority i32, duration f32;
  plausible = v1.0, priority −1..6, duration finite
  0..600 s; duration AND priority are null when the header
  is NOT plausible; else "Binary header does not match
  standard SL .anim v1.0 format." Too small + not BVH →
  format label "Animation" + the too-small warning.
  Material: trimmed text must start with "{" (else "Not a
  valid glTF 2.0 PBR material JSON document."), then
  `GltfMaterial.parseGltf`. The C helper pins only the
  starts-with-"{" gate; full JSON validation is a base-side
  parse. Text: isLsl = .lsl ext OR (contains "default" AND
  contains "state_entry"); lineCount = Kotlin
  text.lines().size (newlines + 1; empty text = 1);
  preview = first 8 lines, capped at 420 chars. C counts
  charCount in BYTES (UTF-8); Kotlin text.length counts
  UTF-16 code units — they differ on non-BMP characters.
- **Background asset cache.** Engine: async write-behind
  for every DiskByteCache bucket (in-flight payloads stay
  readable in memory via pendingReader, so decoding never
  stalls on disk I/O); a 128-deep write queue (SUSPEND on
  overflow — the caller falls back to a synchronous write
  when the queue is saturated); a monitor loop sweeping
  every 45 s (plus a signal when 8 MiB have been written
  since the last sweep); an avatar prefetcher polling the
  SceneStore every 1.5 s and warming own + nearby avatars
  (max 24) on scene-version change. glTF cache: converted/
  downloaded .glb/.gltf stored in the GLTF_ASSETS bucket
  under "gltf_asset_" + key; conversion inputs cached under
  "gltf_conv_" + key. Key = SHA-256 hex of (salt bytes +
  0x00 + payload) (salt first, then one zero byte, then the
  payload). Empty payloads are never cached. get returns
  the pending write-behind bytes first, then disk.
  Prefetch order: own avatar first, then nearby avatars
  closest-first; per avatar: baked texture slots
  (HEAD/UPPER/LOWER/EYES/HAIR/SKIRT/LEFTARM/LEFTLEG/
  AUX1/AUX2/AUX3), active .anim tracks, then body
  attachments (HUD attachments skipped): rigged-mesh
  sculpts → mesh, other sculpts → sculpt, material ids →
  material + its already-parsed PBR channel textures,
  face textures resolved through the avatar appearance.
  NULL_ID / BLANK_ID / IMG_INVISIBLE / IMG_DEFAULT_AVATAR
  textures are never requested. Telemetry: running,
  pendingWrites, completedWrites, bytesWrittenInBackground,
  avatarAssetsPrefetched, gltfAssetsCached, lastSweepMs,
  lastPurge.
  Disk buckets: DOWNLOADS "downloads" weight 0.07 purge 0,
  SOUNDS "sounds" 0.08 purge 1, STREAMING "streaming" 0.20
  purge 2, MESHES_ASSETS "meshes_assets" 0.20 purge 3,
  TEXTURES "textures" 0.30 purge 4, GLTF_ASSETS
  "gltf_assets" 0.15 purge 5. Lower purgePriority is
  reclaimed FIRST (avatar glTF/textures survive longest).
  DIVERGENCE (recorded, not papered over): the cycle-75
  `LpCacheBucket` in this header has only 5 buckets (no
  GLTF_ASSETS) and no purgePriority — the new
  `LpAssetCacheBucket` is the trunk's 6-bucket table and
  does NOT replace the cycle-75 enum (its users keep it);
  the two tables must be reconciled when the base C ABI
  export lands.
  DiskSpacePolicy: minFreeDiskBytes default 512 MiB
  (clamp ≥ 0; policy MIN 128 MiB, MAX 4096 MiB are the
  settings bounds), highWaterRatio 0.90 (clamp 0.50..0.99),
  lowWaterRatio 0.75 (clamp 0.25..highWater),
  maxAssetAgeMs 14 days (0 disables), autoPurgeEnabled
  default true.
  `autoPurgeIfNeeded(nowMs, forceSweep)`, in order: (1)
  stale-age sweep (cutoff = now − maxAge; only when maxAge
  > 0 and cutoff > 0; reason STALE_AGE if it removed
  files); (2) low-disk (liveFree < minFree: reclaim
  minFree + safetyHeadroom − liveFree, where
  safetyHeadroom = minFree/6 capped at 128 MiB; reason
  LOW_DISK_SPACE if it removed files — this reason WINS
  over the high-water reason); (3) high-water (usage >
  highWaterBytes, or forceSweep and usage > lowWaterBytes:
  trim down to lowWaterBytes; reason CACHE_HIGH_WATER, or
  MANUAL_MAINTENANCE when forceSweep and usage ≤
  highWaterBytes — set only if the reason is not already
  LOW_DISK_SPACE). Disabled + no force → summary with
  reason NONE and the live diskPressureActive flag.
  timestampMs = nowMs only when files were removed, else
  0. Eviction walks buckets in purgePriority order
  (DOWNLOADS first), evictOldest(take) per bucket until
  the byte target is met; evictOldest(bytesToFree ≤ 0) and
  purgeOlderThan(cutoff ≤ 0) are no-ops returning an empty
  result. trimToSize(target) evicts LRU until bytesUsed ≤
  target. put() with a backgroundWriter hands the write
  off and returns; when the writer declines (queue
  saturated or payload over the bucket limit) the write
  lands synchronously via putImmediate.
- **Predictive texture preloader.** tick() is throttled:
  min interval 240 ms, halved to 120 ms on significant
  movement (speed ≥ 1.5 m/s OR turn dot < 0.992); the
  first pass always runs (lastPassMs == 0). Disabled →
  empty list + telemetry (enabled=false,
  queuedThisPass=0). A teleport jump (> 30 m in one
  interval) is ignored for velocity (speed 0); dt is
  clamped to [0.016, 2.0] s; speed is clamped to 24 m/s.
  resetMotion() clears the pose history (call on region
  change / teleport).
  Zones: viewport frustum (near 0.1, far = drawDistance
  clamped ≥ 16, FOV clamped 20..120, aspect ≥ 0.2); outer
  frustum = same pose pulled back 2.5 m along the forward
  vector, FOV + 32 deg (max 142), far = outerFar + 2.5;
  look-ahead frustum (only when speed ≥ 0.4 m/s OR turn
  dot < 0.997): eye advanced by velocity × 0.65 s,
  forward bent by turnDirection × 0.45, FOV + 18 deg (max
  135), far = outerFar; near halo = 18 m sphere (10 m on
  battery saver) around the eye. outerFar =
  min(draw × 1.18, draw + 36) — or on battery saver
  min(draw × 1.08, draw + 16).
  Avatars: baked slots (HEAD/UPPER/LOWER/EYES/HAIR/SKIRT
  only — six, not the prefetcher's eleven) + body-
  attachment textures (HUD attachments skipped); self is
  always in the predictive set (score 0); in-viewport
  avatars score 40 + dist × 0.8; outer-only avatars score
  10 + dist × 0.6 − approachBonus. World prims: ONLY
  outer-zone prims (in-viewport prims are skipped — the
  viewport sync already fetches them full-res); score 100
  + dist − min(radius × 2, 12) − approachBonus.
  approachBonus = velocity-alignment × 18 (speed ≥ 0.4)
  + turn-alignment × 22 (turn dot < 0.997), each dot
  clamped ≥ 0. Requests dedup by texture id (keeps the
  max target dim, the MIN score, ORs the avatar/outer
  flags), sorted by score ascending, capped at 12 per pass
  (5 on battery saver).
  Target mip dims: avatar ≤ 28 m → 128, else 64; world ≤
  24 m OR angular size (radius/dist) ≥ 0.14 → 64, else 32;
  battery saver caps avatars at 64 and world at 32.
  NULL_ID / BLANK_ID / IMG_INVISIBLE / IMG_DEFAULT_AVATAR
  are never requested; already-ready-or-queued textures
  are skipped.
  TextureFetcher: requestMip(id, targetDim) returns false
  when the full texture or a mip is already cached/queued,
  or when there is no capability and no local raw bytes;
  the target is clamped to [32, maxDimension]; a source
  already ≤ target promotes DIRECTLY to the full cache
  (no preview mip, no second decode); a real preview mip
  decodes only the J2K wavelet levels down to the target
  (discardLevelsFor: halve while max(w,h) > target) and is
  flagged isPreviewMip; promoting to full res reuses the
  cached J2K bytes with ZERO extra HTTP fetches (disk
  cache "tex_<uuid>", else a 32-entry in-memory raw LRU);
  preloadedMipCount / upgradedToFullCount count the two
  transitions; peekBest = full ?: mip; release() drops
  decoded pixels (failures are kept so bad textures are
  not re-requested). Concurrency: full gate 2, preload
  gate 2, HTTP gate 4; timeout 60 s; Accept
  "image/x-j2c".
- **Avatar-system support** (rode in 6bb511b5, not upload
  UI, but the upload studio's avatar prefetch + uploaded
  rigged meshes depend on it — mirrored here, labelled).
  mergeTextureEntries(previous, incoming, authoritative):
  incoming null → previous; previous null → incoming.
  Default slot: incoming wins iff it is concrete (not
  NULL_ID / IMG_DEFAULT_AVATAR) AND (authoritative OR
  previous is unset). Face slots: incoming wins iff
  previous is NOT concrete (any incoming, even unset,
  replaces it) OR (incoming is concrete AND
  authoritative). Authoritative = AvatarAppearance Low
  158; non-authoritative = ObjectUpdate /
  ImprovedTerseObjectUpdate. SceneStore applies the merge
  on appearance (authoritative), on ObjectUpdate
  (non-authoritative), and on motion updates for avatars
  (non-authoritative); a Killed change for an avatar also
  removes its avatar state now.
  hiddenClassicSlots gains an optional readyAttachmentIds
  filter: when supplied, only attachments whose geometry
  finished loading (localId in the set) hide classic body
  slots — no more headless/invisible avatars while mesh
  bodies stream in.
  AvatarRig: when the blended pose controls mPelvis, the
  pelvisOffsetZ is NOT applied (effective offset 0); the
  AvatarPose pelvis Z uses the effective offset.
  MeshSkinner: fitted-mesh collision volumes — when a
  joint's inverseBind carries the baked inverse of its
  avatar_skeleton.xml rest scale (detected by a row norm
  > 1.5 in the inverse-bind matrix, rest scale ~3.1x..33x
  for PELVIS/CHEST/LEFT_PEC etc.), the joint's rest scale
  is applied to JointWorld so the fitted mesh cancels to
  1:1 and deforms with shape sliders. Unit-scale joints
  and unit-scale inverse-binds pass through untouched.
  Skinning fallback adds pelvisOffset × heightScale to
  the fallback matrix Z (translation element 14) when the
  offset is non-zero.
  ViewerSession, carried (no new symbol): after a teleport
  completes, the session now sends AgentWearablesRequest
  (agentId, sessionId) alongside the AgentUpdate — the
  wearables re-request that the avatar prefetch relies on.

## 3. The contract

`include/linkpoint_base.h` — "ASSET UPLOAD WORKFLOW"
section, before the closing `#endif`. `LpUploadKind`
(6), `LpMeshConversionStage` (6), `LpMeshParser` (3),
`LpColladaUpAxis` (4), `LpAssetCacheBucket` (6 — the
trunk's table, NOT the cycle-75 `LpCacheBucket`),
`LpPurgeReason` (5), `LpUploadSoundWarning` (5),
`LpUploadAnimationWarning` (5); structs
`LpColladaOptions`, `LpColladaMaterial`,
`LpUploadImageInfo`, `LpUploadSoundInfo`,
`LpUploadAnimationInfo`, `LpUploadTextInfo`,
`LpDiskSpacePolicy`, `LpAutoPurgeSummary`,
`LpBackgroundCacheTelemetry`, `LpPredictivePreloadTelemetry`
(the last is cycle 116's — re-used, not re-declared),
`LpPredictiveTextureRequest`; constants
`LP_UPLOAD_PERM_*`, `LP_UPLOAD_NEXT_OWNER_MASK_DEFAULT`
581632, `LP_UPLOAD_COST_*`, `LP_UPLOAD_FOLDER_*` (incl.
`LP_UPLOAD_FOLDER_SCRIPT` 10), `LP_UPLOAD_NAME_MAX_LEN`
63, `LP_UPLOAD_DESC_MAX_LEN` 127,
`LP_UPLOAD_RECEIPTS_MAX` 10, `LP_UPLOAD_DIALOG_WIDE_DP`
820, `LP_UPLOAD_DIALOG_MAX_WIDTH_*` 1160/720,
`LP_UPLOAD_CAPABILITY_NAME` "NewFileAgentInventory",
`LP_UPLOAD_DEFAULT_DESCRIPTION` "Uploaded from Linkpoint",
`LP_MESH_LLMESH_*`, `LP_COLLADA_GLB_*`,
`LP_PREDICTIVE_SIGNIFICANT_*`, `LP_PREDICTIVE_LOOKAHEAD_TURN_DOT`,
`LP_PREDICTIVE_TELEPORT_JUMP_METERS`,
`LP_BACKGROUND_CACHE_*`, `LP_DISK_POLICY_*`,
`LP_AVATAR_TEXTURE_*` (NULL_ID zero UUID,
IMG_DEFAULT_AVATAR c228d1cf-4b5d-4ba8-84f4-899a0796aa97,
IMG_INVISIBLE 38b86f85-2575-52a9-a531-23108d8da837).

Pure helpers (stub-computed for real, NOT counted):
upload/detect (`lp_upload_kind_detect`,
`lp_upload_is_collada_source`, `lp_upload_next_owner_mask`,
`lp_upload_expected_cost`, `lp_upload_default_folder_type`,
`lp_upload_script_folder_type`, `lp_upload_is_ready`,
`lp_upload_format_byte_size`, `lp_upload_image_inspect`,
`lp_upload_sound_inspect`, `lp_upload_animation_inspect`,
`lp_upload_text_inspect`,
`lp_upload_material_looks_valid`); Collada
(`lp_collada_axis_transform`,
`lp_collada_shininess_to_roughness`,
`lp_collada_glb_header_valid`,
`lp_collada_fan_triangulate`,
`lp_collada_up_axis_from_string`); mesh encoder
(`lp_mesh_quantize`, `lp_mesh_parse_model_route`,
`lp_mesh_gltf_json_is_embedded`,
`lp_mesh_submesh_vertex_count_ok`); cache/policy
(`lp_asset_cache_bucket_dir_name`,
`lp_asset_cache_bucket_weight`,
`lp_asset_cache_bucket_purge_priority`,
`lp_asset_cache_bucket_purges_before`,
`lp_asset_cache_key_is_wellformed`,
`lp_disk_space_policy_clamp`,
`lp_disk_purge_reason_select`,
`lp_disk_safety_headroom`); preloader planner — NEW in
this cycle (`lp_predictive_significant_move`,
`lp_predictive_motion_speed`,
`lp_predictive_approach_bonus`,
`lp_predictive_avatar_score`, `lp_predictive_world_score`;
the tuning helpers `lp_predictive_max_requests_per_pass`,
`lp_predictive_near_halo_radius_meters`,
`lp_predictive_effective_interval_ms`,
`lp_predictive_outer_range_meters`,
`lp_predictive_select_target_mip_dimension` already landed
in cycle 116); avatar support
(`lp_avatar_texture_is_unset`,
`lp_avatar_merge_take_default`,
`lp_avatar_merge_take_face`,
`lp_avatar_collision_volume_scale_apply`,
`lp_avatar_pelvis_offset_effective`,
`lp_avatar_hidden_slot_ready_gated`).

Counted session verbs, +20, PROPOSED-ONLY: upload (9) —
`lp_upload_has_capability`,
`lp_upload_new_file_agent_inventory`, `lp_upload_texture`,
`lp_upload_mesh_model`, `lp_upload_sound_asset`,
`lp_upload_animation_asset`, `lp_upload_material_asset`,
`lp_upload_notecard_asset`, `lp_upload_script_asset`;
background cache (8) — `lp_background_cache_start/stop`,
`lp_background_cache_flush_pending_writes`,
`lp_background_cache_run_maintenance_now`,
`lp_background_cache_gltf_asset`,
`lp_background_cache_get_cached_gltf_asset`,
`lp_background_cache_prefetch_avatar_assets`,
`lp_background_cache_telemetry_get`; preloader (3) —
`lp_predictive_preload_tick`,
`lp_predictive_preload_set_enabled`,
`lp_predictive_preload_telemetry_get`. All return
`LP_NOT_LINKED` from the stub and never touch out
pointers. The freeze is owned by the base claim, not
decided here.

CORRECTION (cycle 120, owned here): cycle 116's
`lp_predictive_outer_range_meters` computed the SUM
(draw × 1.18 + 36) and its harness locked in 160 m →
224.8 m; the trunk at 6bb511b5 computes the MINIMUM
minOf(clampedDraw × 1.18, clampedDraw + 36) with
clampedDraw ≥ 16 m, so 160 m → 188.8 m. The stub and the
cycle-116 harness expectation are fixed in this cycle
(same check count, corrected value). The cycle-116 header
comment is corrected the same way.

## 4. Test vectors

From the trunk tests, pinned in
`tools/asset_upload_harness.cpp` (229 checks, 0 failures):

- Kind detection: .dae / `<COLLADA>` / .glb / glTF magic /
  .gltf+meshes → MESH; .gltf−meshes / .json+PBR →
  MATERIAL; .png/.jpg/.bmp → IMAGE; .anim/.bvh → ANIMATION;
  .wav/.ogg → SOUND; .lsl/.txt → TEXT; 4-byte PNG sig /
  FF D8 FF / RIFF / OggS / leading HIERARCHY magics;
  a 2-byte PNG prefix and FF D8 alone do NOT match.
- Collada source: `<collada>` lowercase matches
  (ignoreCase); a payload under 16 bytes never matches.
- Permissions: all-on 581632; all-off → 0x82000 (Transfer
  forced); modify-only → 0x86000; copy-only → 0x88000;
  modify+copy, no transfer → 0x8C000 (no forcing — copy is
  on). Costs 10/10/10/10/0/0; folders 49/0/20/1/57/7;
  script folder 10.
- Readiness: parse error blocks; Collada GLTF_READY +
  Mesh inspection + llMesh → ready; PENDING / CONVERTING /
  FAILED / no inspection / no llMesh → not ready; direct
  glTF DIRECT_GLTF_READY + llMesh → ready; material needs
  inspection + raw; others need raw only.
- Byte size: 512 → "512 B"; 1536 → "1.5 KB"; 2621440 →
  "2.50 MB".
- Image: PNG 128×128 → PoT; 100×128 → not PoT; WebP /
  JPEG 2000 by magic; .tga/.j2k by extension; dot-less →
  "IMAGE".
- Sound: 1 s mono 44100 Hz 16-bit PCM → channels 1, rate
  44100, bits 16, duration 1.0 s, no warning; OggS →
  "Ogg Vorbis (.ogg)"; .ogg ext with WAV bytes is NOT Ogg;
  22050 Hz → WRONG_RATE; 31 s → TOO_LONG; format 3 →
  NOT_PCM; odd JUNK chunk before fmt still parses; a WAV
  with no fmt chunk warns NOTHING; unrecognized → ext +
  UNRECOGNIZED; dot-less → "AUDIO".
- Animation: BVH 2 joints, 60 frames, Frame Time
  0.0333333 → duration ~2.0 s, no warning; no joints →
  NO_HIERARCHY, jointCount −1; lowercase frames:/frame
  time: still parse, 2000 frames → TOO_LONG; .anim v1.0
  priority 2, 3.5 s → plausible; priority 7 / version 2 →
  BAD_HEADER with duration/priority null; priority −1,
  duration 0 → plausible; tiny payload → "Animation" +
  TOO_SMALL; HIERARCHY after 100 spaces still found
  (4096-byte window).
- Text: .lsl → isLsl, 7 lines; default + state_entry in
  .txt → isLsl; "hello\nworld" → 2 lines, 11 chars; empty
  → 1 line; "a\n" → 2 lines.
- Material: "{" → valid; whitespace + "{" → valid; "["
  → invalid.
- Collada: Z_UP (1,2,3) → (1,3,−2); X_UP → (−2,1,3);
  golden vector (0,200,100) cm → (0,1,−2) m; shininess 64
  → 0.575; 0 → 1.0; 128 → 0.15; 200 → 0.15; GLB header
  validates, bad magic/version/length/odd length do not;
  quad fan → (0,1,2)(0,2,3); polygon past the corner count
  stops the fan; up-axis parse incl. lowercase "z_up" →
  Z_UP and "W_UP" → UNKNOWN.
- Mesh encoder: glTF magic / .glb → GLB; .gltf / leading
  "{" → GLTF_JSON; Collada text / empty → COLLADA;
  "data:...;base64,..." → embedded; external .bin → not;
  vertex bound 1..65535; quantize min → 0, max → 65535,
  mid → 32768, clamps, degenerate → 0.
- Cache/policy: all 6 dir names + weights (sum 1.00);
  purge priorities downloads 0 … glTF 5; key wellformed
  (prefix + 64 lowercase hex); policy clamp (high 2.0 →
  0.99, low 0.10 → 0.25, minFree −5 → 0, age −1 → 0,
  low > high → high); purge reason precedence
  (low-disk > high-water > stale-age; forced under
  high-water → MANUAL_MAINTENANCE); headroom minFree/6
  capped at 128 MiB.
- Preloader: significant move (speed ≥ 1.5, turn dot <
  0.992); motion speed (10 m/1 s → 10; teleport > 30 m →
  0; dt clamp; 24 m/s cap); approach bonus (+18 aligned,
  0 away, 0 below 0.4 m/s, +22 turn); avatar scores (self
  0; outer-only 10 + dist×0.6 − bonus; in-viewport 40 +
  dist×0.8, bonus ignored); world score 100 + dist −
  min(radius×2, 12) − bonus; outer range 160 m → 188.8 m
  (CORRECTED), 10 m → 18.88 m (clamped draw 16).
- Avatar: NULL_ID / IMG_DEFAULT_AVATAR unset;
  IMG_INVISIBLE not unset; merge take-default / take-face
  truth tables; collision-volume apply gate; pelvis
  offset 0 when the pose controls mPelvis; hidden-slot
  ready gate.
- Session verbs: all twenty → LP_NOT_LINKED with out
  pointers untouched (sentinel-checked).

## 5. Qt 6 consumption (no Qt 6 on this VM — contract only)

- The Local Asset Upload Studio is a Qt 6 dialog
  (QDialog, two-pane at ≥ 820 dp logical width — read
  `LP_UPLOAD_DIALOG_WIDE_DP` — else stacked; panel max
  widths 1160/720 dp). Kind chips carry the object names
  `upload_kind_<name>` (test hooks, same strings as the
  trunk's testTags). File picking: the platform file
  dialog (images via the system photo picker where
  available, otherwise the document picker); .glb export
  via a save-file dialog with MIME "model/gltf-binary".
- The studio drives the pure helpers for everything that
  does not need the session: kind detection on file pick,
  inspectors for the preview cards, the readiness gate for
  the submit button, the permission mask for the chips,
  the Collada helpers for the conversion card. The
  conversion itself (Collada → glTF) and the LLMesh encode
  are base-side work (see §9) — the dialog only arms the
  state machine and offers Save .glb once GLTF_READY.
- The upload itself is two calls: `lp_upload_has_capability`
  gates the submit button; `lp_upload_new_file_agent_inventory`
  (or the typed verb) performs the two-step POST. Name ≤ 63
  chars, description ≤ 127 chars (enforce in the dialog,
  not in the verb). Receipts: keep the last 10, newest
  first, each with a copy-UUID action.
- The background cache engine is a worker thread owned by
  the shell: start/stop with the session, `flush_pending_writes`
  before a clean shutdown, `run_maintenance_now` on the
  manual-maintenance action. The predictive preloader is a
  per-frame tick hook: call `lp_predictive_preload_tick`
  from the render loop (it throttles itself), `set_enabled`
  from the settings toggle, `resetMotion` semantics live in
  the pure `lp_predictive_motion_speed` / significant-move
  helpers the shell feeds from the camera pose.
- The avatar prefetch runs off the SceneStore version:
  on change, `lp_background_cache_prefetch_avatar_assets`
  (max 24) warms own + nearby avatars; the preloader's
  per-frame tick handles the viewport-adjacent mips.

## 6. Known unverified points (carried, not fixed)

- No Qt 6 build and no base .so link exist on this VM —
  contract + harness only. The dialog, the conversion,
  the LLMesh encode and the live upload are all
  unverified on Linux until the Qt shell + base export
  exist.
- The full Collada → glTF conversion (XML parse,
  geometry/material extraction, GLB packing) is NOT
  implemented in the stub — only its pure helpers
  (axis transform, shininess → roughness, GLB header
  check, fan triangulation, up-axis parse). The real
  converter is a base-side follow-up (§9).
- Full glTF JSON validation (`GltfMaterial.parseGltf`)
  is NOT in the stub — only the starts-with-"{" gate.
- No SHA-256 in the stub (same standing as the
  diagnostics fingerprint): only the key FORMAT rule is
  pinned (`gltf_conv_` / `gltf_asset_` + 64 lowercase
  hex).
- The trunk's own conversion round-trip (converted .glb
  parsed back through `parseGlb` before LLMesh encoding)
  is a base-side behaviour, not a stub check.
- Live upload legs (L-AU-1…) need a live session + real
  asset caps — Joe-gated; nothing here proves an upload
  reaches the grid.

## 7. Traps (do not "fix" them)

- The commit mixes halves: render-settings, chat,
  haptics and misc UI hunks share files with the upload
  hunks. Only the upload hunks are mirrored here.
- The trunk test greps for .gltf material detection by
  "\"meshes\"" presence — a material .gltf WITHOUT a
  meshes array is MATERIAL, even if it is a mesh file
  with no meshes. Do not "fix" the detector to sniff
  harder.
- The permission fallback forces TRANSFER, never COPY:
  all-off → Transfer ON, Modify OFF, Copy OFF (mask
  0x82000 = 532480). The dialog UI enforces the same
  invariant by flipping the OTHER toggle on.
- Material upload is FREE (expected cost 0) and so is
  text; the studio still shows "Free" for them, never
  "L$0". Script assets use folder type 10, not the TEXT
  kind's 7.
- The converted .glb round-trips through parseGlb BEFORE
  LLMesh encoding — a conversion that produces an
  unparseable .glb never reaches the upload gate.
- The preloader NEVER preloads in-viewport world prims
  (score rule excludes them) — only outer-zone prims and
  avatars. A harness that expects centre prims to be
  queued is wrong, not the contract.
- Battery saver does NOT halve the mip dim: it caps
  avatars at 64 and world at 32, and halves the per-pass
  cap (12 → 5) and the halo (18 → 10 m).
- The background cache's write queue is SUSPEND on
  overflow — the caller falls back to a synchronous
  write, so a saturated queue never drops a payload.
- The cycle-75 LpCacheBucket (5 buckets, no GLTF_ASSETS,
  no purgePriority) is NOT the trunk's CacheBucket — use
  LpAssetCacheBucket for this section's tables.
- C vs Kotlin rounding: lp_upload_format_byte_size uses
  C %.1f / %.2f (round-half-even); Kotlin's %.1f rounds
  half-up — a .05-boundary byte count can differ by one
  unit in the last place. The harness checks non-tie
  values only.
- C counts TEXT charCount in BYTES (UTF-8); Kotlin
  text.length counts UTF-16 code units — they differ on
  non-BMP characters. The contract pins bytes. Kotlin
  lines() also splits on a bare carriage return; the C
  helper counts '\n' only.
- The .anim plausibility window is priority −1..6 and
  duration 0..600 s — a priority-7 .anim is NOT plausible
  per the trunk, even though SL priorities run 0..4 (the
  trunk's window is wider by design).
- The OggS check is magic-only; the WAV check needs size
  ≥ 44; a WAV with no fmt chunk warns NOTHING; a data
  chunk is clamped to the bytes actually present.
- The BVH HIERARCHY window is 4096 bytes in
  inspectAnimation but 64 bytes in detectKind — different
  functions, different windows, both pinned.
- The outer range is the MINIMUM min(draw×1.18, draw+36),
  not the sum — cycle 116 got this wrong and cycle 120
  corrected it (stub + harness + header comment).

## 8. Live legs

- L-AU-1 — Login/session against local OpenSim
  (http://127.0.0.1:9000/ only): verify `hasUploadCapability`
  reports the cap absent on OpenSim (no
  NewFileAgentInventory cap) and the studio shows the
  "does not advertise" pill. Joe-gated: needs the Qt shell.
- L-AU-2 — Collada → glTF conversion on the real
  converter (base-side): the Blender 4.2 golden vector
  (Z_UP, unit 0.01, shininess 64 → 0.575, vertex
  (0,200,100) cm → (0,1,−2) m, 3 verts, 1 tri, GLB % 4
  == 0) must round-trip through parseGlb + LLMesh encode.
- L-AU-3 — Live upload to the grid: needs a live session
  + real asset caps + a funded account (L$10 per
  mesh/image/animation/sound). Joe-gated; NOT attempted
  in this cycle.
- L-AU-4 — Background cache engine live: write-behind
  readability, 45 s sweep, low-disk/high-water/stale
  purges against a real disk budget, avatar prefetch on a
  populated scene.
- L-AU-5 — Predictive preloader live: peripheral + near-
  halo prims preload at 32 px, centre prims do not, avatar
  baked textures outrank world prims, pan look-ahead ranks
  the turn-direction object first, promotion reuses cached
  J2K bytes with zero extra HTTP.

## 9. Base follow-ups

- F-AU-1 — Full Collada → glTF 2.0 converter in
  linkpoint-base (XML parse with the trunk's hardening,
  geometry/material extraction, GLB packing) + the
  `GltfMaterial.parseGltf` validator behind
  `lp_upload_material_looks_valid`'s "{" gate.
- F-AU-2 — MeshUploadEncoder in base: `parseModel`
  routing, `parseGlb`/`parseGltfJson` (embedded base64
  only), `parseCollada`, `encodeToLlMesh` (u16 quantization
  + LLSD header + deflated high-LOD block).
- F-AU-3 — The twenty session verbs as real base exports
  (two-step NewFileAgentInventory POST + raw-bytes POST;
  background cache engine with write-behind + sweeps +
  prefetch; predictive preloader tick with the planner).
  The freeze claim for the +20 PROPOSED-ONLY names is
  owned by the base claim, not decided here.
- F-AU-4 — Reconcile the cycle-75 `LpCacheBucket` (5
  buckets) with the trunk's 6-bucket `LpAssetCacheBucket`
  (GLTF_ASSETS + purgePriority) when the base C ABI export
  lands.
- F-AU-5 — SHA-256 key derivation (`gltf_conv_` /
  `gltf_asset_` + hex of salt + 0x00 + payload) in base;
  the stub pins only the key format.
- F-AU-6 — ViewerSession's post-teleport
  AgentWearablesRequest (carried in the trunk diff, no new
  symbol here) belongs to the session/teleport surface,
  not to this upload contract — verify it lands with the
  teleport work, not the upload work.
