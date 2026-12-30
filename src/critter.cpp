#include "critter.h"
#include <QColor>
#include <QLinearGradient>
#include <QPainterPath>
#include <QRadialGradient>
#include <QRandomGenerator>
#include <QtMath>
#include <algorithm>
#include <cmath>

namespace {

void drawEye(QPainter &painter, const QPointF &center, float radius,
             bool happy) {
  if (happy) {
    painter.save();
    painter.setPen(QPen(QColor(30, 22, 18), 1.8, Qt::SolidLine, Qt::RoundCap));
    painter.setBrush(Qt::NoBrush);
    QPainterPath arc;
    arc.moveTo(center.x() - radius * 1.15f, center.y() + 0.5f);
    arc.quadTo(center.x(), center.y() - radius * 1.45f,
               center.x() + radius * 1.15f, center.y() + 0.5f);
    painter.drawPath(arc);
    painter.restore();
  } else {
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(22, 18, 16));
    painter.drawEllipse(center, radius, radius * 1.05f);
    painter.setBrush(QColor(255, 255, 255, 220));
    painter.drawEllipse(center + QPointF(-radius * 0.3f, -radius * 0.35f),
                        radius * 0.36f, radius * 0.36f);
  }
}

void drawBlush(QPainter &painter, const QPointF &center, bool happy) {
  if (!happy)
    return;
  painter.setPen(Qt::NoPen);
  painter.setBrush(QColor(255, 130, 150, 135));
  painter.drawEllipse(center, 3.8f, 2.3f);
}

void drawSquirrel(QPainter &painter, float walkPhase, bool happy) {
  float legSwing = std::sin(walkPhase) * 4.5f;
  float tailWag = std::sin(walkPhase * (happy ? 2.4f : 1.1f)) * (happy ? 9.0f : 5.0f);

  // Fluffy S-curved russet tail behind body
  painter.save();
  painter.translate(-10.0f, -11.0f);
  painter.rotate(tailWag);
  QPainterPath tail;
  tail.moveTo(0, 2);
  tail.cubicTo(-14, 4, -22, -10, -14, -24);
  tail.cubicTo(-9, -32, 3, -30, 1, -20);
  tail.cubicTo(-1, -13, -7, -14, -6, -7);
  tail.cubicTo(-5, -2, 2, -2, 2, 2);
  tail.closeSubpath();

  QLinearGradient tailGrad(-18, -28, 0, 2);
  tailGrad.setColorAt(0.0, QColor(226, 128, 52));
  tailGrad.setColorAt(0.55, QColor(196, 92, 32));
  tailGrad.setColorAt(1.0, QColor(148, 62, 20));
  painter.setPen(QPen(QColor(102, 42, 14, 180), 1.1));
  painter.setBrush(tailGrad);
  painter.drawPath(tail);

  // Soft cream inner tail highlight
  painter.setPen(QPen(QColor(248, 208, 158, 110), 2.0, Qt::SolidLine,
                      Qt::RoundCap));
  painter.setBrush(Qt::NoBrush);
  QPainterPath tailHighlight;
  tailHighlight.moveTo(-12, -19);
  tailHighlight.quadTo(-16, -10, -8, -3);
  painter.drawPath(tailHighlight);
  painter.restore();

  // Back leg
  painter.setPen(QPen(QColor(102, 42, 14, 175), 1.0));
  painter.setBrush(QColor(164, 74, 24));
  painter.drawEllipse(QPointF(-6.0f - legSwing * 0.6f, -4.5f), 5.5f, 4.2f);
  painter.drawRoundedRect(QRectF(-8.5f - legSwing * 0.6f, -3.0f, 8.0f, 3.2f),
                          1.6f, 1.6f);

  // Plump body
  QLinearGradient bodyGrad(-10, -20, 8, -2);
  bodyGrad.setColorAt(0.0, QColor(218, 114, 42));
  bodyGrad.setColorAt(0.7, QColor(186, 86, 28));
  bodyGrad.setColorAt(1.0, QColor(144, 62, 18));
  painter.setPen(QPen(QColor(102, 42, 14, 180), 1.1));
  painter.setBrush(bodyGrad);
  painter.drawEllipse(QPointF(-1.5f, -11.5f), 11.0f, 8.5f);

  // Cream belly patch
  painter.setPen(Qt::NoPen);
  painter.setBrush(QColor(246, 224, 194, 225));
  painter.drawEllipse(QPointF(2.5f, -9.5f), 6.2f, 5.2f);

  // Front paw
  painter.setPen(QPen(QColor(102, 42, 14, 170), 1.0));
  painter.setBrush(QColor(196, 98, 36));
  painter.drawRoundedRect(QRectF(4.0f + legSwing * 0.5f, -5.5f, 6.2f, 3.6f),
                          1.8f, 1.8f);

  // Ears (back & front tufted)
  auto drawEar = [&](QPointF base, QColor outer, QColor inner) {
    QPainterPath ear;
    ear.moveTo(base.x() - 3.0f, base.y());
    ear.quadTo(base.x() - 1.5f, base.y() - 8.5f, base.x() + 1.0f,
               base.y() - 7.5f);
    ear.quadTo(base.x() + 3.5f, base.y() - 5.0f, base.x() + 3.0f, base.y());
    ear.closeSubpath();
    painter.setPen(QPen(QColor(102, 42, 14, 180), 1.0));
    painter.setBrush(outer);
    painter.drawPath(ear);
    painter.setPen(Qt::NoPen);
    painter.setBrush(inner);
    painter.drawEllipse(QPointF(base.x() + 0.2f, base.y() - 3.2f), 1.5f, 2.2f);
  };
  drawEar(QPointF(5.5f, -21.5f), QColor(172, 78, 24), QColor(235, 176, 152));

  // Head
  QRadialGradient headGrad(11.0f, -20.5f, 10.0f);
  headGrad.setColorAt(0.0, QColor(230, 126, 52));
  headGrad.setColorAt(1.0, QColor(182, 82, 26));
  painter.setPen(QPen(QColor(102, 42, 14, 180), 1.1));
  painter.setBrush(headGrad);
  painter.drawEllipse(QPointF(10.5f, -18.5f), 8.2f, 7.2f);

  // Front ear
  drawEar(QPointF(9.0f, -22.5f), QColor(208, 102, 36), QColor(242, 184, 162));

  // Snout / cream cheek
  painter.setPen(Qt::NoPen);
  painter.setBrush(QColor(248, 228, 200));
  painter.drawEllipse(QPointF(15.5f, -16.8f), 4.0f, 3.0f);

  // Tiny nose
  painter.setBrush(QColor(58, 32, 26));
  painter.drawEllipse(QPointF(18.6f, -17.6f), 1.8f, 1.4f);

  // Eye & happy blush
  drawEye(painter, QPointF(13.2f, -19.8f), 2.0f, happy);
  drawBlush(painter, QPointF(14.5f, -16.5f), happy);
}

