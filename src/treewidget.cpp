#include "treewidget.h"
#include "critteroverlay.h"
#include "snowoverlay.h"
#include "tree_data.h"
#include <QActionGroup>
#include <QApplication>
#include <QColor>
#include <QContextMenuEvent>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QGuiApplication>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineF>
#include <QMenu>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRadialGradient>
#include <QRandomGenerator>
#include <QSaveFile>
#include <QScreen>
#include <QStandardPaths>
#include <QtMath>
#include <algorithm>
#include <cmath>

namespace {
constexpr float kPi = static_cast<float>(M_PI);
constexpr float kTwoPi = static_cast<float>(2.0 * M_PI);

QString treeTypeToString(TreeType type) {
  switch (type) {
  case TreeType::Classic:
    return "Classic";
  case TreeType::Snowy:
    return "Snowy";
  case TreeType::BlueSpruce:
    return "BlueSpruce";
  case TreeType::Dark:
    return "Dark";
  case TreeType::GoldenCypress:
    return "GoldenCypress";
  case TreeType::Frosted:
    return "Frosted";
  case TreeType::Cedar:
    return "Cedar";
  case TreeType::Procedural:
    return "Procedural";
  }
  return "Classic";
}

TreeType treeTypeFromString(const QString &str) {
  if (str == "Snowy")
    return TreeType::Snowy;
  if (str == "BlueSpruce")
    return TreeType::BlueSpruce;
  if (str == "Dark")
    return TreeType::Dark;
  if (str == "GoldenCypress")
    return TreeType::GoldenCypress;
  if (str == "Frosted")
    return TreeType::Frosted;
  if (str == "Cedar")
    return TreeType::Cedar;
  if (str == "Procedural")
    return TreeType::Procedural;
  return TreeType::Classic;
}

QString ornamentTypeToString(OrnamentType type) {
  switch (type) {
  case OrnamentType::Red:
    return "Red";
  case OrnamentType::Gold:
    return "Gold";
  case OrnamentType::Blue:
    return "Blue";
  case OrnamentType::Silver:
    return "Silver";
  case OrnamentType::Purple:
    return "Purple";
  case OrnamentType::Star:
    return "Star";
  case OrnamentType::Message:
    return "Message";
  }
  return "Red";
}

OrnamentType ornamentTypeFromString(const QString &str) {
  if (str == "Gold")
    return OrnamentType::Gold;
  if (str == "Blue")
    return OrnamentType::Blue;
  if (str == "Silver")
    return OrnamentType::Silver;
  if (str == "Purple")
    return OrnamentType::Purple;
  if (str == "Star")
    return OrnamentType::Star;
  if (str == "Message")
    return OrnamentType::Message;
  return OrnamentType::Red;
}

QString giftColorToString(GiftColor color) {
  switch (color) {
  case GiftColor::Red:
    return "Red";
  case GiftColor::Blue:
    return "Blue";
  case GiftColor::Gold:
    return "Gold";
  }
  return "Red";
}

GiftColor giftColorFromString(const QString &str) {
  if (str == "Blue")
    return GiftColor::Blue;
  if (str == "Gold")
    return GiftColor::Gold;
  return GiftColor::Red;
}

QString giftSizeToString(GiftSize size) {
  switch (size) {
  case GiftSize::Small:
    return "Small";
  case GiftSize::Medium:
    return "Medium";
  case GiftSize::Large:
    return "Large";
  }
  return "Medium";
}

GiftSize giftSizeFromString(const QString &str) {
  if (str == "Small")
    return GiftSize::Small;
  if (str == "Large")
    return GiftSize::Large;
  return GiftSize::Medium;
}
} // namespace

TreeWidget::TreeWidget(QWidget *parent) : QWidget(parent) {
  setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool |
                 Qt::NoDropShadowWindowHint);
  setAttribute(Qt::WA_TranslucentBackground);
  setAttribute(Qt::WA_NoSystemBackground);
  setFixedSize(TREE_WIDTH, TREE_HEIGHT);

  rebuildTree();
  scheduleNextCritter(true);

  m_timer = new QTimer(this);
  connect(m_timer, &QTimer::timeout, this, &TreeWidget::updateAnimations);
  m_timer->start(30);

  setMouseTracking(true);
}

QString TreeWidget::stateFilePath() {
  QString configDir =
      QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
  return QDir(configDir).filePath("state.json");
}

void TreeWidget::saveState() const {
  QJsonObject root;
  root["version"] = 1;
  root["treeType"] = treeTypeToString(m_treeType);
  if (m_treeType == TreeType::Procedural) {
    root["proceduralSeed"] = static_cast<qint64>(m_treeModel.seed);
  }
  root["currentOrnamentType"] = ornamentTypeToString(m_currentOrnamentType);
  root["crittersEnabled"] = m_crittersEnabled;
  root["snowEnabled"] = m_snowEnabled;
  root["frontSnowEnabled"] = m_frontSnowEnabled;
  root["fullScreenSnow"] = m_fullScreenSnow;
  root["windySnow"] = m_windySnow;

  QJsonObject posObj;
  posObj["x"] = pos().x();
  posObj["y"] = pos().y();
  root["windowPos"] = posObj;

  if (m_backSnow) {
    root["backSnowCount"] = m_backSnow->baseIntensity();
  }
  if (m_frontSnow) {
    root["frontSnowCount"] = m_frontSnow->baseIntensity();
  }

  QJsonArray ornamentsArr;
  for (const auto &orn : m_ornaments) {
    QJsonObject o;
    o["x"] = orn.pos.x();
    o["y"] = orn.pos.y();
    o["type"] = ornamentTypeToString(orn.type);
    if (orn.type == OrnamentType::Message) {
      o["text"] = orn.text;
      QJsonArray colorsArr;
      for (const auto &c : orn.charColors) {
        colorsArr.append(c.name(QColor::HexRgb));
      }
      o["charColors"] = colorsArr;
    }
    ornamentsArr.append(o);
  }
  root["ornaments"] = ornamentsArr;

  QJsonArray giftsArr;
  auto appendGiftJson = [&](const Gift &gift) {
    QJsonObject g;
    g["x"] = gift.pos.x();
    g["y"] = gift.pos.y();
    g["rotation"] = gift.rotation;
    g["color"] = giftColorToString(gift.color);
    g["size"] = giftSizeToString(gift.size);
    giftsArr.append(g);
  };
  for (const auto &gift : m_gifts) {
    appendGiftJson(gift);
  }
  // Keep an in-transit gift safe on disk until the critter actually escapes
  if (m_critter.hasCarriedGift) {
    Gift safeGift = m_critter.carriedGift;
    float half = giftSizePx(safeGift.size) * 0.5f;
    safeGift.pos.setX(std::clamp(static_cast<float>(safeGift.pos.x()),
                                 half + 20.0f,
                                 static_cast<float>(TREE_WIDTH) - half - 20.0f));
    safeGift.pos.setY(FLOOR_Y - half);
    safeGift.rotation = 0.0f;
    appendGiftJson(safeGift);
  }
  root["gifts"] = giftsArr;

  QString path = stateFilePath();
  QDir().mkpath(QFileInfo(path).absolutePath());

  QSaveFile file(path);
  if (file.open(QIODevice::WriteOnly)) {
    file.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    file.commit();
  }
}

