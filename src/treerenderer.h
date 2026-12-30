#ifndef TREERENDERER_H
#define TREERENDERER_H

#include <QColor>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPointF>
#include <QVector>
#include <cstdint>
#include <optional>

enum class TreeType {
  Classic,
  Snowy,
  BlueSpruce,
  Dark,
  GoldenCypress,
  Frosted,
  Cedar,
  Procedural
};

struct TreePalette {
  QColor deepShadow;
  QColor midFoliage;
  QColor lightFoliage;
  QColor rimHighlight;
  QColor outline;
  QColor barkDark;
  QColor barkMid;
  QColor barkLight;
  QColor snowBright;
  QColor snowShade;
  float snowCoverage = 0.0f; // 0 = none, 0.3 = frost/dusting, 0.85 = heavy snow
  bool hasIcicles = false;
  bool moonlightRim = false;
};

struct NeedleStroke {
  QPointF from;
  QPointF to;
  float width;
  bool isHighlight;
};

struct Icicle {
  QPointF tip;
  float width;
  float length;
};

struct TreeTier {
  QPainterPath foliagePath;
  QPainterPath snowPath;
  QVector<NeedleStroke> needles;
  QVector<Icicle> icicles;
  float topY = 0.0f;
  float bottomY = 0.0f;
  float halfWidth = 0.0f;
};

struct TreeModel {
  TreeType type = TreeType::Classic;
  uint32_t seed = 0;
  TreePalette palette;
  QPainterPath trunkPath;
  QPainterPath hitPath; // Combined foliage + trunk path for hit testing
  QVector<QPointF> barkLinesStart;
  QVector<QPointF> barkLinesEnd;
  QVector<TreeTier> tiers; // Ordered bottom-to-top for painter's algorithm
  float trunkTopY = 0.0f;
  float trunkBottomY = 450.0f;
  float trunkHalfW = 20.0f;
  float centerX = 200.0f;
};

class TreeRenderer {
public:
  static TreeModel generate(TreeType type, int width, int height, float floorY,
                            std::optional<uint32_t> customSeed = std::nullopt);
  static void render(QPainter &painter, const TreeModel &model);
  static QPixmap renderToPixmap(const TreeModel &model, int width, int height,
                                qreal dpr);
};

#endif // TREERENDERER_H
