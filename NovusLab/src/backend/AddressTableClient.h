#pragma once

#include <QObject>
#include <QSet>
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
  /** D96 ★B：行备注（显示 / nltable / .CT Description）。 */
  QString description;
  /** D92 ★A：一级子项；-1=根。子项有效址=父基+offset（一层，禁止孙项）。 */
  int parentIndex = -1;
  qint64 offset = 0;
  /** D93 ★A：根行作指针基——子项基址=读内存(父.address) 而非父.address。 */
  bool pointerBase = false;
  /** R-513：最近一次刷值相对上次是否变化。 */
  bool valueChanged = false;
};

/** D52/D69：壳侧表模型 + novus_scan writeValue / DwordFreezeService（按宽）。 */
class AddressTableClient : public QObject {
  Q_OBJECT
public:
  explicit AddressTableClient(QObject* parent = nullptr);
  ~AddressTableClient() override;

  QVector<AddressTableRow> rows() const { return rows_; }
  QStringList displayRows() const;
  /**
   * D77 ★B：树形展示行。
   * texts[i] 为显示文案；rowIndices[i] = 真实表下标，组头为 -1。
   */
  void displayTree(QStringList* texts, QVector<int>* rowIndices) const;
  bool isEmpty() const { return rows_.isEmpty(); }

public slots:
  void setPid(quint32 pid);
  void clear();
  /** sizeBytes: 1/2/4/8；非法则按 4。 */
  void addRow(quint64 address, quint64 value, quint8 sizeBytes = 4);
  void removeAt(int index);
  void setValueAt(int index, quint64 value);
  void setFrozenAt(int index, bool frozen);
  /** D104 ★B：全表冻结/解冻。 */
  void setAllFrozen(bool frozen);
  /** D138 ★B：全表冻态取反。返回翻转行数。 */
  int invertAllFrozen();
  /** D111 ★B：删除全部冻结行（自尾向前，复用 removeAt）。返回删除数。 */
  int removeAllFrozen();
  /** D116 ★B：删除全部未冻结行。返回删除数。 */
  int removeAllUnfrozen();
  /**
   * D115 ★B：再加入——复制根行址/值/宽/分组/备注（不冻、不带子项）。
   * 返回新行下标；失败 -1。
   */
  int duplicateAt(int index);
  /**
   * D99 ★B / R-511：从目标进程按宽重读。
   * @param restrictToIndices true 时只刷 onlyIndices（可为空=零行）；false 时刷全表。
   */
  void refreshValuesFromProcess(const QVector<int>& onlyIndices = {},
                                bool restrictToIndices = false, int* okOut = nullptr,
                                int* failOut = nullptr, int* changedOut = nullptr);
  /** D100 ★B：附加态 hex Dump（非调试亦可）。 */
  QString buildAttachedHexDump(quint64 addr, quint32 byteCount = 256,
                               bool withAsciiRuns = true, bool withUtf16Runs = false) const;
  /** D103 ★A：附加态 Memory map（VirtualQueryEx）。 */
  QStringList buildMemoryMapRows() const;
  /** D73 ★B：设分组标签（空=清）。 */
  void setGroupAt(int index, const QString& group);
  /** D96 ★B：设备注（空=清）。 */
  void setDescriptionAt(int index, const QString& description);
  /**
   * D92 ★A：在 parentIndex 下挂子项（一层）。
   * parent 须为根；offset 相对父址；返回新行下标，失败 -1。
   */
  int addChildRow(int parentIndex, qint64 offset, quint64 value, quint8 sizeBytes = 4);
  /** 解析有效绝对址（子项=父基+偏移；指针基则读 *[父]）。 */
  quint64 effectiveAddress(int index) const;
  /** D93：标记/取消指针基（仅根行）。 */
  void setPointerBaseAt(int index, bool on);
  void togglePointerBaseAt(int index);
  /** D93：按指针基重算该父下所有子项地址。 */
  bool refreshPointerFollow(int parentIndex);
  /**
   * D94 ★A：指针扫结果入表——根=base（指针基）+ 子项 offset。
   * 返回父行下标；失败 -1。
   */
  int addPointerChain(quint64 base, qint64 offset, quint64 targetValue, quint8 ptrSize = 8);
  /**
   * D101 ★B：多级指针链入表——每层一个指针基+子项（禁止孙项；bases.size==offsets.size）。
   * 返回最外层父行下标；失败 -1。
   */
  int addPointerChainDeep(const QVector<quint64>& bases, const QVector<qint64>& offsets,
                          quint64 targetValue, quint8 ptrSize = 8);
  /** D80 ★B：折叠/展开；空字符串=「（未分组）」哨兵。 */
  void toggleGroupCollapsed(const QString& group);
  /** D120 ★B：全部折叠/展开（含未分组哨兵）。 */
  void setAllGroupsCollapsed(bool collapsed);
  /** D121 ★B：清除全部分组标签（不删行）。返回清掉的行数。 */
  int clearAllGroups();
  /** D122 ★B：统计根行数与冻行数。 */
  void countRows(int* totalOut, int* frozenOut) const;
  /** D137 ★B：统计有备注/无备注行数。 */
  void countDescriptions(int* describedOut, int* undescribedOut) const;
  /** D123 ★B：清除全部备注。返回清掉的行数。 */
  int clearAllDescriptions();
  /** D135 ★B：删除全部无备注行（自尾向前）。返回删除数。 */
  int removeAllUndescribed();
  /** D139 ★B：删除全部无分组行（自尾向前）。返回删除数。 */
  int removeAllUngrouped();
  /** D255 ★B：删除全部有指针基行（自尾向前）。返回删除数。 */
  int removeAllPointer();
  /** D256 ★B：删除全部无指针基行（自尾向前）。返回删除数。 */
  int removeAllNonPointer();
  /** D257 ★B：清除全部指针基标记（行保留）。返回清除数。 */
  int clearAllPointerBases();
  /** D258/D259 ★B：根行全部标/取消指针基。返回变更数。 */
  int setAllPointerBases(bool on);
  /** D266 ★B：根行指针基取反。返回翻转数。 */
  int invertAllPointerBases();
  /** D260 ★B：统计有/无指针基行数。 */
  void countPointers(int* pointerOut, int* nonPointerOut) const;
  /** D262–D265 ★B：按是否指针基批量冻/解冻。返回变更数。 */
  int setFrozenByPointer(bool wantPointer, bool frozen);
  /** D267/D268 ★B：按是否指针基清除备注。返回清除数。 */
  int clearDescriptionsByPointer(bool wantPointer);
  /** D269/D270 ★B：按是否指针基清除分组。返回清除数。 */
  int clearGroupsByPointer(bool wantPointer);
  /** D271/D272 ★B：某指针态下有/无备注计数。 */
  void countDescriptionsByPointer(bool wantPointer, int* describedOut, int* undescribedOut) const;
  /** D273/D274 ★B：某指针态下有/无分组计数。 */
  void countGroupsByPointer(bool wantPointer, int* groupedOut, int* ungroupedOut) const;
  /** D275–D278 ★B：按指针态×是否有备注批量冻/解冻。 */
  int setFrozenByPointerDescribed(bool wantPointer, bool wantDescribed, bool frozen);
  /** D279–D282 ★B：按指针态×是否有分组批量冻/解冻。 */
  int setFrozenByPointerGrouped(bool wantPointer, bool wantGrouped, bool frozen);
  /** D319–D326 ★B：按 有组×有备注 批冻/解冻。 */
  int setFrozenByGroupedDescribed(bool wantGrouped, bool wantDescribed, bool frozen);
  /** D346/D347/D350/D351 ★B：按是否有组批冻/解冻。 */
  int setFrozenByGrouped(bool wantGrouped, bool frozen);
  /** D348/D349 ★B：按是否有备注批冻/解冻。 */
  int setFrozenByDescribed(bool wantDescribed, bool frozen);
  /** D358 ★B：全表统一备注。 */
  int setAllDescriptions(const QString& description);
  /** D360 ★B：全表统一分组。 */
  int setAllGroups(const QString& group);
  /** D382/D383 ★B：按 冻×指针 删除。 */
  int removeByFrozenPointer(bool wantFrozen, bool wantPointer);
  /** D384/D385 ★B：按 有组×有备注 删除。 */
  int removeByGroupedDescribed(bool wantGrouped, bool wantDescribed);
  /** D386/D387 ★B：按是否有组统一备注。 */
  int setDescriptionByGrouped(bool wantGrouped, const QString& description);
  /** D388/D389 ★B：按是否有备注统一分组。 */
  int setGroupByDescribed(bool wantDescribed, const QString& group);
  /** D283 ★B：有指针行统一设备注（空=清）。返回变更数。 */
  int setDescriptionByPointer(bool wantPointer, const QString& description);
  /** D293/D294 ★B：按是否指针基统一设分组。 */
  int setGroupByPointer(bool wantPointer, const QString& group);
  /** D402+ ★B：按 冻×备注 删除。 */
  int removeByFrozenDescribed(bool wantFrozen, bool wantDescribed);
  /** D404+ ★B：按 冻×组 删除。 */
  int removeByFrozenGrouped(bool wantFrozen, bool wantGrouped);
  /** D406+ ★B：按 指针×备注 删除。 */
  int removeByPointerDescribed(bool wantPointer, bool wantDescribed);
  /** D414+ ★B：按 指针×组 删除。 */
  int removeByPointerGrouped(bool wantPointer, bool wantGrouped);
  /** D408+ ★B：按冻态批设备注。 */
  int setDescriptionByFrozen(bool wantFrozen, const QString& description);
  /** D410+ ★B：按冻态批设分组。 */
  int setGroupByFrozen(bool wantFrozen, const QString& group);
  /** D432+ ★B：冻×组 批设备注。 */
  int setDescriptionByFrozenGrouped(bool wantFrozen, bool wantGrouped, const QString& description);
  /** D434+ ★B：冻×备注 批设分组。 */
  int setGroupByFrozenDescribed(bool wantFrozen, bool wantDescribed, const QString& group);
  /** D440+ ★B：指针×组 批设备注。 */
  int setDescriptionByPointerGrouped(bool wantPointer, bool wantGrouped, const QString& description);
  /** D442+ ★B：指针×备注 批设分组。 */
  int setGroupByPointerDescribed(bool wantPointer, bool wantDescribed, const QString& group);


  /** D140 ★B：有分组/无分组行数 + 去重组数。 */
  void countGroups(int* groupedOut, int* ungroupedOut, int* uniqueGroupsOut) const;
  /** D71 ★A：保存/加载 `*.nltable.json`（【ForgeLab】F-26 子集）。 */
  bool saveToFile(const QString& path);
  bool loadFromFile(const QString& path);
  /** D77 ★A：【ForgeLab】CheatTable XML `.CT` 子集（无 AA/脚本）。 */
  bool saveToCtFile(const QString& path);
  bool loadFromCtFile(const QString& path);

signals:
  void rowsChanged();
  void log(const QString& line);
  void failed(const QString& reason);

private:
  void syncFreeze();
  void refreshChildAddressesFrom(int parentIndex);
  QString formatRow(int index) const;
  QString formatRow(const AddressTableRow& r) const;
  static quint8 normalizeSize(quint8 sizeBytes);

  quint32 pid_ = 0;
  QVector<AddressTableRow> rows_;
  QSet<QString> collapsedGroups_;  // D80：含空串=未分组折叠
  std::unique_ptr<novus_scan::DwordFreezeService> freeze_;
};