bool TreeWidget::loadState() {
  QFile file(stateFilePath());
  if (!file.open(QIODevice::ReadOnly)) {
    return false;
  }

  QJsonParseError err;
  QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &err);
  if (err.error != QJsonParseError::NoError || !doc.isObject()) {
    return false;
  }

  QJsonObject root = doc.object();

  m_treeType = treeTypeFromString(root["treeType"].toString("Classic"));
  std::optional<uint32_t> savedSeed;
  if (m_treeType == TreeType::Procedural && root.contains("proceduralSeed")) {
    savedSeed = static_cast<uint32_t>(root["proceduralSeed"].toInteger());
  }
  rebuildTree(savedSeed);

  m_currentOrnamentType =
      ornamentTypeFromString(root["currentOrnamentType"].toString("Red"));
  m_crittersEnabled = root["crittersEnabled"].toBool(true);
  m_snowEnabled = root["snowEnabled"].toBool(true);
  m_frontSnowEnabled = root["frontSnowEnabled"].toBool(true);
  m_fullScreenSnow = root["fullScreenSnow"].toBool(false);
  m_windySnow = root["windySnow"].toBool(false);

  if (m_backSnow && root.contains("backSnowCount")) {
    m_backSnow->setBaseIntensity(
        root["backSnowCount"].toInt(SnowOverlay::DEFAULT_SNOWFLAKES));
  }
  if (m_frontSnow && root.contains("frontSnowCount")) {
    m_frontSnow->setBaseIntensity(
        root["frontSnowCount"].toInt(SnowOverlay::DEFAULT_SNOWFLAKES));
  }

  m_ornaments.clear();
  QJsonArray ornamentsArr = root["ornaments"].toArray();
  for (const auto &val : ornamentsArr) {
    if (!val.isObject())
      continue;
    QJsonObject o = val.toObject();
    Ornament orn;
    orn.pos = QPointF(o["x"].toDouble(), o["y"].toDouble());
    orn.type = ornamentTypeFromString(o["type"].toString());
    orn.pulsePhase =
        static_cast<float>(QRandomGenerator::global()->generateDouble()) *
        kTwoPi;
    if (orn.type == OrnamentType::Message) {
      orn.text = o["text"].toString();
      if (orn.text.isEmpty())
        continue;
      QJsonArray colorsArr = o["charColors"].toArray();
      for (const auto &cVal : colorsArr) {
        QColor c(cVal.toString());
        orn.charColors.append(c.isValid() ? c : QColor(220, 20, 60));
      }
    }
    m_ornaments.append(orn);
  }

  m_gifts.clear();
  QJsonArray giftsArr = root["gifts"].toArray();
  for (const auto &val : giftsArr) {
    if (!val.isObject())
      continue;
    QJsonObject g = val.toObject();
    Gift gift;
    gift.id = m_nextGiftId++;
    gift.color = giftColorFromString(g["color"].toString());
    gift.size = giftSizeFromString(g["size"].toString());
    float half = giftSizePx(gift.size) * 0.5f;
    float x = std::clamp(static_cast<float>(g["x"].toDouble()), half + 16.0f,
                         static_cast<float>(TREE_WIDTH) - half - 16.0f);
    float y = std::min(static_cast<float>(g["y"].toDouble()), FLOOR_Y - half);
    gift.pos = QPointF(x, y);
    gift.rotation = static_cast<float>(g["rotation"].toDouble());
    gift.resting = false; // Let physics settle cleanly on load
    m_gifts.append(gift);
  }

  update();

  bool restoredPos = false;
  if (root.contains("windowPos") && root["windowPos"].isObject()) {
    QJsonObject posObj = root["windowPos"].toObject();
    QPoint savedPos(posObj["x"].toInt(), posObj["y"].toInt());
    QRect candidateRect(savedPos, size());
    for (QScreen *screen : QGuiApplication::screens()) {
      if (screen && screen->availableGeometry().intersects(candidateRect)) {
        move(savedPos);
        restoredPos = true;
        break;
      }
    }
  }
  return restoredPos;
}

void TreeWidget::resetTree() {
  m_ornaments.clear();
  m_gifts.clear();
  m_critter = Critter{};
  m_crittersEnabled = true;
  m_snowEnabled = true;
  m_frontSnowEnabled = true;
  m_fullScreenSnow = false;
  m_windySnow = false;
  scheduleNextCritter(true);
  setGiftPlacementMode(false);
  m_treeType = TreeType::Classic;
  m_currentOrnamentType = OrnamentType::Red;

  if (m_backSnow) {
    m_backSnow->setBaseIntensity(SnowOverlay::DEFAULT_SNOWFLAKES);
  }
  if (m_frontSnow) {
    m_frontSnow->setBaseIntensity(SnowOverlay::DEFAULT_SNOWFLAKES);
  }
  applySnowSettings();

  if (m_critterOverlay) {
    m_critterOverlay->clearCritter();
  }
  rebuildTree();
  saveState();
  update();
  raiseFrontSnow();
}

void TreeWidget::setCritterOverlay(CritterOverlay *overlay) {
  m_critterOverlay = overlay;
  if (m_critterOverlay) {
    connect(m_critterOverlay, &CritterOverlay::critterClicked, this, [this]() {
      petCritter();
      raiseFrontSnow();
    });
  }
}

void TreeWidget::confirmAndResetTree() {
  QMessageBox msgBox(this);
  msgBox.setWindowTitle("Ağacı Sıfırla");
  msgBox.setIcon(QMessageBox::Question);
  msgBox.setText("Ağacı sıfırlamak istediğinizden emin misiniz?");
  msgBox.setInformativeText(
      "Tüm süsler, mesajlar, hediye paketleri, ağaç tipi ve kar ayarları "
      "varsayılana döndürülecektir.");
  msgBox.setWindowFlag(Qt::WindowStaysOnTopHint, true);

  QPushButton *resetBtn =
      msgBox.addButton("Evet, Sıfırla", QMessageBox::DestructiveRole);
  QPushButton *cancelBtn = msgBox.addButton("İptal", QMessageBox::RejectRole);
  msgBox.setDefaultButton(cancelBtn);

  msgBox.exec();
  if (msgBox.clickedButton() == resetBtn) {
    resetTree();
  } else {
    raiseFrontSnow();
  }
}

void TreeWidget::syncSnowLayers() {
  if (m_backSnow) {
    m_backSnow->syncToTree(pos(), width());
  }
  if (m_frontSnow) {
    m_frontSnow->syncToTree(pos(), width());
  }
}

void TreeWidget::applySnowSettings() {
  if (m_backSnow) {
    m_backSnow->setFullScreen(m_fullScreenSnow);
    m_backSnow->setWindy(m_windySnow);
    m_backSnow->setActive(m_snowEnabled);
  }
  if (m_frontSnow) {
    m_frontSnow->setFullScreen(m_fullScreenSnow);
    m_frontSnow->setWindy(m_windySnow);
    m_frontSnow->setActive(m_snowEnabled && m_frontSnowEnabled);
  }
  syncSnowLayers();
  syncCritterOverlay();
  raiseFrontSnow();
}

void TreeWidget::raiseFrontSnow() {
  if (m_critterOverlay && m_critterOverlay->isVisible()) {
    m_critterOverlay->raise();
  }
  if (m_frontSnow && m_snowEnabled && m_frontSnowEnabled) {
    m_frontSnow->raise();
  }
}

void TreeWidget::setGiftPlacementMode(bool enabled) {
  m_giftPlacementMode = enabled;
  if (enabled) {
    setCursor(Qt::CrossCursor);
  } else {
    unsetCursor();
  }
}

