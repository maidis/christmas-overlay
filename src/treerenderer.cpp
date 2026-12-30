#include "treerenderer.h"
#include <QLinearGradient>
#include <QRadialGradient>
#include <QRandomGenerator>
#include <QtMath>
#include <algorithm>
#include <cmath>

namespace {

struct TreeSpec {
  uint32_t seed = 1;
  int tiers = 6;
  float topY = 26.0f;
  float foliageBottomY = 406.0f;
  float topHalfWidth = 30.0f;
  float maxHalfWidth = 148.0f;
  float shapeExponent = 0.95f;
  float tierOverlap = 0.34f;
  float droopFactor = 0.18f;
  float scallopDepth = 0.15f;
  float asymmetry = 0.045f;
  float trunkTopHalfW = 16.0f;
  float trunkBaseHalfW = 24.0f;
  TreePalette palette;
};

float randRange(QRandomGenerator &rng, float minVal, float maxVal) {
  return minVal + static_cast<float>(rng.generateDouble()) * (maxVal - minVal);
}

TreePalette classicPalette() {
  TreePalette p;
  p.deepShadow = QColor(12, 48, 22);
  p.midFoliage = QColor(28, 98, 42);
  p.lightFoliage = QColor(54, 144, 62);
  p.rimHighlight = QColor(118, 194, 96, 82);
  p.outline = QColor(10, 38, 16, 155);
  p.barkDark = QColor(56, 32, 18);
  p.barkMid = QColor(94, 56, 32);
  p.barkLight = QColor(126, 82, 50);
  p.snowBright = QColor(248, 252, 255);
  p.snowShade = QColor(196, 220, 240);
  p.snowCoverage = 0.0f;
  return p;
}

TreePalette snowyPalette() {
  TreePalette p;
  p.deepShadow = QColor(12, 44, 34);
  p.midFoliage = QColor(24, 82, 58);
  p.lightFoliage = QColor(46, 120, 86);
  p.rimHighlight = QColor(150, 206, 212, 78);
  p.outline = QColor(10, 36, 28, 155);
  p.barkDark = QColor(52, 36, 26);
  p.barkMid = QColor(86, 62, 44);
  p.barkLight = QColor(118, 90, 70);
  p.snowBright = QColor(252, 254, 255);
  p.snowShade = QColor(186, 214, 238);
  p.snowCoverage = 0.88f;
  return p;
}

TreePalette blueSprucePalette() {
  TreePalette p;
  p.deepShadow = QColor(16, 50, 62);
  p.midFoliage = QColor(38, 98, 112);
  p.lightFoliage = QColor(78, 148, 160);
  p.rimHighlight = QColor(168, 222, 228, 86);
  p.outline = QColor(14, 42, 52, 155);
  p.barkDark = QColor(60, 44, 36);
  p.barkMid = QColor(92, 70, 58);
  p.barkLight = QColor(122, 96, 82);
  p.snowBright = QColor(242, 250, 255);
  p.snowShade = QColor(178, 212, 230);
  p.snowCoverage = 0.30f;
  return p;
}

TreePalette darkPalette() {
  TreePalette p;
  p.deepShadow = QColor(7, 22, 17);
  p.midFoliage = QColor(16, 50, 36);
  p.lightFoliage = QColor(30, 80, 60);
  p.rimHighlight = QColor(130, 186, 222, 74);
  p.outline = QColor(5, 16, 12, 190);
  p.barkDark = QColor(34, 22, 16);
  p.barkMid = QColor(58, 38, 26);
  p.barkLight = QColor(82, 56, 40);
  p.snowBright = QColor(216, 232, 248);
  p.snowShade = QColor(140, 168, 198);
  p.snowCoverage = 0.0f;
  p.moonlightRim = true;
  return p;
}

TreePalette goldenCypressPalette() {
  TreePalette p;
  p.deepShadow = QColor(24, 52, 16);
  p.midFoliage = QColor(54, 108, 28);
  p.lightFoliage = QColor(122, 168, 44);
  p.rimHighlight = QColor(224, 226, 104, 86);
  p.outline = QColor(22, 44, 12, 155);
  p.barkDark = QColor(68, 40, 20);
  p.barkMid = QColor(108, 66, 34);
  p.barkLight = QColor(142, 92, 52);
  p.snowBright = QColor(255, 252, 242);
  p.snowShade = QColor(225, 220, 204);
  p.snowCoverage = 0.0f;
  return p;
}

TreePalette frostedPalette() {
  TreePalette p;
  p.deepShadow = QColor(22, 56, 68);
  p.midFoliage = QColor(52, 104, 118);
  p.lightFoliage = QColor(108, 162, 178);
  p.rimHighlight = QColor(220, 244, 255, 92);
  p.outline = QColor(22, 58, 70, 150);
  p.barkDark = QColor(54, 50, 54);
  p.barkMid = QColor(86, 82, 88);
  p.barkLight = QColor(124, 120, 128);
  p.snowBright = QColor(244, 252, 255);
  p.snowShade = QColor(172, 214, 242);
  p.snowCoverage = 0.46f;
  p.hasIcicles = true;
  return p;
}

TreePalette cedarPalette() {
  TreePalette p;
  p.deepShadow = QColor(22, 46, 24);
  p.midFoliage = QColor(46, 86, 40);
  p.lightFoliage = QColor(98, 118, 52);
  p.rimHighlight = QColor(198, 156, 84, 84);
  p.outline = QColor(20, 36, 18, 165);
  p.barkDark = QColor(78, 28, 18);
  p.barkMid = QColor(122, 48, 28);
  p.barkLight = QColor(158, 74, 46);
  p.snowBright = QColor(250, 248, 244);
  p.snowShade = QColor(210, 206, 200);
  p.snowCoverage = 0.0f;
  return p;
}

TreeSpec buildSpec(TreeType type, std::optional<uint32_t> customSeed) {
  TreeSpec spec;
  switch (type) {
  case TreeType::Classic:
    spec.seed = 101;
    spec.tiers = 6;
    spec.topY = 26.0f;
    spec.foliageBottomY = 406.0f;
    spec.topHalfWidth = 30.0f;
    spec.maxHalfWidth = 148.0f;
    spec.shapeExponent = 0.94f;
    spec.tierOverlap = 0.35f;
    spec.droopFactor = 0.17f;
    spec.scallopDepth = 0.15f;
    spec.asymmetry = 0.035f;
    spec.trunkTopHalfW = 16.0f;
    spec.trunkBaseHalfW = 24.0f;
    spec.palette = classicPalette();
    break;

  case TreeType::Snowy:
    spec.seed = 202;
    spec.tiers = 6;
    spec.topY = 28.0f;
    spec.foliageBottomY = 408.0f;
    spec.topHalfWidth = 34.0f;
    spec.maxHalfWidth = 156.0f;
    spec.shapeExponent = 0.90f;
    spec.tierOverlap = 0.38f;
    spec.droopFactor = 0.23f; // Snow weighs branches gently downward
    spec.scallopDepth = 0.16f;
    spec.asymmetry = 0.04f;
    spec.trunkTopHalfW = 17.0f;
    spec.trunkBaseHalfW = 25.0f;
    spec.palette = snowyPalette();
    break;

  case TreeType::BlueSpruce:
    spec.seed = 303;
    spec.tiers = 7;
    spec.topY = 22.0f;
    spec.foliageBottomY = 408.0f;
    spec.topHalfWidth = 26.0f;
    spec.maxHalfWidth = 140.0f;
    spec.shapeExponent = 1.02f;
    spec.tierOverlap = 0.36f;
    spec.droopFactor = 0.15f;
    spec.scallopDepth = 0.17f;
    spec.asymmetry = 0.035f;
    spec.trunkTopHalfW = 15.0f;
    spec.trunkBaseHalfW = 23.0f;
    spec.palette = blueSprucePalette();
    break;

  case TreeType::Dark:
    spec.seed = 404;
    spec.tiers = 6;
    spec.topY = 24.0f;
    spec.foliageBottomY = 406.0f;
    spec.topHalfWidth = 28.0f;
    spec.maxHalfWidth = 144.0f;
    spec.shapeExponent = 1.05f;
    spec.tierOverlap = 0.34f;
    spec.droopFactor = 0.20f;
    spec.scallopDepth = 0.16f;
    spec.asymmetry = 0.04f;
    spec.trunkTopHalfW = 16.0f;
    spec.trunkBaseHalfW = 24.0f;
    spec.palette = darkPalette();
    break;

  case TreeType::GoldenCypress:
    spec.seed = 505;
    spec.tiers = 7;
    spec.topY = 18.0f;
    spec.foliageBottomY = 412.0f;
    spec.topHalfWidth = 22.0f;
    spec.maxHalfWidth = 114.0f; // Slender graceful silhouette
    spec.shapeExponent = 0.84f;
    spec.tierOverlap = 0.40f;
    spec.droopFactor = 0.12f;
    spec.scallopDepth = 0.13f;
    spec.asymmetry = 0.03f;
    spec.trunkTopHalfW = 13.0f;
    spec.trunkBaseHalfW = 20.0f;
    spec.palette = goldenCypressPalette();
    break;

  case TreeType::Frosted:
    spec.seed = 606;
    spec.tiers = 6;
    spec.topY = 24.0f;
    spec.foliageBottomY = 404.0f;
    spec.topHalfWidth = 29.0f;
    spec.maxHalfWidth = 146.0f;
    spec.shapeExponent = 0.98f;
    spec.tierOverlap = 0.34f;
    spec.droopFactor = 0.19f;
    spec.scallopDepth = 0.16f;
    spec.asymmetry = 0.04f;
    spec.trunkTopHalfW = 16.0f;
    spec.trunkBaseHalfW = 24.0f;
    spec.palette = frostedPalette();
    break;

  case TreeType::Cedar:
    spec.seed = 707;
    spec.tiers = 5;
    spec.topY = 30.0f;
    spec.foliageBottomY = 402.0f;
    spec.topHalfWidth = 36.0f;
    spec.maxHalfWidth = 158.0f; // Broad stately boughs
    spec.shapeExponent = 0.88f;
    spec.tierOverlap = 0.34f;
    spec.droopFactor = 0.22f;
    spec.scallopDepth = 0.17f;
    spec.asymmetry = 0.045f;
    spec.trunkTopHalfW = 19.0f;
    spec.trunkBaseHalfW = 28.0f;
    spec.palette = cedarPalette();
    break;

  case TreeType::Procedural: {
    if (customSeed.has_value()) {
      spec.seed = *customSeed;
    } else {
      spec.seed = QRandomGenerator::global()->generate();
    }
    QRandomGenerator rng(spec.seed);

    // Choose a realistic conifer silhouette archetype
    int archetype = rng.bounded(3);
    if (archetype == 0) {
      // Tall Alpine Spruce
      spec.tiers = rng.bounded(6, 9); // 6..8
      spec.topY = randRange(rng, 18.0f, 28.0f);
      spec.foliageBottomY = randRange(rng, 402.0f, 414.0f);
      spec.topHalfWidth = randRange(rng, 22.0f, 30.0f);
      spec.maxHalfWidth = randRange(rng, 118.0f, 140.0f);
      spec.shapeExponent = randRange(rng, 0.94f, 1.12f);
      spec.droopFactor = randRange(rng, 0.14f, 0.22f);
    } else if (archetype == 1) {
      // Lush Nordmann Fir
      spec.tiers = rng.bounded(5, 8); // 5..7
      spec.topY = randRange(rng, 24.0f, 34.0f);
      spec.foliageBottomY = randRange(rng, 400.0f, 412.0f);
      spec.topHalfWidth = randRange(rng, 28.0f, 36.0f);
      spec.maxHalfWidth = randRange(rng, 138.0f, 158.0f);
      spec.shapeExponent = randRange(rng, 0.86f, 1.02f);
      spec.droopFactor = randRange(rng, 0.16f, 0.24f);
    } else {
      // Broad Mountain Pine / Cedar
      spec.tiers = rng.bounded(5, 7); // 5..6
      spec.topY = randRange(rng, 28.0f, 38.0f);
      spec.foliageBottomY = randRange(rng, 396.0f, 408.0f);
      spec.topHalfWidth = randRange(rng, 32.0f, 40.0f);
      spec.maxHalfWidth = randRange(rng, 146.0f, 162.0f);
      spec.shapeExponent = randRange(rng, 0.82f, 0.96f);
      spec.droopFactor = randRange(rng, 0.18f, 0.26f);
    }

    spec.tierOverlap = randRange(rng, 0.32f, 0.40f);
    spec.scallopDepth = randRange(rng, 0.13f, 0.18f);
    spec.asymmetry = randRange(rng, 0.03f, 0.055f);

    // Proportional trunk based on canopy width
    spec.trunkTopHalfW = std::clamp(spec.maxHalfWidth * 0.11f, 13.0f, 19.0f);
    spec.trunkBaseHalfW = spec.trunkTopHalfW * randRange(rng, 1.38f, 1.56f);

    // Natural conifer HSV palette (warm olive pine -> forest -> blue spruce)
    int baseHue = rng.bounded(98, 178);
    int baseSat = rng.bounded(95, 175);
    int baseVal = rng.bounded(72, 122);

    TreePalette p;
    p.deepShadow = QColor::fromHsv(baseHue, std::min(220, baseSat + 25),
                                   std::max(28, baseVal - 42));
    p.midFoliage = QColor::fromHsv(baseHue, baseSat, baseVal);
    p.lightFoliage =
        QColor::fromHsv(std::max(72, baseHue - rng.bounded(4, 14)),
                        std::max(70, baseSat - 18), std::min(185, baseVal + 46));
    p.rimHighlight =
        QColor::fromHsv(std::max(65, baseHue - 12), std::max(50, baseSat - 45),
                        std::min(225, baseVal + 84), 84);
    p.outline = QColor::fromHsv(baseHue, std::min(230, baseSat + 30),
                                std::max(18, baseVal - 56), 155);

    int barkHue = rng.bounded(18, 30);
    p.barkDark =
        QColor::fromHsv(barkHue, rng.bounded(120, 165), rng.bounded(42, 62));
    p.barkMid =
        QColor::fromHsv(barkHue, rng.bounded(110, 155), rng.bounded(78, 108));
    p.barkLight =
        QColor::fromHsv(barkHue, rng.bounded(95, 140), rng.bounded(112, 142));
    p.snowBright = QColor(250, 253, 255);
    p.snowShade = QColor(186, 214, 238);

    // Optional snow dusting / heavy snow on some procedural trees
    double snowRoll = rng.generateDouble();
    if (snowRoll < 0.22) {
      p.snowCoverage = randRange(rng, 0.72f, 0.90f);
    } else if (snowRoll < 0.45) {
      p.snowCoverage = randRange(rng, 0.26f, 0.46f);
      p.hasIcicles = (rng.generateDouble() < 0.35);
    } else {
      p.snowCoverage = 0.0f;
    }

    spec.palette = p;
    break;
  }
  }
  return spec;
}

} // namespace

