#include "pages/AttachEmptyPage.h"

#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

AttachEmptyPage::AttachEmptyPage(QWidget* parent) : QWidget(parent) {
  auto* layout = new QVBoxLayout(this);
  layout->setAlignment(Qt::AlignCenter);

  auto* title = new QLabel(QStringLiteral("NovusLab"), this);
  title->setStyleSheet(QStringLiteral("font-size: 22px; font-weight: 600;"));
  auto* hint = new QLabel(
      QStringLiteral(
          "附加优先空态（D14）。可附加已有进程，或「打开文件调试」走【NovusDbg】Init。"),
      this);
  hint->setWordWrap(true);
  hint->setAlignment(Qt::AlignCenter);

  attachBtn_ = new QPushButton(QStringLiteral("附加进程"), this);
  openBtn_ = new QPushButton(QStringLiteral("打开文件调试"), this);

  layout->addWidget(title);
  layout->addWidget(hint);
  layout->addSpacing(12);
  layout->addWidget(attachBtn_, 0, Qt::AlignCenter);
  layout->addWidget(openBtn_, 0, Qt::AlignCenter);

  connect(attachBtn_, &QPushButton::clicked, this, &AttachEmptyPage::attachRequested);
  connect(openBtn_, &QPushButton::clicked, this, &AttachEmptyPage::openFileRequested);
}