void drawFox(QPainter &painter, float walkPhase, bool happy) {
  float legSwing = std::sin(walkPhase) * 5.2f;
  float tailWag = std::sin(walkPhase * (happy ? 2.6f : 1.0f)) * (happy ? 10.0f : 4.5f);

  // Bushy white-tipped tail
  painter.save();
  painter.translate(-14.0f, -13.0f);
  painter.rotate(tailWag);
  QPainterPath tail;
  tail.moveTo(2, 1);
  tail.cubicTo(-8, -6, -22, -4, -26, 4);
  tail.cubicTo(-22, 10, -8, 11, 2, 5);
  tail.closeSubpath();

  QLinearGradient tailGrad(-24, 0, 2, 2);
  tailGrad.setColorAt(0.0, QColor(248, 248, 250));
  tailGrad.setColorAt(0.32, QColor(246, 244, 242));
  tailGrad.setColorAt(0.38, QColor(224, 98, 34));
  tailGrad.setColorAt(1.0, QColor(186, 68, 22));
  painter.setPen(QPen(QColor(110, 40, 14, 175), 1.1));
  painter.setBrush(tailGrad);
  painter.drawPath(tail);
  painter.restore();

  // Far legs (with dark fox socks)
  auto drawLeg = [&](float x, float swing, bool dark) {
    painter.save();
    painter.translate(x, -10.0f);
    painter.rotate(swing * 3.5f);
    painter.setPen(QPen(QColor(50, 26, 18, 170), 0.9));
    painter.setBrush(dark ? QColor(168, 64, 20) : QColor(214, 88, 28));
    painter.drawRoundedRect(QRectF(-2.2f, 0.0f, 4.4f, 6.5f), 2.0f, 2.0f);
    painter.setBrush(QColor(38, 32, 32));
    painter.drawRoundedRect(QRectF(-2.2f, 5.2f, 4.6f, 5.0f), 1.8f, 1.8f);
    painter.restore();
  };
  drawLeg(-9.5f, -legSwing, true);
  drawLeg(6.5f, legSwing, true);

  // Sleek orange body
  QLinearGradient bodyGrad(-14, -22, 12, -8);
  bodyGrad.setColorAt(0.0, QColor(232, 104, 36));
  bodyGrad.setColorAt(0.65, QColor(208, 82, 24));
  bodyGrad.setColorAt(1.0, QColor(168, 58, 18));
  painter.setPen(QPen(QColor(110, 40, 14, 180), 1.1));
  painter.setBrush(bodyGrad);
  painter.drawEllipse(QPointF(-2.0f, -14.5f), 14.5f, 7.2f);

  // White fluffy chest ruff
  painter.setPen(Qt::NoPen);
  painter.setBrush(QColor(248, 246, 242));
  painter.drawEllipse(QPointF(9.5f, -13.5f), 5.8f, 5.4f);

  // Near legs
  drawLeg(-11.0f, legSwing, false);
  drawLeg(8.0f, -legSwing, false);

  // Pointed ears (dark tips)
  auto drawFoxEar = [&](QPointF base, bool front) {
    QPainterPath ear;
    ear.moveTo(base.x() - 3.5f, base.y());
    ear.lineTo(base.x() + 0.5f, base.y() - 10.0f);
    ear.lineTo(base.x() + 4.0f, base.y() - 1.0f);
    ear.closeSubpath();
    QLinearGradient earGrad(base.x(), base.y() - 10.0f, base.x(), base.y());
    earGrad.setColorAt(0.0, QColor(42, 32, 28));
    earGrad.setColorAt(0.38, front ? QColor(224, 96, 32) : QColor(186, 72, 22));
    earGrad.setColorAt(1.0, front ? QColor(214, 86, 26) : QColor(172, 64, 18));
    painter.setPen(QPen(QColor(90, 34, 12, 180), 1.0));
    painter.setBrush(earGrad);
    painter.drawPath(ear);
    if (front) {
      painter.setPen(Qt::NoPen);
      painter.setBrush(QColor(246, 232, 222, 210));
      QPainterPath inner;
      inner.moveTo(base.x() - 1.4f, base.y() - 1.2f);
      inner.lineTo(base.x() + 0.5f, base.y() - 6.2f);
      inner.lineTo(base.x() + 2.2f, base.y() - 1.4f);
      inner.closeSubpath();
      painter.drawPath(inner);
    }
  };
  drawFoxEar(QPointF(10.0f, -24.0f), false);

  // Head + pointed fox muzzle
  QPainterPath head;
  head.moveTo(5.5f, -21.0f);
  head.quadTo(12.5f, -27.5f, 19.5f, -21.0f);
  head.lineTo(26.5f, -17.5f); // Pointed snout tip
  head.quadTo(20.0f, -13.0f, 11.0f, -14.2f);
  head.quadTo(5.0f, -15.5f, 5.5f, -21.0f);
  head.closeSubpath();

  QLinearGradient headGrad(10, -26, 20, -14);
  headGrad.setColorAt(0.0, QColor(238, 108, 38));
  headGrad.setColorAt(1.0, QColor(202, 78, 22));
  painter.setPen(QPen(QColor(110, 40, 14, 180), 1.1));
  painter.setBrush(headGrad);
  painter.drawPath(head);

  // White cheek fur clipped inside head
  painter.save();
  painter.setClipPath(head);
  painter.setPen(Qt::NoPen);
  painter.setBrush(QColor(250, 248, 245));
  painter.drawEllipse(QPointF(16.5f, -14.0f), 10.0f, 4.4f);
  painter.restore();

  drawFoxEar(QPointF(13.5f, -24.5f), true);

  // Black nose tip
  painter.setPen(Qt::NoPen);
  painter.setBrush(QColor(28, 24, 24));
  painter.drawEllipse(QPointF(26.0f, -17.6f), 2.0f, 1.5f);

  drawEye(painter, QPointF(16.8f, -20.2f), 1.9f, happy);
  drawBlush(painter, QPointF(18.0f, -17.2f), happy);
}