TreeModel TreeRenderer::generate(TreeType type, int width, int height,
                                 float floorY,
                                 std::optional<uint32_t> customSeed) {
  Q_UNUSED(height);
  TreeSpec spec = buildSpec(type, customSeed);
  QRandomGenerator rng(spec.seed);

  TreeModel model;
  model.type = type;
  model.seed = spec.seed;
  model.palette = spec.palette;
  model.centerX = width * 0.5f;
  model.trunkBottomY = floorY;

  const float cx = model.centerX;
  const float totalFoliageH = spec.foliageBottomY - spec.topY;

  struct TierMetrics {
    float topY;
    float baseY;
    float topHalfW;
    float leftW;
    float rightW;
    float droop;
  };

  QVector<TierMetrics> metrics(spec.tiers);

  // Slightly increasing vertical spacing toward the bottom (like real conifers)
  float weightSum = 0.0f;
  QVector<float> stepWeights(spec.tiers);
  for (int i = 0; i < spec.tiers; ++i) {
    float t = static_cast<float>(i) / std::max(1, spec.tiers - 1);
    stepWeights[i] = 0.78f + 0.44f * t;
    weightSum += stepWeights[i];
  }

  float accumY = spec.topY;
  float prevHalfW = 0.0f;

  for (int i = 0; i < spec.tiers; ++i) {
    float t = static_cast<float>(i + 1) / static_cast<float>(spec.tiers);
    float nominalStepH = totalFoliageH * (stepWeights[i] / weightSum);
    float baseY = accumY + nominalStepH;
    float tierTopY =
        (i == 0) ? spec.topY : (accumY - nominalStepH * spec.tierOverlap);
    accumY = baseY;

    // Smooth conical envelope with subtle bounded jitter
    float targetW =
        spec.topHalfWidth + (spec.maxHalfWidth - spec.topHalfWidth) *
                                std::pow(t, spec.shapeExponent);
    float jitter = randRange(rng, -0.035f, 0.035f) * targetW;
    float halfW = targetW + jitter;

    // Enforce realistic monotonic widening (never narrower than tier above)
    if (i > 0) {
      float minIncrement =
          (spec.maxHalfWidth - spec.topHalfWidth) / (spec.tiers * 1.6f);
      halfW = std::max(halfW, prevHalfW + minIncrement);
    }
    halfW = std::min(halfW, width * 0.46f);
    prevHalfW = halfW;

    float asym = randRange(rng, -spec.asymmetry, spec.asymmetry);
    float leftW = halfW * (1.0f - asym);
    float rightW = halfW * (1.0f + asym);

    float tierTopHalfW = (i == 0) ? 0.0f : metrics[i - 1].rightW * 0.38f;
    float droop = nominalStepH * spec.droopFactor * (0.75f + 0.5f * t);

    metrics[i] = {tierTopY, baseY, tierTopHalfW, leftW, rightW, droop};
  }

  // Build wooden trunk path (gently tapered with natural root flare)
  float trunkTopY = metrics.last().baseY - 18.0f;
  model.trunkTopY = trunkTopY;
  model.trunkHalfW = spec.trunkBaseHalfW;

  QPainterPath trunk;
  trunk.moveTo(cx - spec.trunkTopHalfW, trunkTopY);
  trunk.lineTo(cx + spec.trunkTopHalfW, trunkTopY);
  trunk.quadTo(cx + spec.trunkTopHalfW * 1.08f, (trunkTopY + floorY) * 0.55f,
               cx + spec.trunkBaseHalfW, floorY);
  trunk.quadTo(cx, floorY + 5.0f, cx - spec.trunkBaseHalfW, floorY);
  trunk.quadTo(cx - spec.trunkTopHalfW * 1.08f, (trunkTopY + floorY) * 0.55f,
               cx - spec.trunkTopHalfW, trunkTopY);
  trunk.closeSubpath();
  model.trunkPath = trunk;

  // Bark texture lines
  int barkCount = 7;
  for (int b = 0; b < barkCount; ++b) {
    float frac = -0.68f + (1.36f * b) / (barkCount - 1);
    float xTop = cx + frac * spec.trunkTopHalfW;
    float xBot = cx + frac * spec.trunkBaseHalfW * 0.92f;
    float yStart = trunkTopY + randRange(rng, 10.0f, 20.0f);
    float yEnd = floorY - randRange(rng, 3.0f, 12.0f);
    model.barkLinesStart.append(QPointF(xTop, yStart));
    model.barkLinesEnd.append(QPointF(xBot, yEnd));
  }

  // Build each tier bottom-to-top for painter's algorithm
  model.tiers.reserve(spec.tiers);
  QPainterPath combinedHit = trunk;

  for (int i = spec.tiers - 1; i >= 0; --i) {
    const auto &m = metrics[i];
    TreeTier tier;
    tier.topY = m.topY;
    tier.bottomY = m.baseY + m.droop;
    tier.halfWidth = std::max(m.leftW, m.rightW);

    const float tierH = std::max(28.0f, m.baseY - m.topY);
    const float tipYRight = m.baseY + m.droop * randRange(rng, 0.92f, 1.08f);
    const float tipYLeft = m.baseY + m.droop * randRange(rng, 0.92f, 1.08f);

    QPointF rightTip(cx + m.rightW, tipYRight);
    QPointF leftTip(cx - m.leftW, tipYLeft);

    QPointF rightCtrl(cx + m.topHalfW + (m.rightW - m.topHalfW) * 0.44f,
                      m.topY + tierH * 0.64f);
    QPointF leftCtrl(cx - m.topHalfW - (m.leftW - m.topHalfW) * 0.44f,
                     m.topY + tierH * 0.64f);

    // Feathered bough lobes across the bottom edge (right -> left)
    int numLobes = (tier.halfWidth < 55.0f) ? 3
                   : (tier.halfWidth < 105.0f) ? 5
                                               : 7;
    float lobeDrop = tierH * spec.scallopDepth;

    QVector<QPointF> lobePeaks;
    QVector<QPointF> lobeValleys;
    lobePeaks.reserve(numLobes);
    lobeValleys.reserve(numLobes + 1);

    for (int v = 0; v <= numLobes; ++v) {
      float u = static_cast<float>(v) / static_cast<float>(numLobes);
      float x = rightTip.x() + (leftTip.x() - rightTip.x()) * u;
      float arch = std::sin(u * static_cast<float>(M_PI)) * (m.droop * 0.68f);
      float y = m.baseY + arch;
      if (v == 0) {
        lobeValleys.append(rightTip);
      } else if (v == numLobes) {
        lobeValleys.append(leftTip);
      } else {
        float jitterX = randRange(rng, -3.5f, 3.5f);
        float jitterY = randRange(rng, -3.0f, 2.0f);
        lobeValleys.append(
            QPointF(x + jitterX, y - lobeDrop * 0.42f + jitterY));
      }
    }

    for (int l = 0; l < numLobes; ++l) {
      QPointF a = lobeValleys[l];
      QPointF b = lobeValleys[l + 1];
      float midX = (a.x() + b.x()) * 0.5f + randRange(rng, -2.5f, 2.5f);
      float midY =
          (a.y() + b.y()) * 0.5f + lobeDrop * randRange(rng, 0.88f, 1.28f);
      lobePeaks.append(QPointF(midX, midY));
    }

    QPainterPath path;
    if (i == 0) {
      path.moveTo(cx, m.topY);
      path.quadTo(rightCtrl, rightTip);
    } else {
      path.moveTo(cx - m.topHalfW, m.topY);
      path.lineTo(cx + m.topHalfW, m.topY);
      path.quadTo(rightCtrl, rightTip);
    }

    for (int l = 0; l < numLobes; ++l) {
      const QPointF &start = lobeValleys[l];
      const QPointF &peak = lobePeaks[l];
      const QPointF &end = lobeValleys[l + 1];

      // Slightly more pointed, organic conifer bough tufts
      QPointF c1(start.x() + (peak.x() - start.x()) * 0.55f,
                 start.y() + (peak.y() - start.y()) * 0.72f);
      QPointF c2(end.x() + (peak.x() - end.x()) * 0.55f,
                 end.y() + (peak.y() - end.y()) * 0.72f);
      path.quadTo(c1, peak);
      path.quadTo(c2, end);
    }

    if (i == 0) {
      path.quadTo(leftCtrl, QPointF(cx, m.topY));
    } else {
      path.quadTo(leftCtrl, QPointF(cx - m.topHalfW, m.topY));
    }
    path.closeSubpath();

    tier.foliagePath = path;
    combinedHit = combinedHit.united(path);

    // Pre-generate clustered pine-needle fan tufts (softer & organic)
    int tuftCount =
        std::clamp(static_cast<int>(tier.halfWidth * 0.36f), 14, 52);
    tier.needles.reserve(tuftCount * 3);
    for (int n = 0; n < tuftCount; ++n) {
      float relY = randRange(rng, 0.22f, 0.90f);
      float y = m.topY + relY * tierH;
      float widthAtY = m.topHalfW + (tier.halfWidth - m.topHalfW) * relY;
      float relX = randRange(rng, -0.88f, 0.88f);
      float x = cx + relX * widthAtY;

      float baseDirX = (relX >= 0.0f ? 1.0f : -1.0f) *
                       (0.28f + std::abs(relX) * 0.52f);
      float baseDirY = 0.76f;
      float baseAngle = std::atan2(baseDirY, baseDirX);
      bool highlight = (relY > 0.42f && rng.generateDouble() < 0.58) ||
                       (relX < -0.10f && rng.generateDouble() < 0.55);

      // 3-needle mini-tuft fanned out like a real spruce sprig
      for (int sprig = -1; sprig <= 1; ++sprig) {
        float angle = baseAngle + sprig * 0.26f + randRange(rng, -0.05f, 0.05f);
        float len = randRange(rng, 6.5f, 11.5f) * (sprig == 0 ? 1.15f : 0.88f);
        NeedleStroke stroke;
        stroke.from = QPointF(x, y);
        stroke.to = QPointF(x + std::cos(angle) * len,
                            y + std::sin(angle) * len);
        stroke.width = randRange(rng, 1.3f, 2.2f);
        stroke.isHighlight = highlight;
        tier.needles.append(stroke);
      }
    }

    // Natural snowdrifts & frost resting on upper/outer branch slopes
    // (leaving rich dark-green needles clearly visible along the lower half!)
    if (spec.palette.snowCoverage > 0.05f) {
      float cov = spec.palette.snowCoverage;
      QPainterPath snow;

      // How far down the tier slope the snow reaches (leaves bottom needles visible!)
      float reachFrac = (cov >= 0.65f) ? (0.48f + 0.16f * cov) : (0.28f + 0.30f * cov);
      if (i == 0) {
        reachFrac = std::min(0.76f, reachFrac + 0.12f);
      }

      auto evalSlope = [](const QPointF &p0, const QPointF &ctrl,
                          const QPointF &p1, float u) {
        float inv = 1.0f - u;
        return QPointF(inv * inv * p0.x() + 2 * inv * u * ctrl.x() +
                           u * u * p1.x(),
                       inv * inv * p0.y() + 2 * inv * u * ctrl.y() +
                           u * u * p1.y());
      };

      QPointF topLeft = (i == 0) ? QPointF(cx, m.topY)
                                 : QPointF(cx - m.topHalfW, m.topY);
      QPointF topRight = (i == 0) ? QPointF(cx, m.topY)
                                  : QPointF(cx + m.topHalfW, m.topY);

      if (cov >= 0.65f) {
        // Fluffy alpine snow blanket resting on upper half + draped outer tips
        snow.moveTo(topLeft);
        if (i > 0) {
          snow.lineTo(topRight);
        }
        // Trace right outer slope all the way to the branch tip
        snow.quadTo(rightCtrl, rightTip);

        // Undulating scalloped snow bottom edge rising higher over the center
        // so deep green boughs peek out robustly underneath!
        int snowBumps = numLobes + 1;
        QVector<QPointF> snowPts;
        snowPts.reserve(snowBumps + 1);
        snowPts.append(QPointF(rightTip.x() - 2.0f, rightTip.y() - 3.0f));
        for (int s = 1; s < snowBumps; ++s) {
          float u = static_cast<float>(s) / static_cast<float>(snowBumps);
          float x = rightTip.x() + (leftTip.x() - rightTip.x()) * u;
          // Higher in the middle (more green shown), deeper near outer tips
          float edgeWeight = std::abs(2.0f * u - 1.0f); // 0 at center, 1 at tips
          float localReach = reachFrac * (0.68f + 0.36f * edgeWeight);
          float y = m.topY + tierH * localReach +
                    randRange(rng, -4.5f, 5.5f);
          snowPts.append(QPointF(x, y));
        }
        snowPts.append(QPointF(leftTip.x() + 2.0f, leftTip.y() - 3.0f));

        for (int s = 0; s < snowPts.size() - 1; ++s) {
          QPointF a = snowPts[s];
          QPointF b = snowPts[s + 1];
          float dipY = std::max(a.y(), b.y()) + randRange(rng, 5.0f, 11.0f);
          snow.quadTo((a.x() + b.x()) * 0.5f, dipY, b.x(), b.y());
        }

        snow.quadTo(leftCtrl, topLeft);
        snow.closeSubpath();
      } else {
        // Light winter frost / snow dusting clinging naturally to upper-outer
        // bough ridges (two graceful ribbons on left & right slopes + soft crown)
        auto addSlopeRibbon = [&](const QPointF &p0, const QPointF &ctrl,
                                  const QPointF &tip, float inwardSign) {
          const int steps = 6;
          QVector<QPointF> outerPts;
          QVector<QPointF> innerPts;
          float uStart = (i == 0) ? 0.0f : 0.20f;
          for (int k = 0; k <= steps; ++k) {
            float u = uStart + (1.0f - uStart) * (static_cast<float>(k) / steps);
            QPointF pt = evalSlope(p0, ctrl, tip, u);
            outerPts.append(pt);
            float ribbonThick = (5.0f + 12.0f * cov) *
                                (0.45f + 0.75f * std::sin(u * static_cast<float>(M_PI) * 0.85f));
            innerPts.append(QPointF(pt.x() + inwardSign * ribbonThick * 1.35f,
                                    pt.y() + ribbonThick * 0.45f +
                                        randRange(rng, -2.0f, 2.5f)));
          }
          QPainterPath ribbon;
          ribbon.moveTo(outerPts.first());
          for (int k = 1; k < outerPts.size(); ++k) {
            ribbon.lineTo(outerPts[k]);
          }
          for (int k = innerPts.size() - 1; k >= 0; --k) {
            ribbon.lineTo(innerPts[k]);
          }
          ribbon.closeSubpath();
          snow.addPath(ribbon);
        };

        addSlopeRibbon(topRight, rightCtrl, rightTip, -1.0f);
        addSlopeRibbon(topLeft, leftCtrl, leftTip, +1.0f);
      }

      tier.snowPath = snow.intersected(path);
    }

    // Delicate hanging icicles for Frosted / icy procedural trees
    if (spec.palette.hasIcicles && i > 0) {
      for (int l = 0; l < numLobes; ++l) {
        if (rng.generateDouble() < 0.50) {
          Icicle ic;
          ic.tip = QPointF(lobePeaks[l].x() + randRange(rng, -3.0f, 3.0f),
                           lobePeaks[l].y() - 1.5f);
          ic.width = randRange(rng, 2.2f, 3.8f);
          ic.length = randRange(rng, 8.0f, 16.0f);
          tier.icicles.append(ic);
        }
      }
      if (rng.generateDouble() < 0.75) {
        tier.icicles.append({QPointF(rightTip.x() - 2.0f, rightTip.y() - 1.0f),
                             3.0f, randRange(rng, 10.0f, 18.0f)});
      }
      if (rng.generateDouble() < 0.75) {
        tier.icicles.append({QPointF(leftTip.x() + 2.0f, leftTip.y() - 1.0f),
                             3.0f, randRange(rng, 10.0f, 18.0f)});
      }
    }

    model.tiers.append(tier);
  }

  model.hitPath = combinedHit;
  return model;
}

