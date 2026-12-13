# C509 — Thermal headroom (mirror cycle 509, Android PR #389)

Briefed PR #316 (merge 16c8d69b) was CI/tooling only — no shell
surface — so the leg fell through per brief order to PR #389
(merge 2fe085ab, head 794ca10c, base d3057b11, 9f +925/-120).
Contract: `include/linkpoint_linux/ThermalHeadroom.h`, Qt-free,
Linux desktop translation (mouse/keyboard, multi-window,
Filament Vulkan, base linuxX64/linuxArm64 .so C ABI).

- D-C509-1 sanitize/tiers: null/NaN/inf/<0 unavailable; OS
  thermal-throttling (MODERATE+) => THROTTLED; >=0.90
  THROTTLED; >=0.75 PRE_THROTTLE; else NORMAL. PRE_THROTTLE
  does not FPS-constrain; THROTTLED does.
- D-C509-2 poller: forecast 10 s, min interval 10000 ms,
  first poll immediate, cache inside interval, invalid/
  throwing provider keeps last valid, unsupported no-ops.
- D-C509-3 profiles: NORMAL user toggle/min=baseMin/max=1.0/
  HQ/no cap; PRE forced on/min=min(baseMin,0.90)/max=0.90/HQ/
  cap; THROTTLED or battery-saver 0.50-0.72/lightweight/cap.
- D-C509-4 cap: tier!=NORMAL or battery saver caps glow,
  DOF (needsPost), and stereo refraction; tier change marks
  dynamic-res dirty + glow resync; hysteresis 0.70/0.85 exits.
- D-C509-5 hint session: target = trunc(1e9/sanitizeHz),
  refresh NaN/inf/<=0=>60 clamp [24,240]; lazy create,
  update-on-change, failed update retried, report <=0
  ignored, close idempotent, exceptions swallowed.
- D-C509-6 step-down: divisor round(refresh/30) clamp [1,8],
  fps <=30, reason thermal > saver > low-bat.
- D-C509-7 Linux: hwmon/thermal-zone + UPower/power-profiles
  provider (platform-owned normalization), QTimer 10000 ms,
  QScreen refresh, Filament DynamicResolutionOptions, hint
  sink record-only + optional sched latency hint (pending,
  never ADPF equivalence). One poller per process, all views.

Defects not copied (7): stale cache forever on failed polls
(expires 30000 ms); clock-backwards/invalid poll params;
implausible finite headroom >10; boundary flapping (hysteresis);
battery-saver profile/renderer cap mismatch; hint creation
latching on transient failure; report path not applying
target changes. Also recorded: 100 Hz divisor/fps mismatch,
NaN baseMin propagation (sanitized).

Pending (contract-only): Qt6 QTimer/sysfs wiring, Filament
dynamic-res/glow/DOF wiring, base linux .so, live thermal
leg. Camera-bookmark Linux leg still owed.
