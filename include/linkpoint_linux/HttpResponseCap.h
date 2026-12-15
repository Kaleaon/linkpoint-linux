/* HttpResponseCap.h — mirror cycle 455 (Linux).
 *
 * Android PR #113 (merge 39c53bfd, HEAD form at
 * 052ce1a2) enforced per-request HTTP response byte
 * caps across Http, CachingHttp, UrlConnectionHttp
 * (incl. rawSocketRequest) and OkHttpViewerHttp so an
 * untrusted grid / capability / asset server cannot
 * OOM the viewer (CWE-789). Linux has no HTTP surface
 * in src/ yet (only the OpenSim login URL string), so
 * the exact cap arithmetic + bounded readers land
 * here Qt-free for the future Qt6 QNetworkAccessManager
 * wiring to consume (D-C455-1..5 in
 * docs/C455-HTTP-RESPONSE-CAP-PARAMETERS.md). The
 * readers operate on std::istream exactly as the
 * Android ones operate on InputStream: 8 KiB chunks,
 * no pre-allocation of an untrusted declared length,
 * IOException-equivalent std::runtime_error on
 * overflow with Android's exact messages. Cycle 506
 * (Android PR #376): oversize failures are the typed
 * HttpResponseTooLarge below, in place. */
#ifndef LINKPOINT_LINUX_HTTP_RESPONSE_CAP_H
#define LINKPOINT_LINUX_HTTP_RESPONSE_CAP_H

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <istream>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace linkpoint {
namespace httpcap {

/* Http companion constants, exact. */
inline constexpr int32_t kDefaultMaxResponseBytes =
    16 * 1024 * 1024;
inline constexpr int32_t kMaxErrorResponseBytes = 64 * 1024;
inline constexpr int32_t kMaxHeaderBytes = 64 * 1024;
inline constexpr int32_t kReadChunkBytes = 8 * 1024;
inline constexpr int32_t kInitialCapacityCap = 65536;
inline constexpr int32_t kDefaultTimeoutMs = 30000;

/* Domain caps, exact (PR #113 call sites, updated cycle
 * 503 for Android ce10de8b login/seed caps). */
inline constexpr int32_t kCapabilityBytes = 1 * 1024 * 1024;
inline constexpr int32_t kLoginXmlRpcBytes = 16 * 1024 * 1024;
inline constexpr int32_t kSeedBytes = 8 * 1024 * 1024;
inline constexpr int32_t kEventQueueBytes = 8 * 1024 * 1024;
inline constexpr int32_t kAssetBytes = 32 * 1024 * 1024;
inline constexpr int32_t kSoundDefaultBytes = 4 * 1024 * 1024;

enum class Domain : int32_t {
  Default = 0,        /* Http.DEFAULT_MAX_RESPONSE_BYTES */
  Capability = 1,     /* Caps / ViewerSession cap RPCs */
  EventQueue = 2,     /* Caps.MAX_EVENT_QUEUE_RESPONSE_BYTES (c503) */
  GridMetadata = 3,   /* GridInfoClient 1 MiB */
  LoginXmlRpc = 4,    /* LoginClient 16 MiB (c503) */
  GridInfo = 5,       /* LoginClient probe 1 MiB */
  VoiceSignaling = 6, /* VoiceSignaling 1 MiB */
  MaterialWriter = 7, /* MaterialWriter 1 MiB literal */
  Texture = 8,        /* TextureFetcher 32 MiB */
  Mesh = 9,           /* MeshFetcher 32 MiB */
  Sculpt = 10,        /* SculptFetcher 32 MiB literal */
  Sound = 11,         /* SoundFetcher maxBytesPerSound */
  CapabilityAssetCacheDefault = 12, /* 16 MiB default */
  Seed = 13,          /* Caps.MAX_SEED_RESPONSE_BYTES (c503) */
};

/* The cap a domain passes as maxResponseBytes.
 * Sound forwards its configured maxBytesPerSound
 * (default kSoundDefaultBytes); every other domain
 * is a fixed constant. */
inline int32_t domainCap(Domain domain,
                         int32_t soundMaxBytes =
                             kSoundDefaultBytes) {
  switch (domain) {
    case Domain::LoginXmlRpc:
      return kLoginXmlRpcBytes;
    case Domain::Seed:
      return kSeedBytes;
    case Domain::EventQueue:
      return kEventQueueBytes;
    case Domain::Capability:
    case Domain::GridMetadata:
    case Domain::GridInfo:
    case Domain::VoiceSignaling:
    case Domain::MaterialWriter:
      return kCapabilityBytes;
    case Domain::Texture:
    case Domain::Mesh:
    case Domain::Sculpt:
      return kAssetBytes;
    case Domain::Sound:
      return soundMaxBytes;
    case Domain::Default:
    case Domain::CapabilityAssetCacheDefault:
    default:
      return kDefaultMaxResponseBytes;
  }
}

/* HttpResponseTooLargeException (PR #376, c506):
 * IOException subclass carrying maxBytes +
 * declaredLength (default -1 = unknown/streamed).
 * Default message exact; caller message overrides. */
class HttpResponseTooLarge : public std::runtime_error {
 public:
  int32_t maxBytes;
  int64_t declaredLength;
  HttpResponseTooLarge(int32_t max, int64_t declared = -1)
      : std::runtime_error(
            declared > (int64_t)max
                ? "HTTP response body length " +
                      std::to_string(declared) +
                      " exceeds limit of " +
                      std::to_string(max) + " bytes"
                : "HTTP response body exceeded limit of " +
                      std::to_string(max) + " bytes"),
        maxBytes(max), declaredLength(declared) {}
  HttpResponseTooLarge(int32_t max, int64_t declared,
                       const std::string& message)
      : std::runtime_error(message), maxBytes(max),
        declaredLength(declared) {}
};

/* require(maxResponseBytes >= 0), exact message.
 * Android: IllegalArgumentException. */
inline void requireNonNegativeCap(int32_t maxResponseBytes) {
  if (maxResponseBytes < 0)
    throw std::invalid_argument(
        "maxResponseBytes must be non-negative: " +
        std::to_string(maxResponseBytes));
}

/* effectiveResponseCap, exact: status >= 400 bodies
 * are capped at min(caller cap, 64 KiB); every other
 * status (incl. 3xx) keeps the caller cap. */
inline int32_t effectiveResponseCap(int32_t status,
                                    int32_t maxResponseBytes) {
  requireNonNegativeCap(maxResponseBytes);
  return status >= 400
             ? std::min(maxResponseBytes,
                        kMaxErrorResponseBytes)
             : maxResponseBytes;
}

/* readBoundedBytes initial buffer sizing, exact:
 * declared > 0 -> min(declared, 65536) (a spoofed
 * Content-Length never pre-allocates the heap);
 * otherwise min(maxBytes, 8192). */
inline int32_t initialCapacity(int64_t declaredLength,
                               int32_t maxBytes) {
  if (declaredLength > 0)
    return (int32_t)std::min<int64_t>(declaredLength,
                                      kInitialCapacityCap);
  return std::min(maxBytes, kReadChunkBytes);
}

/* readBoundedBytes, exact: reject declaredLength >
 * maxBytes before reading a byte; stream in 8 KiB
 * chunks; throw the moment the streamed total
 * exceeds maxBytes (early abort, stream not drained).
 * A spoofed smaller declaredLength does not weaken
 * the streamed check. Exact boundary succeeds. */
inline std::vector<uint8_t> readBoundedBytes(
    std::istream& stream, int64_t declaredLength,
    int32_t maxBytes) {
  if (maxBytes < 0)
    throw std::invalid_argument(
        "maxBytes must be non-negative: " +
        std::to_string(maxBytes));
  if (declaredLength > (int64_t)maxBytes)
    throw HttpResponseTooLarge(maxBytes, declaredLength);
  std::vector<uint8_t> out;
  out.reserve((size_t)initialCapacity(declaredLength,
                                      maxBytes));
  std::vector<uint8_t> buf(kReadChunkBytes);
  int64_t total = 0;
  while (true) {
    stream.read(reinterpret_cast<char*>(buf.data()),
                (std::streamsize)buf.size());
    std::streamsize read = stream.gcount();
    if (read <= 0) break;
    total += read;
    if (total > (int64_t)maxBytes)
      throw HttpResponseTooLarge(maxBytes);
    out.insert(out.end(), buf.begin(), buf.begin() + read);
  }
  return out;
}

/* readBoundedFixedLength (raw socket), exact:
 * declared > max throws before reading; 0 is empty;
 * reads at most declaredLength in 8 KiB chunks and
 * returns the truncated body on EOF (no throw). */
inline std::vector<uint8_t> readBoundedFixedLength(
    std::istream& stream, int64_t declaredLength,
    int32_t maxBytes) {
  if (declaredLength > (int64_t)maxBytes)
    throw HttpResponseTooLarge(maxBytes, declaredLength);
  if (declaredLength == 0) return {};
  std::vector<uint8_t> out;
  out.reserve((size_t)std::min<int64_t>(
      declaredLength, kInitialCapacityCap));
  std::vector<uint8_t> buf(kReadChunkBytes);
  int64_t remaining = declaredLength;
  while (remaining > 0) {
    int64_t toRead =
        std::min<int64_t>((int64_t)buf.size(), remaining);
    stream.read(reinterpret_cast<char*>(buf.data()),
                (std::streamsize)toRead);
    std::streamsize read = stream.gcount();
    if (read <= 0) break;
    out.insert(out.end(), buf.begin(), buf.begin() + read);
    remaining -= read;
  }
  return out;
}

/* readAsciiLine, exact: returns {line, bytesRead}
 * where bytesRead counts every byte consumed
 * including the terminating '\n'; the line has a
 * trailing '\r' stripped. EOF with nothing read is
 * nullopt; EOF mid-line returns the partial line.
 * Exceeding maxLineBytes throws with the header
 * limit message (the constant, even when the
 * remaining budget passed in is smaller). */
inline std::optional<std::pair<std::string, int32_t>>
readAsciiLine(std::istream& input, int32_t maxLineBytes) {
  std::string buf;
  bool sawAny = false;
  int32_t bytesRead = 0;
  while (true) {
    int b = input.get();
    if (b == std::char_traits<char>::eof()) {
      if (!sawAny) return std::nullopt;
      if (!buf.empty() && buf.back() == '\r') buf.pop_back();
      return std::make_pair(buf, bytesRead);
    }
    sawAny = true;
    bytesRead++;
    if (bytesRead > maxLineBytes)
      throw std::runtime_error(
          "HTTP response header exceeded limit of " +
          std::to_string(kMaxHeaderBytes) + " bytes");
    if (b == '\n') {
      if (!buf.empty() && buf.back() == '\r') buf.pop_back();
      return std::make_pair(buf, bytesRead);
    }
    buf.push_back((char)b);
  }
}

/* Chunk-size line parsing, exact: the caller takes
 * substringBefore(';').trim() (extensions dropped);
 * empty or signed sizes are invalid; non-hex or
 * overflowing (> int64) sizes are invalid-or-
 * overflowed. Both throw; never a silent break. */
enum class ChunkSizeError : int32_t {
  Ok = 0,
  Invalid = 1,
  InvalidOrOverflowed = 2,
};
inline ChunkSizeError parseChunkSize(
    const std::string& rawLine, int64_t* outSize) {
  std::string sizeLine = rawLine.substr(
      0, rawLine.find(';'));
  size_t first = sizeLine.find_first_not_of(" \t\r\n");
  size_t last = sizeLine.find_last_not_of(" \t\r\n");
  sizeLine = first == std::string::npos
                 ? ""
                 : sizeLine.substr(first, last - first + 1);
  if (sizeLine.empty() || sizeLine[0] == '-' ||
      sizeLine[0] == '+')
    return ChunkSizeError::Invalid;
  int64_t value = 0;
  for (char c : sizeLine) {
    int digit;
    if (c >= '0' && c <= '9') digit = c - '0';
    else if (c >= 'a' && c <= 'f') digit = c - 'a' + 10;
    else if (c >= 'A' && c <= 'F') digit = c - 'A' + 10;
    else return ChunkSizeError::InvalidOrOverflowed;
    if (value > (INT64_MAX - digit) / 16)
      return ChunkSizeError::InvalidOrOverflowed;
    value = value * 16 + digit;
  }
  if (outSize) *outSize = value;
  return ChunkSizeError::Ok;
}
inline std::string chunkSizeErrorMessage(
    ChunkSizeError error, const std::string& sizeLine) {
  if (error == ChunkSizeError::Invalid)
    return "Invalid HTTP chunk size: '" + sizeLine + "'";
  return "Invalid or overflowed HTTP chunk size: '" +
         sizeLine + "'";
}

/* readChunkedBody, exact: size lines capped at
 * 64 KiB; a chunk that would push the total past
 * maxBytes throws before its bytes are read; EOF
 * mid-chunk throws; the 0-chunk's trailer lines
 * share one fresh 64 KiB budget; the CRLF after
 * each chunk is consumed (64 KiB line cap). */
inline std::vector<uint8_t> readChunkedBody(
    std::istream& input, int32_t maxBytes) {
  std::vector<uint8_t> out;
  out.reserve((size_t)std::min(maxBytes, kReadChunkBytes));
  std::vector<uint8_t> buf(kReadChunkBytes);
  int64_t totalRead = 0;
  while (true) {
    auto sizeLineOpt = readAsciiLine(input, kMaxHeaderBytes);
    if (!sizeLineOpt) break;
    std::string raw = sizeLineOpt->first;
    std::string trimmed = raw.substr(0, raw.find(';'));
    size_t first = trimmed.find_first_not_of(" \t\r\n");
    size_t last = trimmed.find_last_not_of(" \t\r\n");
    trimmed = first == std::string::npos
                  ? ""
                  : trimmed.substr(first, last - first + 1);
    int64_t chunkSize = 0;
    ChunkSizeError err = parseChunkSize(raw, &chunkSize);
    if (err != ChunkSizeError::Ok)
      throw std::runtime_error(
          chunkSizeErrorMessage(err, trimmed));
    if (chunkSize == 0) {
      int32_t trailerRemaining = kMaxHeaderBytes;
      while (true) {
        auto trailer =
            readAsciiLine(input, trailerRemaining);
        if (!trailer) break;
        trailerRemaining -= trailer->second;
        if (trailer->first.empty()) break;
      }
      break;
    }
    if (chunkSize > (int64_t)maxBytes - totalRead)
      throw HttpResponseTooLarge(
          maxBytes, -1,
          "Chunked HTTP response exceeded limit of " +
              std::to_string(maxBytes) + " bytes");
    int64_t remaining = chunkSize;
    while (remaining > 0) {
      int64_t toRead =
          std::min<int64_t>((int64_t)buf.size(), remaining);
      input.read(reinterpret_cast<char*>(buf.data()),
                 (std::streamsize)toRead);
      std::streamsize read = input.gcount();
      if (read <= 0)
        throw std::runtime_error(
            "Unexpected EOF while reading HTTP chunk");
      out.insert(out.end(), buf.begin(),
                 buf.begin() + read);
      totalRead += read;
      remaining -= read;
    }
    readAsciiLine(input, kMaxHeaderBytes);
  }
  return out;
}

/* Raw-socket body dispatch, exact precedence:
 * HEAD / 204 / 304 -> empty (body never read);
 * else chunked; else Content-Length fixed; else
 * close-delimited bounded read. */
enum class BodyKind : int32_t {
  Empty = 0,
  Chunked = 1,
  FixedLength = 2,
  CloseDelimited = 3,
};
inline BodyKind bodyKind(bool methodIsHead, int32_t status,
                         bool transferChunked,
                         bool hasContentLength) {
  if (methodIsHead || status == 204 || status == 304)
    return BodyKind::Empty;
  if (transferChunked) return BodyKind::Chunked;
  if (hasContentLength) return BodyKind::FixedLength;
  return BodyKind::CloseDelimited;
}

/* Content-Length header parsing, exact: trimmed;
 * unparseable (incl. overflow) is malformed; a
 * parsed negative is its own error. (Kotlin
 * toLongOrNull accepts a leading '+'; so does this.) */
enum class ContentLengthError : int32_t {
  Ok = 0,
  Malformed = 1,
  Negative = 2,
};
inline ContentLengthError parseContentLength(
    const std::string& rawHeader, int64_t* outLength) {
  size_t first = rawHeader.find_first_not_of(" \t\r\n");
  size_t last = rawHeader.find_last_not_of(" \t\r\n");
  std::string header = first == std::string::npos
                           ? ""
                           : rawHeader.substr(
                                 first, last - first + 1);
  if (header.empty()) return ContentLengthError::Malformed;
  size_t i = 0;
  bool negative = false;
  if (header[i] == '+' || header[i] == '-') {
    negative = header[i] == '-';
    i++;
  }
  if (i >= header.size())
    return ContentLengthError::Malformed;
  int64_t value = 0;
  for (; i < header.size(); i++) {
    char c = header[i];
    if (c < '0' || c > '9')
      return ContentLengthError::Malformed;
    int digit = c - '0';
    if (value > (INT64_MAX - digit) / 10)
      return ContentLengthError::Malformed;
    value = value * 10 + digit;
  }
  if (negative && value != 0) {
    if (outLength) *outLength = -value;
    return ContentLengthError::Negative;
  }
  if (outLength) *outLength = value;
  return ContentLengthError::Ok;
}

/* CachingHttp cache-hit guard, exact: a cached body
 * larger than the caller's cap throws (it is NOT
 * served, NOT evicted-and-refetched); equal serves.
 * The delegate always receives the caller's cap. */
inline void checkCachedSize(int64_t cachedSize,
                            int32_t maxResponseBytes) {
  requireNonNegativeCap(maxResponseBytes);
  if (cachedSize > (int64_t)maxResponseBytes)
    throw HttpResponseTooLarge(
        maxResponseBytes, cachedSize,
        "Cached HTTP response body (" +
            std::to_string(cachedSize) +
            " bytes) exceeds limit of " +
            std::to_string(maxResponseBytes) + " bytes");
}

/* UrlConnectionHttp upfront declared-length check,
 * exact: HEAD is exempt (headers only); every other
 * method rejects declared > effectiveCap before the
 * body stream is touched. OkHttp has no such upfront
 * check — readBoundedBytes' declared check covers it
 * (HEAD included there, via contentLength). */
inline void checkDeclaredLength(bool methodIsHead,
                                int64_t declaredLength,
                                int32_t effectiveCap) {
  if (!methodIsHead &&
      declaredLength > (int64_t)effectiveCap)
    throw HttpResponseTooLarge(effectiveCap,
                               declaredLength);
}

/* Interface-default dispatch, exact: request()
 * routes GET/POST/PUT/DELETE (case-insensitive)
 * forwarding maxResponseBytes, default put()
 * delegates to post() forwarding the cap, default
 * delete() answers 405 with an empty body, and any
 * other method is UnsupportedOperationException.
 * CachingHttp instead forwards unknown methods to
 * its delegate's request() with the cap. Test fakes
 * MUST forward the cap the same way (D-C455-4). */
enum class Dispatch : int32_t {
  Get = 0,
  Post = 1,
  Put = 2,
  Delete = 3,
  DelegateRequest = 4, /* CachingHttp unknown method */
  Unsupported = 5,     /* Http default unknown method */
};
inline Dispatch dispatchMethod(const std::string& method,
                               bool cachingWrapper) {
  std::string upper = method;
  std::transform(upper.begin(), upper.end(), upper.begin(),
                 [](unsigned char c) {
                   return (char)std::toupper(c);
                 });
  if (upper == "GET") return Dispatch::Get;
  if (upper == "POST") return Dispatch::Post;
  if (upper == "PUT") return Dispatch::Put;
  if (upper == "DELETE") return Dispatch::Delete;
  return cachingWrapper ? Dispatch::DelegateRequest
                        : Dispatch::Unsupported;
}

/* ---- Mirror cycle 627: bounded collector forwarding ----
 * Apple 49b22629 changed only optional-call syntax on the
 * 13 forwarded delegate calls in BoundedDataDelegate; the
 * substantive contract verified at that head is that a
 * collector which takes over a task must not drop the
 * caller's or session's existing guards. Linux c455 had
 * the bounded readers but no collector contract. This is
 * the Qt-free policy the QNetworkAccessManager/QNetworkReply
 * wiring consumes (docs/C627). Presence of a handler is
 * NOT implementation of an event: routing requires the
 * explicit implements flag (Apple's responds(to:) check),
 * never an assumed vtable/slot. */
inline constexpr int32_t kCycle627 = 627;
inline constexpr int32_t kDecisions627 = 5;
inline constexpr const char* kOriginSha627 =
    "49b226295afbbf27100fc0f1e0300a4e8a1af64a";

enum class CollectorEvent : int32_t {
  Redirect = 0, Challenge = 1, SendProgress = 2,
  NeedBodyStream = 3, Metrics = 4, Complete = 5,
};
struct HandlerSet {
  bool taskPresent = false, taskImplements = false;
  bool sessionTaskPresent = false,
       sessionTaskImplements = false;
  bool sessionPresent = false, sessionImplements = false;
};
enum class ForwardRoute : int32_t {
  Task = 0, SessionTask = 1, Session = 2,
  DefaultAllowRequest = 3, DefaultPerformHandling = 4,
  DefaultNilStream = 5, Drop = 6,
  BothTaskAndSessionTask = 7,
};
struct ForwardDecision {
  ForwardRoute route;
  bool toTask, toSessionTask, toSession;
};
inline ForwardDecision forwardDecision(
    CollectorEvent event, const HandlerSet& h) {
  const bool task = h.taskPresent && h.taskImplements;
  const bool stask =
      h.sessionTaskPresent && h.sessionTaskImplements;
  const bool sess = h.sessionPresent && h.sessionImplements;
  auto one = [](ForwardRoute r) {
    return ForwardDecision{r, r == ForwardRoute::Task,
        r == ForwardRoute::SessionTask,
        r == ForwardRoute::Session};
  };
  switch (event) {
    case CollectorEvent::Complete:
      /* Cleanup runs on BOTH, never else-if: redirect-count
       * / session cleanup must not be starved by the task
       * handler (Apple-exact). */
      if (task && stask)
        return {ForwardRoute::BothTaskAndSessionTask,
                true, true, false};
      if (task) return one(ForwardRoute::Task);
      if (stask) return one(ForwardRoute::SessionTask);
      return one(ForwardRoute::Drop);
    case CollectorEvent::Redirect:
      if (task) return one(ForwardRoute::Task);
      if (stask) return one(ForwardRoute::SessionTask);
      /* Default follows the ORIGINAL request, never a
       * nil/cancelled one. */
      return one(ForwardRoute::DefaultAllowRequest);
    case CollectorEvent::Challenge:
      if (task) return one(ForwardRoute::Task);
      if (stask) return one(ForwardRoute::SessionTask);
      if (sess) return one(ForwardRoute::Session);
      return one(ForwardRoute::DefaultPerformHandling);
    case CollectorEvent::NeedBodyStream:
      if (task) return one(ForwardRoute::Task);
      if (stask) return one(ForwardRoute::SessionTask);
      /* Nil stream fails the upload; it never hangs
       * waiting for a handler that does not exist. */
      return one(ForwardRoute::DefaultNilStream);
    case CollectorEvent::SendProgress:
    case CollectorEvent::Metrics:
    default:
      if (task) return one(ForwardRoute::Task);
      if (stask) return one(ForwardRoute::SessionTask);
      return one(ForwardRoute::Drop);
  }
}

enum class CollectorOutcome : int32_t {
  Pending = 0, Success = 1, TooLargeDeclared = 2,
  TooLargeBody = 3, InvalidAccumulation = 4,
  CallerCancelled = 5, Failed = 6, BadResponse = 7,
};
enum class CollectorError : int32_t {
  None = 0, Cancelled = 1, Other = 2,
};
enum class HeadersDecision : int32_t {
  Allow = 0, CancelTooLarge = 1, CancelAlreadyFinished = 2,
};
enum class DataDecision : int32_t {
  Append = 0, CancelTooLarge = 1, CancelInvalid = 2,
  IgnoredAlreadyFinished = 3,
};

/* Collector state: headers-alone declared rejection,
 * streamed cap with the offending chunk never appended,
 * exactly-once finish, retained until completion even
 * after an early cap rejection (so completion forwarding
 * still runs), caller-cancellation mapping only when the
 * caller cancelled AND the transport reports cancelled. */
class BoundedCollector {
 public:
  explicit BoundedCollector(int32_t maxResponseBytes)
      : max_(maxResponseBytes) {
    requireNonNegativeCap(maxResponseBytes);
  }
  bool start() {
    if (started_) return false;
    started_ = true; retained_ = true; return true;
  }
  void markCallerCancelled() { callerCancelled_ = true; }
  HeadersDecision onHeaders(int32_t status,
                            int64_t declaredLength) {
    if (finished_)
      return HeadersDecision::CancelAlreadyFinished;
    int32_t limit = effectiveResponseCap(status, max_);
    if (declaredLength > (int64_t)limit) {
      finish(CollectorOutcome::TooLargeDeclared);
      return HeadersDecision::CancelTooLarge;
    }
    limit_ = limit; total_ = 0; appended_ = 0;
    hasResponse_ = true;
    capacity_ = initialCapacity(declaredLength, limit);
    return HeadersDecision::Allow;
  }
  DataDecision onData(int64_t chunkSize) {
    if (finished_)
      return DataDecision::IgnoredAlreadyFinished;
    if (chunkSize < 0) {
      finish(CollectorOutcome::InvalidAccumulation);
      return DataDecision::CancelInvalid;
    }
    /* limit_ is 0 before headers (Apple-exact): body
     * bytes before a response are over a zero limit,
     * never silently buffered. */
    if (total_ > limit_ || chunkSize > limit_ - total_) {
      finish(CollectorOutcome::TooLargeBody);
      return DataDecision::CancelTooLarge;
    }
    total_ += chunkSize; appended_ += chunkSize;
    return DataDecision::Append;
  }
  /* Returns true only for the call that finishes the
   * collector; forwarding (forwardDecision) is decided
   * by the caller BEFORE this, on every completion. */
  bool complete(CollectorError error,
                bool hasFallbackResponse) {
    retained_ = false; completed_ = true;
    if (finished_) return false;
    if (error != CollectorError::None)
      finish(callerCancelled_ &&
                     error == CollectorError::Cancelled
                 ? CollectorOutcome::CallerCancelled
                 : CollectorOutcome::Failed);
    else if (hasResponse_ || hasFallbackResponse)
      finish(CollectorOutcome::Success);
    else
      finish(CollectorOutcome::BadResponse);
    return true;
  }
  CollectorOutcome outcome() const { return outcome_; }
  bool finished() const { return finished_; }
  bool completed() const { return completed_; }
  bool retained() const { return retained_; }
  int64_t total() const { return total_; }
  int64_t appended() const { return appended_; }
  int32_t limit() const { return limit_; }
  int32_t capacity() const { return capacity_; }
  int finishCount() const { return finishCount_; }

 private:
  void finish(CollectorOutcome o) {
    if (finished_) return;
    finished_ = true; outcome_ = o; finishCount_++;
  }
  int32_t max_, limit_ = 0, capacity_ = 0;
  int64_t total_ = 0, appended_ = 0;
  bool started_ = false, retained_ = false,
       finished_ = false, completed_ = false,
       callerCancelled_ = false, hasResponse_ = false;
  CollectorOutcome outcome_ = CollectorOutcome::Pending;
  int finishCount_ = 0;
};

inline bool boundedCollector627Ok() {
  HandlerSet none;
  HandlerSet taskOnly; taskOnly.taskPresent = true;
  taskOnly.taskImplements = true;
  HandlerSet both = taskOnly;
  both.sessionTaskPresent = true;
  both.sessionTaskImplements = true;
  BoundedCollector c(10); c.start();
  bool ok = forwardDecision(CollectorEvent::Redirect, none)
                    .route ==
                ForwardRoute::DefaultAllowRequest &&
            forwardDecision(CollectorEvent::Complete, both)
                    .route ==
                ForwardRoute::BothTaskAndSessionTask &&
            c.onHeaders(200, 10) == HeadersDecision::Allow &&
            c.onData(10) == DataDecision::Append &&
            c.complete(CollectorError::None, false) &&
            c.outcome() == CollectorOutcome::Success &&
            !c.retained();
  return ok;
}
inline bool planOk627(bool a, bool b, bool c, bool d, bool e,
                      bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

/* ---- Mirror cycle 629: finish before cancel ----
 * Apple a1a0b974 (s1322): at all three cap-rejection
 * sites the collector now finishes with the cap error
 * BEFORE cancelling the transport. Cancelling first
 * let didCompleteWithError(.cancelled) race the cap
 * error for the continuation, so the caller surfaced
 * CancellationError / -1001 instead of the cap verdict.
 * The watchdog polling task.response is a belt only:
 * Appetize at 628ebab4 showed task.response itself can
 * stay deferred on a headers-only stall, so it is never
 * the sole guard. Parent 628ebab4 (absent on Linux):
 * declaredLength is identity-only on every path. */
inline constexpr int32_t kCycle629 = 629;
inline constexpr int32_t kDecisions629 = 5;
inline constexpr const char* kOriginSha629 =
    "a1a0b9748387b4215bf330e69357175bcbfc4678";
inline constexpr int32_t kWatchdogPollMs629 = 25;

enum class RejectionSite : int32_t {
  Watchdog = 0, DeclaredHeaders = 1, StreamingData = 2,
};
enum class RejectionStep : int32_t {
  FinishCapError = 0, CancelTransport = 1,
  IgnoreCancelledCompletion = 2,
};
/* The one legal order at every site, no exceptions:
 * finish(cap) first, then cancel, then the cancelled
 * completion that cancel provokes is ignored (the
 * c627 exactly-once finish already guarantees it
 * cannot refinish; this pins that the cap outcome is
 * what the caller sees, never the transport cancel). */
inline RejectionStep rejectionStep(RejectionSite site,
                                   int32_t step) {
  (void)site;
  if (step <= 0) return RejectionStep::FinishCapError;
  if (step == 1) return RejectionStep::CancelTransport;
  return RejectionStep::IgnoreCancelledCompletion;
}
inline bool finishBeforeCancel(RejectionSite site) {
  return rejectionStep(site, 0) ==
             RejectionStep::FinishCapError &&
         rejectionStep(site, 1) ==
             RejectionStep::CancelTransport &&
         rejectionStep(site, 2) ==
             RejectionStep::IgnoreCancelledCompletion;
}

/* Identity-only declared length (Apple 628ebab4,
 * exact): encoding is checked FIRST. Absent, empty
 * (after trim) or "identity" (case-insensitive) may
 * use expectedContentLength, falling back to a parsed
 * non-negative Content-Length header. Any other
 * encoding returns -1 on EVERY path: the compressed
 * declared length is not the decoded length the cap
 * governs, so it must neither reject upfront nor size
 * the buffer; streaming enforcement on decoded bytes
 * still applies. */
inline std::string trimLower629(const std::string& s) {
  size_t b = s.find_first_not_of(" \t\r\n");
  if (b == std::string::npos) return "";
  size_t e = s.find_last_not_of(" \t\r\n");
  std::string out = s.substr(b, e - b + 1);
  std::transform(out.begin(), out.end(), out.begin(),
                 [](unsigned char c) {
                   return (char)std::tolower(c);
                 });
  return out;
}
inline bool identityEncoding629(
    const std::optional<std::string>& encoding) {
  if (!encoding) return true;
  std::string e = trimLower629(*encoding);
  return e.empty() || e == "identity";
}
inline int64_t declaredLength629(
    int64_t expectedContentLength,
    const std::optional<std::string>& contentLengthHeader,
    const std::optional<std::string>& contentEncoding) {
  if (!identityEncoding629(contentEncoding)) return -1;
  if (expectedContentLength >= 0)
    return expectedContentLength;
  if (!contentLengthHeader) return -1;
  int64_t parsed = -1;
  if (parseContentLength(*contentLengthHeader, &parsed) !=
          ContentLengthError::Ok ||
      parsed < 0)
    return -1;
  return parsed;
}

/* Headers-only stall model: headers may be deferred
 * by the transport until body bytes or completion
 * arrive, and a polled response snapshot may stay
 * absent for the same stall (falsified assumption,
 * not copied as a guarantee). The watchdog therefore
 * only ever ADDS a rejection when a snapshot exists;
 * absence of a snapshot is "keep waiting", never
 * "within cap", and the request timeout remains the
 * backstop for an in-cap stall. Test doubles must
 * deliver headers asynchronously like a real stack:
 * synchronous in-startLoading delivery plus a stall
 * is the shape that hid this. */
enum class WatchdogDecision : int32_t {
  KeepPolling = 0, StopDelegateRan = 1,
  StopFinished = 2, RejectDeclared = 3,
};
inline WatchdogDecision watchdogDecision629(
    bool delegateRan, bool finished, bool hasSnapshot,
    int32_t status, int64_t declaredLength,
    int32_t maxResponseBytes) {
  if (delegateRan) return WatchdogDecision::StopDelegateRan;
  if (finished) return WatchdogDecision::StopFinished;
  if (!hasSnapshot) return WatchdogDecision::KeepPolling;
  int32_t limit =
      effectiveResponseCap(status, maxResponseBytes);
  if (declaredLength > (int64_t)limit)
    return WatchdogDecision::RejectDeclared;
  /* In-cap declared length keeps polling: a redirect
   * may still replace the response. */
  return WatchdogDecision::KeepPolling;
}
inline bool mockHeadersAsync629(bool deliveredInStartLoading,
                                bool stoppedBeforeDelivery) {
  /* Legal double: async delivery, suppressed if the
   * load stopped first; body chunks follow headers
   * only when a body is stubbed. */
  return !deliveredInStartLoading &&
         stoppedBeforeDelivery;
}

inline bool boundedCollector629Ok() {
  BoundedCollector c(10); c.start();
  bool rejected =
      c.onHeaders(200, 11) ==
          HeadersDecision::CancelTooLarge &&
      c.outcome() == CollectorOutcome::TooLargeDeclared &&
      finishBeforeCancel(RejectionSite::DeclaredHeaders) &&
      !c.complete(CollectorError::Cancelled, false) &&
      c.outcome() == CollectorOutcome::TooLargeDeclared &&
      c.finishCount() == 1;
  return rejected &&
         declaredLength629(100, std::nullopt,
                           std::string("gzip")) == -1 &&
         declaredLength629(-1, std::string("42"),
                           std::string(" Identity ")) == 42 &&
         watchdogDecision629(false, false, false, 200,
                             999, 10) ==
             WatchdogDecision::KeepPolling &&
         watchdogDecision629(false, false, true, 200, 11,
                             10) ==
             WatchdogDecision::RejectDeclared;
}
inline bool planOk629(bool a, bool b, bool c, bool d, bool e,
                      bool f, bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace httpcap
}  // namespace linkpoint

#endif /* LINKPOINT_LINUX_HTTP_RESPONSE_CAP_H */
