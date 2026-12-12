#include "backend/AddressTableClient.h"

#include "novus_scan/MemoryDword.h"

AddressTableClient::AddressTableClient(QObject* parent)
    : QObject(parent), freeze_(std::make_unique<novus_scan::DwordFreezeService>()) {}

AddressTableClient::~AddressTableClient() {
  if (freeze_) {
    freeze_->clear();
  }
}

QStringList AddressTableClient::displayRows() const {
  QStringList out;
  out.reserve(rows_.size());
  for (const auto& r : rows_) {
    out << formatRow(r);
  }
  return out;
}

void AddressTableClient::setPid(quint32 pid) {
  if (pid_ == pid) {
    return;
  }
  pid_ = pid;
  if (pid_ == 0) {
    clear();
    return;
  }
  syncFreeze();
}

void AddressTableClient::clear() {
  if (rows_.isEmpty() && pid_ == 0) {
    if (freeze_) {
      freeze_->clear();
    }
    return;
  }
  rows_.clear();
  pid_ = 0;
  if (freeze_) {
    freeze_->clear();
  }
  emit rowsChanged();
  emit log(QStringLiteral("AddressTable：已清空"));
}

void AddressTableClient::addRow(quint64 address, quint32 value) {
  if (address == 0) {
    emit failed(QStringLiteral("无效地址"));
    return;
  }
  for (const auto& r : rows_) {
    if (r.address == address) {
      emit log(QStringLiteral("AddressTable：地址已在表中 0x%1")
                   .arg(address, 16, 16, QLatin1Char('0')));
      return;
    }
  }
  AddressTableRow row;
  row.address = address;
  row.value = value;
  row.frozen = false;
  rows_.push_back(row);
  emit rowsChanged();
  emit log(QStringLiteral("AddressTable：加入 %1").arg(formatRow(row)));
}

void AddressTableClient::removeAt(int index) {
  if (index < 0 || index >= rows_.size()) {
    return;
  }
  rows_.removeAt(index);
  syncFreeze();
  emit rowsChanged();
}

void AddressTableClient::setValueAt(int index, quint32 value) {
  if (index < 0 || index >= rows_.size()) {
    return;
  }
  if (pid_ == 0) {
    emit failed(QStringLiteral("无 pid（请先附加）"));
    return;
  }
  const auto wr = novus_scan::writeDword(pid_, rows_[index].address, value);
  if (!wr.ok) {
    emit failed(QString::fromStdString(wr.error));
    return;
  }
  rows_[index].value = value;
  syncFreeze();
  emit rowsChanged();
  emit log(QStringLiteral("AddressTable：已写入 %1").arg(formatRow(rows_[index])));
}

void AddressTableClient::setFrozenAt(int index, bool frozen) {
  if (index < 0 || index >= rows_.size()) {
    return;
  }
  if (pid_ == 0) {
    emit failed(QStringLiteral("无 pid（请先附加）"));
    return;
  }
  rows_[index].frozen = frozen;
  if (frozen) {
    const auto wr = novus_scan::writeDword(pid_, rows_[index].address, rows_[index].value);
    if (!wr.ok) {
      rows_[index].frozen = false;
      emit failed(QString::fromStdString(wr.error));
      emit rowsChanged();
      return;
    }
  }
  syncFreeze();
  emit rowsChanged();
  emit log(frozen ? QStringLiteral("AddressTable：冻结 %1").arg(formatRow(rows_[index]))
                  : QStringLiteral("AddressTable：解冻 0x%1")
                        .arg(rows_[index].address, 16, 16, QLatin1Char('0')));
}

void AddressTableClient::syncFreeze() {
  if (!freeze_) {
    return;
  }
  if (pid_ == 0) {
    freeze_->clear();
    return;
  }
  std::vector<novus_scan::FreezeEntry> entries;
  for (const auto& r : rows_) {
    if (!r.frozen) {
      continue;
    }
    novus_scan::FreezeEntry e;
    e.address = r.address;
    e.value = r.value;
    entries.push_back(e);
  }
  freeze_->replaceEntries(pid_, std::move(entries));
}

QString AddressTableClient::formatRow(const AddressTableRow& r) const {
  return QStringLiteral("0x%1  = %2%3")
      .arg(r.address, 16, 16, QLatin1Char('0'))
      .arg(r.value)
      .arg(r.frozen ? QStringLiteral("  [冻]") : QString());
}
