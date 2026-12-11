#pragma once

#include <QWidget>

class QPushButton;

class AttachEmptyPage : public QWidget {
  Q_OBJECT
public:
  explicit AttachEmptyPage(QWidget* parent = nullptr);

signals:
  void attachRequested();
  void openFileRequested();

private:
  QPushButton* attachBtn_ = nullptr;
  QPushButton* openBtn_ = nullptr;
};
