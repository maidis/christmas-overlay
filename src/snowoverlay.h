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
  void setBaseIntensity(int count);
  int baseIntensity() const { return m_baseIntensity; }

  void setFullScreen(bool enabled);
  bool isFullScreen() const { return m_fullScreen; }

  void setWindy(bool enabled);
  bool isWindy() const { return m_windy; }

  void setActive(bool active);
  bool isActive() const { return m_active; }

  void syncToTree(const QPoint &treePos, int treeWidth);

  static constexpr int DEFAULT_SNOWFLAKES = 200;

protected:
  void paintEvent(QPaintEvent *event) override;

private slots:
  void updateSnow();

private:
  void rebuildSnowCount();
  void addSnowflakes(int count);
  int effectiveTargetCount() const;

  bool m_isForeground;
  bool m_fullScreen = false;
  bool m_windy = false;
  bool m_active = true;
  int m_baseIntensity = DEFAULT_SNOWFLAKES;
  int m_columnWidth = 400;
  int m_screenWidth = 400;
  int m_screenHeight = 1080;
  QPoint m_lastTreePos;
  QVector<Snowflake> m_snowflakes;
  QTimer *m_timer;

  static constexpr int MAX_BASE_INTENSITY = 1000;
  static constexpr int MAX_RENDERED_SNOWFLAKES = 2200;
};

#endif // SNOWOVERLAY_H
