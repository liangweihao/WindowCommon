#include "widgets/ProcessPickerDialog.h"

#include <QAbstractItemView>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

ProcessPickerDialog::ProcessPickerDialog(QWidget* parent) : QDialog(parent) {
  setWindowTitle(QStringLiteral("附加进程 · 锚定（非 Titan 调试）"));
  resize(720, 480);

  auto* root = new QVBoxLayout(this);
  table_ = new QTableWidget(this);
  table_->setColumnCount(4);
  table_->setHorizontalHeaderLabels(
      {QStringLiteral("PID"), QStringLiteral("名称"), QStringLiteral("架构"),
       QStringLiteral("路径")});
  table_->setSelectionBehavior(QAbstractItemView::SelectRows);
  table_->setSelectionMode(QAbstractItemView::SingleSelection);
  table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
  table_->verticalHeader()->setVisible(false);
  table_->horizontalHeader()->setStretchLastSection(true);
  table_->setSortingEnabled(true);
  root->addWidget(table_);

  auto* row = new QHBoxLayout();
  auto* refreshBtn = new QPushButton(QStringLiteral("刷新"), this);
  row->addWidget(refreshBtn);
  row->addStretch(1);
  auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
  row->addWidget(buttons);
  root->addLayout(row);

  connect(refreshBtn, &QPushButton::clicked, this, &ProcessPickerDialog::refresh);
  connect(buttons, &QDialogButtonBox::accepted, this, &ProcessPickerDialog::acceptCurrent);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
  connect(table_, &QTableWidget::cellDoubleClicked, this, [this](int, int) { acceptCurrent(); });

  refresh();
}

void ProcessPickerDialog::refresh() {
  table_->setSortingEnabled(false);
  table_->setRowCount(0);
  const auto rows = ProcessAnchor::listProcesses();
  table_->setRowCount(rows.size());
  for (int i = 0; i < rows.size(); ++i) {
    const auto& p = rows[i];
    auto* pidItem = new QTableWidgetItem;
    pidItem->setData(Qt::DisplayRole, static_cast<qulonglong>(p.pid));
    pidItem->setData(Qt::UserRole, QVariant::fromValue(p.pid));
    table_->setItem(i, 0, pidItem);
    table_->setItem(i, 1, new QTableWidgetItem(p.name));
    table_->setItem(i, 2, new QTableWidgetItem(p.arch));
    QString pathCol = p.path;
    if (!p.pathNote.isEmpty()) {
      pathCol = pathCol.isEmpty() ? QStringLiteral("(%1)").arg(p.pathNote)
                                  : pathCol + QStringLiteral(" · ") + p.pathNote;
    }
    table_->setItem(i, 3, new QTableWidgetItem(pathCol));
  }
  table_->resizeColumnToContents(0);
  table_->resizeColumnToContents(1);
  table_->resizeColumnToContents(2);
  table_->setSortingEnabled(true);
  table_->sortByColumn(1, Qt::AscendingOrder);
}

void ProcessPickerDialog::acceptCurrent() {
  const auto items = table_->selectedItems();
  if (items.isEmpty()) return;
  const int row = items.first()->row();
  auto* pidItem = table_->item(row, 0);
  if (!pidItem) return;
  const quint32 pid = pidItem->data(Qt::UserRole).toUInt();
  const auto r = ProcessAnchor::query(pid);
  if (!r.ok) return;
  selected_ = r.info;
  accept();
}
