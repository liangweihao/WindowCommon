#include "MainWindow.h"
#include "theme/CoderNightTheme.h"

#include <QApplication>
#include <QIcon>

static QIcon loadNovusLabIcon() {
  QIcon icon;
  icon.addFile(QStringLiteral(":/icons/novuslab-16.png"));
  icon.addFile(QStringLiteral(":/icons/novuslab-32.png"));
  icon.addFile(QStringLiteral(":/icons/novuslab-48.png"));
  icon.addFile(QStringLiteral(":/icons/novuslab-256.png"));
  if (icon.isNull()) {
    icon.addFile(QStringLiteral(":/icons/novuslab.png"));
  }
  return icon;
}

int main(int argc, char* argv[]) {
  QApplication app(argc, argv);
  QApplication::setApplicationName(QStringLiteral("NovusLab"));
  QApplication::setOrganizationName(QStringLiteral("WindowCommon"));
  CoderNight::applyToApplication(&app);
  const QIcon appIcon = loadNovusLabIcon();
  QApplication::setWindowIcon(appIcon);

  MainWindow w;
  w.setWindowIcon(appIcon);
  w.show();
  return app.exec();
}