float TreeWidget::giftSizePx(GiftSize size) {
  return CritterRenderer::giftSizePx(size);
}

QRectF TreeWidget::messageBoundingRect(const Ornament &orn) const {
  int n = std::max(1, static_cast<int>(orn.text.length()));
  float charW = 22.0f * orn.scale;
  float totalW = n * charW;
  float sagHeight = 25.0f * orn.scale;
  float padX = 12.0f;
  float topY = orn.pos.y() - 10.0f;
  float height = sagHeight + 36.0f;
  return QRectF(orn.pos.x() - totalW / 2.0f - padX, topY, totalW + 2.0f * padX,
                height);
}

int TreeWidget::hitTestOrnament(const QPointF &pos) const {
  for (int i = m_ornaments.size() - 1; i >= 0; --i) {
    const auto &orn = m_ornaments[i];
    if (orn.type == OrnamentType::Message) {
      if (messageBoundingRect(orn).contains(pos)) {
        return i;
      }
    } else {
      float radius =
          (orn.type == OrnamentType::Star ? 24.0f : 20.0f) * orn.scale;
      if (QLineF(pos, orn.pos).length() < radius) {
        return i;
      }
    }
  }
  return -1;
}

int TreeWidget::hitTestGift(const QPointF &pos) const {
  for (int i = m_gifts.size() - 1; i >= 0; --i) {
    float halfDiag = giftSizePx(m_gifts[i].size) * 0.65f;
    if (QLineF(pos, m_gifts[i].pos).length() < halfDiag) {
      return i;
    }
  }
  return -1;
}

int TreeWidget::findGiftIndexById(uint64_t id) const {
  for (int i = 0; i < m_gifts.size(); ++i) {
    if (m_gifts[i].id == id) {
      return i;
    }
  }
  return -1;
}

bool TreeWidget::hasLandedGift() const {
  for (int i = 0; i < m_gifts.size(); ++i) {
    if (i == m_draggedGiftIndex) {
      continue;
    }
    if (m_gifts[i].resting) {
      return true;
    }
  }
  return false;
}

void TreeWidget::wakeAllGifts() {
  for (auto &gift : m_gifts) {
    gift.resting = false;
  }
}

bool TreeWidget::updateGiftPhysics(float dtSec) {
  if (m_gifts.isEmpty()) {
    return false;
  }

  // Process gifts from bottom-most to top-most so lower supports settle first
  QVector<int> order;
  order.reserve(m_gifts.size());
  for (int i = 0; i < m_gifts.size(); ++i) {
    if (i != m_draggedGiftIndex) {
      order.append(i);
    }
  }
  std::sort(order.begin(), order.end(), [this](int a, int b) {
    return m_gifts[a].pos.y() > m_gifts[b].pos.y();
  });

  bool anyMoved = false;
  constexpr float kGravity = 980.0f;
  constexpr float kMarginX = 16.0f;

  for (int idx : order) {
    Gift &gift = m_gifts[idx];
    float half = giftSizePx(gift.size) * 0.5f;

    // Verify a resting gift still has valid support underneath
    if (gift.resting) {
      float bottom = static_cast<float>(gift.pos.y()) + half;
      bool supported = (bottom >= FLOOR_Y - 1.0f);
      if (!supported) {
        for (int j = 0; j < m_gifts.size(); ++j) {
          if (j == idx || j == m_draggedGiftIndex) {
            continue;
          }
          float otherHalf = giftSizePx(m_gifts[j].size) * 0.5f;
          float otherTop = static_cast<float>(m_gifts[j].pos.y()) - otherHalf;
          float dx = std::abs(static_cast<float>(gift.pos.x() - m_gifts[j].pos.x()));
          if (std::abs(bottom - otherTop) <= 1.5f && dx <= otherHalf * 0.96f) {
            supported = m_gifts[j].resting;
            break;
          }
        }
      }
      if (!supported) {
        gift.resting = false;
      } else {
        continue;
      }
    }

    anyMoved = true;
    float prevBottom = static_cast<float>(gift.pos.y()) + half;

    gift.vy += kGravity * dtSec;
    gift.pos.rx() += gift.vx * dtSec;
    gift.pos.ry() += gift.vy * dtSec;
    gift.rotation += gift.angularVel * dtSec;

    // Keep within horizontal widget bounds
    float minX = half + kMarginX;
    float maxX = static_cast<float>(TREE_WIDTH) - half - kMarginX;
    if (gift.pos.x() < minX) {
      gift.pos.setX(minX);
      gift.vx = std::abs(gift.vx) * 0.35f;
    } else if (gift.pos.x() > maxX) {
      gift.pos.setX(maxX);
      gift.vx = -std::abs(gift.vx) * 0.35f;
    }

    // Find highest supporting surface (floor or top of another gift box)
    float supportY = FLOOR_Y;
    int supportIdx = -1;
    float newBottom = static_cast<float>(gift.pos.y()) + half;

    for (int j = 0; j < m_gifts.size(); ++j) {
      if (j == idx || j == m_draggedGiftIndex) {
        continue;
      }
      const Gift &other = m_gifts[j];
      float otherHalf = giftSizePx(other.size) * 0.5f;
      float otherTop = static_cast<float>(other.pos.y()) - otherHalf;
      float dx = std::abs(static_cast<float>(gift.pos.x() - other.pos.x()));
      float combinedHalf = half + otherHalf;

      if (dx < combinedHalf * 0.92f && prevBottom <= otherTop + 12.0f &&
          newBottom >= otherTop) {
        if (otherTop < supportY) {
          supportY = otherTop;
          supportIdx = j;
        }
      }
    }

    if (newBottom >= supportY) {
      gift.pos.setY(supportY - half);

      bool tippingOff = false;
      if (supportIdx != -1) {
        const Gift &sup = m_gifts[supportIdx];
        float supHalf = giftSizePx(sup.size) * 0.5f;
        float overhang = static_cast<float>(gift.pos.x() - sup.pos.x());
        // If center of mass hangs past the edge of the box below, tip off!
        if (std::abs(overhang) > supHalf * 0.95f) {
          tippingOff = true;
          float dir = (overhang >= 0.0f) ? 1.0f : -1.0f;
          gift.vx += dir * 240.0f * dtSec;
          gift.angularVel += dir * 260.0f * dtSec;
          gift.vy = std::min(gift.vy, 0.0f);
        }
      }

      if (!tippingOff) {
        if (gift.vy > 135.0f) {
          gift.vy = -gift.vy * 0.18f;
          gift.vx *= 0.65f;
          gift.angularVel *= 0.5f;
        } else {
          gift.vy = 0.0f;
          gift.vx *= 0.72f;
          gift.angularVel *= 0.55f;
          gift.rotation *= 0.72f;
          if (std::abs(gift.vx) < 4.0f && std::abs(gift.angularVel) < 4.0f &&
              std::abs(gift.rotation) < 0.6f) {
            gift.vx = 0.0f;
            gift.vy = 0.0f;
            gift.angularVel = 0.0f;
            gift.rotation = 0.0f;
            gift.resting = (supportIdx == -1) || m_gifts[supportIdx].resting;
          }
        }
      }
    }

    // Gentle same-level horizontal separation so side-by-side floor boxes don't overlap heavily
    for (int j = 0; j < m_gifts.size(); ++j) {
      if (j == idx || j == m_draggedGiftIndex) {
        continue;
      }
      const Gift &other = m_gifts[j];
      float otherHalf = giftSizePx(other.size) * 0.5f;
      float dy = std::abs(static_cast<float>(gift.pos.y() - other.pos.y()));
      float dx = static_cast<float>(gift.pos.x() - other.pos.x());
      float combinedHalf = half + otherHalf;
      if (dy < combinedHalf * 0.55f && std::abs(dx) < combinedHalf * 0.85f) {
        float pushDir = (std::abs(dx) < 0.01f) ? ((idx > j) ? 1.0f : -1.0f)
                                               : ((dx > 0.0f) ? 1.0f : -1.0f);
        float overlap = combinedHalf * 0.85f - std::abs(dx);
        float oldX = static_cast<float>(gift.pos.x());
        float newX = std::clamp(oldX + pushDir * overlap * 0.35f, minX, maxX);
        if (std::abs(newX - oldX) > 0.25f) {
          gift.pos.setX(newX);
          gift.resting = false;
        }
      }
    }
  }

  return anyMoved;
}

