#include "snowoverlay.h"
#include <QApplication>
#include <QGuiApplication>
#include <QPainter>
#include <QRandomGenerator>
#include <QScreen>
#include <QtMath>
#include <algorithm>
#include <cmath>

namespace {
constexpr float kTwoPi = static_cast<float>(2.0 * M_PI);
}

SnowOverlay::SnowOverlay(bool isForeground, QWidget *parent)
    : QWidget(parent), m_isForeground(isForeground) {
  // Disable window shadows to prevent "ghost" snow artifacts
  setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool |
                 Qt::WindowTransparentForInput | Qt::WindowDoesNotAcceptFocus |
                 Qt::NoDropShadowWindowHint);

  setAttribute(Qt::WA_TranslucentBackground);
  setAttribute(Qt::WA_ShowWithoutActivating);

  QScreen *screen = QApplication::primaryScreen();
  m_screenWidth = m_columnWidth;
  m_screenHeight = screen ? screen->geometry().height() : 1080;
  setFixedSize(m_screenWidth, m_screenHeight);

  rebuildSnowCount();

  m_timer = new QTimer(this);
  connect(m_timer, &QTimer::timeout, this, &SnowOverlay::updateSnow);
  m_timer->start(33);
}

int SnowOverlay::effectiveTargetCount() const {
  if (m_baseIntensity <= 0) {
    return 0;
  }
  double widthRatio =
      static_cast<double>(m_screenWidth) / static_cast<double>(m_columnWidth);
  int scaled = qRound(m_baseIntensity * std::max(1.0, widthRatio));
  return std::clamp(scaled, 0, MAX_RENDERED_SNOWFLAKES);
}

void SnowOverlay::setFullScreen(bool enabled) {
  if (m_fullScreen == enabled) {
    return;
  }
  m_fullScreen = enabled;
  syncToTree(m_lastTreePos, m_columnWidth);
}

void SnowOverlay::setWindy(bool enabled) { m_windy = enabled; }

void SnowOverlay::setActive(bool active) {
  m_active = active;
  if (m_active) {
    if (!m_timer->isActive()) {
      m_timer->start(33);
    }
    show();
    update();
  } else {
    m_timer->stop();
    hide();
  }
}

void SnowOverlay::syncToTree(const QPoint &treePos, int treeWidth) {
  m_lastTreePos = treePos;
  m_columnWidth = std::max(100, treeWidth);

  QPoint probePoint(treePos.x() + m_columnWidth / 2, treePos.y() + 10);
  QScreen *screen = QGuiApplication::screenAt(probePoint);
  if (!screen) {
    screen = QApplication::primaryScreen();
  }

  int targetW = m_columnWidth;
  int targetH = 1080;
  int targetX = treePos.x();
  int targetY = 0;

  if (screen) {
    QRect geom = screen->geometry();
    targetH = geom.height();
    targetY = geom.top();
    if (m_fullScreen) {
      targetW = geom.width();
      targetX = geom.left();
    }
  }

  bool sizeChanged = (targetW != m_screenWidth || targetH != m_screenHeight);
  if (sizeChanged) {
    int oldW = std::max(1, m_screenWidth);
    m_screenWidth = targetW;
    m_screenHeight = targetH;
    setFixedSize(m_screenWidth, m_screenHeight);

    auto *gen = QRandomGenerator::global();
    double scaleX = static_cast<double>(m_screenWidth) / oldW;
    for (auto &s : m_snowflakes) {
      s.pos.setX(s.pos.x() * scaleX);
      if (s.pos.y() > m_screenHeight) {
        s.pos.setY(gen->bounded(m_screenHeight));
      }
      if (s.pos.x() < 0 || s.pos.x() > m_screenWidth) {
        s.pos.setX(gen->bounded(m_screenWidth));
      }
    }
    rebuildSnowCount();
  }

  move(targetX, targetY);
  if (sizeChanged && m_active) {
    update();
  }
}

void SnowOverlay::rebuildSnowCount() {
  int target = effectiveTargetCount();
  int current = static_cast<int>(m_snowflakes.size());
  if (target > current) {
    addSnowflakes(target - current);
  } else if (target < current) {
    m_snowflakes.resize(target);
  }
}

void SnowOverlay::addSnowflakes(int count) {
  int available =
      MAX_RENDERED_SNOWFLAKES - static_cast<int>(m_snowflakes.size());
  int toAdd = std::clamp(count, 0, std::max(0, available));
  if (toAdd <= 0) {
    return;
  }

  auto *gen = QRandomGenerator::global();
  m_snowflakes.reserve(m_snowflakes.size() + toAdd);
  for (int i = 0; i < toAdd; ++i) {
    Snowflake s;
    s.pos = QPointF(gen->bounded(std::max(1, m_screenWidth)),
                    gen->bounded(std::max(1, m_screenHeight)));

    if (m_isForeground) {
      s.speed = 1.2f + static_cast<float>(gen->generateDouble()) * 2.5f;
      s.size = 3.0f + static_cast<float>(gen->generateDouble()) * 3.0f;
    } else {
      s.speed = 0.3f + static_cast<float>(gen->generateDouble()) * 0.5f;
      s.size = 1.0f + static_cast<float>(gen->generateDouble()) * 1.5f;
    }

    s.drift = static_cast<float>(gen->generateDouble()) * 1.5f;
    s.driftPhase = static_cast<float>(gen->generateDouble()) * kTwoPi;
    m_snowflakes.append(s);
  }
}

void SnowOverlay::changeSnowIntensity(int delta) {
  setBaseIntensity(m_baseIntensity + delta);
}

void SnowOverlay::setBaseIntensity(int count) {
  m_baseIntensity = std::clamp(count, 0, MAX_BASE_INTENSITY);
  rebuildSnowCount();
  if (m_active) {
    update();
  }
}

void SnowOverlay::updateSnow() {
  if (!m_active || m_snowflakes.isEmpty()) {
    return;
  }

  auto *gen = QRandomGenerator::global();
  float windX = m_windy ? (m_isForeground ? 2.1f : 0.95f) : 0.0f;

  for (auto &s : m_snowflakes) {
    s.pos.ry() += s.speed;
    s.driftPhase += 0.05f;
    s.pos.rx() += std::sin(s.driftPhase) * s.drift + windX;

    if (s.pos.y() > m_screenHeight) {
      s.pos.setY(-20);
      s.pos.setX(gen->bounded(std::max(1, m_screenWidth)));
    }
    if (m_windy && s.pos.x() > m_screenWidth + 10) {
      s.pos.setX(-10);
    } else if (s.pos.x() < -12) {
      s.pos.setX(m_screenWidth + 8);
    }
  }
  update();
}

void SnowOverlay::paintEvent(QPaintEvent *) {
  QPainter painter(this);
  // Definitive clear to prevent ghosting
  painter.setCompositionMode(QPainter::CompositionMode_Source);
  painter.fillRect(rect(), Qt::transparent);
  painter.setCompositionMode(QPainter::CompositionMode_SourceOver);

  if (!m_active || m_snowflakes.isEmpty()) {
    return;
  }

  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(Qt::NoPen);
  painter.setBrush(Qt::white);
  painter.setOpacity(m_isForeground ? 0.9 : 0.4);

  for (const auto &s : m_snowflakes) {
    painter.drawEllipse(s.pos, s.size, s.size);
  }
}
