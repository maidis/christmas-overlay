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
  m_screenWidth = 400; // Fixed column width matching tree width
  m_screenHeight = screen ? screen->geometry().height() : 1080;
  setFixedSize(m_screenWidth, m_screenHeight);

  addSnowflakes(DEFAULT_SNOWFLAKES);

  m_timer = new QTimer(this);
  connect(m_timer, &QTimer::timeout, this, &SnowOverlay::updateSnow);
  m_timer->start(33);
}

void SnowOverlay::syncToTree(const QPoint &treePos, int treeWidth) {
  QPoint probePoint(treePos.x() + treeWidth / 2, treePos.y() + 10);
  QScreen *screen = QGuiApplication::screenAt(probePoint);
  if (!screen) {
    screen = QApplication::primaryScreen();
  }

  if (screen) {
    QRect geom = screen->geometry();
    if (geom.height() != m_screenHeight || treeWidth != m_screenWidth) {
      m_screenWidth = treeWidth;
      m_screenHeight = geom.height();
      setFixedSize(m_screenWidth, m_screenHeight);

      auto *gen = QRandomGenerator::global();
      for (auto &s : m_snowflakes) {
        if (s.pos.y() > m_screenHeight) {
          s.pos.setY(gen->bounded(m_screenHeight));
        }
        if (s.pos.x() < 0 || s.pos.x() > m_screenWidth) {
          s.pos.setX(gen->bounded(m_screenWidth));
        }
      }
    }
    move(treePos.x(), geom.top());
  } else {
    move(treePos.x(), 0);
  }
}

void SnowOverlay::addSnowflakes(int count) {
  int available = MAX_SNOWFLAKES - static_cast<int>(m_snowflakes.size());
  int toAdd = std::clamp(count, 0, std::max(0, available));
  if (toAdd <= 0) {
    return;
  }

  auto *gen = QRandomGenerator::global();
  m_snowflakes.reserve(m_snowflakes.size() + toAdd);
  for (int i = 0; i < toAdd; ++i) {
    Snowflake s;
    s.pos = QPointF(gen->bounded(m_screenWidth), gen->bounded(m_screenHeight));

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
  setSnowflakeCount(static_cast<int>(m_snowflakes.size()) + delta);
}

void SnowOverlay::setSnowflakeCount(int count) {
  int target = std::clamp(count, 0, MAX_SNOWFLAKES);
  int current = static_cast<int>(m_snowflakes.size());
  if (target > current) {
    addSnowflakes(target - current);
    update();
  } else if (target < current) {
    m_snowflakes.resize(target);
    update();
  }
}

void SnowOverlay::updateSnow() {
  if (m_snowflakes.isEmpty()) {
    return;
  }

  auto *gen = QRandomGenerator::global();
  for (auto &s : m_snowflakes) {
    s.pos.ry() += s.speed;
    s.driftPhase += 0.05f;
    s.pos.rx() += std::sin(s.driftPhase) * s.drift;

    if (s.pos.y() > m_screenHeight) {
      s.pos.setY(-20);
      s.pos.setX(gen->bounded(m_screenWidth));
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

  if (m_snowflakes.isEmpty()) {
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