void drawCat(QPainter &painter, float walkPhase, bool happy) {
  float legSwing = std::sin(walkPhase) * 4.5f;
  float tailSway = std::sin(walkPhase * (happy ? 2.2f : 0.9f)) * (happy ? 11.0f : 6.0f);

  // Curled upright expressive tabby tail
  painter.save();
  painter.translate(-12.0f, -14.0f);
  painter.rotate(tailSway);
  QPainterPath tail;
  tail.moveTo(0, 0);
  tail.cubicTo(-9, -4, -12, -16, -6, -22);
  tail.quadTo(-3, -24, -1, -21);
  painter.setPen(QPen(QColor(130, 84, 42, 180), 5.6, Qt::SolidLine, Qt::RoundCap));
  painter.setBrush(Qt::NoBrush);
  painter.drawPath(tail);
  painter.setPen(QPen(QColor(238, 174, 96), 4.0, Qt::SolidLine, Qt::RoundCap));
  painter.drawPath(tail);
  // Cream tail tip
  painter.setPen(Qt::NoPen);
  painter.setBrush(QColor(252, 242, 224));
  painter.drawEllipse(QPointF(-2.5f, -21.8f), 2.4f, 2.4f);
  painter.restore();

  // Legs with white mittens
  auto drawCatLeg = [&](float x, float swing, bool far) {
    painter.save();
    painter.translate(x, -9.5f);
    painter.rotate(swing * 3.2f);
    painter.setPen(QPen(QColor(130, 84, 42, 170), 0.9));
    painter.setBrush(far ? QColor(208, 144, 72) : QColor(236, 170, 94));
    painter.drawRoundedRect(QRectF(-2.3f, 0.0f, 4.6f, 7.2f), 2.2f, 2.2f);
    painter.setBrush(QColor(252, 246, 236));
    painter.drawEllipse(QPointF(0.6f, 8.2f), 2.8f, 2.0f);
    painter.restore();
  };
  drawCatLeg(-8.0f, -legSwing, true);
  drawCatLeg(6.0f, legSwing, true);

  // Cozy ginger tabby body
  QLinearGradient bodyGrad(-12, -21, 10, -8);
  bodyGrad.setColorAt(0.0, QColor(246, 184, 104));
  bodyGrad.setColorAt(0.65, QColor(228, 154, 76));
  bodyGrad.setColorAt(1.0, QColor(196, 122, 54));
  painter.setPen(QPen(QColor(130, 84, 42, 175), 1.1));
  painter.setBrush(bodyGrad);
  painter.drawEllipse(QPointF(-1.5f, -13.5f), 13.0f, 7.4f);

  // Subtle tabby stripes on back
  painter.setPen(QPen(QColor(174, 98, 36, 125), 2.0, Qt::SolidLine, Qt::RoundCap));
  painter.drawLine(QPointF(-6.0f, -19.5f), QPointF(-4.5f, -14.5f));
  painter.drawLine(QPointF(-1.5f, -20.2f), QPointF(-0.5f, -14.8f));
  painter.drawLine(QPointF(3.0f, -19.5f), QPointF(3.5f, -14.8f));

  // Cream chest
  painter.setPen(Qt::NoPen);
  painter.setBrush(QColor(252, 244, 230));
  painter.drawEllipse(QPointF(8.5f, -12.5f), 4.8f, 4.6f);

  drawCatLeg(-9.5f, legSwing, false);
  drawCatLeg(7.5f, -legSwing, false);

  // Festive red collar ribbon!
  painter.setPen(QPen(QColor(160, 16, 36), 0.9));
  painter.setBrush(QColor(220, 24, 56));
  painter.drawRoundedRect(QRectF(5.0f, -16.8f, 9.0f, 3.2f), 1.5f, 1.5f);
  painter.setBrush(QColor(255, 215, 0));
  painter.drawEllipse(QPointF(12.2f, -13.6f), 1.9f, 1.9f); // Tiny gold bell

  // Ears
  auto drawCatEar = [&](QPointF base, bool front) {
    QPainterPath ear;
    ear.moveTo(base.x() - 3.2f, base.y());
    ear.lineTo(base.x() - 0.5f, base.y() - 7.5f);
    ear.lineTo(base.x() + 3.5f, base.y() - 0.8f);
    ear.closeSubpath();
    painter.setPen(QPen(QColor(130, 84, 42, 175), 1.0));
    painter.setBrush(front ? QColor(242, 174, 94) : QColor(208, 140, 68));
    painter.drawPath(ear);
    if (front) {
      painter.setPen(Qt::NoPen);
      painter.setBrush(QColor(248, 184, 186));
      QPainterPath inner;
      inner.moveTo(base.x() - 1.4f, base.y() - 0.8f);
      inner.lineTo(base.x() - 0.3f, base.y() - 4.8f);
      inner.lineTo(base.x() + 1.8f, base.y() - 1.0f);
      inner.closeSubpath();
      painter.drawPath(inner);
    }
  };
  drawCatEar(QPointF(9.5f, -24.5f), false);

  // Round cat head
  QRadialGradient headGrad(13.0f, -22.5f, 9.5f);
  headGrad.setColorAt(0.0, QColor(248, 190, 114));
  headGrad.setColorAt(1.0, QColor(222, 148, 72));
  painter.setPen(QPen(QColor(130, 84, 42, 175), 1.1));
  painter.setBrush(headGrad);
  painter.drawEllipse(QPointF(13.0f, -20.5f), 8.2f, 7.2f);

  drawCatEar(QPointF(13.5f, -25.2f), true);

  // Cream muzzle
  painter.setPen(Qt::NoPen);
  painter.setBrush(QColor(254, 246, 234));
  painter.drawEllipse(QPointF(18.0f, -18.6f), 4.0f, 3.0f);

  // Cute pink triangle nose
  painter.setBrush(QColor(238, 134, 148));
  painter.drawEllipse(QPointF(20.6f, -19.2f), 1.6f, 1.3f);

  // Whiskers
  painter.setPen(QPen(QColor(255, 250, 244, 185), 0.9, Qt::SolidLine, Qt::RoundCap));
  painter.drawLine(QPointF(18.5f, -18.2f), QPointF(24.5f, -19.2f));
  painter.drawLine(QPointF(18.5f, -17.4f), QPointF(24.2f, -17.0f));

  drawEye(painter, QPointF(16.0f, -21.6f), 2.0f, happy);
  drawBlush(painter, QPointF(17.2f, -18.2f), happy);
}

