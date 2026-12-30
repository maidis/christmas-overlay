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
  QPointF pos; // Center of the gift box
  float vx = 0.0f;
  float vy = 0.0f;
  float rotation = 0.0f;
  float angularVel = 0.0f;
  bool resting = false;
  GiftColor color = GiftColor::Red;
  GiftSize size = GiftSize::Medium;
};

#endif // TREE_DATA_H
