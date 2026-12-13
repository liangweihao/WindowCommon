#include "backend/AddressTableClient.h"

#include "novus_scan/MemoryDword.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

AddressTableClient::AddressTableClient(QObject* parent)
    : QObject(parent), freeze_(std::make_unique<novus_scan::DwordFreezeService>()) {}

AddressTableClient::~AddressTableClient() {
  if (freeze_) {
    freeze_->clear();
  }
}

quint8 AddressTableClient::normalizeSize(quint8 sizeBytes) {
  if (sizeBytes == 1 || sizeBytes == 2 || sizeBytes == 4 || sizeBytes == 8) return sizeBytes;
  return 4;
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

void AddressTableClient::addRow(quint64 address, quint64 value, quint8 sizeBytes) {
  if (address == 0) {
    emit failed(QStringLiteral("无效地址"));
    return;
  }
  const quint8 sz = normalizeSize(sizeBytes);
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
  row.sizeBytes = sz;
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

void AddressTableClient::setValueAt(int index, quint64 value) {
  if (index < 0 || index >= rows_.size()) {
    return;
  }
  if (pid_ == 0) {
    emit failed(QStringLiteral("无 pid（请先附加）"));
    return;
  }
  const quint8 sz = normalizeSize(rows_[index].sizeBytes);
  const auto wr = novus_scan::writeValue(pid_, rows_[index].address, value, sz);
  if (!wr.ok) {
    emit failed(QString::fromStdString(wr.error));
    return;
  }
  rows_[index].value = value;
  rows_[index].sizeBytes = sz;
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
    const quint8 sz = normalizeSize(rows_[index].sizeBytes);
    const auto wr =
        novus_scan::writeValue(pid_, rows_[index].address, rows_[index].value, sz);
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
    e.sizeBytes = normalizeSize(r.sizeBytes);
    entries.push_back(e);
  }
  freeze_->replaceEntries(pid_, std::move(entries));
}

QString AddressTableClient::formatRow(const AddressTableRow& r) const {
  const QString w = QStringLiteral("%1B").arg(normalizeSize(r.sizeBytes));
  QString g;
  if (!r.group.isEmpty()) g = QStringLiteral(" [g:%1]").arg(r.group);
  return QStringLiteral("0x%1  = %2  [%3]%4%5")
      .arg(r.address, 16, 16, QLatin1Char('0'))
      .arg(r.value)
      .arg(w)
      .arg(r.frozen ? QStringLiteral(" [冻]") : QString())
      .arg(g);
}

void AddressTableClient::setGroupAt(int index, const QString& group) {
  if (index < 0 || index >= rows_.size()) return;
  rows_[index].group = group.trimmed();
  emit rowsChanged();
  emit log(rows_[index].group.isEmpty()
               ? QStringLiteral("AddressTable：已清分组 0x%1")
                     .arg(rows_[index].address, 0, 16)
               : QStringLiteral("AddressTable：分组 %1").arg(formatRow(rows_[index])));
}

bool AddressTableClient::saveToFile(const QString& path) {
  if (path.isEmpty()) {
    emit failed(QStringLiteral("保存路径为空"));
    return false;
  }
  QJsonObject root;
  root.insert(QStringLiteral("format"), QStringLiteral("novuslab.nltable"));
  root.insert(QStringLiteral("version"), 1);
  root.insert(QStringLiteral("note"),
              QStringLiteral("D71/D73 subset of ForgeLab .CT — not binary CT compatible"));
  QJsonArray arr;
  for (const auto& r : rows_) {
    QJsonObject o;
    o.insert(QStringLiteral("address"),
             QStringLiteral("0x%1").arg(r.address, 0, 16));
    o.insert(QStringLiteral("value"), static_cast<double>(r.value));
    o.insert(QStringLiteral("sizeBytes"), static_cast<int>(normalizeSize(r.sizeBytes)));
    o.insert(QStringLiteral("frozen"), r.frozen);
    if (!r.group.isEmpty()) o.insert(QStringLiteral("group"), r.group);
    arr.append(o);
  }
  root.insert(QStringLiteral("rows"), arr);

  QFile f(path);
  if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    emit failed(QStringLiteral("无法写入：%1").arg(path));
    return false;
  }
  f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
  f.close();
  emit log(QStringLiteral("AddressTable：已保存 %1 行 → %2").arg(rows_.size()).arg(path));
  return true;
}

bool AddressTableClient::loadFromFile(const QString& path) {
  if (path.isEmpty()) {
    emit failed(QStringLiteral("加载路径为空"));
    return false;
  }
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) {
    emit failed(QStringLiteral("无法读取：%1").arg(path));
    return false;
  }
  QJsonParseError err{};
  const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
  f.close();
  if (err.error != QJsonParseError::NoError || !doc.isObject()) {
    emit failed(QStringLiteral("JSON 解析失败：%1").arg(err.errorString()));
    return false;
  }
  const QJsonObject root = doc.object();
  if (root.value(QStringLiteral("format")).toString() != QStringLiteral("novuslab.nltable")) {
    emit failed(QStringLiteral("不是 novuslab.nltable 格式"));
    return false;
  }
  const QJsonArray arr = root.value(QStringLiteral("rows")).toArray();
  QVector<AddressTableRow> loaded;
  loaded.reserve(arr.size());
  for (const auto& v : arr) {
    const QJsonObject o = v.toObject();
    QString a = o.value(QStringLiteral("address")).toString().trimmed();
    if (a.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) a = a.mid(2);
    bool okA = false;
    const quint64 addr = a.toULongLong(&okA, 16);
    if (!okA || addr == 0) continue;
    AddressTableRow row;
    row.address = addr;
    row.value = static_cast<quint64>(o.value(QStringLiteral("value")).toDouble());
    row.sizeBytes = normalizeSize(static_cast<quint8>(o.value(QStringLiteral("sizeBytes")).toInt(4)));
    row.frozen = o.value(QStringLiteral("frozen")).toBool(false);
    row.group = o.value(QStringLiteral("group")).toString();
    loaded.push_back(row);
  }
  rows_ = loaded;
  // 加载后先不解冻写盘（需已附加）；冻状态保留，sync 若有 pid
  syncFreeze();
  emit rowsChanged();
  emit log(QStringLiteral("AddressTable：已加载 %1 行 ← %2").arg(rows_.size()).arg(path));
  return true;
}
