#ifndef TREEWIDGET_H
#define TREEWIDGET_H

#include "tree_data.h"
#include "treerenderer.h"
#include <QCloseEvent>
#include <QColor>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainterPath>
#include <QPixmap>
#include <QPointF>
#include <QRectF>
#include <QTimer>
#include <QVector>
#include <QWidget>

enum class OrnamentType { Red, Gold, Blue, Silver, Purple, Star, Message };

struct Ornament {
  QPointF pos;
  OrnamentType type;
  float scale = 1.0f;
  float pulsePhase = 0.0f;
  QString text;               // For Message type
  QVector<QColor> charColors; // Random colors for each cardboard piece
};

class SnowOverlay;

class TreeWidget : public QWidget {
  Q_OBJECT

public:
  explicit TreeWidget(QWidget *parent = nullptr);
  void setSnowLayers(SnowOverlay *back, SnowOverlay *front) {
    m_backSnow = back;
    m_frontSnow = front;
  }
  void syncSnowLayers();

public slots:
  void raiseFrontSnow();

protected:
  void paintEvent(QPaintEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;
  void keyPressEvent(QKeyEvent *event) override;
  void closeEvent(QCloseEvent *event) override;
  void contextMenuEvent(QContextMenuEvent *event) override;

private slots:
  void updateAnimations();
  void setTreeType(TreeType type);
  void setOrnamentType(OrnamentType type);

private:
  void rebuildTree();
  void refreshTreePixmap();
  void setGiftPlacementMode(bool enabled);
  int hitTestOrnament(const QPointF &pos) const;
  int hitTestGift(const QPointF &pos) const;
  QRectF messageBoundingRect(const Ornament &orn) const;
  static float giftSizePx(GiftSize size);

  void drawTree(QPainter &painter);
  void drawOrnaments(QPainter &painter);
  void drawOrnament(QPainter &painter, const Ornament &orn);
  void drawStar(QPainter &painter, const QPointF &pos, float scale);
  void drawMessage(QPainter &painter, const Ornament &orn);
  void drawGift(QPainter &painter, const Gift &gift);
  QColor getOrnamentColor(OrnamentType type) const;
  QColor getGiftColor(GiftColor color) const;

  // State
  TreeType m_treeType = TreeType::Classic;
  OrnamentType m_currentOrnamentType = OrnamentType::Red;
  GiftColor m_nextGiftColor = GiftColor::Red;
  GiftSize m_nextGiftSize = GiftSize::Medium;
  bool m_giftPlacementMode = false;

  TreeModel m_treeModel;
  QPixmap m_treePixmap;
  qreal m_cachedDpr = 0.0;
  QPainterPath m_treePath;
  QVector<Ornament> m_ornaments;
  QVector<Gift> m_gifts;
  QTimer *m_timer;
  SnowOverlay *m_backSnow = nullptr;
  SnowOverlay *m_frontSnow = nullptr;

  // Drag and Drop
  int m_draggedOrnamentIndex = -1;
  int m_draggedGiftIndex = -1;
  QPointF m_dragOffset;

  // Window Drag & Add Ornament Logic
  bool m_isWindowDragging = false;
  bool m_potentialAddOrnament = false;
  QPointF m_lastPressPos;
  QPoint m_windowDragStartPos;

  // Constants
  static constexpr int TREE_WIDTH = 400;
  static constexpr int TREE_HEIGHT = 500;
  static constexpr float FLOOR_Y = 450.0f;
};

#endif // TREEWIDGET_H