void drawRaccoon(QPainter &painter, float walkPhase, bool happy) {
  float legSwing = std::sin(walkPhase) * 4.2f;
  float tailWag = std::sin(walkPhase * (happy ? 2.4f : 1.0f)) * (happy ? 9.0f : 4.0f);

  // Iconic ringed bushy tail
  painter.save();
  painter.translate(-13.0f, -12.0f);
  painter.rotate(tailWag);
  QPainterPath tail;
  tail.moveTo(2, 0);
  tail.cubicTo(-8, -5, -20, -3, -24, 4);
  tail.cubicTo(-20, 10, -7, 10, 2, 5);
  tail.closeSubpath();

  painter.setPen(QPen(QColor(48, 48, 54, 185), 1.1));
  painter.setBrush(QColor(148, 152, 160));
  painter.drawPath(tail);

  // Dark rings clipped to tail
  painter.save();
  painter.setClipPath(tail);
  painter.setPen(Qt::NoPen);
  painter.setBrush(QColor(42, 44, 50));
  painter.drawRect(QRectF(-25.0f, -6.0f, 5.0f, 18.0f));
  painter.drawRect(QRectF(-16.0f, -6.0f, 4.2f, 18.0f));
  painter.drawRect(QRectF(-7.5f, -6.0f, 3.8f, 18.0f));
  painter.restore();
  painter.restore();

  // Legs
  auto drawRaccoonLeg = [&](float x, float swing, bool far) {
    painter.save();
    painter.translate(x, -8.5f);
    painter.rotate(swing * 3.0f);
    painter.setPen(QPen(QColor(36, 38, 44, 180), 0.9));
    painter.setBrush(far ? QColor(58, 60, 68) : QColor(74, 76, 86));
    painter.drawRoundedRect(QRectF(-2.6f, 0.0f, 5.2f, 8.5f), 2.2f, 2.2f);
    painter.restore();
  };
  drawRaccoonLeg(-8.5f, -legSwing, true);
  drawRaccoonLeg(6.0f, legSwing, true);

  // Plump silver-gray body
  QLinearGradient bodyGrad(-12, -21, 10, -7);
  bodyGrad.setColorAt(0.0, QColor(168, 172, 180));
  bodyGrad.setColorAt(0.65, QColor(126, 130, 140));
  bodyGrad.setColorAt(1.0, QColor(88, 92, 102));
  painter.setPen(QPen(QColor(48, 50, 58, 180), 1.1));
  painter.setBrush(bodyGrad);
  painter.drawEllipse(QPointF(-1.5f, -13.0f), 13.8f, 8.4f);

  drawRaccoonLeg(-10.0f, legSwing, false);
  drawRaccoonLeg(7.5f, -legSwing, false);

  // Rounded ears with white rims
  auto drawRaccoonEar = [&](QPointF base, bool front) {
    painter.setPen(QPen(QColor(54, 56, 64, 180), 1.0));
    painter.setBrush(QColor(236, 238, 242));
    painter.drawEllipse(base, 3.6f, 4.2f);
    painter.setPen(Qt::NoPen);
    painter.setBrush(front ? QColor(72, 74, 82) : QColor(58, 60, 68));
    painter.drawEllipse(base + QPointF(0.2f, 0.4f), 2.2f, 2.8f);
  };
  drawRaccoonEar(QPointF(8.5f, -24.0f), false);

  // Head
  QPainterPath head;
  head.moveTo(5.0f, -19.5f);
  head.quadTo(11.5f, -26.5f, 18.5f, -20.5f);
  head.lineTo(24.0f, -17.2f);
  head.quadTo(18.5f, -12.5f, 9.5f, -13.5f);
  head.quadTo(4.5f, -15.0f, 5.0f, -19.5f);
  head.closeSubpath();

  QLinearGradient headGrad(10, -25, 18, -14);
  headGrad.setColorAt(0.0, QColor(172, 176, 184));
  headGrad.setColorAt(1.0, QColor(124, 128, 138));
  painter.setPen(QPen(QColor(48, 50, 58, 180), 1.1));
  painter.setBrush(headGrad);
  painter.drawPath(head);

  // Iconic bandit mask & white snout/brows clipped inside head
  painter.save();
  painter.setClipPath(head);
  painter.setPen(Qt::NoPen);
  painter.setBrush(QColor(242, 244, 248));
  painter.drawEllipse(QPointF(21.0f, -16.8f), 5.5f, 4.2f);
  painter.setBrush(QColor(34, 36, 44));
  painter.drawEllipse(QPointF(15.2f, -19.2f), 5.2f, 3.8f);
  // White eyebrow highlight above mask
  painter.setPen(QPen(QColor(244, 246, 250), 1.6, Qt::SolidLine, Qt::RoundCap));
  painter.drawLine(QPointF(11.5f, -22.5f), QPointF(17.5f, -22.0f));
  painter.restore();

  drawRaccoonEar(QPointF(12.2f, -24.5f), true);

  // Nose
  painter.setPen(Qt::NoPen);
  painter.setBrush(QColor(24, 24, 28));
  painter.drawEllipse(QPointF(23.6f, -17.4f), 2.0f, 1.5f);

  // Eye (white outline helps it pop on the dark bandit mask!)
  if (happy) {
    painter.setPen(QPen(QColor(248, 248, 252), 1.8, Qt::SolidLine, Qt::RoundCap));
    painter.setBrush(Qt::NoBrush);
    QPainterPath arc;
    arc.moveTo(13.6f, -18.8f);
    arc.quadTo(15.8f, -21.6f, 18.0f, -18.8f);
    painter.drawPath(arc);
  } else {
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(245, 245, 250, 210));
    painter.drawEllipse(QPointF(15.8f, -19.4f), 2.4f, 2.4f);
    drawEye(painter, QPointF(15.8f, -19.4f), 1.7f, false);
  }
  drawBlush(painter, QPointF(18.0f, -16.6f), happy);
}

