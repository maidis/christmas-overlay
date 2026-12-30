#ifndef CRITTEROVERLAY_H
#define CRITTEROVERLAY_H

#include "critter.h"
#include <QMouseEvent>
#include <QPoint>
#include <QWidget>

class CritterOverlay : public QWidget {
  Q_OBJECT

public:
  explicit CritterOverlay(QWidget *parent = nullptr);

  void syncState(const QPoint &treePos, int treeWidth, const Critter &critter,
                 bool fullScreenBounds);
  void clearCritter();

signals:
  void critterClicked();

protected:
  void paintEvent(QPaintEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;

private:
  QRectF localHitRect() const;

  Critter m_critter;
  QPoint m_treePos;
  int m_treeWidth = 400;
  bool m_fullScreenBounds = false;

  static constexpr int OVERLAY_WIDTH = 200;
  static constexpr int OVERLAY_HEIGHT = 180;
  static constexpr int ANCHOR_X = 100;
  static constexpr int ANCHOR_Y = 152;
};

#endif // CRITTEROVERLAY_H