void TreeWidget::critterBoundsLocal(float &leftOut, float &rightOut) const {
  if (m_snowEnabled && m_fullScreenSnow) {
    QPoint center = pos() + QPoint(width() / 2, height() / 2);
    QScreen *screen = QGuiApplication::screenAt(center);
    if (!screen) {
      screen = QApplication::primaryScreen();
    }
    if (screen) {
      QRect geom = screen->geometry();
      leftOut = static_cast<float>(geom.left() - pos().x()) - 62.0f;
      rightOut = static_cast<float>(geom.right() - pos().x()) + 62.0f;
      return;
    }
  }
  leftOut = -58.0f;
  rightOut = static_cast<float>(TREE_WIDTH) + 58.0f;
}

void TreeWidget::syncCritterOverlay() {
  if (!m_critterOverlay) {
    return;
  }
  bool wasVisible = m_critterOverlay->isVisible();
  m_critterOverlay->syncState(pos(), width(), m_critter,
                              m_snowEnabled && m_fullScreenSnow);
  if (!wasVisible && m_critterOverlay->isVisible()) {
    raiseFrontSnow();
  }
}

void TreeWidget::scheduleNextCritter(bool firstVisit) {
  auto *rng = QRandomGenerator::global();
  if (firstVisit) {
    m_critterCooldownMs = 10000.0f + static_cast<float>(rng->bounded(8000));
  } else {
    m_critterCooldownMs = 20000.0f + static_cast<float>(rng->bounded(25000));
  }
}

void TreeWidget::spawnRandomCritter() {
  QVector<int> groundIndices;
  QVector<int> anyLandedIndices;
  for (int i = 0; i < m_gifts.size(); ++i) {
    if (i != m_draggedGiftIndex && m_gifts[i].resting) {
      anyLandedIndices.append(i);
      float half = giftSizePx(m_gifts[i].size) * 0.5f;
      if (m_gifts[i].pos.y() + half >= FLOOR_Y - 4.0f) {
        groundIndices.append(i);
      }
    }
  }
  const auto &pool = groundIndices.isEmpty() ? anyLandedIndices : groundIndices;
  if (pool.isEmpty()) {
    scheduleNextCritter(false);
    return;
  }

  auto *rng = QRandomGenerator::global();
  int targetIdx = pool[rng->bounded(pool.size())];
  const Gift &targetGift = m_gifts[targetIdx];

  m_critter = Critter{};
  m_critter.species = static_cast<CritterSpecies>(rng->bounded(4));
  m_critter.targetGiftId = targetGift.id;
  m_critter.state = CritterState::Approaching;

  bool enterFromLeft = false;
  if (m_snowEnabled && m_fullScreenSnow) {
    enterFromLeft = (rng->bounded(2) == 0);
  } else {
    enterFromLeft = (targetGift.pos.x() < TREE_WIDTH * 0.5f);
    if (rng->bounded(100) < 35) {
      enterFromLeft = !enterFromLeft;
    }
  }

  float leftBound = 0.0f;
  float rightBound = 0.0f;
  critterBoundsLocal(leftBound, rightBound);

  m_critter.facing = enterFromLeft ? 1 : -1;
  float startX = enterFromLeft ? leftBound : rightBound;
  m_critter.pos = QPointF(startX, FLOOR_Y);
  m_critter.walkPhase = 0.0f;
  syncCritterOverlay();
}

void TreeWidget::petCritter() {
  if (!m_critter.isCatchable()) {
    return;
  }

  bool rescuedGift = false;
  if (m_critter.hasCarriedGift) {
    Gift rescued = m_critter.carriedGift;
    float half = giftSizePx(rescued.size) * 0.5f;
    float cx = static_cast<float>(m_critter.pos.x());
    float dropX = std::clamp(cx, half + 20.0f,
                             static_cast<float>(TREE_WIDTH) - half - 20.0f);
    bool outsideTree = (cx < 0.0f || cx > static_cast<float>(TREE_WIDTH));
    rescued.pos = QPointF(dropX, FLOOR_Y - half - (outsideTree ? 28.0f : 18.0f));
    rescued.vx = outsideTree ? ((cx > TREE_WIDTH) ? -85.0f : 85.0f) : 0.0f;
    rescued.vy = outsideTree ? -145.0f : -45.0f;
    rescued.angularVel = 0.0f;
    rescued.resting = false;
    m_gifts.append(rescued);
    m_critter.hasCarriedGift = false;
    wakeAllGifts();
    rescuedGift = true;
  }

  m_critter.state = CritterState::Petted;
  m_critter.stateTimerMs = 1750.0f;
  m_critter.spawnHearts(5);
  syncCritterOverlay();

  if (rescuedGift) {
    saveState();
  }
  update();
}