void drawHeartShape(QPainter &painter, const QPointF &pos, float size,
                    float alpha) {
  painter.save();
  painter.translate(pos);
  painter.setOpacity(std::clamp(alpha, 0.0f, 1.0f));
  painter.setPen(Qt::NoPen);

  QPainterPath p;
  p.moveTo(0, size * 0.35f);
  p.cubicTo(-size * 0.1f, -size * 0.45f, -size, -size * 0.25f, -size * 0.85f,
            size * 0.35f);
  p.cubicTo(-size * 0.7f, size * 0.85f, 0, size * 1.15f, 0, size * 1.35f);
  p.cubicTo(0, size * 1.15f, size * 0.7f, size * 0.85f, size * 0.85f,
            size * 0.35f);
  p.cubicTo(size, -size * 0.25f, size * 0.1f, -size * 0.45f, 0, size * 0.35f);
  p.closeSubpath();

  QRadialGradient g(0, size * 0.3f, size * 1.3f);
  g.setColorAt(0.0, QColor(255, 118, 154));
  g.setColorAt(1.0, QColor(232, 34, 82));
  painter.setBrush(g);
  painter.drawPath(p);
  painter.restore();
}

} // namespace

float Critter::scaleFactor() const {
  switch (species) {
  case CritterSpecies::Squirrel:
    return 1.30f;
  case CritterSpecies::Cat:
    return 1.40f;
  case CritterSpecies::Raccoon:
    return 1.42f;
  case CritterSpecies::Fox:
    return 1.48f;
  }
  return 1.40f;
}

