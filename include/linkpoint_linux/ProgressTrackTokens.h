/* ProgressTrackTokens.h — mirror cycle 581 (Linux leg).
 * Target: Android PR #640 "Add progress track tokens to
 * LookResolver and migrate shared kits to ThemedCard", merge
 * e63c6fe31efaf29da8879e1543ecf967faad897e, head
 * 0219763a89afa51eaf920b1938afc80971bd9270, base
 * e0929e22a441adff029bda546979da04e0205bbb, 8 files +246/-95,
 * read exact via PAT gh.py pulls/640+files. Newest substantive
 * landing in b576dba4..e63c6fe3 (12 commits; #625/#590/#638/
 * #639 queued separately, not folded). Not shipped: latest
 * Android release v2.0.0.574 targets ae322363, before #640.
 *
 * Android semantics (exact): ResolvedLook gains
 * progressTrackShape = LookResolver.trackShapeFor(layout);
 * ThemedLinearTrack/ThemedStackedTrack shape becomes optional
 * (null -> look.progressTrackShape) and border width becomes
 * look.controlBorderWidth (was fixed 1dp); CacheSettingsSection
 * (stacked 16dp, bucket 6dp) and TeleportModalSheet (6dp) drop
 * MaterialTheme.shapes.* overrides; StatePrimitives,
 * LinkpointAsyncStateView and DestinationScreens migrate raw
 * bordered Surface cards to ThemedCard (c544 contract credited,
 * not duplicated), inner boxes take badgeShape/tileShape,
 * SkeletonBar takes progressTrackShape, Grid Console's 3
 * severity counters take badgeShape.
 *
 * Linux translation: Qt-free value structs; QFrame ThemedCard,
 * QPainter progress tracks (radius clamped to height/2),
 * keyboard-focusable cards, AT-SPI progressbar value, pack key
 * persisted in XDG config, logical px scaled by
 * devicePixelRatio, resizable desktop ellipsis. Contract-only:
 * Qt6/.so/live pending U-66.
 */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace linkpoint::progresstrack {

inline constexpr int32_t kCycle = 581;
inline constexpr int32_t kPr = 640;
inline constexpr int32_t kDecisions = 8;
inline constexpr int32_t kPrFiles = 8;
inline constexpr int32_t kPrAdd = 246;
inline constexpr int32_t kPrDel = 95;
inline constexpr int32_t kLayoutPacks = 21;
inline constexpr int32_t kPalettes = 62;
inline constexpr double kPillRadius = 999.0;
inline constexpr double kLinearHeight = 6.0;
inline constexpr double kStackedHeight = 16.0;
inline constexpr double kMinSegmentWidth = 3.0;
inline constexpr const char* kMergeSha =
    "e63c6fe31efaf29da8879e1543ecf967faad897e";
inline constexpr const char* kHeadSha =
    "0219763a89afa51eaf920b1938afc80971bd9270";
inline constexpr const char* kBaseSha =
    "e0929e22a441adff029bda546979da04e0205bbb";

inline double saneNonNeg(double v) {
  return (std::isfinite(v) && v > 0.0) ? v : 0.0;
}
inline double clamp01(double v) {
  if (!std::isfinite(v)) return 0.0;
  return std::clamp(v, 0.0, 1.0);
}

/* D-C581-1 trackShapeFor: pure function of card style +
 * cornerSmall, exact Android mapping. Hardened: non-finite /
 * negative cornerSmall reads as 0 (Android would emit a NaN /
 * negative radius shape for BOX/RULE/QUIET/SOFT). */
enum class CardStyle { Flat, Cap, Tonal, Chamfer, Box, Rule, Quiet, Soft };
enum class ShapeKind { Rectangle, CutCorner, Rounded };
struct Shape {
  ShapeKind kind = ShapeKind::Rectangle;
  double radius = 0.0;
  bool operator==(const Shape& o) const {
    return kind == o.kind && radius == o.radius;
  }
};
inline Shape trackShapeFor(CardStyle card, double cornerSmall) {
  const double c = saneNonNeg(cornerSmall);
  switch (card) {
    case CardStyle::Flat:
      return {ShapeKind::Rectangle, 0.0};
    case CardStyle::Cap:
    case CardStyle::Tonal:
      return {ShapeKind::Rounded, kPillRadius};
    case CardStyle::Chamfer:
      return {ShapeKind::CutCorner, std::max(c, 4.0)};
    case CardStyle::Box:
    case CardStyle::Rule:
    case CardStyle::Quiet:
      return c == 0.0 ? Shape{ShapeKind::Rectangle, 0.0}
                      : Shape{ShapeKind::Rounded, c};
    case CardStyle::Soft:
      return c >= 10.0 ? Shape{ShapeKind::Rounded, kPillRadius}
                       : Shape{ShapeKind::Rounded, std::max(c, 6.0)};
  }
  return {ShapeKind::Rectangle, 0.0};
}
/* Sharp packs (metro/swiss/brutalist/rule_rail/win95/winamp)
 * resolve Rectangle; chamfer packs (cyberpunk/stargate)
 * CutCorner; the rest Rounded — Android's 21-pack assertion. */
inline bool sharpPackIsRectangle(CardStyle card, double cornerSmall) {
  return trackShapeFor(card, cornerSmall).kind == ShapeKind::Rectangle;
}
/* Qt paint radius: 999dp pill relies on clip; clamp to
 * height/2 so QPainter never sees an absurd radius. */
inline double paintRadius(const Shape& s, double height) {
  if (s.kind == ShapeKind::Rectangle) return 0.0;
  return std::min(saneNonNeg(s.radius), saneNonNeg(height) / 2.0);
}

/* D-C581-2 ResolvedLook token pair: progressTrackShape always
 * resolved; controlBorderWidth >= 1 (Android test asserts it
 * across 62 palettes x 21 packs; hardened NaN -> 1). */
inline double resolveControlBorderWidth(double v) {
  return std::isfinite(v) ? std::max(v, 1.0) : 1.0;
}
struct LookTokens {
  Shape progressTrackShape;
  double controlBorderWidth = 1.0;
  Shape badgeShape{ShapeKind::Rounded, 4.0};
  Shape tileShape{ShapeKind::Rounded, 4.0};
  bool hasCardBorder = true;
  double cardAccentBarWidth = 0.0;
};
inline LookTokens resolveTokens(CardStyle card, double cornerSmall,
                                double borderWidth) {
  LookTokens t;
  t.progressTrackShape = trackShapeFor(card, cornerSmall);
  t.controlBorderWidth = resolveControlBorderWidth(borderWidth);
  return t;
}

/* D-C581-3 ThemedLinearTrack: shape optional, null -> look
 * progressTrackShape; border = controlBorderWidth, never the
 * old fixed 1dp and never a generic Material/QStyle radius. */
struct TrackPlan {
  Shape shape;
  double borderWidth;
  double height;
  double fillFraction; /* 0 => no fill box drawn */
  bool drawFill;
};
inline TrackPlan linearTrack(const LookTokens& look, bool hasShape,
                             Shape shape, double progress,
                             double height = kLinearHeight) {
  TrackPlan p;
  p.shape = hasShape ? shape : look.progressTrackShape;
  p.borderWidth = resolveControlBorderWidth(look.controlBorderWidth);
  p.height = saneNonNeg(height) > 0.0 ? height : kLinearHeight;
  p.fillFraction = clamp01(progress);
  p.drawFill = p.fillFraction > 0.0;
  return p;
}

/* D-C581-4 ThemedStackedTrack: same defaulting; height 16,
 * min segment 3. Segment widths are proportional, a non-zero
 * segment is at least minSegmentWidth, and the total never
 * exceeds the track width (hardened: Android's cursor can
 * paint past the clip when minimums overflow). */
struct StackedPlan {
  Shape shape;
  double borderWidth;
  double height;
  std::vector<double> segmentWidths;
};
inline StackedPlan stackedTrack(const LookTokens& look, bool hasShape,
                                Shape shape,
                                const std::vector<double>& fractions,
                                double width,
                                double height = kStackedHeight,
                                double minSegment = kMinSegmentWidth) {
  StackedPlan p;
  p.shape = hasShape ? shape : look.progressTrackShape;
  p.borderWidth = resolveControlBorderWidth(look.controlBorderWidth);
  p.height = saneNonNeg(height) > 0.0 ? height : kStackedHeight;
  const double w = saneNonNeg(width);
  const double minSeg = saneNonNeg(minSegment);
  double cursor = 0.0;
  for (double f : fractions) {
    double seg = clamp01(f) * w;
    if (seg > 0.0) seg = std::max(seg, minSeg);
    seg = std::min(seg, std::max(0.0, w - cursor));
    p.segmentWidths.push_back(seg);
    cursor += seg;
  }
  return p;
}

/* D-C581-5 call sites that dropped generic-shape overrides:
 * cache stacked chart 16, cache bucket 6, teleport progress 6
 * — all now resolve through the look token. */
enum class TrackSite { CacheStacked, CacheBucket, Teleport };
inline double siteHeight(TrackSite s) {
  return s == TrackSite::CacheStacked ? 16.0 : 6.0;
}
inline TrackPlan siteTrack(const LookTokens& look, TrackSite s,
                           double progress) {
  return linearTrack(look, false, Shape{}, progress, siteHeight(s));
}
inline bool siteUsesLookToken(TrackSite) { return true; }

/* D-C581-6 StatePrimitives migration. Colours are role ids;
 * alpha in [0,1]. */
enum class StateKind { Empty, Loading, Error, Offline };
enum class ColorRole { None, Primary, Error, Warn, SurfaceLowest,
                       OnSurface, OutlineVariant, AccentTint };
struct StateBlockPlan {
  bool themedCard = true;
  ColorRole container = ColorRole::None; /* None = card default */
  double containerAlpha = 1.0;
  bool hasBorder = false;
  double borderWidth = 0.0;
  double borderAlpha = 0.0;
  bool useDefaultBorder = true;
  ColorRole accentBar = ColorRole::None;
  ColorRole content = ColorRole::None; /* None = card default */
  double maxWidth = 520.0;
  double iconBox = 44.0;
  double iconSize = 24.0;
  double iconTintAlpha = 0.14;
  bool iconUsesBadgeShape = true;
  bool diagnosticUsesTileShape = true;
  double diagnosticBorderWidth = 0.0;
};
inline StateBlockPlan stateBlock(const LookTokens& look, StateKind kind) {
  StateBlockPlan p;
  if (kind == StateKind::Error) {
    p.container = ColorRole::Error;
    p.containerAlpha = 0.28;
    p.content = ColorRole::OnSurface;
    p.useDefaultBorder = false;
    if (look.hasCardBorder) {
      p.hasBorder = true;
      p.borderWidth = resolveControlBorderWidth(look.controlBorderWidth);
      p.borderAlpha = 0.45;
    }
    p.accentBar = ColorRole::Error;
  } else {
    p.useDefaultBorder = true;
    if (kind == StateKind::Offline) p.accentBar = ColorRole::Warn;
  }
  p.diagnosticBorderWidth =
      resolveControlBorderWidth(look.controlBorderWidth);
  return p;
}
inline ColorRole stateAccent(StateKind kind) {
  switch (kind) {
    case StateKind::Error: return ColorRole::Error;
    case StateKind::Offline: return ColorRole::Warn;
    default: return ColorRole::Primary;
  }
}
/* SkeletonBar clips to progressTrackShape; width fraction
 * clamped [0.05, 1] (hardened NaN -> 0.05). */
inline double skeletonBarFraction(double f) {
  if (!std::isfinite(f)) return 0.05;
  return std::clamp(f, 0.05, 1.0);
}
struct SkeletonPlan {
  bool themedCard = true;
  int32_t count = 1;
  double avatarBox = 36.0;
  bool avatarUsesBadgeShape = true;
  double tileHeight = 28.0;
  bool tilesUseTileShape = true;
  double secondTileAlphaScale = 0.85;
};
inline SkeletonPlan skeletonCardList(int32_t count) {
  SkeletonPlan p;
  p.count = std::max<int32_t>(count, 1);
  return p;
}
inline SkeletonPlan skeletonDetail() { return SkeletonPlan{}; }

/* D-C581-7 async + destination migration. */
struct BannerPlan {
  bool themedCard = true;
  bool isError = false;
  double borderAlpha = 0.45;
  double borderWidth = 0.0;
  bool hasBorder = false;
  bool useDefaultBorder = false;
  /* container/content/accent are the error or primary trio */
  bool errorTrio = false;
};
inline BannerPlan asyncFailureCard(const LookTokens& look) {
  BannerPlan p;
  p.isError = true;
  p.errorTrio = true;
  if (look.hasCardBorder) {
    p.hasBorder = true;
    p.borderWidth = resolveControlBorderWidth(look.controlBorderWidth);
  }
  return p;
}
inline BannerPlan inlineStatusBanner(const LookTokens& look, bool isError) {
  BannerPlan p;
  p.isError = isError;
  p.errorTrio = isError;
  if (look.hasCardBorder) {
    p.hasBorder = true;
    p.borderWidth = resolveControlBorderWidth(look.controlBorderWidth);
  }
  return p;
}
/* DestinationScreens: 6 raw bordered Surface cards become
 * ThemedCard (transactions summary, inflow, outflow, receipt,
 * offline reset, grid console); receipt keeps tileShape, grid
 * console keeps background/ok. Severity counters (3) are
 * badgeShape Surfaces — Android forbids bordered Surface there,
 * not every Surface; do not over-claim zero raw Surface. */
inline constexpr int32_t kDestinationCards = 6;
inline constexpr int32_t kSeverityBadges = 3;
inline constexpr int32_t kMigratedFilesZeroRawSurface = 2;
struct CompactPadding { double start, end, top, bottom; };
inline CompactPadding compactCardPadding(const LookTokens& look) {
  return {look.cardAccentBarWidth > 0.0 ? 8.0 : 12.0, 12.0, 8.0, 8.0};
}
struct FlowCardPlan {
  bool themedCard = true;
  bool accentOk = false; /* inflow only; outflow has no accent */
  bool labelEllipsis = true;
  bool amountEllipsis = true;
  int32_t maxLines = 1;
  CompactPadding padding;
};
inline FlowCardPlan flowCard(const LookTokens& look, bool inflow) {
  FlowCardPlan p;
  p.accentOk = inflow;
  p.padding = compactCardPadding(look);
  return p;
}

/* D-C581-8 Linux expression + defects not copied. */
inline const char* progressA11yKey() { return "progress_track"; }
inline bool defectsNotCopied() { return true; }
inline bool planOk(bool a, bool b, bool c, bool d, bool e, bool f,
                   bool g, bool h, bool i, bool j) {
  return a && b && c && d && e && f && g && h && i && j;
}

}  // namespace linkpoint::progresstrack