bool TreeWidget::updateCritter(float dtMs) {
  m_critter.updateHearts(dtMs / 1000.0f);

  if (!m_critter.isActive()) {
    if (m_crittersEnabled && hasLandedGift()) {
      m_critterCooldownMs -= dtMs;
      if (m_critterCooldownMs <= 0.0f) {
        spawnRandomCritter();
        return true;
      }
    }
    syncCritterOverlay();
    return !m_critter.hearts.isEmpty();
  }

  float leftBound = 0.0f;
  float rightBound = 0.0f;
  critterBoundsLocal(leftBound, rightBound);

  auto isOutsideTree = [&]() {
    float x = static_cast<float>(m_critter.pos.x());
    return (x < -10.0f || x > static_cast<float>(TREE_WIDTH) + 10.0f);
  };

  auto nearestExitFacing = [&]() {
    float distLeft = static_cast<float>(m_critter.pos.x()) - leftBound;
    float distRight = rightBound - static_cast<float>(m_critter.pos.x());
    return (distLeft <= distRight) ? -1 : 1;
  };

  auto finishOffscreen = [&]() {
    if (m_critter.pos.x() < leftBound - 10.0f ||
        m_critter.pos.x() > rightBound + 10.0f) {
      bool escapedWithGift = m_critter.hasCarriedGift;
      m_critter.hasCarriedGift = false;
      m_critter.state = CritterState::Inactive;
      if (!m_giftPlacementMode && cursor().shape() == Qt::PointingHandCursor) {
        unsetCursor();
      }
      if (escapedWithGift) {
        saveState();
      }
      scheduleNextCritter(false);
    }
  };

  switch (m_critter.state) {
  case CritterState::Approaching: {
    int idx = findGiftIndexById(m_critter.targetGiftId);
    if (idx == -1) {
      m_critter.state = CritterState::LeavingHappy;
      m_critter.facing = nearestExitFacing();
      break;
    }

    const Gift &target = m_gifts[idx];
    float dx = static_cast<float>(target.pos.x() - m_critter.pos.x());
    m_critter.facing = (dx >= 0.0f) ? 1 : -1;
    float stopX = static_cast<float>(target.pos.x()) - m_critter.facing * 20.0f;
    float dist = stopX - static_cast<float>(m_critter.pos.x());
    float speed = isOutsideTree()
                      ? ((m_critter.species == CritterSpecies::Squirrel) ? 3.6f : 3.2f)
                      : ((m_critter.species == CritterSpecies::Squirrel) ? 2.25f : 1.85f);

    if (std::abs(dist) <= speed + 2.0f) {
      m_critter.pos.setX(stopX);
      m_critter.state = CritterState::Grabbing;
      m_critter.stateTimerMs = 480.0f;
    } else {
      m_critter.pos.rx() += (dist > 0.0f ? speed : -speed);
      m_critter.walkPhase += isOutsideTree() ? 0.36f : 0.28f;
    }
    break;
  }

  case CritterState::Grabbing: {
    int idx = findGiftIndexById(m_critter.targetGiftId);
    if (idx == -1 || idx == m_draggedGiftIndex) {
      m_critter.state = CritterState::LeavingHappy;
      m_critter.facing = nearestExitFacing();
      break;
    }

    m_critter.walkPhase += 0.14f;
    m_critter.stateTimerMs -= dtMs;
    if (m_critter.stateTimerMs <= 0.0f) {
      m_critter.carriedGift = m_gifts[idx];
      m_critter.hasCarriedGift = true;
      m_gifts.removeAt(idx);
      wakeAllGifts(); // Any gifts stacked on top of the stolen one tumble down!
      update();

      // Pick an exit direction with enough runway (~150px+) so user can catch it
      float distLeft = static_cast<float>(m_critter.pos.x()) - leftBound;
      float distRight = rightBound - static_cast<float>(m_critter.pos.x());
      if (distLeft >= 150.0f && distLeft <= distRight) {
        m_critter.facing = -1;
      } else if (distRight >= 150.0f && distRight < distLeft) {
        m_critter.facing = 1;
      } else {
        m_critter.facing = (distRight >= distLeft) ? 1 : -1;
      }

      m_critter.carriedGift.pos =
          m_critter.carriedGiftAnchor(giftSizePx(m_critter.carriedGift.size));
      m_critter.state = CritterState::CarryingAway;
    }
    break;
  }

  case CritterState::CarryingAway: {
    float speed = isOutsideTree()
                      ? ((m_critter.species == CritterSpecies::Squirrel) ? 3.0f : 2.65f)
                      : ((m_critter.species == CritterSpecies::Squirrel) ? 2.55f : 2.15f);
    m_critter.pos.rx() += m_critter.facing * speed;
    m_critter.walkPhase += 0.36f;
    m_critter.carriedGift.pos =
        m_critter.carriedGiftAnchor(giftSizePx(m_critter.carriedGift.size));
    m_critter.carriedGift.rotation = std::sin(m_critter.walkPhase) * 9.0f;
    finishOffscreen();
    break;
  }

  case CritterState::Petted: {
    m_critter.walkPhase += 0.28f;
    m_critter.petPulse += 0.24f;
    m_critter.stateTimerMs -= dtMs;
    if (QRandomGenerator::global()->bounded(100) < 8) {
      m_critter.spawnHearts(1);
    }
    if (m_critter.stateTimerMs <= 0.0f) {
      m_critter.state = CritterState::LeavingHappy;
      m_critter.facing = nearestExitFacing();
    }
    break;
  }

  case CritterState::LeavingHappy: {
    float speed = isOutsideTree()
                      ? ((m_critter.species == CritterSpecies::Squirrel) ? 3.5f : 3.1f)
                      : ((m_critter.species == CritterSpecies::Squirrel) ? 2.35f : 2.0f);
    m_critter.pos.rx() += m_critter.facing * speed;
    m_critter.walkPhase += isOutsideTree() ? 0.34f : 0.28f;
    finishOffscreen();
    break;
  }

  case CritterState::Inactive:
    break;
  }

  syncCritterOverlay();
  return !m_critterOverlay;
}

void TreeWidget::rebuildTree(std::optional<uint32_t> customSeed) {
  m_treeModel = TreeRenderer::generate(m_treeType, TREE_WIDTH, TREE_HEIGHT,
                                       FLOOR_Y, customSeed);
  m_treePath = m_treeModel.hitPath;
  refreshTreePixmap();
}

void TreeWidget::refreshTreePixmap() {
  m_cachedDpr = devicePixelRatioF();
  m_treePixmap = TreeRenderer::renderToPixmap(m_treeModel, TREE_WIDTH,
                                              TREE_HEIGHT, m_cachedDpr);
}

void TreeWidget::updateAnimations() {
  bool needsRepaint = false;

  // Pulse ornaments
  if (!m_ornaments.isEmpty()) {
    needsRepaint = true;
    for (auto &orn : m_ornaments) {
      if (orn.type == OrnamentType::Message) {
        orn.pulsePhase += 0.05f;
        orn.scale = 1.0f + 0.03f * std::sin(orn.pulsePhase);
      } else {
        orn.pulsePhase += 0.15f;
        orn.scale = 1.0f + 0.08f * std::sin(orn.pulsePhase);
      }
    }
  }

  // Update Gifts (2D gravity, stacking, and tipping)
  if (updateGiftPhysics(0.03f)) {
    needsRepaint = true;
  }

  if (updateCritter(30.0f)) {
    needsRepaint = true;
  }

  if (needsRepaint) {
    update();
  }
}

void TreeWidget::paintEvent(QPaintEvent *) {
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);

  drawTree(painter);
  drawOrnaments(painter);

  // Draw Gifts
  for (const auto &gift : m_gifts) {
    drawGift(painter, gift);
  }

  // Draw mischievous winter critter inline only if no CritterOverlay is attached
  if (!m_critterOverlay) {
    if (m_critter.isActive()) {
      CritterRenderer::draw(painter, m_critter);
      if (m_critter.hasCarriedGift) {
        drawGift(painter, m_critter.carriedGift);
      }
    }
    CritterRenderer::drawHearts(painter, m_critter.hearts);
  }
}

void TreeWidget::drawTree(QPainter &painter) {
  if (m_treePixmap.isNull() ||
      !qFuzzyCompare(m_cachedDpr, devicePixelRatioF())) {
    refreshTreePixmap();
  }
  painter.drawPixmap(0, 0, m_treePixmap);
}

void TreeWidget::drawOrnaments(QPainter &painter) {
  painter.save();
  for (const auto &orn : m_ornaments) {
    drawOrnament(painter, orn);
  }
  painter.restore();
}

void TreeWidget::drawOrnament(QPainter &painter, const Ornament &orn) {
  if (orn.type == OrnamentType::Message) {
    drawMessage(painter, orn);
    return;
  }
  if (orn.type == OrnamentType::Star) {
    drawStar(painter, orn.pos, orn.scale);
    return;
  }

  painter.save();
  painter.setBrush(Qt::NoBrush);
  painter.setPen(Qt::NoPen);

  QColor baseColor = getOrnamentColor(orn.type);

  // Outer Glow
  float glowSize = 18 * orn.scale;
  QRadialGradient gradient(orn.pos, glowSize);
  gradient.setColorAt(0.0, baseColor);
  gradient.setColorAt(
      0.4, QColor(baseColor.red(), baseColor.green(), baseColor.blue(), 150));
  gradient.setColorAt(1.0, Qt::transparent);

  painter.setBrush(gradient);
  painter.drawEllipse(orn.pos, glowSize, glowSize);

  // Ornament body
  painter.setBrush(baseColor);
  painter.setPen(QPen(Qt::white, 1));
  painter.drawEllipse(orn.pos, 8 * orn.scale, 8 * orn.scale);

  // Highlight
  painter.setBrush(QColor(255, 255, 255, 180));
  painter.setPen(Qt::NoPen);
  painter.drawEllipse(orn.pos + QPointF(-3, -3) * orn.scale, 3 * orn.scale,
                      3 * orn.scale);

  painter.restore();
}