QRectF Critter::hitRect() const {
  float s = scaleFactor();
  return QRectF(pos.x() - 32.0f * s, pos.y() - 52.0f * s, 64.0f * s, 58.0f * s);
}

QPointF Critter::carriedGiftAnchor(float giftSizePx) const {
  float s = scaleFactor();
  float bob = std::abs(std::sin(walkPhase)) * 3.2f * s;
  if (giftSizePx <= 22.0f) {
    // Small gift held right in front of the snout so the face stays visible
    float snoutX = ((species == CritterSpecies::Squirrel) ? 20.0f : 26.0f) * s;
    float offsetX = snoutX + giftSizePx * 0.42f;
    float offsetY = -12.0f * s;
    return QPointF(pos.x() + facing * offsetX, pos.y() + offsetY - bob);
  }
  // Medium / Large gifts carried proudly on the critter's back
  float backX = -3.0f * s;
  float backY = -19.5f * s - giftSizePx * 0.48f;
  return QPointF(pos.x() + facing * backX, pos.y() + backY - bob);
}

void Critter::spawnHearts(int count) {
  float s = scaleFactor();
  auto *rng = QRandomGenerator::global();
  for (int i = 0; i < count; ++i) {
    HeartParticle h;
    float spreadX =
        (static_cast<float>(rng->generateDouble()) * 32.0f - 16.0f) * s;
    float spreadY = static_cast<float>(rng->generateDouble()) * 10.0f * s;
    h.pos = QPointF(pos.x() + facing * 10.0f * s + spreadX,
                    pos.y() - 34.0f * s - spreadY);
    h.vx = static_cast<float>(rng->generateDouble()) * 20.0f - 10.0f;
    h.vy = -(24.0f + static_cast<float>(rng->generateDouble()) * 18.0f);
    h.size = 5.5f + static_cast<float>(rng->generateDouble()) * 3.2f;
    h.life = 0.85f + static_cast<float>(rng->generateDouble()) * 0.25f;
    hearts.append(h);
  }
}

