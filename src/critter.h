#ifndef CRITTER_H
#define CRITTER_H

#include "tree_data.h"
#include <QPainter>
#include <QPointF>
#include <QRectF>
#include <QVector>
#include <cstdint>

enum class CritterSpecies { Squirrel, Fox, Cat, Raccoon };

enum class CritterState {
  Inactive,
  Approaching,
  Grabbing,
  CarryingAway,
  Petted,
  LeavingHappy
};

struct HeartParticle {
  QPointF pos;
  float vx = 0.0f;
  float vy = -1.0f;
  float size = 7.0f;
  float life = 1.0f; // 1.0 -> 0.0
};

struct Critter {
  CritterSpecies species = CritterSpecies::Fox;
  CritterState state = CritterState::Inactive;
  QPointF pos; // Bottom-center (paws resting on floorY)
  int facing = 1; // +1 right, -1 left
  float walkPhase = 0.0f;
  float stateTimerMs = 0.0f;
  float petPulse = 0.0f;
  uint64_t targetGiftId = 0;
  bool hasCarriedGift = false;
  Gift carriedGift;
  QVector<HeartParticle> hearts;

  bool isActive() const { return state != CritterState::Inactive; }
  bool isCatchable() const {
    return state == CritterState::Approaching ||
           state == CritterState::Grabbing ||
           state == CritterState::CarryingAway ||
           state == CritterState::Petted ||
           state == CritterState::LeavingHappy;
  }
  float scaleFactor() const;
  QRectF hitRect() const;
  QPointF carriedGiftAnchor(float giftSizePx) const;
  void spawnHearts(int count);
  void updateHearts(float dtSec);
};

class CritterRenderer {
public:
  static void draw(QPainter &painter, const Critter &critter);
  static void drawHearts(QPainter &painter,
                         const QVector<HeartParticle> &hearts);
  static void drawGift(QPainter &painter, const Gift &gift);
  static float giftSizePx(GiftSize size);
};

#endif // CRITTER_H
