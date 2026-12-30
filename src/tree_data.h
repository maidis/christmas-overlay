#ifndef TREE_DATA_H
#define TREE_DATA_H

#include <QPointF>
#include <QString>
#include <cstdint>

enum class GiftColor { Red, Blue, Gold };
enum class GiftSize { Small, Medium, Large };

struct GiftOption {
  QString name;
  GiftColor color;
  GiftSize size;
};

struct Gift {
  uint64_t id = 0;
  QPointF pos;
  float currentY = 0.0f;
  float targetY = 0.0f;
  float rotation = 0.0f;
  GiftColor color = GiftColor::Red;
  GiftSize size = GiftSize::Medium;
  float fallSpeed = 2.0f;
};

#endif // TREE_DATA_H
