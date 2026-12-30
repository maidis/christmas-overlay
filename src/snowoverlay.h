#ifndef SNOWOVERLAY_H
#define SNOWOVERLAY_H

#include <QPoint>
#include <QPointF>
#include <QTimer>
#include <QVector>
#include <QWidget>

struct Snowflake {
  QPointF pos;
  float speed;
  float drift;
  float driftPhase;
  float size;
};

class SnowOverlay : public QWidget {
  Q_OBJECT
public:
  explicit SnowOverlay(bool isForeground, QWidget *parent = nullptr);
  void changeSnowIntensity(int delta);
  void setSnowflakeCount(int count);
  int snowflakeCount() const { return static_cast<int>(m_snowflakes.size()); }
  void syncToTree(const QPoint &treePos, int treeWidth);

  static constexpr int DEFAULT_SNOWFLAKES = 200;

protected:
  void paintEvent(QPaintEvent *event) override;

private slots:
  void updateSnow();

private:
  void addSnowflakes(int count);

  bool m_isForeground;
  int m_screenWidth;
  int m_screenHeight;
  QVector<Snowflake> m_snowflakes;
  QTimer *m_timer;

  static constexpr int MAX_SNOWFLAKES = 1000;
};

#endif // SNOWOVERLAY_H