void TreeWidget::drawGift(QPainter &painter, const Gift &gift) {
  CritterRenderer::drawGift(painter, gift);
}

void TreeWidget::drawStar(QPainter &painter, const QPointF &pos, float scale) {
  painter.save();
  painter.setBrush(Qt::NoBrush);

  // Outer glow
  QRadialGradient glow(pos, 30 * scale);
  glow.setColorAt(0.0, QColor(255, 255, 200, 200));
  glow.setColorAt(0.5, QColor(255, 200, 0, 100));
  glow.setColorAt(1.0, Qt::transparent);
  painter.setBrush(glow);
  painter.setPen(Qt::NoPen);
  painter.drawEllipse(pos, 30 * scale, 30 * scale);

  // Star shape
  painter.setBrush(QColor(255, 220, 0));
  painter.setPen(QPen(QColor(255, 165, 0), 1.5f));

  QPainterPath path;
  for (int i = 0; i < 5; ++i) {
    float angle = -kPi / 2.0f + i * kTwoPi / 5.0f;
    QPointF p(pos.x() + 15 * scale * std::cos(angle),
              pos.y() + 15 * scale * std::sin(angle));
    if (i == 0)
      path.moveTo(p);
    else
      path.lineTo(p);

    angle += kPi / 5.0f;
    path.lineTo(pos.x() + 7 * scale * std::cos(angle),
                pos.y() + 7 * scale * std::sin(angle));
  }
  path.closeSubpath();
  painter.drawPath(path);
  painter.restore();
}

void TreeWidget::drawMessage(QPainter &painter, const Ornament &orn) {
  if (orn.text.isEmpty())
    return;

  painter.save();
  QFont font("Comic Sans MS", 14, QFont::Bold);
  painter.setFont(font);

  int n = orn.text.length();
  float charW = 22 * orn.scale;
  float totalW = n * charW;
  float startX = orn.pos.x() - totalW / 2.0f;
  float sagHeight = 25.0f * orn.scale;

  auto getSagY = [&](float progress) {
    return sagHeight * 4.0f * progress * (1.0f - progress);
  };

  // Draw the connecting string
  painter.setPen(QPen(QColor(240, 240, 240), 1.5f));
  painter.setBrush(Qt::NoBrush);
  QPainterPath garlandPath;
  for (int i = 0; i <= n * 8; ++i) {
    float progress = static_cast<float>(i) / (n * 8);
    float px = startX + progress * totalW;
    float py = orn.pos.y() + getSagY(progress);
    if (i == 0)
      garlandPath.moveTo(px, py);
    else
      garlandPath.lineTo(px, py);
  }
  painter.drawPath(garlandPath);

  for (int i = 0; i < n; ++i) {
    QChar c = orn.text[i];
    if (c.isSpace())
      continue;

    float pLeft = static_cast<float>(i) / n;
    float pRight = static_cast<float>(i + 1) / n;

    float x1 = startX + pLeft * totalW + 2;
    float y1 = orn.pos.y() + getSagY(pLeft + 2.0f / totalW);
    float x2 = startX + pRight * totalW - 2;
    float y2 = orn.pos.y() + getSagY(pRight - 2.0f / totalW);

    float cx = (x1 + x2) / 2.0f;
    float cy = (y1 + y2) / 2.0f;

    QColor cardColor =
        (i < orn.charColors.size()) ? orn.charColors[i] : Qt::red;

    painter.save();
    painter.translate(cx, cy + 8);

    float angle = std::atan2(y2 - y1, x2 - x1) * 180.0f / kPi;
    float sway = std::sin(orn.pulsePhase * 0.5f + i * 0.3f) * 1.5f;
    painter.rotate(angle + sway);

    painter.setPen(QPen(cardColor.darker(), 2));
    painter.setBrush(cardColor);
    QRectF rect(-10, -12, 20, 24);
    painter.drawRoundedRect(rect, 3, 3);

    painter.setBrush(QColor(0, 0, 0, 100));
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(QPointF(-7, -9), 2, 2);
    painter.drawEllipse(QPointF(7, -9), 2, 2);

    painter.setPen(Qt::white);
    painter.drawText(rect, Qt::AlignCenter, QString(c));
    painter.restore();
  }
  painter.restore();
}

QColor TreeWidget::getOrnamentColor(OrnamentType type) const {
  switch (type) {
  case OrnamentType::Red:
    return QColor(220, 20, 60);
  case OrnamentType::Gold:
    return QColor(255, 215, 0);
  case OrnamentType::Blue:
    return QColor(30, 144, 255);
  case OrnamentType::Silver:
    return QColor(192, 192, 192);
  case OrnamentType::Purple:
    return QColor(147, 112, 219);
  default:
    return Qt::white;
  }
}

void TreeWidget::setTreeType(TreeType type) {
  m_treeType = type;
  rebuildTree();
  saveState();
  update();
}

void TreeWidget::setOrnamentType(OrnamentType type) {
  m_currentOrnamentType = type;
  setGiftPlacementMode(false);
  saveState();
}

QColor TreeWidget::getGiftColor(GiftColor color) const {
  switch (color) {
  case GiftColor::Red:
    return QColor(220, 20, 60);
  case GiftColor::Blue:
    return QColor(30, 144, 255);
  case GiftColor::Gold:
    return QColor(255, 215, 0);
  }
  return Qt::red;
}

void TreeWidget::mousePressEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton) {
    m_lastPressPos = event->position();
    m_draggedOrnamentIndex = -1;
    m_draggedGiftIndex = -1;
    m_windowDidMove = false;

    if (!m_giftPlacementMode) {
      if (m_critter.isCatchable() &&
          m_critter.hitRect().contains(event->position())) {
        petCritter();
        raiseFrontSnow();
        return;
      }

      m_draggedOrnamentIndex = hitTestOrnament(event->position());
      if (m_draggedOrnamentIndex != -1) {
        m_dragOffset =
            m_ornaments[m_draggedOrnamentIndex].pos - event->position();
      } else {
        m_draggedGiftIndex = hitTestGift(event->position());
        if (m_draggedGiftIndex != -1) {
          m_dragOffset = m_gifts[m_draggedGiftIndex].pos - event->position();
          m_gifts[m_draggedGiftIndex].vx = 0.0f;
          m_gifts[m_draggedGiftIndex].vy = 0.0f;
          m_gifts[m_draggedGiftIndex].angularVel = 0.0f;
          wakeAllGifts();
        }
      }

      if (m_draggedOrnamentIndex == -1 && m_draggedGiftIndex == -1) {
        m_isWindowDragging = true;
        m_windowDragStartPos =
            event->globalPosition().toPoint() - frameGeometry().topLeft();
        m_potentialAddOrnament = m_treePath.contains(event->position());
      }
    }

    raiseFrontSnow();
  }
}

