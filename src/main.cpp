#include "snowoverlay.h"
#include "treewidget.h"
#include <QApplication>
#include <QScreen>
#include <QTimer>

int main(int argc, char *argv[]) {
  QApplication a(argc, argv);

  TreeWidget tree;
  SnowOverlay backSnow(false);
  SnowOverlay frontSnow(true);

  tree.setSnowLayers(&backSnow, &frontSnow);

  if (QScreen *screen = QApplication::primaryScreen()) {
    QRect screenGeometry = screen->availableGeometry();
    int x = screenGeometry.left() + (screenGeometry.width() - tree.width()) / 2;
    int y =
        screenGeometry.top() + (screenGeometry.height() - tree.height()) / 2;
    tree.move(x, y);
  }

  tree.syncSnowLayers();

  backSnow.show();
  tree.show();
  frontSnow.show();

  // Enforce front snow on top of the tree after the window manager maps windows
  QTimer::singleShot(100, &tree, &TreeWidget::raiseFrontSnow);

  return a.exec();
}