void Critter::updateHearts(float dtSec) {
  for (int i = hearts.size() - 1; i >= 0; --i) {
    auto &h = hearts[i];
    h.pos.rx() += h.vx * dtSec;
    h.pos.ry() += h.vy * dtSec;
    h.life -= dtSec * 0.72f;
    if (h.life <= 0.0f) {
      hearts.removeAt(i);
    }
  }
}

void CritterRenderer::draw(QPainter &painter, const Critter &critter) {
  if (!critter.isActive()) {
    return;
  }

  painter.save();
  painter.setRenderHint(QPainter::Antialiasing, true);

  bool happy = (critter.state == CritterState::Petted ||
                critter.state == CritterState::LeavingHappy);
  bool moving = (critter.state == CritterState::Approaching ||
                 critter.state == CritterState::CarryingAway ||
                 critter.state == CritterState::LeavingHappy);

  float baseScale = critter.scaleFactor();
  float bounceAmp =
      ((critter.species == CritterSpecies::Squirrel) ? 4.8f : 2.6f) * baseScale;
  float bounceY = moving ? std::abs(std::sin(critter.walkPhase)) * bounceAmp : 0.0f;

  // Soft ground shadow beneath the critter
  {
    float shadowRx = 18.0f * baseScale - bounceY * 0.35f;
    QRadialGradient shGrad(critter.pos.x(), critter.pos.y() + 1.0f, shadowRx);
    shGrad.setColorAt(0.0, QColor(0, 0, 0, 80));
    shGrad.setColorAt(1.0, Qt::transparent);
    painter.save();
    painter.translate(critter.pos.x(), critter.pos.y() + 1.0f);
    painter.scale(1.0, 0.28);
    painter.setPen(Qt::NoPen);
    painter.setBrush(shGrad);
    painter.drawEllipse(QPointF(0, 0), shadowRx, shadowRx);
    painter.restore();
  }

  painter.translate(critter.pos.x(), critter.pos.y() - bounceY);

  // Cute affectionate squish when being petted!
  float scaleX = static_cast<float>(critter.facing) * baseScale;
  float scaleY = baseScale;
  if (critter.state == CritterState::Petted) {
    float squish = std::sin(critter.petPulse) * 0.06f;
    scaleX *= (1.0f + squish);
    scaleY *= (1.0f - squish);
  }
  painter.scale(scaleX, scaleY);

  switch (critter.species) {
  case CritterSpecies::Squirrel:
    drawSquirrel(painter, critter.walkPhase, happy);
    break;
  case CritterSpecies::Fox:
    drawFox(painter, critter.walkPhase, happy);
    break;
  case CritterSpecies::Cat:
    drawCat(painter, critter.walkPhase, happy);
    break;
  case CritterSpecies::Raccoon:
    drawRaccoon(painter, critter.walkPhase, happy);
    break;
  }

  painter.restore();
}

