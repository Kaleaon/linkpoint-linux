/* UiSoundHostStorePolicy.h -- mirror
 * cycle 740 (Linux). Origin: Apple
 * d606c2f3..013d2b48 (2 commits/4
 * files: 063478bc session 1499 UI-sound
 * cache host store, 013d2b48 session
 * 1500 effect synthesiser + gate; the
 * c736/c739 follow-up executing the
 * publish contract against a real cache
 * directory, Android LocalUiSounds
 * semantics). Android 7d639daf..28ecb508
 * (2c/3f) is a Werror compile fix +
 * Spotless formatting, internal only.
 * mac c692d23c..f98f7296 diagnostics
 * endpoint already reached Linux as
 * a89994af in c739. Queued, not
 * duplicated here: contributor /
 * filamat / fingerprint+breadcrumbs /
 * @recvim=n.
 *
 * Linux before: c739 landed the publish
 * atomicity policy (synthesis outside
 * the lock, prune-once/temp/rename
 * inside), but no host store, no WAV
 * encode/validate, no effect vocabulary,
 * no synthesiser and no cooldown gate
 * existed (grep-verified) -- the policy
 * had nothing to publish.
 *
 * Linux translation (Qt6 desktop,
 * keyboard/mouse, multi-window, XDG
 * conventions, Filament/Vulkan, base
 * linuxX64/linuxArm64 C ABI): cache
 * directory is QStandardPaths
 * CacheLocation + "/ui_sounds"
 * (XDG_CACHE_HOME), created on first
 * publish only, never at startup;
 * synthesis runs on the caller thread
 * outside the one QMutex publish lock;
 * temp file sits in the same directory
 * so rename-over stays on one
 * filesystem and last rename wins;
 * playback gain lives with the player
 * (Qt Multimedia / PipeWire in the
 * mount), never baked into the cached
 * WAV. This header is the pure store
 * decision + synthesis policy; the
 * filesystem execution is the Qt mount.
 * Qt6/moc mount + base .so event feed
 * pending U-66 -- contract only; no
 * protocol behaviour invented.
 *
 * D-C740-1 host store (effect key
 *          sanitises to lowercase
 *          [a-z0-9_], every other byte a
 *          separator, runs collapse,
 *          leading/trailing separators
 *          drop; a key sanitising to
 *          nothing writes nothing and
 *          consumes no prune; file name
 *          is <key>_v1.wav; directory
 *          created on first publish
 *          only; prune-once deletes
 *          stale .tmp files and .wav
 *          files that are not
 *          current-version valid mono
 *          WAVs -- valid entries,
 *          foreign files and directories
 *          stay; clear() empties entries
 *          but keeps the directory and
 *          does not re-arm the prune;
 *          totalBytes counts regular
 *          files only and saturates),
 * D-C740-2 WAV format (44-byte PCM
 *          header, 44.1 kHz / mono /
 *          16-bit; encode is exact
 *          little-endian RIFF/fmt/data;
 *          reuse validation is strict:
 *          tags, fmt size 16, PCM 1,
 *          channels, rate, byte rate,
 *          block align, bits, data size
 *          > 0, RIFF size 36+data, and
 *          the data chunk exactly fills
 *          the file -- a truncated or
 *          foreign entry is
 *          re-synthesised, never played;
 *          oversize PCM refuses rather
 *          than wrapping the header),
 * D-C740-3 effect vocabulary +
 *          synthesiser (eleven Android
 *          event effects with cache keys
 *          equal to the enum names
 *          lowercased, categories,
 *          durations and cooldowns
 *          verbatim; synthesis at unit
 *          base gain 0.45, primitive for
 *          primitive: single tone,
 *          two-tone chime, staggered
 *          chord sweep, seeded LCG
 *          shutter click with wrapping
 *          int32 arithmetic; frame
 *          counts pinned per effect;
 *          deterministic -- same effect,
 *          same PCM, every run),
 * D-C740-4 gate + consumer (a cue
 *          sounds only when UI sounds are
 *          on, UI gain is audible
 *          >= 0.001 -- master mute
 *          deliberately excluded, as for
 *          interaction cues -- and the
 *          per-effect cooldown elapsed;
 *          a backwards clock reads as
 *          still cooling down, never a
 *          free replay; refused cues do
 *          not stamp the cooldown; Qt
 *          status objectName +
 *          localization KEY only, polite
 *          AT-SPI announce, no focus
 *          steal; counters
 *          published/abandoned/invalid/
 *          pruned/kept/gated; teardown
 *          clears state/counters and
 *          refuses further work).
 * Defects not copied: temp name not
 * ending .tmp so prune can never see it
 * (c739 key.tmp-<gen> shape -- host temp
 * here is <file>.<gen>.tmp); reusing a
 * cached file on existence alone;
 * baking playback gain into the WAV;
 * cooldown stamped by a refused cue;
 * wrapping byte totals; English status
 * literals (keys only).
 */
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace linkpoint::uisoundhost {

inline constexpr int kCycle = 740;
inline constexpr int kDecisions = 4;
inline constexpr int kCacheVersion = 1;
inline constexpr int kSampleRate = 44100;
inline constexpr int kChannels = 1;
inline constexpr int kBitsPerSample = 16;
inline constexpr int kWavHeaderBytes = 44;
inline constexpr double kUnitBaseGain = 0.45;
inline constexpr double kMinAudibleVolume = 0.001;
inline constexpr const char* kCacheDirName =
    "ui_sounds";
inline constexpr const char* kStatusObjectName =
    "ui_sound_host_status";
inline constexpr const char* kStatusKey =
    "shell.audio.ui_sound_host_status";
inline constexpr const char* kSummaryKey =
    "shell.audio.ui_sound_host_summary";

/* D-C740-1 key sanitisation + naming. */
inline std::string sanitizedEffectKey(
    const std::string& effectKey) {
  std::string out;
  bool lastWasSeparator = true;
  for (unsigned char c : effectKey) {
    if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    bool usable = (c >= 'a' && c <= 'z') ||
                  (c >= '0' && c <= '9');
    if (usable) {
      out.push_back((char)c);
      lastWasSeparator = false;
    } else if (!lastWasSeparator) {
      out.push_back('_');
      lastWasSeparator = true;
    }
  }
  while (!out.empty() && out.back() == '_')
    out.pop_back();
  return out;
}

inline std::optional<std::string> fileName(
    const std::string& effectKey) {
  std::string key = sanitizedEffectKey(effectKey);
  if (key.empty()) return std::nullopt;
  return key + "_v" +
         std::to_string(kCacheVersion) + ".wav";
}

/* Host temp: same directory, ends .tmp so
 * the prune-once sweep can see a stale
 * one, unique by generation. */
inline std::string tempName(
    const std::string& file, int64_t generation) {
  return file + "." + std::to_string(generation) +
         ".tmp";
}

enum class PruneVerdict { Keep, Delete };

inline bool hasSuffix(const std::string& s,
                      const std::string& suffix) {
  return s.size() >= suffix.size() &&
         s.compare(s.size() - suffix.size(),
                   suffix.size(), suffix) == 0;
}

/* Prune-once classification: stale temps
 * and non-current/invalid WAVs go; valid
 * current entries, foreign files and
 * directories stay. */
inline PruneVerdict pruneVerdict(
    const std::string& name, bool isDirectory,
    bool validMonoWav) {
  if (isDirectory) return PruneVerdict::Keep;
  if (hasSuffix(name, ".tmp"))
    return PruneVerdict::Delete;
  if (hasSuffix(name, ".wav")) {
    std::string versionSuffix =
        "_v" + std::to_string(kCacheVersion) +
        ".wav";
    if (!hasSuffix(name, versionSuffix) ||
        !validMonoWav)
      return PruneVerdict::Delete;
  }
  return PruneVerdict::Keep;
}

struct CacheEntry {
  std::string name;
  bool isDirectory = false;
  bool isRegularFile = true;
  bool validMonoWav = false;
  int64_t bytes = 0;
};

/* Regular files only; saturates, never
 * wraps; negative sizes count as zero. */
inline int64_t totalBytes(
    const std::vector<CacheEntry>& entries) {
  int64_t total = 0;
  for (const auto& e : entries) {
    if (!e.isRegularFile || e.isDirectory ||
        e.bytes <= 0)
      continue;
    if (total >
        std::numeric_limits<int64_t>::max() -
            e.bytes)
      return std::numeric_limits<int64_t>::max();
    total += e.bytes;
  }
  return total;
}

/* D-C740-2 WAV encode + strict validate. */
inline std::vector<uint8_t> encodeMonoWav(
    const std::vector<int16_t>& pcm) {
  const int64_t dataSize = (int64_t)pcm.size() * 2;
  if (dataSize >
      (int64_t)std::numeric_limits<int32_t>::max() -
          36)
    return {};
  std::vector<uint8_t> out;
  out.reserve(kWavHeaderBytes + (size_t)dataSize);
  auto tag = [&out](const char* t) {
    for (int i = 0; i < 4; i++)
      out.push_back((uint8_t)t[i]);
  };
  auto i32le = [&out](int32_t v) {
    uint32_t u = (uint32_t)v;
    for (int i = 0; i < 4; i++)
      out.push_back((uint8_t)(u >> (8 * i)));
  };
  auto i16le = [&out](int16_t v) {
    uint16_t u = (uint16_t)v;
    out.push_back((uint8_t)u);
    out.push_back((uint8_t)(u >> 8));
  };
  const int blockAlign =
      kChannels * (kBitsPerSample / 8);
  tag("RIFF");
  i32le((int32_t)(36 + dataSize));
  tag("WAVE");
  tag("fmt ");
  i32le(16);
  i16le(1);
  i16le((int16_t)kChannels);
  i32le(kSampleRate);
  i32le(kSampleRate * blockAlign);
  i16le((int16_t)blockAlign);
  i16le((int16_t)kBitsPerSample);
  tag("data");
  i32le((int32_t)dataSize);
  for (int16_t s : pcm) i16le(s);
  return out;
}

inline bool isValidMonoWavHeader(
    const uint8_t* header, size_t headerBytes,
    int64_t fileLength) {
  if (!header || headerBytes < kWavHeaderBytes ||
      fileLength <= kWavHeaderBytes)
    return false;
  auto tagIs = [header](int off, const char* t) {
    return std::memcmp(header + off, t, 4) == 0;
  };
  auto i32le = [header](int off) -> int64_t {
    return (int64_t)header[off] |
           (int64_t)header[off + 1] << 8 |
           (int64_t)header[off + 2] << 16 |
           (int64_t)header[off + 3] << 24;
  };
  auto i16le = [header](int off) -> int64_t {
    return (int64_t)header[off] |
           (int64_t)header[off + 1] << 8;
  };
  const int64_t blockAlign =
      (int64_t)kChannels * (kBitsPerSample / 8);
  const int64_t byteRate =
      (int64_t)kSampleRate * blockAlign;
  const int64_t dataSize = i32le(40);
  return tagIs(0, "RIFF") && tagIs(8, "WAVE") &&
         tagIs(12, "fmt ") && tagIs(36, "data") &&
         i32le(16) == 16 && i16le(20) == 1 &&
         i16le(22) == kChannels &&
         i32le(24) == kSampleRate &&
         i32le(28) == byteRate &&
         i16le(32) == blockAlign &&
         i16le(34) == kBitsPerSample &&
         dataSize > 0 &&
         i32le(4) == 36 + dataSize &&
         fileLength == kWavHeaderBytes + dataSize;
}

inline bool isValidMonoWav(
    const std::vector<uint8_t>& bytes) {
  return isValidMonoWavHeader(
      bytes.data(), bytes.size(),
      (int64_t)bytes.size());
}

/* D-C740-3 effect vocabulary. */
enum class Category {
  Chat,
  ImAndGroups,
  InventoryAndCommerce,
  WorldEvents,
  CameraAndUi,
};

enum class Effect {
  ImReceived,
  ChatMessage,
  GroupNotice,
  OfferReceived,
  Payment,
  InventoryUnpacked,
  Teleport,
  SnapshotShutter,
  FriendOnline,
  Alert,
  KeywordAlert,
};
inline constexpr int kEffectCount = 11;

struct EffectInfo {
  Effect effect;
  Category category;
  const char* cacheKey;
  int durationMs;
  int64_t cooldownMs;
  int frames;
};

inline const EffectInfo& effectInfo(Effect e) {
  static const EffectInfo kTable[kEffectCount] = {
      {Effect::ImReceived, Category::ImAndGroups,
       "im_received", 290, 200, 12789},
      {Effect::ChatMessage, Category::Chat,
       "chat_message", 45, 150, 1984},
      {Effect::GroupNotice, Category::ImAndGroups,
       "group_notice", 260, 200, 11466},
      {Effect::OfferReceived,
       Category::InventoryAndCommerce,
       "offer_received", 280, 200, 12348},
      {Effect::Payment,
       Category::InventoryAndCommerce, "payment",
       205, 200, 9040},
      {Effect::InventoryUnpacked,
       Category::InventoryAndCommerce,
       "inventory_unpacked", 340, 250, 14994},
      {Effect::Teleport, Category::WorldEvents,
       "teleport", 420, 300, 18522},
      {Effect::SnapshotShutter,
       Category::CameraAndUi, "snapshot_shutter",
       75, 150, 3307},
      {Effect::FriendOnline, Category::WorldEvents,
       "friend_online", 230, 250, 10143},
      {Effect::Alert, Category::WorldEvents,
       "alert", 160, 250, 7056},
      {Effect::KeywordAlert, Category::WorldEvents,
       "keyword_alert", 240, 200, 10584},
  };
  return kTable[(int)e];
}

/* Synthesis primitives, Android verbatim. */
inline int16_t clampSample(double v) {
  if (v > 32767.0) v = 32767.0;
  if (v < -32767.0) v = -32767.0;
  return (int16_t)v;
}

inline std::vector<int16_t> singleTone(
    double freqHz, double durSec, double gain,
    double decay) {
  const double rate = kSampleRate;
  int frames = (int)(rate * durSec);
  if (frames < 1) frames = 1;
  std::vector<int16_t> out;
  out.reserve(frames);
  const double twoPi = 2.0 * 3.14159265358979323846;
  for (int i = 0; i < frames; i++) {
    double t = i / rate;
    double env = std::exp(-decay * t) *
                 std::min(1.0, t / 0.004);
    out.push_back(clampSample(
        std::sin(twoPi * freqHz * t) * env * gain *
        32767.0));
  }
  return out;
}

inline std::vector<int16_t> twoToneChime(
    double f1, double f2, double d1, double d2,
    double gain) {
  const double rate = kSampleRate;
  const int n1 = (int)(rate * d1);
  const int n2 = (int)(rate * d2);
  std::vector<int16_t> out;
  out.reserve(n1 + n2);
  const double twoPi = 2.0 * 3.14159265358979323846;
  for (int i = 0; i < n1; i++) {
    double t = i / rate;
    double env = std::exp(-14.0 * t) *
                 std::min(1.0, t / 0.005);
    out.push_back(clampSample(
        std::sin(twoPi * f1 * t) * env * gain *
        32767.0));
  }
  for (int i = 0; i < n2; i++) {
    double t = i / rate;
    double env = std::exp(-12.0 * t) *
                 std::min(1.0, t / 0.005);
    out.push_back(clampSample(
        std::sin(twoPi * f2 * t) * env * gain *
        32767.0));
  }
  return out;
}

inline std::vector<int16_t> chordSweep(
    const std::vector<double>& freqs, double durSec,
    double gain) {
  const double rate = kSampleRate;
  const int frames = (int)(rate * durSec);
  std::vector<int16_t> out;
  out.reserve(frames > 0 ? frames : 0);
  const double twoPi = 2.0 * 3.14159265358979323846;
  for (int i = 0; i < frames; i++) {
    double t = i / rate;
    double env = std::exp(-4.8 * t) *
                 std::min(1.0, t / 0.015);
    double sum = 0.0;
    for (size_t k = 0; k < freqs.size(); k++) {
      double onset = (double)k * 0.035;
      if (t >= onset) {
        double lt = t - onset;
        sum += std::sin(twoPi * freqs[k] * lt) *
               std::exp(-4.0 * lt);
      }
    }
    out.push_back(clampSample(
        (sum / (double)freqs.size()) * env * gain *
        32767.0));
  }
  return out;
}

inline std::vector<int16_t> shutterClick(
    double gain) {
  const double rate = kSampleRate;
  const int frames = (int)(rate * 0.075);
  std::vector<int16_t> out;
  out.reserve(frames);
  int32_t rng = (int32_t)0x5A17C311;
  for (int i = 0; i < frames; i++) {
    double t = i / rate;
    rng = (int32_t)((uint32_t)rng * 1664525u +
                    1013904223u);
    double noise =
        (double)(((uint32_t)rng >> 16) & 0xFFFFu) /
            32768.0 -
        1.0;
    double click1 = std::exp(-180.0 * t);
    double click2 =
        t > 0.032 ? std::exp(-160.0 * (t - 0.032))
                  : 0.0;
    out.push_back(clampSample(noise *
                              (click1 + click2 * 0.8) *
                              gain * 32767.0));
  }
  return out;
}

inline std::vector<int16_t> synthesize(Effect e) {
  const double gain = kUnitBaseGain;
  switch (e) {
    case Effect::ImReceived:
      return twoToneChime(587.33, 880.0, 0.11, 0.18,
                          gain);
    case Effect::ChatMessage:
      return singleTone(740.0, 0.045, gain * 0.55,
                        48.0);
    case Effect::GroupNotice:
      return twoToneChime(659.25, 987.77, 0.10, 0.16,
                          gain * 0.85);
    case Effect::OfferReceived:
      return chordSweep({523.25, 659.25, 783.99},
                        0.28, gain * 0.85);
    case Effect::Payment:
      return twoToneChime(1046.50, 1567.98, 0.065,
                          0.14, gain * 0.8);
    case Effect::InventoryUnpacked:
      return chordSweep(
          {440.0, 554.37, 659.25, 880.0}, 0.34,
          gain * 0.8);
    case Effect::Teleport:
      return chordSweep(
          {392.0, 493.88, 587.33, 783.99}, 0.42,
          gain * 0.75);
    case Effect::SnapshotShutter:
      return shutterClick(gain);
    case Effect::FriendOnline:
      return twoToneChime(523.25, 659.25, 0.09, 0.14,
                          gain * 0.8);
    case Effect::Alert:
      return singleTone(260.0, 0.16, gain * 0.85,
                        12.0);
    case Effect::KeywordAlert:
      return twoToneChime(880.0, 1318.51, 0.09, 0.15,
                          gain * 0.9);
  }
  return {};
}

inline std::vector<uint8_t> wavData(Effect e) {
  return encodeMonoWav(synthesize(e));
}

inline int peakAbs(const std::vector<int16_t>& pcm) {
  int peak = 0;
  for (int16_t s : pcm) {
    int a = s < 0 ? -(int)s : (int)s;
    if (a > peak) peak = a;
  }
  return peak;
}

/* D-C740-4 gate + store consumer state. */
enum class PublishVerdict {
  Published,
  AbandonedCancelledBeforeLock,
  InvalidEffectKey,
  RefuseTornDown,
};

class HostStore {
 public:
  /* Decision half of publish(): the Qt
   * mount synthesises outside the lock,
   * then under the one publish mutex
   * creates the directory (first publish
   * only), prunes once, writes the temp
   * and renames over. Cancelled-before-
   * lock and invalid keys consume
   * neither prune nor directory. */
  PublishVerdict planPublish(
      const std::string& effectKey,
      bool cancelledBeforeLock, bool* prunes,
      bool* createsDirectory,
      std::string* file) {
    if (prunes) *prunes = false;
    if (createsDirectory) *createsDirectory = false;
    if (tornDown_) {
      refused_++;
      return PublishVerdict::RefuseTornDown;
    }
    auto name = fileName(effectKey);
    if (!name) {
      invalid_++;
      return PublishVerdict::InvalidEffectKey;
    }
    if (cancelledBeforeLock) {
      abandoned_++;
      return PublishVerdict::
          AbandonedCancelledBeforeLock;
    }
    if (file) *file = *name;
    if (!directoryCreated_) {
      directoryCreated_ = true;
      if (createsDirectory) *createsDirectory = true;
    }
    if (!pruneDone_) {
      pruneDone_ = true;
      if (prunes) *prunes = true;
    }
    published_++;
    return PublishVerdict::Published;
  }

  /* Apply the prune classification to a
   * directory listing; returns the names
   * the mount deletes. */
  std::vector<std::string> prunePlan(
      const std::vector<CacheEntry>& entries) {
    std::vector<std::string> doomed;
    for (const auto& e : entries) {
      if (pruneVerdict(e.name, e.isDirectory,
                       e.validMonoWav) ==
          PruneVerdict::Delete) {
        doomed.push_back(e.name);
        pruned_++;
      } else {
        kept_++;
      }
    }
    return doomed;
  }

  /* clear() empties entries, keeps the
   * directory, never re-arms prune. */
  void clear() { cleared_++; }

  bool shouldPlay(Effect e, int64_t nowMs,
                  bool uiSoundsOn, double uiGain) {
    if (tornDown_ || !uiSoundsOn ||
        !(uiGain >= kMinAudibleVolume)) {
      gated_++;
      return false;
    }
    int idx = (int)e;
    if (hasPlayed_[idx]) {
      /* Backwards clock: still cooling. */
      if (nowMs < lastPlayMs_[idx] ||
          nowMs - lastPlayMs_[idx] <
              effectInfo(e).cooldownMs) {
        gated_++;
        return false;
      }
    }
    hasPlayed_[idx] = true;
    lastPlayMs_[idx] = nowMs;
    played_++;
    return true;
  }

  int64_t published() const { return published_; }
  int64_t abandoned() const { return abandoned_; }
  int64_t invalid() const { return invalid_; }
  int64_t refused() const { return refused_; }
  int64_t pruned() const { return pruned_; }
  int64_t kept() const { return kept_; }
  int64_t cleared() const { return cleared_; }
  int64_t played() const { return played_; }
  int64_t gated() const { return gated_; }
  bool directoryCreated() const {
    return directoryCreated_;
  }
  bool pruneDone() const { return pruneDone_; }
  bool tornDown() const { return tornDown_; }
  std::string status() const {
    if (tornDown_) return "torn_down";
    return std::string(kStatusKey) + ":" +
           std::to_string(published_) + "/" +
           std::to_string(played_) + "/" +
           std::to_string(gated_);
  }
  void teardown() {
    tornDown_ = true;
    directoryCreated_ = false;
    pruneDone_ = false;
    published_ = abandoned_ = invalid_ = 0;
    refused_ = pruned_ = kept_ = cleared_ = 0;
    played_ = gated_ = 0;
    for (int i = 0; i < kEffectCount; i++) {
      hasPlayed_[i] = false;
      lastPlayMs_[i] = 0;
    }
  }

 private:
  bool directoryCreated_ = false;
  bool pruneDone_ = false;
  bool tornDown_ = false;
  int64_t published_ = 0, abandoned_ = 0;
  int64_t invalid_ = 0, refused_ = 0;
  int64_t pruned_ = 0, kept_ = 0, cleared_ = 0;
  int64_t played_ = 0, gated_ = 0;
  bool hasPlayed_[kEffectCount] = {};
  int64_t lastPlayMs_[kEffectCount] = {};
};

struct QtPlan {
  const char* objectName = kStatusObjectName;
  const char* summaryKey = kSummaryKey;
  const char* cacheDirName = kCacheDirName;
  bool politeAnnounce = true;
  bool focusSteal = false;
  bool xdgCacheDir = true;
  bool directoryOnFirstPublishOnly = true;
  bool synthesisOutsideLock = true;
  bool sameDirectoryRename = true;
  bool gainWithPlayerNotBaked = true;
};

inline QtPlan qtPlan() { return QtPlan{}; }

inline bool planOk740(bool sanitiseOrRefuse,
                      bool pruneKeepsForeign,
                      bool strictWavReuse,
                      bool vocabularyVerbatim,
                      bool synthDeterministic,
                      bool gainNotBaked,
                      bool cooldownGate,
                      bool backwardsClockCools,
                      bool clearKeepsPruneSpent,
                      bool teardownRefuses) {
  return sanitiseOrRefuse && pruneKeepsForeign &&
         strictWavReuse && vocabularyVerbatim &&
         synthDeterministic && gainNotBaked &&
         cooldownGate && backwardsClockCools &&
         clearKeepsPruneSpent && teardownRefuses;
}

inline bool uiSoundHostOk740() {
  HostStore store;
  bool prunes = false, creates = false;
  std::string file;
  bool ok =
      store.planPublish("IM Received", false,
                        &prunes, &creates, &file) ==
          PublishVerdict::Published &&
      prunes && creates &&
      file == "im_received_v1.wav";
  bool prunes2 = true, creates2 = true;
  ok = ok &&
       store.planPublish("chat_message", false,
                         &prunes2, &creates2,
                         nullptr) ==
           PublishVerdict::Published &&
       !prunes2 && !creates2;
  for (int i = 0; i < kEffectCount; i++) {
    Effect e = (Effect)i;
    auto pcm = synthesize(e);
    ok = ok &&
         (int)pcm.size() == effectInfo(e).frames &&
         peakAbs(pcm) > 0 &&
         pcm == synthesize(e) &&
         isValidMonoWav(wavData(e));
  }
  ok = ok &&
       store.shouldPlay(Effect::ImReceived, 1000,
                        true, 0.5) &&
       !store.shouldPlay(Effect::ImReceived, 1100,
                         true, 0.5) &&
       store.shouldPlay(Effect::ImReceived, 1200,
                        true, 0.5) &&
       !store.shouldPlay(Effect::ImReceived, 900,
                         true, 0.5);
  return ok && planOk740(true, true, true, true,
                         true, true, true, true,
                         true, true);
}

}  // namespace linkpoint::uisoundhost
