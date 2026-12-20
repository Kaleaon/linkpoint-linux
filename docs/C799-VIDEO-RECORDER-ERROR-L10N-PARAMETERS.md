# C799 — Video recorder error l10n (Linux parameters)

Mirror cycle 799. Origin: Android `52f3fe7e`
"i18n(video): localize recorder error
messages" (exact via PAT commit read,
12 files).

## What Android did

`ViewportVideoRecorder` surfaced fourteen
hardcoded English messages through its state
errorMessage — storage blocks for record and
replay-save, encoder init/drain/failure,
finalize, worker unavailable, and clip save
failures. They now come from thirteen new
`world_video_error_*` keys in all 11 locales
(en, ar, de, es, fr, it, ja, ko, pt-rBR, ru,
zh-rCN; sorted, strings_world), the storage
messages carrying the required-MB `%1$d`
placeholder and `encoder_failed` serving both
the worker-fault and fault-fallback surfaces.
Exception messages are still preferred where
they were before.

## Linux translation (Qt6 desktop parameters)

- Multi-window desktop shell (mouse +
  keyboard): viewport window + recorder status
  surface, AT-SPI polite announcement, no
  focus steal. Clip destination is the XDG
  Videos-folder class, not Android
  Movies/Linkpoint — the resolved catalogue
  text owns that label; this policy never
  hardcodes a path. Filament/Vulkan and the
  base linuxX64/linuxArm64 C ABI are
  untouched — a shell error-label contract.
- D-C799-1 catalogue: exactly 13 keys,
  KEY-only, 11 locales, unique; 14 surfaces
  (encoder_failed reused); only the two
  storage keys take one `%1$d` argument;
  stable objectNames `video_recorder_error_*`
  never localize.
- D-C799-2 selection: each surface maps to
  exactly its own key; record vs replay-save
  storage, encoder vs replay-encoder init,
  save vs save-replay, and folder vs generic
  save failure never borrow each other's key;
  unknown surfaces are invalid.
- D-C799-3 formatting: non-blank exception /
  fault text is preferred verbatim
  (outer-trimmed) exactly where Android
  preferred it (encoder init, replay init,
  save-replay, finalize, encoder worker,
  drain, encoder failed + fault fallback,
  save) and ignored elsewhere (storage
  blocks, replay-save worker, folder save
  failures); caller-resolved text trimmed;
  missing locale shows the KEY itself, never
  silently English; the storage template must
  carry `%1$d` exactly once and required MB
  is ceil(minFreeBytes / MiB), at least 1,
  only under a positive floor with available
  bytes below it.
- D-C799-4 consumer: objectName + KEY only,
  reasons ok/invalid, per-reason counters,
  teardown clears counters and refuses until
  re-created.

## Defects not copied

Hardcoded English errors; English fallback
masking a missing locale; record key for
replay-save (or vice versa); exception text
leaking into surfaces that never showed it;
required-MB 0 or floor division understating
the floor; MB dropped or duplicated by a
template without/with repeated `%1$d`;
localized objectNames; Android Movies path
hardcoded on Linux.

## Pending (honest)

Qt6/moc recorder mount and base .so feed are
U-66 contract-only on this VM (no Qt6);
arm64 full-suite CI pending; #776 untouched.
Disk below the 55 GB floor this cycle: light
verification only, manifest checks and count
bump deferred (c798 + c799 catch-up queued).
