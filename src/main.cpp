#include "critteroverlay.h"
#include "snowoverlay.h"
#include "treewidget.h"
#include <QApplication>
#include <QScreen>
#include <QTimer>

int main(int argc, char *argv[]) {
  QApplication a(argc, argv);
  QCoreApplication::setOrganizationName("Maidis");
  QCoreApplication::setApplicationName("ChristmasOverlay");

  TreeWidget tree;
  SnowOverlay backSnow(false);
  SnowOverlay frontSnow(true);
  CritterOverlay critterOverlay;

  tree.setSnowLayers(&backSnow, &frontSnow);
  tree.setCritterOverlay(&critterOverlay);

  bool restoredPos = tree.loadState();
  if (!restoredPos) {
    if (QScreen *screen = QApplication::primaryScreen()) {
      QRect screenGeometry = screen->availableGeometry();
      int x =
          screenGeometry.left() + (screenGeometry.width() - tree.width()) / 2;
      int y =
          screenGeometry.top() + (screenGeometry.height() - tree.height()) / 2;
      tree.move(x, y);
    }
  }

  tree.applySnowSettings();

  QObject::connect(&a, &QCoreApplication::aboutToQuit, &tree,
                   &TreeWidget::saveState);

  tree.show();

  // Enforce front snow on top of the tree after the window manager maps windows
  QTimer::singleShot(100, &tree, &TreeWidget::raiseFrontSnow);

  return a.exec();
}