void TreeRenderer::render(QPainter &painter, const TreeModel &model) {
  painter.save();
  painter.setRenderHint(QPainter::Antialiasing, true);

  const auto &pal = model.palette;
  const float cx = model.centerX;

  // 1. Soft ground shadow beneath the tree
  {
    float shadowRx =
        model.tiers.isEmpty() ? 70.0f : model.tiers.first().halfWidth * 0.72f;
    float shadowRy = 13.0f;
    QPointF shadowCenter(cx, model.trunkBottomY + 2.0f);
    QRadialGradient groundGrad(shadowCenter, shadowRx);
    groundGrad.setColorAt(0.0, QColor(0, 0, 0, 95));
    groundGrad.setColorAt(0.55, QColor(0, 0, 0, 42));
    groundGrad.setColorAt(1.0, Qt::transparent);

    painter.save();
    painter.translate(shadowCenter);
    painter.scale(1.0, shadowRy / shadowRx);
    painter.setPen(Qt::NoPen);
    painter.setBrush(groundGrad);
    painter.drawEllipse(QPointF(0, 0), shadowRx, shadowRx);
    painter.restore();
  }

  // 2. Wooden trunk with 3D cylindrical lighting and bark lines
  {
    QLinearGradient barkGrad(cx - model.trunkHalfW, 0, cx + model.trunkHalfW,
                             0);
    barkGrad.setColorAt(0.0, pal.barkDark);
    barkGrad.setColorAt(0.32, pal.barkLight);
    barkGrad.setColorAt(0.62, pal.barkMid);
    barkGrad.setColorAt(1.0, pal.barkDark);

    painter.setPen(QPen(pal.barkDark.darker(130), 1.4));
    painter.setBrush(barkGrad);
    painter.drawPath(model.trunkPath);

    painter.save();
    painter.setClipPath(model.trunkPath);
    for (int b = 0; b < model.barkLinesStart.size(); ++b) {
      QColor lineColor = (b % 2 == 0) ? QColor(0, 0, 0, 55)
                                      : QColor(255, 240, 220, 35);
      painter.setPen(QPen(lineColor, 1.3, Qt::SolidLine, Qt::RoundCap));
      painter.drawLine(model.barkLinesStart[b], model.barkLinesEnd[b]);
    }

    QLinearGradient aoGrad(0, model.trunkTopY, 0, model.trunkTopY + 32.0f);
    aoGrad.setColorAt(0.0, QColor(0, 0, 0, 145));
    aoGrad.setColorAt(1.0, Qt::transparent);
    painter.fillRect(QRectF(cx - model.trunkHalfW - 4, model.trunkTopY,
                            model.trunkHalfW * 2 + 8, 32.0f),
                     aoGrad);
    painter.restore();

    if (pal.snowCoverage >= 0.7f) {
      QLinearGradient moundGrad(0, model.trunkBottomY - 8.0f, 0,
                                model.trunkBottomY + 8.0f);
      moundGrad.setColorAt(0.0, pal.snowBright);
      moundGrad.setColorAt(1.0, pal.snowShade);
      painter.setPen(Qt::NoPen);
      painter.setBrush(moundGrad);
      painter.drawEllipse(QPointF(cx, model.trunkBottomY + 1.0f),
                          model.trunkHalfW * 1.65f, 8.5f);
    }
  }

  // 3. Draw overlapping foliage tiers bottom-to-top
  for (int i = 0; i < model.tiers.size(); ++i) {
    const auto &tier = model.tiers[i];

    // Drop shadow cast by this tier onto the tier below
    if (i > 0) {
      painter.save();
      painter.setClipPath(model.tiers[i - 1].foliagePath);
      painter.setPen(Qt::NoPen);
      painter.setBrush(QColor(0, 0, 0, 74));
      painter.drawPath(tier.foliagePath.translated(0.0, 9.5));
      painter.restore();
    }

    // Main foliage gradient
    QLinearGradient tierGrad(cx + tier.halfWidth * 0.25f, tier.topY,
                             cx - tier.halfWidth * 0.35f, tier.bottomY);
    tierGrad.setColorAt(0.0, pal.deepShadow);
    tierGrad.setColorAt(0.45, pal.midFoliage);
    tierGrad.setColorAt(0.88, pal.lightFoliage);
    tierGrad.setColorAt(1.0, pal.lightFoliage.lighter(108));

    painter.setPen(
        QPen(pal.outline, 1.3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(tierGrad);
    painter.drawPath(tier.foliagePath);

    painter.save();
    painter.setClipPath(tier.foliagePath);

    // Subtle 3D cylindrical lighting across the tier
    QLinearGradient sideGrad(cx - tier.halfWidth, 0, cx + tier.halfWidth, 0);
    if (pal.moonlightRim) {
      sideGrad.setColorAt(0.0, QColor(150, 205, 245, 58));
      sideGrad.setColorAt(0.18, QColor(120, 175, 215, 20));
      sideGrad.setColorAt(0.55, Qt::transparent);
      sideGrad.setColorAt(1.0, QColor(0, 8, 14, 85));
    } else {
      sideGrad.setColorAt(0.0, QColor(255, 255, 235, 34));
      sideGrad.setColorAt(0.45, Qt::transparent);
      sideGrad.setColorAt(1.0, QColor(0, 10, 16, 66));
    }
    painter.setPen(Qt::NoPen);
    painter.setBrush(sideGrad);
    painter.drawRect(tier.foliagePath.boundingRect());

    // Soft clustered pine needle tufts
    for (const auto &n : tier.needles) {
      QColor strokeCol = n.isHighlight ? pal.rimHighlight
                                       : QColor(pal.deepShadow.red(),
                                                pal.deepShadow.green(),
                                                pal.deepShadow.blue(), 88);
      painter.setPen(QPen(strokeCol, n.width, Qt::SolidLine, Qt::RoundCap));
      painter.drawLine(n.from, n.to);
    }

    // Snowdrifts / frost layer draped naturally over upper-outer slopes
    if (!tier.snowPath.isEmpty()) {
      painter.setPen(Qt::NoPen);
      painter.setBrush(QColor(12, 34, 56, 52));
      painter.drawPath(tier.snowPath.translated(0.0, 2.5));

      QLinearGradient snowGrad(0, tier.topY, 0, tier.bottomY);
      snowGrad.setColorAt(0.0, pal.snowBright);
      snowGrad.setColorAt(0.55, pal.snowBright);
      snowGrad.setColorAt(1.0, pal.snowShade);

      painter.setOpacity(pal.snowCoverage >= 0.65f ? 0.94 : 0.78);
      painter.setBrush(snowGrad);
      painter.drawPath(tier.snowPath);
      painter.setOpacity(1.0);
    }

    painter.restore();

    // Translucent hanging icicles
    if (!tier.icicles.isEmpty()) {
      for (const auto &ic : tier.icicles) {
        QPainterPath icPath;
        icPath.moveTo(ic.tip.x() - ic.width * 0.5f, ic.tip.y());
        icPath.lineTo(ic.tip.x() + ic.width * 0.5f, ic.tip.y());
        icPath.lineTo(ic.tip.x(), ic.tip.y() + ic.length);
        icPath.closeSubpath();

        QLinearGradient icGrad(ic.tip.x(), ic.tip.y(), ic.tip.x(),
                               ic.tip.y() + ic.length);
        icGrad.setColorAt(0.0, QColor(235, 248, 255, 215));
        icGrad.setColorAt(0.6, QColor(175, 224, 250, 175));
        icGrad.setColorAt(1.0, QColor(255, 255, 255, 230));

        painter.setPen(QPen(QColor(145, 200, 235, 160), 0.7));
        painter.setBrush(icGrad);
        painter.drawPath(icPath);
      }
    }
  }

  painter.restore();
}

QPixmap TreeRenderer::renderToPixmap(const TreeModel &model, int width,
                                     int height, qreal dpr) {
  if (dpr < 1.0) {
    dpr = 1.0;
  }
  QPixmap pixmap(qRound(width * dpr), qRound(height * dpr));
  pixmap.setDevicePixelRatio(dpr);
  pixmap.fill(Qt::transparent);

  QPainter painter(&pixmap);
  render(painter, model);
  return pixmap;
}