void TreeWidget::mouseMoveEvent(QMouseEvent *event) {
  if (m_draggedOrnamentIndex != -1) {
    m_ornaments[m_draggedOrnamentIndex].pos = event->position() + m_dragOffset;
    update();
  } else if (m_draggedGiftIndex != -1) {
    float half = giftSizePx(m_gifts[m_draggedGiftIndex].size) * 0.5f;
    QPointF newPos = event->position() + m_dragOffset;
    newPos.setX(std::clamp(static_cast<float>(newPos.x()), half + 16.0f,
                           static_cast<float>(TREE_WIDTH) - half - 16.0f));
    newPos.setY(std::min(static_cast<float>(newPos.y()), FLOOR_Y - half));
    m_gifts[m_draggedGiftIndex].pos = newPos;
    m_gifts[m_draggedGiftIndex].vx = 0.0f;
    m_gifts[m_draggedGiftIndex].vy = 0.0f;
    m_gifts[m_draggedGiftIndex].resting = false;
    update();
  } else if (m_isWindowDragging) {
    QPointF travel = event->position() - m_lastPressPos;
    if (travel.manhattanLength() > 5) {
      m_potentialAddOrnament = false;
      m_windowDidMove = true;
    }

    QPoint newPos = event->globalPosition().toPoint() - m_windowDragStartPos;
    move(newPos);
    syncSnowLayers();
    syncCritterOverlay();
  } else if (!m_giftPlacementMode) {
    if (m_critter.isCatchable() &&
        m_critter.hitRect().contains(event->position())) {
      if (cursor().shape() != Qt::PointingHandCursor) {
        setCursor(Qt::PointingHandCursor);
      }
    } else if (cursor().shape() == Qt::PointingHandCursor) {
      unsetCursor();
    }
  }
}

void TreeWidget::mouseReleaseEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton) {
    bool stateChanged =
        (m_draggedOrnamentIndex != -1) || (m_draggedGiftIndex != -1) ||
        m_windowDidMove;

    if (m_giftPlacementMode) {
      Gift newGift;
      newGift.id = m_nextGiftId++;
      newGift.color = m_nextGiftColor;
      newGift.size = m_nextGiftSize;

      float half = giftSizePx(newGift.size) * 0.5f;
      QPointF clickPos = event->position();
      clickPos.setX(std::clamp(static_cast<float>(clickPos.x()), half + 16.0f,
                               static_cast<float>(TREE_WIDTH) - half - 16.0f));
      clickPos.setY(std::min(static_cast<float>(clickPos.y()), FLOOR_Y - half));

      // If dropped directly over an existing gift, start slightly above it so it stacks cleanly
      for (const auto &other : m_gifts) {
        float otherHalf = giftSizePx(other.size) * 0.5f;
        float dx = std::abs(static_cast<float>(clickPos.x() - other.pos.x()));
        if (dx < (half + otherHalf) * 0.85f) {
          float aboveY = static_cast<float>(other.pos.y()) - otherHalf - half - 2.0f;
          if (clickPos.y() > aboveY) {
            clickPos.setY(aboveY);
          }
        }
      }

      newGift.pos = clickPos;
      newGift.resting = false;
      auto *rng = QRandomGenerator::global();
      newGift.rotation =
          static_cast<float>(rng->generateDouble()) * 16.0f - 8.0f;

      m_gifts.append(newGift);
      setGiftPlacementMode(false);
      stateChanged = true;
    } else if (m_potentialAddOrnament && m_draggedOrnamentIndex == -1 &&
               m_draggedGiftIndex == -1) {
      if (m_currentOrnamentType == OrnamentType::Message) {
        bool ok = false;
        QString text = QInputDialog::getText(
            this, "Mesaj Ekle", "Ağaca asılacak mesaj:", QLineEdit::Normal, "",
            &ok);
        if (ok && !text.isEmpty()) {
          Ornament newOrn;
          newOrn.pos = event->position();
          newOrn.type = m_currentOrnamentType;
          newOrn.pulsePhase =
              static_cast<float>(QRandomGenerator::global()->generateDouble()) *
              kTwoPi;
          newOrn.text = text;
          QVector<QColor> colors = {
              QColor(220, 20, 60), QColor(46, 139, 87), QColor(30, 144, 255),
              QColor(255, 215, 0), QColor(255, 69, 0),  QColor(147, 112, 219)};
          for (int i = 0; i < text.length(); ++i) {
            QColor newColor;
            do {
              int colorIdx = QRandomGenerator::global()->bounded(colors.size());
              newColor = colors[colorIdx];
            } while (!newOrn.charColors.isEmpty() &&
                     newColor == newOrn.charColors.last());
            newOrn.charColors.append(newColor);
          }
          m_ornaments.append(newOrn);
          stateChanged = true;
        }
      } else {
        Ornament newOrn;
        newOrn.pos = event->position();
        newOrn.type = m_currentOrnamentType;
        newOrn.pulsePhase =
            static_cast<float>(QRandomGenerator::global()->generateDouble()) *
            kTwoPi;
        m_ornaments.append(newOrn);
        stateChanged = true;
      }
    }

    if (stateChanged) {
      saveState();
      update();
    }

    m_draggedOrnamentIndex = -1;
    m_draggedGiftIndex = -1;
    m_isWindowDragging = false;
    m_windowDidMove = false;
    m_potentialAddOrnament = false;
    raiseFrontSnow();
  }
}

void TreeWidget::keyPressEvent(QKeyEvent *event) {
  if (event->key() == Qt::Key_Escape && m_giftPlacementMode) {
    setGiftPlacementMode(false);
    event->accept();
    return;
  }
  QWidget::keyPressEvent(event);
}

void TreeWidget::closeEvent(QCloseEvent *event) {
  saveState();
  if (m_critterOverlay) {
    m_critterOverlay->close();
  }
  if (m_backSnow) {
    m_backSnow->close();
  }
  if (m_frontSnow) {
    m_frontSnow->close();
  }
  QWidget::closeEvent(event);
}

