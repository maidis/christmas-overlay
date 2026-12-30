#include "critteroverlay.h"
#include <QPainter>
#include <algorithm>

CritterOverlay::CritterOverlay(QWidget *parent) : QWidget(parent) {
  setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool |
                 Qt::WindowDoesNotAcceptFocus | Qt::NoDropShadowWindowHint);
  setAttribute(Qt::WA_TranslucentBackground);
  setAttribute(Qt::WA_NoSystemBackground);
  setAttribute(Qt::WA_ShowWithoutActivating);
  setFixedSize(OVERLAY_WIDTH, OVERLAY_HEIGHT);
  setMouseTracking(true);
}

void CritterOverlay::clearCritter() {
  m_critter = Critter{};
  unsetCursor();
  hide();
}

void CritterOverlay::syncState(const QPoint &treePos, int treeWidth,
                               const Critter &critter,
                               bool fullScreenBounds) {
  m_treePos = treePos;
  m_treeWidth = treeWidth;
  m_critter = critter;
  m_fullScreenBounds = fullScreenBounds;

  bool shouldBeVisible =
      m_critter.isActive() || !m_critter.hearts.isEmpty();
  if (!shouldBeVisible) {
    if (isVisible()) {
      unsetCursor();
      hide();
    }
    return;
  }

  QPoint globalAnchor = m_treePos + m_critter.pos.toPoint();
  move(globalAnchor.x() - ANCHOR_X, globalAnchor.y() - ANCHOR_Y);

  if (!isVisible()) {
    show();
  }
  update();
}

QRectF CritterOverlay::localHitRect() const {
  if (!m_critter.isCatchable()) {
    return QRectF();
  }
  QRectF worldRect = m_critter.hitRect();
  QPointF offset = QPointF(ANCHOR_X, ANCHOR_Y) - m_critter.pos;
  return worldRect.translated(offset);
}

void CritterOverlay::paintEvent(QPaintEvent *) {
  QPainter painter(this);
  painter.setCompositionMode(QPainter::CompositionMode_Source);
  painter.fillRect(rect(), Qt::transparent);
  painter.setCompositionMode(QPainter::CompositionMode_SourceOver);

  if (!m_critter.isActive() && m_critter.hearts.isEmpty()) {
    return;
  }

  painter.setRenderHint(QPainter::Antialiasing, true);

  // In column-only snow mode, softly fade near the tree column edges so the
  // critter enters/exits smoothly instead of hard-clipping
  qreal edgeOpacity = 1.0;
  if (!m_fullScreenBounds && m_critter.isActive()) {
    float x = static_cast<float>(m_critter.pos.x());
    if (x < 0.0f) {
      edgeOpacity = std::clamp(1.0 + x / 48.0, 0.0, 1.0);
    } else if (x > m_treeWidth) {
      edgeOpacity = std::clamp(1.0 - (x - m_treeWidth) / 48.0, 0.0, 1.0);
    }
  }

  QPointF offset = QPointF(ANCHOR_X, ANCHOR_Y) - m_critter.pos;
  painter.save();
  painter.translate(offset);
  painter.setOpacity(edgeOpacity);

  if (m_critter.isActive()) {
    CritterRenderer::draw(painter, m_critter);
    if (m_critter.hasCarriedGift) {
      CritterRenderer::drawGift(painter, m_critter.carriedGift);
    }
  }
  painter.setOpacity(1.0);
  CritterRenderer::drawHearts(painter, m_critter.hearts);
  painter.restore();
}

void CritterOverlay::mousePressEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton && m_critter.isCatchable() &&
      localHitRect().contains(event->position())) {
    emit critterClicked();
    event->accept();
    return;
  }
  QWidget::mousePressEvent(event);
}

void CritterOverlay::mouseMoveEvent(QMouseEvent *event) {
  if (m_critter.isCatchable() && localHitRect().contains(event->position())) {
    if (cursor().shape() != Qt::PointingHandCursor) {
      setCursor(Qt::PointingHandCursor);
    }
  } else if (cursor().shape() == Qt::PointingHandCursor) {
    unsetCursor();
  }
  QWidget::mouseMoveEvent(event);
}
