#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVector>

#include <cstdint>
#include <memory>

namespace novus_scan {
class DwordFreezeService;
}

struct AddressTableRow {
  quint64 address = 0;
  quint64 value = 0;
  quint8 sizeBytes = 4;  // D69 ★A：1/2/4/8
  bool frozen = false;
  QString group;  // D73 ★B：简单分组标签（非树）
};

/** D52/D69：壳侧表模型 + novus_scan writeValue / DwordFreezeService（按宽）。 */
class AddressTableClient : public QObject {
  Q_OBJECT
public:
  explicit AddressTableClient(QObject* parent = nullptr);
  ~AddressTableClient() override;

  QVector<AddressTableRow> rows() const { return rows_; }
  QStringList displayRows() const;
  bool isEmpty() const { return rows_.isEmpty(); }

public slots:
  void setPid(quint32 pid);
  void clear();
  /** sizeBytes: 1/2/4/8；非法则按 4。 */
  void addRow(quint64 address, quint64 value, quint8 sizeBytes = 4);
  void removeAt(int index);
  void setValueAt(int index, quint64 value);
  void setFrozenAt(int index, bool frozen);
  /** D73 ★B：设分组标签（空=清）。 */
  void setGroupAt(int index, const QString& group);
  /** D71 ★A：保存/加载 `*.nltable.json`（【ForgeLab】F-26 子集 · 非二进制 .CT）。 */
  bool saveToFile(const QString& path);
  bool loadFromFile(const QString& path);

signals:
  void rowsChanged();
  void log(const QString& line);
  void failed(const QString& reason);

private:
  void syncFreeze();
  QString formatRow(const AddressTableRow& r) const;
  static quint8 normalizeSize(quint8 sizeBytes);

  quint32 pid_ = 0;
  QVector<AddressTableRow> rows_;
  std::unique_ptr<novus_scan::DwordFreezeService> freeze_;
};