void TreeWidget::contextMenuEvent(QContextMenuEvent *event) {
  QMenu menu(this);

  if (m_giftPlacementMode) {
    QAction *cancelGiftAction = menu.addAction("Hediye Yerleştirmeyi İptal Et");
    connect(cancelGiftAction, &QAction::triggered, this,
            [this]() { setGiftPlacementMode(false); });
    menu.addSeparator();
  }

  // Check for ornament or gift near click position
  int clickedOrnIndex = hitTestOrnament(event->pos());
  int clickedGiftIndex =
      (clickedOrnIndex == -1) ? hitTestGift(event->pos()) : -1;

  if (clickedOrnIndex != -1) {
    QAction *removeAction = menu.addAction("Süsü Kaldır");
    connect(removeAction, &QAction::triggered, this, [this, clickedOrnIndex]() {
      m_ornaments.removeAt(clickedOrnIndex);
      saveState();
      update();
    });
    menu.addSeparator();
  } else if (clickedGiftIndex != -1) {
    QAction *removeAction = menu.addAction("Hediyeyi Kaldır");
    connect(removeAction, &QAction::triggered, this,
            [this, clickedGiftIndex]() {
              m_gifts.removeAt(clickedGiftIndex);
              wakeAllGifts();
              saveState();
              update();
            });
    menu.addSeparator();
  }

  // Tree type submenu with checkable selection indicator
  QMenu *treeMenu = menu.addMenu("Ağaç Tipi");
  QActionGroup *treeGroup = new QActionGroup(treeMenu);
  treeGroup->setExclusive(true);

  const QVector<QPair<QString, TreeType>> presetTreeOptions = {
      {"Klasik Köknar", TreeType::Classic},
      {"Karlı Çam", TreeType::Snowy},
      {"Mavi Ladin", TreeType::BlueSpruce},
      {"Gece Çamı", TreeType::Dark},
      {"Altın Selvi", TreeType::GoldenCypress},
      {"Buzul Ladini", TreeType::Frosted},
      {"Kızıl Sedir", TreeType::Cedar},
  };
  for (const auto &opt : presetTreeOptions) {
    QAction *act = treeMenu->addAction(opt.first);
    act->setCheckable(true);
    act->setChecked(m_treeType == opt.second);
    treeGroup->addAction(act);
    connect(act, &QAction::triggered, this,
            [this, type = opt.second]() { setTreeType(type); });
  }

  treeMenu->addSeparator();
  QString proceduralLabel = (m_treeType == TreeType::Procedural)
                                ? "Prosedürel (Yeniden Üret)"
                                : "Prosedürel";
  QAction *procAct = treeMenu->addAction(proceduralLabel);
  procAct->setCheckable(true);
  procAct->setChecked(m_treeType == TreeType::Procedural);
  treeGroup->addAction(procAct);
  connect(procAct, &QAction::triggered, this,
          [this]() { setTreeType(TreeType::Procedural); });

  // Ornament type submenu with checkable selection indicator
  QMenu *ornMenu = menu.addMenu("Süs Tipi");
  QActionGroup *ornGroup = new QActionGroup(ornMenu);
  ornGroup->setExclusive(true);

  const QVector<QPair<QString, OrnamentType>> ornOptions = {
      {"Kırmızı", OrnamentType::Red},
      {"Altın", OrnamentType::Gold},
      {"Mavi", OrnamentType::Blue},
      {"Gümüş", OrnamentType::Silver},
      {"Mor", OrnamentType::Purple},
      {"Yıldız", OrnamentType::Star},
      {"Mesaj", OrnamentType::Message},
  };
  for (const auto &opt : ornOptions) {
    QAction *act = ornMenu->addAction(opt.first);
    act->setCheckable(true);
    act->setChecked(m_currentOrnamentType == opt.second);
    ornGroup->addAction(act);
    connect(act, &QAction::triggered, this,
            [this, type = opt.second]() { setOrnamentType(type); });
  }

  // Gift submenu
  QMenu *giftMenu = menu.addMenu("Hediye Paketi Ekle");
  const QVector<GiftOption> giftOptions = {
      {"Küçük Kırmızı", GiftColor::Red, GiftSize::Small},
      {"Orta Kırmızı", GiftColor::Red, GiftSize::Medium},
      {"Büyük Kırmızı", GiftColor::Red, GiftSize::Large},
      {"Küçük Mavi", GiftColor::Blue, GiftSize::Small},
      {"Orta Mavi", GiftColor::Blue, GiftSize::Medium},
      {"Büyük Mavi", GiftColor::Blue, GiftSize::Large},
      {"Küçük Altın", GiftColor::Gold, GiftSize::Small},
      {"Orta Altın", GiftColor::Gold, GiftSize::Medium},
      {"Büyük Altın", GiftColor::Gold, GiftSize::Large},
  };

  for (const auto &opt : giftOptions) {
    QAction *act = giftMenu->addAction(opt.name);
    connect(act, &QAction::triggered, this, [this, opt]() {
      m_nextGiftColor = opt.color;
      m_nextGiftSize = opt.size;
      setGiftPlacementMode(true);
    });
  }

  menu.addSeparator();

  QMenu *snowMenu = menu.addMenu("Kar Ayarları");

  QAction *snowToggleAction = snowMenu->addAction("Kar Yağışı");
  snowToggleAction->setCheckable(true);
  snowToggleAction->setChecked(m_snowEnabled);
  connect(snowToggleAction, &QAction::toggled, this, [this](bool enabled) {
    m_snowEnabled = enabled;
    applySnowSettings();
    saveState();
  });

  QAction *frontSnowAction =
      snowMenu->addAction("Ön Plan Karı (Ağacın Önünde)");
  frontSnowAction->setCheckable(true);
  frontSnowAction->setChecked(m_frontSnowEnabled);
  frontSnowAction->setEnabled(m_snowEnabled);
  connect(frontSnowAction, &QAction::toggled, this, [this](bool enabled) {
    m_frontSnowEnabled = enabled;
    applySnowSettings();
    saveState();
  });

  QAction *fullScreenSnowAction =
      snowMenu->addAction("Tüm Ekranda Kar Yağsın");
  fullScreenSnowAction->setCheckable(true);
  fullScreenSnowAction->setChecked(m_fullScreenSnow);
  fullScreenSnowAction->setEnabled(m_snowEnabled);
  connect(fullScreenSnowAction, &QAction::toggled, this, [this](bool enabled) {
    m_fullScreenSnow = enabled;
    applySnowSettings();
    saveState();
  });

  QAction *windySnowAction = snowMenu->addAction("Rüzgarlı Kar");
  windySnowAction->setCheckable(true);
  windySnowAction->setChecked(m_windySnow);
  windySnowAction->setEnabled(m_snowEnabled);
  connect(windySnowAction, &QAction::toggled, this, [this](bool enabled) {
    m_windySnow = enabled;
    applySnowSettings();
    saveState();
  });

  snowMenu->addSeparator();

  QAction *incSnowAction = snowMenu->addAction("Karı Artır");
  QAction *decSnowAction = snowMenu->addAction("Karı Azalt");
  incSnowAction->setEnabled(m_snowEnabled);
  decSnowAction->setEnabled(m_snowEnabled);

  connect(incSnowAction, &QAction::triggered, this, [this]() {
    if (m_backSnow)
      m_backSnow->changeSnowIntensity(50);
    if (m_frontSnow)
      m_frontSnow->changeSnowIntensity(20);
    saveState();
  });

  connect(decSnowAction, &QAction::triggered, this, [this]() {
    if (m_backSnow)
      m_backSnow->changeSnowIntensity(-50);
    if (m_frontSnow)
      m_frontSnow->changeSnowIntensity(-20);
    saveState();
  });

  menu.addSeparator();

  QAction *crittersAction = menu.addAction("Hediye Hırsızı Hayvanlar");
  crittersAction->setCheckable(true);
  crittersAction->setChecked(m_crittersEnabled);
  connect(crittersAction, &QAction::toggled, this, [this](bool enabled) {
    m_crittersEnabled = enabled;
    if (!enabled && m_critter.isActive()) {
      if (m_critter.hasCarriedGift) {
        petCritter(); // Gracefully return the gift before leaving
      } else {
        m_critter.state = CritterState::LeavingHappy;
        m_critter.facing = (m_critter.pos.x() < TREE_WIDTH * 0.5f) ? -1 : 1;
      }
    } else if (enabled && !m_critter.isActive()) {
      scheduleNextCritter(true);
    }
    saveState();
  });

  menu.addSeparator();

  QAction *resetAction = menu.addAction("Ağacı Sıfırla");
  connect(resetAction, &QAction::triggered, this,
          &TreeWidget::confirmAndResetTree);

  QAction *exitAction = menu.addAction("Çıkış");
  connect(exitAction, &QAction::triggered, qApp, &QApplication::quit);

  menu.exec(event->globalPos());
  raiseFrontSnow();
}
