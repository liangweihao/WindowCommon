#include "MainWindow.h"

#include <QApplication>

int main(int argc, char* argv[]) {
  QApplication app(argc, argv);
  QApplication::setApplicationName(QStringLiteral("NovusLab"));
  QApplication::setOrganizationName(QStringLiteral("WindowCommon"));

  MainWindow w;
  w.show();
  return app.exec();
}
