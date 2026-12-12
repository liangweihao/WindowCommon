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
  quint32 value = 0;
  bool frozen = false;
};

/** D52：壳侧表模型 + novus_scan writeDword / DwordFreezeService。 */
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
  void addRow(quint64 address, quint32 value);
  void removeAt(int index);
  void setValueAt(int index, quint32 value);
  void setFrozenAt(int index, bool frozen);

signals:
  void rowsChanged();
  void log(const QString& line);
  void failed(const QString& reason);

private:
  void syncFreeze();
  QString formatRow(const AddressTableRow& r) const;

  quint32 pid_ = 0;
  QVector<AddressTableRow> rows_;
  std::unique_ptr<novus_scan::DwordFreezeService> freeze_;
};