void CritterRenderer::drawHearts(QPainter &painter,
                                 const QVector<HeartParticle> &hearts) {
  if (hearts.isEmpty()) {
    return;
  }
  painter.save();
  painter.setRenderHint(QPainter::Antialiasing, true);
  for (const auto &h : hearts) {
    drawHeartShape(painter, h.pos, h.size, h.life);
  }
  painter.restore();
}

float CritterRenderer::giftSizePx(GiftSize size) {
  switch (size) {
  case GiftSize::Small:
    return 20.0f;
  case GiftSize::Medium:
    return 28.0f;
  case GiftSize::Large:
    return 38.0f;
  }
  return 28.0f;
}

void CritterRenderer::drawGift(QPainter &painter, const Gift &gift) {
  painter.save();
  painter.setRenderHint(QPainter::Antialiasing, true);
  painter.translate(gift.pos);
  painter.rotate(gift.rotation);

  float s = giftSizePx(gift.size);
  QRectF rect(-s / 2, -s / 2, s, s);

  QColor base;
  switch (gift.color) {
  case GiftColor::Red:
    base = QColor(220, 20, 60);
    break;
  case GiftColor::Blue:
    base = QColor(30, 144, 255);
    break;
  case GiftColor::Gold:
    base = QColor(255, 215, 0);
    break;
  }

  painter.setBrush(base);
  painter.setPen(QPen(base.darker(), 1));
  painter.drawRect(rect);

  // Ribbon
  painter.setBrush(QColor(255, 255, 255, 210));
  painter.setPen(Qt::NoPen);
  painter.drawRect(QRectF(-s / 6, -s / 2, s / 3, s));
  painter.drawRect(QRectF(-s / 2, -s / 6, s, s / 3));

  // Small festive bow loops on top
  painter.setPen(QPen(QColor(255, 255, 255, 225), 1.6));
  painter.setBrush(QColor(255, 255, 255, 165));
  float bowW = s * 0.22f;
  float bowH = s * 0.14f;
  painter.drawEllipse(QPointF(-bowW * 0.7f, -s * 0.5f - bowH * 0.45f), bowW,
                      bowH);
  painter.drawEllipse(QPointF(bowW * 0.7f, -s * 0.5f - bowH * 0.45f), bowW,
                      bowH);

  painter.restore();
}
