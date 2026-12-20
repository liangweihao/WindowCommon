#pragma once

#include <QWidget>

class QCheckBox;
class QComboBox;
class QLabel;
class QListWidget;
class QMenu;
class QPushButton;
class QLineEdit;
class QSpinBox;

/** 模式 B：扫描 + 地址表（D49/D52/D65）。 */
class ScanModePage : public QWidget {
  Q_OBJECT
public:
  explicit ScanModePage(QWidget* parent = nullptr);

  void setAttached(bool attached);
  /** G-T3-SCAN / G-T3-WIDTH：填精确值并开始一次十六进制首扫。widthIndex：2=Dword 4 字节，3=Qword 8 字节。 */
  void beginExactHexScan(const QString& hexText, int widthIndex);

  /**
   * G-UX-SCAN-BAR：页顶功能栏露专项扫+结果主操作；顶栏「扫描」菜单为镜像（不嵌套专项子菜单）。
   * 地址表细命令仍走顶栏/右键；过滤复选进对话框。
   */
  void populateTopMenus(QMenu* scanMenu, QMenu* tableMenu);

signals:
  void attachRequested();
  /** widthIndex: 0..4；firstMode: 0=精确 1=未知 2=区间 3=大于 4=小于 */
  void startScanRequested(const QString& valueText, int widthIndex, int firstMode);
  /** nextMode: 0..9 同前；10=增加了X% 11=减少了X%（D81） */
  void nextScanRequested(const QString& valueText, int widthIndex, int nextMode);
  void cancelScanRequested();
  /** D66 ★D：一层指针扫。 */
  void pointerScanRequested();
  /** D69 ★B：薄 AOB。 */
  void aobScanRequested();
  /** D73 ★A：字符串扫。 */
  void stringScanRequested();
  /** D84 ★A：薄 AA。 */
  void thinAaRequested();
  void greyCapabilityClicked(const QString& ledgerId, const QString& title);
  /** D69 ★A：带宽度入表（widthIndex 0..3 → 1/2/4/8）。 */
  void addResultToTableRequested(quint64 address, quint64 value, int widthIndex);
  /** D94 ★A：指针扫行入表（基址+首跳偏移+目标值）。 */
  void addPointerChainRequested(quint64 base, qint64 offset, quint64 targetValue);
  /** D101 ★B：多级指针扫行入表（每层基址+偏移）。 */
  void addPointerChainDeepRequested(const QVector<quint64>& bases, const QVector<qint64>& offsets,
                                    quint64 targetValue);
  void tableSetValueRequested(int index, quint64 value);
  void tableFreezeRequested(int index, bool frozen);
  /** D104 ★B：全表冻结/解冻。 */
  void tableFreezeAllRequested(bool frozen);
  /** D105 ★B：清空地址表（壳侧确认后）。 */
  void tableClearRequested();
  void tableRemoveRequested(int index);
  /** D99 ★B：从表进程重读全部行值。 */
  void tableRefreshRequested();
  /** D100 ★B：选中表行下标 → Dump（壳侧取 effectiveAddress）。 */
  void tableDumpRequested(int index);
  /** G-TBL-GO：选中地址表行跟到反汇。index 小于 0 表示没选中。 */
  void tableDisasmRequested(int index);
  /** D103 ★B：复制址到剪贴板（结果或表）。 */
  void copyAddressRequested(quint64 address);
  /** G-SCAN-GO：选中扫表结果跟到反汇。selected 为假表示没选中。 */
  void scanResultDisasmRequested(quint64 addr, bool selected);
  /** G-SCAN-VAL：复制选中结果等号后面的值。kind：0 没选中，1 没有值，2 有值。 */
  void copyScanValueRequested(const QString& token, int kind);
  /** G-TBL-DESC：复制选中地址表行「」里的描述。kind：0 没选中，1 没有描述，2 有描述。 */
  void copyTableDescriptionRequested(const QString& text, int kind);
  /** D108 ★B：批量复制过滤后结果址（多行 0x）。 */
  void copyAllResultAddressesRequested(const QStringList& hexLines);
  /** D107 ★B：导出地址表显示行为纯文本。 */
  void exportTableTextRequested();
  /** D110 ★B：从剪贴板粘贴多行 0x 址入表。 */
  void pasteAddressesRequested();
  /** D111 ★B：删除全部冻结行。 */
  void tableRemoveFrozenRequested();
  /** D112 ★B：清空扫描结果（hits+UI）。 */
  void clearResultsRequested();
  /** D113 ★B：导出扫描结果（过滤源行）为 txt。 */
  void exportResultsRequested(const QStringList& rows);
  /** D114 ★B：复制选中表行整行文本。 */
  void copyTableRowRequested(const QString& line);
  /** D115 ★B：选中根行再加入副本。 */
  void tableDuplicateRequested(int index);
  /** D116 ★B：删除全部未冻结行。 */
  void tableRemoveUnfrozenRequested();
  /** D117 ★B：导出冻结行文本。 */
  void exportFrozenRowsRequested();
  /** D118 ★B：粘贴剪贴板为选中行备注。 */
  void pasteDescriptionRequested(int index);
  /** D119 ★B：复制全部冻结行有效址。 */
  void copyFrozenAddressesRequested();
  /** D120 ★B：全折/全展分组。 */
  void tableFoldAllRequested(bool collapsed);
  /** D121 ★B：清除全部分组标签。 */
  void tableClearGroupsRequested();
  /** D122 ★B：表行统计。 */
  void tableStatsRequested();
  /** D123 ★B：清除全部备注。 */
  void tableClearDescriptionsRequested();
  /** D124 ★B：导出未冻结行。 */
  void exportUnfrozenRowsRequested();
  /** D125 ★B：复制全部未冻结行有效址。 */
  void copyUnfrozenAddressesRequested();
  /** D126 ★B：复制全部表行有效址。 */
  void copyAllTableAddressesRequested();
  /** D127 ★B：粘贴剪贴板为选中行分组。 */
  void pasteGroupRequested(int index);
  /** D128 ★B：导出带备注的表行。 */
  void exportDescribedRowsRequested();
  /** D129 ★B：导出带分组的表行。 */
  void exportGroupedRowsRequested();
  /** D130 ★B：复制去重分组名。 */
  void copyGroupNamesRequested();
  /** D131 ★B：导出无分组表行。 */
  void exportUngroupedRowsRequested();
  /** D132 ★B：复制带备注行有效址。 */
  void copyDescribedAddressesRequested();
  /** D133 ★B：复制带分组行有效址。 */
  void copyGroupedAddressesRequested();
  /** D135 ★B：删除全部无备注行。 */
  void tableRemoveUndescribedRequested();
  /** D136 ★B：扫描结果行数统计（过滤源 allResultRows_）。 */
  void resultStatsRequested(int count);
  /** R-557：选中入表完成计数。 */
  void selectedResultsAdded(int count);
  void bottomNoticeRequested(const QString& problem, const QString& logLine);
  /** D137 ★B：备注有/无计数。 */
  void descriptionStatsRequested();
  /** D138 ★B：全表冻态取反。 */
  void tableInvertFreezeRequested();
  /** D139 ★B：删除全部无分组行。 */
  void tableRemoveUngroupedRequested();
  /** D140 ★B：分组覆盖统计。 */
  void groupStatsRequested();
  /** D141 ★B：复制无分组行有效址。 */
  void copyUngroupedAddressesRequested();
  /** D142 ★B：复制有分组且有备注行有效址。 */
  void copyGroupedDescribedAddressesRequested();
  /** D143 ★B：复制无备注行有效址。 */
  void copyUndescribedAddressesRequested();
  /** D145 ★B：导出无备注表行。 */
  void exportUndescribedRowsRequested();
  /** D147 ★B：导出有分组且有备注表行。 */
  void exportGroupedDescribedRowsRequested();
  /** D150 ★B：导出有分组且无备注表行。 */
  void exportGroupedUndescribedRowsRequested();
  /** D152 ★B：导出无分组且有备注表行。 */
  void exportUngroupedDescribedRowsRequested();
  /** D153 ★B：导出无分组且无备注表行。 */
  void exportUngroupedUndescribedRowsRequested();
  /** D154 ★B：复制有分组且无备注行有效址。 */
  void copyGroupedUndescribedAddressesRequested();
  /** D155 ★B：复制无分组且有备注行有效址。 */
  void copyUngroupedDescribedAddressesRequested();
  /** D156 ★B：复制无分组且无备注行有效址。 */
  void copyUngroupedUndescribedAddressesRequested();
  /** D222 ★B：复制无分组且无备注表显示行。 */
  void copyUngroupedUndescribedRowsRequested();
  /** D223 ★B：复制无分组且有备注表显示行。 */
  void copyUngroupedDescribedRowsRequested();
  /** D224 ★B：复制有分组且无备注表显示行。 */
  void copyGroupedUndescribedRowsRequested();
  /** D225 ★B：复制有分组且有备注表显示行。 */
  void copyGroupedDescribedRowsRequested();
  /** D226 ★B：复制冻结且无备注表显示行。 */
  void copyFrozenUndescribedRowsRequested();
  /** D227 ★B：复制未冻且无备注表显示行。 */
  void copyUnfrozenUndescribedRowsRequested();
  /** D228 ★B：复制冻结且有备注表显示行。 */
  void copyFrozenDescribedRowsRequested();
  /** D229 ★B：复制未冻且有备注表显示行。 */
  void copyUnfrozenDescribedRowsRequested();
  /** D230 ★B：复制冻且有组表显示行。 */
  void copyFrozenGroupedRowsRequested();
  /** D231 ★B：复制未冻且有组表显示行。 */
  void copyUnfrozenGroupedRowsRequested();
  /** D232 ★B：复制冻且无组表显示行。 */
  void copyFrozenUngroupedRowsRequested();
  /** D233 ★B：复制未冻且无组表显示行。 */
  void copyUnfrozenUngroupedRowsRequested();
  /** D234 ★B：复制冻且有指针表显示行。 */
  void copyFrozenPointerRowsRequested();
  /** D235 ★B：复制未冻且有指针表显示行。 */
  void copyUnfrozenPointerRowsRequested();
  /** D236 ★B：复制有组且有指针表显示行。 */
  void copyGroupedPointerRowsRequested();
  /** D237 ★B：复制无组且有指针表显示行。 */
  void copyUngroupedPointerRowsRequested();
  /** D238 ★B：复制有备注且有指针表显示行。 */
  void copyDescribedPointerRowsRequested();
  /** D239 ★B：复制无备注且有指针表显示行。 */
  void copyUndescribedPointerRowsRequested();
  /** D240 ★B：复制冻且无指针表显示行。 */
  void copyFrozenNonPointerRowsRequested();
  /** D241 ★B：复制未冻且无指针表显示行。 */
  void copyUnfrozenNonPointerRowsRequested();
  /** D242 ★B：复制有组且无指针表显示行。 */
  void copyGroupedNonPointerRowsRequested();
  /** D243 ★B：复制无组且无指针表显示行。 */
  void copyUngroupedNonPointerRowsRequested();
  /** D244 ★B：复制有备注且无指针表显示行。 */
  void copyDescribedNonPointerRowsRequested();
  /** D245 ★B：复制无备注且无指针表显示行。 */
  void copyUndescribedNonPointerRowsRequested();
  /** D246 ★B：复制无指针表显示行（¬ptr 全量）。 */
  void copyNonPointerRowsRequested();
  /** D247 ★B：复制有指针表显示行（ptr 全量）。 */
  void copyPointerRowsRequested();
  /** D248 ★B：导出无指针表显示行到 txt。 */
  void exportNonPointerRowsRequested();
  /** D249 ★B：导出有指针表显示行到 txt。 */
  void exportPointerRowsRequested();
  /** D250 ★B：导出有指针行有效址到 txt。 */
  void exportPointerAddressesRequested();
  /** D251 ★B：复制有指针行有效址。 */
  void copyPointerAddressesRequested();
  /** D252 ★B：导出无指针行有效址到 txt。 */
  void exportNonPointerAddressesRequested();
  /** D253 ★B：复制无指针行有效址。 */
  void copyNonPointerAddressesRequested();
  /** D255 ★B：确认后删除全部有指针行。 */
  void tableRemovePointerRequested();
  /** D256 ★B：确认后删除全部无指针行。 */
  void tableRemoveNonPointerRequested();
  /** D257 ★B：清除全部指针基标记（保留行）。 */
  void clearAllPointerMarksRequested();
  /** D258 ★B：根行全部标为指针基。 */
  void setAllPointerMarksRequested();
  /** D259 ★B：根行全部取消指针基。 */
  void clearAllPointerMarksOffRequested();
  /** D260 ★B：指针/无指针行数统计（日志）。 */
  void pointerStatsRequested();
  /** D261 ★B：导出全部有效址到 txt。 */
  void exportAllTableAddressesRequested();
  /** D262 ★B：冻结全部有指针行。 */
  void freezeAllPointerRequested();
  /** D263 ★B：解冻全部有指针行。 */
  void unfreezeAllPointerRequested();
  /** D264 ★B：冻结全部无指针行。 */
  void freezeAllNonPointerRequested();
  /** D265 ★B：解冻全部无指针行。 */
  void unfreezeAllNonPointerRequested();
  /** D266 ★B：根行指针基取反。 */
  void invertAllPointerMarksRequested();
  /** D267 ★B：清除有指针行备注。 */
  void clearPointerDescriptionsRequested();
  /** D268 ★B：清除无指针行备注。 */
  void clearNonPointerDescriptionsRequested();
  /** D269 ★B：清除有指针行分组。 */
  void clearPointerGroupsRequested();
  /** D270 ★B：清除无指针行分组。 */
  void clearNonPointerGroupsRequested();
  /** D271 ★B：有指针备注统计。 */
  void pointerDescriptionStatsRequested();
  /** D272 ★B：无指针备注统计。 */
  void nonPointerDescriptionStatsRequested();
  /** D273 ★B：有指针分组统计。 */
  void pointerGroupStatsRequested();
  /** D274 ★B：无指针分组统计。 */
  void nonPointerGroupStatsRequested();
  /** D275 ★B：冻有备注有指针。 */
  void freezeDescribedPointerRequested();
  /** D276 ★B：解冻有备注有指针。 */
  void unfreezeDescribedPointerRequested();
  /** D277 ★B：冻无备注无指针。 */
  void freezeUndescribedNonPointerRequested();
  /** D278 ★B：解冻无备注无指针。 */
  void unfreezeUndescribedNonPointerRequested();
  /** D279 ★B：冻有组有指针。 */
  void freezeGroupedPointerRequested();
  /** D280 ★B：解冻有组有指针。 */
  void unfreezeGroupedPointerRequested();
  /** D281 ★B：冻无组无指针。 */
  void freezeUngroupedNonPointerRequested();
  /** D282 ★B：解冻无组无指针。 */
  void unfreezeUngroupedNonPointerRequested();
  /** D283 ★B：有指针统一备注 ptr。 */
  void setAllPointerDescriptionPtrRequested();
  /** D284 ★B：无指针清空备注。 */
  void clearAllNonPointerDescriptionsRequested();
  /** D285 ★B：导出有指针有备注有效址。 */
  void exportDescribedPointerAddressesRequested();
  /** D286 ★B：导出无指针无备注有效址。 */
  void exportUndescribedNonPointerAddressesRequested();
  /** D287 ★B：导出有指针无备注址。 */
  void exportUndescribedPointerAddressesRequested();
  /** D288 ★B：导出无指针有备注址。 */
  void exportDescribedNonPointerAddressesOnlyRequested();
  /** D289 ★B：导出有指针有组址。 */
  void exportGroupedPointerAddressesOnlyRequested();
  /** D290 ★B：导出有指针无组址。 */
  void exportUngroupedPointerAddressesOnlyRequested();
  /** D291 ★B：导出无指针有组址。 */
  void exportGroupedNonPointerAddressesOnlyRequested();
  /** D292 ★B：导出无指针无组址。 */
  void exportUngroupedNonPointerAddressesOnlyRequested();
  /** D293 ★B：有指针统一分组。 */
  void setAllPointerGroupGRequested();
  /** D294 ★B：无指针统一分组。 */
  void setAllNonPointerGroupNgRequested();
  /** D295 ★B：冻有备注无指针。 */
  void freezeDescribedNonPointerRequested();
  /** D296 ★B：解冻有备注无指针。 */
  void unfreezeDescribedNonPointerRequested();
  /** D297 ★B：冻无备注有指针。 */
  void freezeUndescribedPointerRequested();
  /** D298 ★B：解冻无备注有指针。 */
  void unfreezeUndescribedPointerRequested();
  /** D299 ★B：冻无组有指针。 */
  void freezeUngroupedPointerRequested();
  /** D300 ★B：解冻无组有指针。 */
  void unfreezeUngroupedPointerRequested();
  /** D301 ★B：冻有组无指针。 */
  void freezeGroupedNonPointerRequested();
  /** D302 ★B：解冻有组无指针。 */
  void unfreezeGroupedNonPointerRequested();
  /** D304 ★B：复制无指针有备注址。 */
  void copyDescribedNonPointerAddressesOnlyRequested();
  /** D305 ★B：复制有指针有组址。 */
  void copyGroupedPointerAddressesOnlyRequested();
  /** D306 ★B：复制无指针无组址。 */
  void copyUngroupedNonPointerAddressesOnlyRequested();
  /** D307 ★B：复制有指针无组址。 */
  void copyUngroupedPointerAddressesOnlyRequested();
  /** D308 ★B：复制无指针有组址。 */
  void copyGroupedNonPointerAddressesOnlyRequested();
  /** D309 ★B：有指针无备注统计。 */
  void undescribedPointerStatsRequested();
  /** D310 ★B：无指针有备注统计。 */
  void describedNonPointerStatsRequested();
  /** D311 ★B：有指针无组统计。 */
  void ungroupedPointerStatsRequested();
  /** D313 ★B：无指针有组统计。 */
  void nonPointerGroupedStatsAliasRequested();
  /** D314 ★B：无指针无组统计。 */
  void ungroupedNonPointerStatsRequested();
  /** D315 ★B：导出有组有备注址。 */
  void exportGroupedDescribedAddressesOnlyRequested();
  /** D316 ★B：导出无组无备注址。 */
  void exportUngroupedUndescribedAddressesOnlyRequested();
  /** D317 ★B：复制有组无备注址。 */
  void copyGroupedUndescribedAddressesOnlyRequested();
  /** D318 ★B：复制无组有备注址。 */
  void copyUngroupedDescribedAddressesOnlyRequested();
  /** D319 ★B：冻有组有备注。 */
  void freezeGroupedDescribedRequested();
  /** D320 ★B：解冻有组有备注。 */
  void unfreezeGroupedDescribedRequested();
  /** D321 ★B：冻无组无备注。 */
  void freezeUngroupedUndescribedRequested();
  /** D322 ★B：解冻无组无备注。 */
  void unfreezeUngroupedUndescribedRequested();
  /** D323 ★B：冻无组有备注。 */
  void freezeUngroupedDescribedRequested();
  /** D324 ★B：解冻无组有备注。 */
  void unfreezeUngroupedDescribedRequested();
  /** D325 ★B：冻有组无备注。 */
  void freezeGroupedUndescribedRequested();
  /** D326 ★B：解冻有组无备注。 */
  void unfreezeGroupedUndescribedRequested();
  /** D327 ★B：导出冻且有组址。 */
  void exportFrozenGroupedAddressesOnlyRequested();
  /** D328 ★B：导出冻且无备注址。 */
  void exportFrozenUndescribedAddressesOnlyRequested();
  /** D329 ★B：导出未冻有备注址。 */
  void exportUnfrozenDescribedAddressesOnlyRequested();
  /** D330 ★B：复制冻且有组址。 */
  void copyFrozenGroupedAddressesOnlyRequested();
  /** D331 ★B：复制冻且无备注址。 */
  void copyFrozenUndescribedAddressesOnlyRequested();
  /** D332 ★B：复制未冻有备注址。 */
  void copyUnfrozenDescribedAddressesOnlyRequested();
  /** D333 ★B：导出未冻无组址。 */
  void exportUnfrozenUngroupedAddressesOnlyRequested();
  /** D334 ★B：导出冻且无组址。 */
  void exportFrozenUngroupedAddressesOnlyRequested();
  /** D335 ★B：复制未冻无组址。 */
  void copyUnfrozenUngroupedAddressesOnlyRequested();
  /** D336 ★B：复制冻且有组行。 */
  void copyFrozenGroupedRowsOnlyRequested();
  /** D337 ★B：复制冻且无备注行。 */
  void copyFrozenUndescribedRowsOnlyRequested();
  /** D338 ★B：复制未冻有备注行。 */
  void copyUnfrozenDescribedRowsOnlyRequested();
  /** D339 ★B：导出未冻无组行。 */
  void exportUnfrozenUngroupedRowsOnlyRequested();
  /** D340 ★B：仅无备注有指针。 */
  void filterUndescribedPointerOnlyRequested();
  /** D341 ★B：仅有备注无指针。 */
  void filterDescribedNonPointerOnlyRequested();
  /** D342 ★B：导出冻且有指针址。 */
  void exportFrozenPointerAddressesOnlyRequested();
  /** D343 ★B：导出未冻有指针址。 */
  void exportUnfrozenPointerAddressesOnlyRequested();
  /** D344 ★B：复制冻且无指针址。 */
  void copyFrozenNonPointerAddressesOnlyRequested();
  /** D345 ★B：复制未冻无指针址。 */
  void copyUnfrozenNonPointerAddressesOnlyRequested();
  /** D346 ★B：冻全部有组。 */
  void freezeAllGroupedRequested();
  /** D347 ★B：解冻全部有组。 */
  void unfreezeAllGroupedRequested();
  /** D348 ★B：冻全部有备注。 */
  void freezeAllDescribedRequested();
  /** D349 ★B：解冻全部有备注。 */
  void unfreezeAllDescribedRequested();
  /** D350 ★B：冻全部无组。 */
  void freezeAllUngroupedRequested();
  /** D351 ★B：解冻全部无组。 */
  void unfreezeAllUngroupedRequested();
  /** D352 ★B：导出冻且有指针行。 */
  void exportFrozenPointerRowsOnlyRequested();
  /** D353 ★B：导出未冻有指针行。 */
  void exportUnfrozenPointerRowsOnlyRequested();
  /** D354 ★B：复制冻且有指针行。 */
  void copyFrozenPointerRowsOnlyRequested();
  /** D355 ★B：复制未冻有指针行。 */
  void copyUnfrozenPointerRowsOnlyRequested();
  /** D356 ★B：导出冻且无指针行。 */
  void exportFrozenNonPointerRowsOnlyRequested();
  /** D357 ★B：导出未冻无指针行。 */
  void exportUnfrozenNonPointerRowsOnlyRequested();
  /** D358 ★B：全部统一备注。 */
  void setAllDescriptionsNoteRequested();
  /** D359 ★B：清空全部备注。 */
  void clearAllDescriptionsAliasRequested();
  /** D360 ★B：全部统一分组。 */
  void setAllGroupsG2Requested();
  /** D361 ★B：清空全部分组。 */
  void clearAllGroupsAliasRequested();
  /** D362 ★B：反转全部冻结。 */
  void invertAllFreezeAliasRequested();
  /** D363 ★B：导出有组有备注行。 */
  void exportGroupedDescribedRowsOnlyRequested();
  /** D364 ★B：导出无组无备注行。 */
  void exportUngroupedUndescribedRowsOnlyRequested();
  /** D365 ★B：复制有组无备注行。 */
  void copyGroupedUndescribedRowsOnlyRequested();
  /** D366 ★B：复制无组有备注行。 */
  void copyUngroupedDescribedRowsOnlyRequested();
  /** D367 ★B：仅有备注有指针。 */
  void filterDescribedPointerOnlyRequested();
  /** D368 ★B：仅无备注无指针。 */
  void filterUndescribedNonPointerOnlyRequested();
  /** D369 ★B：仅无组有指针。 */
  void filterUngroupedPointerOnlyRequested();
  /** D370 ★B：仅有组无指针。 */
  void filterGroupedNonPointerOnlyRequested();
  /** D371 ★B：仅冻且无组。 */
  void filterFrozenUngroupedOnlyRequested();
  /** D372 ★B：导出冻且有备注址。 */
  void exportFrozenDescribedAddressesOnlyRequested();
  /** D373 ★B：导出未冻无备注址。 */
  void exportUnfrozenUndescribedAddressesOnlyRequested();
  /** D374 ★B：复制冻且有备注址。 */
  void copyFrozenDescribedAddressesOnlyRequested();
  /** D375 ★B：复制未冻无备注址。 */
  void copyUnfrozenUndescribedAddressesOnlyRequested();
  /** D376 ★B：冻全部无备注。 */
  void freezeAllUndescribedRequested();
  /** D377 ★B：解冻全部无备注。 */
  void unfreezeAllUndescribedRequested();
  /** D378 ★B：导出冻且有组行。 */
  void exportFrozenGroupedRowsOnlyRequested();
  /** D379 ★B：导出未冻有组行。 */
  void exportUnfrozenGroupedRowsOnlyRequested();
  /** D380 ★B：复制冻且无组行。 */
  void copyFrozenUngroupedRowsOnlyRequested();
  /** D381 ★B：复制未冻无组行。 */
  void copyUnfrozenUngroupedRowsOnlyRequested();
  /** D382 ★B：删除冻且有指针。 */
  void removeFrozenPointerRequested();
  /** D383 ★B：删除未冻无指针。 */
  void removeUnfrozenNonPointerRequested();
  /** D384 ★B：删除有组有备注。 */
  void removeGroupedDescribedRequested();
  /** D385 ★B：删除无组无备注。 */
  void removeUngroupedUndescribedRequested();
  /** D386 ★B：有组统一备注。 */
  void setGroupedDescriptionGdescRequested();
  /** D387 ★B：无组统一备注。 */
  void setUngroupedDescriptionUgdescRequested();
  /** D388 ★B：有备注统一分组。 */
  void setDescribedGroupDgrpRequested();
  /** D389 ★B：无备注统一分组。 */
  void setUndescribedGroupNdgrpRequested();
  /** D402 ★B */
  void removeFrozenDescribedRequested();
  /** D403 ★B */
  void removeUnfrozenUndescribedRequested();
  /** D404 ★B */
  void removeFrozenGroupedRequested();
  /** D405 ★B */
  void removeUnfrozenUngroupedRequested();
  /** D406 ★B */
  void removePointerDescribedRequested();
  /** D407 ★B */
  void removeNonPointerUndescribedRequested();
  /** D408 ★B */
  void setFrozenDescriptionFdescRequested();
  /** D409 ★B */
  void setUnfrozenDescriptionUfdescRequested();
  /** D410 ★B */
  void setFrozenGroupFgrpRequested();
  /** D411 ★B */
  void setUnfrozenGroupUfgrpRequested();
  /** D412 ★B */
  void clearFrozenDescriptionsRequested();
  /** D413 ★B */
  void clearUnfrozenGroupsRequested();
  /** D414 ★B */
  void removePointerGroupedRequested();
  /** D415 ★B */
  void removeNonPointerUngroupedRequested();
  /** D416 ★B */
  void exportFrozenDescribedRowsOnly2Requested();
  /** D417 ★B */
  void copyUnfrozenUndescribedRowsOnlyRequested();
  /** D418 ★B */
  void exportFrozenGroupedAddressesOnly2Requested();
  /** D419 ★B */
  void copyUnfrozenUngroupedAddressesOnly2Requested();
  /** D420 ★B */
  void setNonPointerDescriptionNpdescRequested();
  /** D421 ★B */
  void setPointerGroupPg2Requested();
  /** D422 ★B */
  void freezeAllGroupedDescribedRequested();
  /** D423 ★B */
  void unfreezeAllUngroupedUndescribedRequested();
  void setFrozenGroupedDescriptionFgdescRequested();
  void setUnfrozenUngroupedDescriptionUfugdescRequested();
  void setFrozenDescribedGroupFddgrpRequested();
  void setUnfrozenUndescribedGroupUfndgrpRequested();
  void clearPointerDescriptionsOnly2Requested();
  void clearNonPointerDescriptionsOnly2Requested();
  void clearPointerGroupsOnly2Requested();
  void clearNonPointerGroupsOnly2Requested();
  void setPointerGroupedDescriptionPgdescRequested();
  void setNonPointerUngroupedDescriptionNpugdescRequested();
  void setPointerDescribedGroupPddgrpRequested();
  void setNonPointerUndescribedGroupNpndgrpRequested();
  void exportFrozenUngroupedRowsOnly2Requested();
  void copyUnfrozenDescribedRowsOnly2Requested();
  void exportFrozenUndescribedAddressesOnly2Requested();
  void copyUnfrozenGroupedAddressesOnly3Requested();
  void freezeAllPointerDescribedRequested();
  void unfreezeAllNonPointerUndescribedRequested();
  void removeFrozenUndescribedRequested();
  void removeUnfrozenDescribedRequested();
  void removeFrozenUngroupedRequested();
  void removeUnfrozenGroupedRequested();
  void exportFrozenPointerRowsOnly2Requested();
  void copyUnfrozenNonPointerRowsOnlyRequested();

  // D462–D491 ★B signals
  void setFrozenUngroupedDescriptionFugdescRequested();
  void setUnfrozenGroupedDescriptionUfgdescRequested();
  void setFrozenUndescribedGroupFndgrpRequested();
  void setUnfrozenDescribedGroupUfddgrpRequested();
  void setPointerUngroupedDescriptionPugdescRequested();
  void setNonPointerGroupedDescriptionNpgdescRequested();
  void setPointerUndescribedGroupPndgrpRequested();
  void setNonPointerDescribedGroupNpddgrpRequested();
  void clearFrozenGroupedDescriptionsRequested();
  void clearUnfrozenUngroupedDescriptionsRequested();
  void clearFrozenDescribedGroupsRequested();
  void clearUnfrozenUndescribedGroupsRequested();
  void clearPointerGroupedDescriptionsRequested();
  void clearNonPointerUngroupedDescriptionsRequested();
  void clearPointerDescribedGroupsRequested();
  void clearNonPointerUndescribedGroupsRequested();
  void removePointerUndescribedRequested();
  void removeNonPointerDescribedRequested();
  void removePointerUngroupedRequested();
  void removeNonPointerGroupedRequested();
  void exportFrozenGroupedRowsOnly2Requested();
  void copyUnfrozenUngroupedRowsOnly2Requested();
  void exportFrozenDescribedAddressesOnly2Requested();
  void copyUnfrozenPointerRowsOnly2Requested();
  void freezeAllUngroupedUndescribedOnly2Requested();
  void unfreezeAllGroupedDescribedOnly2Requested();

  // D492–D541 ★B signals
  void freezeAllGroupedUndescribedRequested();
  void unfreezeAllUngroupedDescribedRequested();
  void freezeAllPointerUngroupedRequested();
  void unfreezeAllNonPointerGroupedRequested();
  void freezeAllPointerUndescribedRequested();
  void unfreezeAllNonPointerDescribedRequested();
  void removeFrozenPointerOnly2Requested();
  void removeUnfrozenNonPointerOnly2Requested();
  void removeFrozenNonPointerRequested();
  void removeUnfrozenPointerRequested();
  void setGroupedDescriptionGdesc2Requested();
  void setUngroupedDescriptionUgdesc2Requested();
  void setDescribedGroupDdgrpRequested();
  void setUndescribedGroupNdgrp2Requested();
  void setFrozenDescriptionFdesc2Requested();
  void setUnfrozenDescriptionUfdesc2Requested();
  void setFrozenGroupFgrp2Requested();
  void setUnfrozenGroupUfgrp2Requested();
  void clearGroupedDescriptionsRequested();
  void clearUngroupedDescriptionsRequested();
  void clearDescribedGroupsRequested();
  void clearUndescribedGroupsRequested();
  void removeGroupedDescribedOnly2Requested();
  void removeUngroupedUndescribedOnly2Requested();
  void removeGroupedUndescribedRequested();
  void removeUngroupedDescribedRequested();
  void exportFrozenGroupedAddressesOnly3Requested();
  void copyUnfrozenUngroupedAddressesOnly3Requested();
  void exportFrozenDescribedRowsOnly3Requested();
  void copyUnfrozenUndescribedRowsOnly3Requested();
  void exportPointerGroupedRowsOnlyRequested();
  void copyNonPointerUngroupedRowsOnlyRequested();
  void exportPointerDescribedAddressesOnlyRequested();
  void copyNonPointerUndescribedAddressesOnlyRequested();


  
  // D542–D621 ★B signals
  void nlD542BRequested();
  void nlD543BRequested();
  void nlD544BRequested();
  void nlD545BRequested();
  void nlD546BRequested();
  void nlD547BRequested();
  void nlD548BRequested();
  void nlD549BRequested();
  void nlD550BRequested();
  void nlD551BRequested();
  void nlD552BRequested();
  void nlD553BRequested();
  void nlD554BRequested();
  void nlD555BRequested();
  void nlD556BRequested();
  void nlD557BRequested();
  void nlD558BRequested();
  void nlD559BRequested();
  void nlD560BRequested();
  void nlD561BRequested();
  void nlD562BRequested();
  void nlD563BRequested();
  void nlD564BRequested();
  void nlD565BRequested();
  void nlD566BRequested();
  void nlD567BRequested();
  void nlD568BRequested();
  void nlD569BRequested();
  void nlD570BRequested();
  void nlD571BRequested();
  void nlD572BRequested();
  void nlD573BRequested();
  void nlD574BRequested();
  void nlD575BRequested();
  void nlD576BRequested();
  void nlD577BRequested();
  void nlD578BRequested();
  void nlD579BRequested();
  void nlD580BRequested();
  void nlD581BRequested();
  void nlD582BRequested();
  void nlD583BRequested();
  void nlD584BRequested();
  void nlD585BRequested();
  void nlD586BRequested();
  void nlD587BRequested();
  void nlD588BRequested();
  void nlD589BRequested();
  void nlD590BRequested();
  void nlD591BRequested();
  void nlD592BRequested();
  void nlD593BRequested();
  void nlD594BRequested();
  void nlD595BRequested();
  void nlD596BRequested();
  void nlD597BRequested();
  void nlD598BRequested();
  void nlD599BRequested();
  void nlD600BRequested();
  void nlD601BRequested();
  void nlD602BRequested();

  // D622–D701 ★B signals
  void nlD622BRequested();
  void nlD623BRequested();
  void nlD624BRequested();
  void nlD625BRequested();
  void nlD626BRequested();
  void nlD627BRequested();
  void nlD628BRequested();
  void nlD629BRequested();
  void nlD630BRequested();
  void nlD631BRequested();
  void nlD632BRequested();
  void nlD633BRequested();
  void nlD634BRequested();
  void nlD635BRequested();
  void nlD636BRequested();
  void nlD637BRequested();
  void nlD638BRequested();
  void nlD639BRequested();
  void nlD640BRequested();
  void nlD641BRequested();
  void nlD642BRequested();
  void nlD643BRequested();
  void nlD644BRequested();
  void nlD645BRequested();
  void nlD646BRequested();
  void nlD647BRequested();
  void nlD648BRequested();
  void nlD649BRequested();
  void nlD650BRequested();
  void nlD651BRequested();
  void nlD652BRequested();
  void nlD653BRequested();
  void nlD654BRequested();
  void nlD655BRequested();
  void nlD656BRequested();
  void nlD657BRequested();
  void nlD658BRequested();
  void nlD659BRequested();
  void nlD660BRequested();
  void nlD661BRequested();
  void nlD662BRequested();
  void nlD663BRequested();
  void nlD664BRequested();
  void nlD665BRequested();
  void nlD666BRequested();
  void nlD667BRequested();
  void nlD668BRequested();
  void nlD669BRequested();
  void nlD670BRequested();
  void nlD671BRequested();
  void nlD672BRequested();
  void nlD673BRequested();
  void nlD674BRequested();
  void nlD675BRequested();
  void nlD676BRequested();
  void nlD677BRequested();
  void nlD678BRequested();
  void nlD679BRequested();
  void nlD680BRequested();
  void nlD681BRequested();
  void nlD682BRequested();
  void nlD683BRequested();
  void nlD684BRequested();
  void nlD685BRequested();
  void nlD686BRequested();

  // D702–D781 ★B signals
  void nlD702BRequested();
  void nlD703BRequested();
  void nlD704BRequested();
  void nlD705BRequested();
  void nlD706BRequested();
  void nlD707BRequested();
  void nlD708BRequested();
  void nlD709BRequested();
  void nlD710BRequested();
  void nlD711BRequested();
  void nlD712BRequested();
  void nlD713BRequested();
  void nlD714BRequested();
  void nlD715BRequested();
  void nlD716BRequested();
  void nlD717BRequested();
  void nlD718BRequested();
  void nlD719BRequested();
  void nlD720BRequested();
  void nlD721BRequested();
  void nlD722BRequested();
  void nlD723BRequested();
  void nlD724BRequested();
  void nlD725BRequested();
  void nlD726BRequested();
  void nlD727BRequested();
  void nlD728BRequested();
  void nlD729BRequested();
  void nlD730BRequested();
  void nlD731BRequested();
  void nlD732BRequested();
  void nlD733BRequested();
  void nlD734BRequested();
  void nlD735BRequested();
  void nlD736BRequested();
  void nlD737BRequested();
  void nlD738BRequested();
  void nlD739BRequested();
  void nlD740BRequested();
  void nlD741BRequested();
  void nlD742BRequested();
  void nlD743BRequested();
  void nlD744BRequested();
  void nlD745BRequested();
  void nlD746BRequested();
  void nlD747BRequested();
  void nlD748BRequested();
  void nlD749BRequested();
  void nlD750BRequested();
  void nlD751BRequested();
  void nlD752BRequested();
  void nlD753BRequested();
  void nlD754BRequested();
  void nlD755BRequested();
  void nlD756BRequested();
  void nlD757BRequested();
  void nlD758BRequested();
  void nlD759BRequested();
  void nlD760BRequested();
  void nlD761BRequested();
  void nlD762BRequested();
  void nlD763BRequested();
  void nlD764BRequested();
  void nlD765BRequested();
  void nlD766BRequested();

  // D782–D861 ★B signals
  void nlD782BRequested();
  void nlD783BRequested();
  void nlD784BRequested();
  void nlD785BRequested();
  void nlD786BRequested();
  void nlD787BRequested();
  void nlD788BRequested();
  void nlD789BRequested();
  void nlD790BRequested();
  void nlD791BRequested();
  void nlD792BRequested();
  void nlD793BRequested();
  void nlD794BRequested();
  void nlD795BRequested();
  void nlD796BRequested();
  void nlD797BRequested();
  void nlD798BRequested();
  void nlD799BRequested();
  void nlD800BRequested();
  void nlD801BRequested();
  void nlD802BRequested();
  void nlD803BRequested();
  void nlD804BRequested();
  void nlD805BRequested();
  void nlD806BRequested();
  void nlD807BRequested();
  void nlD808BRequested();
  void nlD809BRequested();
  void nlD810BRequested();
  void nlD811BRequested();
  void nlD812BRequested();
  void nlD813BRequested();
  void nlD814BRequested();
  void nlD815BRequested();
  void nlD816BRequested();
  void nlD817BRequested();
  void nlD818BRequested();
  void nlD819BRequested();
  void nlD820BRequested();
  void nlD821BRequested();
  void nlD822BRequested();
  void nlD823BRequested();
  void nlD824BRequested();
  void nlD825BRequested();
  void nlD826BRequested();
  void nlD827BRequested();
  void nlD828BRequested();
  void nlD829BRequested();
  void nlD830BRequested();
  void nlD831BRequested();
  void nlD832BRequested();
  void nlD833BRequested();
  void nlD834BRequested();
  void nlD835BRequested();
  void nlD836BRequested();
  void nlD837BRequested();
  void nlD838BRequested();
  void nlD839BRequested();
  void nlD840BRequested();
  void nlD841BRequested();
  void nlD842BRequested();
  void nlD843BRequested();
  void nlD844BRequested();
  void nlD845BRequested();
  void nlD846BRequested();

  // D862–D961 ★B signals
  void nlD862BRequested();
  void nlD863BRequested();
  void nlD864BRequested();
  void nlD865BRequested();
  void nlD866BRequested();
  void nlD867BRequested();
  void nlD868BRequested();
  void nlD869BRequested();
  void nlD870BRequested();
  void nlD871BRequested();
  void nlD872BRequested();
  void nlD873BRequested();
  void nlD874BRequested();
  void nlD875BRequested();
  void nlD876BRequested();
  void nlD877BRequested();
  void nlD878BRequested();
  void nlD879BRequested();
  void nlD880BRequested();
  void nlD881BRequested();
  void nlD882BRequested();
  void nlD883BRequested();
  void nlD884BRequested();
  void nlD885BRequested();
  void nlD886BRequested();
  void nlD887BRequested();
  void nlD888BRequested();
  void nlD889BRequested();
  void nlD890BRequested();
  void nlD891BRequested();
  void nlD892BRequested();
  void nlD893BRequested();
  void nlD894BRequested();
  void nlD895BRequested();
  void nlD896BRequested();
  void nlD897BRequested();
  void nlD898BRequested();
  void nlD899BRequested();
  void nlD900BRequested();
  void nlD901BRequested();
  void nlD902BRequested();
  void nlD903BRequested();
  void nlD904BRequested();
  void nlD905BRequested();
  void nlD906BRequested();
  void nlD907BRequested();
  void nlD908BRequested();
  void nlD909BRequested();
  void nlD910BRequested();
  void nlD911BRequested();
  void nlD912BRequested();
  void nlD913BRequested();
  void nlD914BRequested();
  void nlD915BRequested();
  void nlD916BRequested();
  void nlD917BRequested();
  void nlD918BRequested();
  void nlD919BRequested();
  void nlD920BRequested();
  void nlD921BRequested();
  void nlD922BRequested();
  void nlD923BRequested();
  void nlD924BRequested();
  void nlD925BRequested();
  void nlD926BRequested();

  // D962–D1161 ★B signals
  void nlD962BRequested();
  void nlD963BRequested();
  void nlD964BRequested();
  void nlD965BRequested();
  void nlD966BRequested();
  void nlD967BRequested();
  void nlD968BRequested();
  void nlD969BRequested();
  void nlD970BRequested();
  void nlD971BRequested();
  void nlD972BRequested();
  void nlD973BRequested();
  void nlD974BRequested();
  void nlD975BRequested();
  void nlD976BRequested();
  void nlD977BRequested();
  void nlD978BRequested();
  void nlD979BRequested();
  void nlD980BRequested();
  void nlD981BRequested();
  void nlD982BRequested();
  void nlD983BRequested();
  void nlD984BRequested();
  void nlD985BRequested();
  void nlD986BRequested();
  void nlD987BRequested();
  void nlD988BRequested();
  void nlD989BRequested();
  void nlD990BRequested();
  void nlD991BRequested();
  void nlD992BRequested();
  void nlD993BRequested();
  void nlD994BRequested();
  void nlD995BRequested();
  void nlD996BRequested();
  void nlD997BRequested();
  void nlD998BRequested();
  void nlD999BRequested();
  void nlD1000BRequested();
  void nlD1001BRequested();
  void nlD1002BRequested();
  void nlD1003BRequested();
  void nlD1004BRequested();
  void nlD1005BRequested();
  void nlD1006BRequested();
  void nlD1007BRequested();
  void nlD1008BRequested();
  void nlD1009BRequested();
  void nlD1010BRequested();
  void nlD1011BRequested();
  void nlD1012BRequested();
  void nlD1013BRequested();
  void nlD1014BRequested();
  void nlD1015BRequested();
  void nlD1016BRequested();
  void nlD1017BRequested();
  void nlD1018BRequested();
  void nlD1019BRequested();
  void nlD1020BRequested();
  void nlD1021BRequested();
  void nlD1022BRequested();
  void nlD1023BRequested();
  void nlD1024BRequested();
  void nlD1025BRequested();
  void nlD1026BRequested();

  // D1162–D1361 ★B signals
  void nlD1162BRequested();
  void nlD1163BRequested();
  void nlD1164BRequested();
  void nlD1165BRequested();
  void nlD1166BRequested();
  void nlD1167BRequested();
  void nlD1168BRequested();
  void nlD1169BRequested();
  void nlD1170BRequested();
  void nlD1171BRequested();
  void nlD1172BRequested();
  void nlD1173BRequested();
  void nlD1174BRequested();
  void nlD1175BRequested();
  void nlD1176BRequested();
  void nlD1177BRequested();
  void nlD1178BRequested();
  void nlD1179BRequested();
  void nlD1180BRequested();
  void nlD1181BRequested();
  void nlD1182BRequested();
  void nlD1183BRequested();
  void nlD1184BRequested();
  void nlD1185BRequested();
  void nlD1186BRequested();
  void nlD1187BRequested();
  void nlD1188BRequested();
  void nlD1189BRequested();
  void nlD1190BRequested();
  void nlD1191BRequested();
  void nlD1192BRequested();
  void nlD1193BRequested();
  void nlD1194BRequested();
  void nlD1195BRequested();
  void nlD1196BRequested();
  void nlD1197BRequested();
  void nlD1198BRequested();
  void nlD1199BRequested();
  void nlD1200BRequested();
  void nlD1201BRequested();
  void nlD1202BRequested();
  void nlD1203BRequested();
  void nlD1204BRequested();
  void nlD1205BRequested();
  void nlD1206BRequested();
  void nlD1207BRequested();
  void nlD1208BRequested();
  void nlD1209BRequested();
  void nlD1210BRequested();
  void nlD1211BRequested();
  void nlD1212BRequested();
  void nlD1213BRequested();
  void nlD1214BRequested();
  void nlD1215BRequested();
  void nlD1216BRequested();
  void nlD1217BRequested();
  void nlD1218BRequested();
  void nlD1219BRequested();
  void nlD1220BRequested();
  void nlD1221BRequested();
  void nlD1222BRequested();
  void nlD1223BRequested();
  void nlD1224BRequested();
  void nlD1225BRequested();
  void nlD1226BRequested();

  // D1362–D1661 ★B signals
  void nlD1362BRequested();
  void nlD1363BRequested();
  void nlD1364BRequested();
  void nlD1365BRequested();
  void nlD1366BRequested();
  void nlD1367BRequested();
  void nlD1368BRequested();
  void nlD1369BRequested();
  void nlD1370BRequested();
  void nlD1371BRequested();
  void nlD1372BRequested();
  void nlD1373BRequested();
  void nlD1374BRequested();
  void nlD1375BRequested();
  void nlD1376BRequested();
  void nlD1377BRequested();
  void nlD1378BRequested();
  void nlD1379BRequested();
  void nlD1380BRequested();
  void nlD1381BRequested();
  void nlD1382BRequested();
  void nlD1383BRequested();
  void nlD1384BRequested();
  void nlD1385BRequested();
  void nlD1386BRequested();
  void nlD1387BRequested();
  void nlD1388BRequested();
  void nlD1389BRequested();
  void nlD1390BRequested();
  void nlD1391BRequested();
  void nlD1392BRequested();
  void nlD1393BRequested();
  void nlD1394BRequested();
  void nlD1395BRequested();
  void nlD1396BRequested();
  void nlD1397BRequested();
  void nlD1398BRequested();
  void nlD1399BRequested();
  void nlD1400BRequested();
  void nlD1401BRequested();
  void nlD1402BRequested();
  void nlD1403BRequested();
  void nlD1404BRequested();
  void nlD1405BRequested();
  void nlD1406BRequested();
  void nlD1407BRequested();
  void nlD1408BRequested();
  void nlD1409BRequested();
  void nlD1410BRequested();
  void nlD1411BRequested();
  void nlD1412BRequested();
  void nlD1413BRequested();
  void nlD1414BRequested();
  void nlD1415BRequested();
  void nlD1416BRequested();
  void nlD1417BRequested();
  void nlD1418BRequested();
  void nlD1419BRequested();
  void nlD1420BRequested();
  void nlD1421BRequested();
  void nlD1422BRequested();
  void nlD1423BRequested();
  void nlD1424BRequested();
  void nlD1425BRequested();
  void nlD1426BRequested();

  // D1662–D2161 ★B signals
  void nlD1662BRequested();
  void nlD1663BRequested();
  void nlD1664BRequested();
  void nlD1665BRequested();
  void nlD1666BRequested();
  void nlD1667BRequested();
  void nlD1668BRequested();
  void nlD1669BRequested();
  void nlD1670BRequested();
  void nlD1671BRequested();
  void nlD1672BRequested();
  void nlD1673BRequested();
  void nlD1674BRequested();
  void nlD1675BRequested();
  void nlD1676BRequested();
  void nlD1677BRequested();
  void nlD1678BRequested();
  void nlD1679BRequested();
  void nlD1680BRequested();
  void nlD1681BRequested();
  void nlD1682BRequested();
  void nlD1683BRequested();
  void nlD1684BRequested();
  void nlD1685BRequested();
  void nlD1686BRequested();
  void nlD1687BRequested();
  void nlD1688BRequested();
  void nlD1689BRequested();
  void nlD1690BRequested();
  void nlD1691BRequested();
  void nlD1692BRequested();
  void nlD1693BRequested();
  void nlD1694BRequested();
  void nlD1695BRequested();
  void nlD1696BRequested();
  void nlD1697BRequested();
  void nlD1698BRequested();
  void nlD1699BRequested();
  void nlD1700BRequested();
  void nlD1701BRequested();
  void nlD1702BRequested();
  void nlD1703BRequested();
  void nlD1704BRequested();
  void nlD1705BRequested();
  void nlD1706BRequested();
  void nlD1707BRequested();
  void nlD1708BRequested();
  void nlD1709BRequested();
  void nlD1710BRequested();
  void nlD1711BRequested();
  void nlD1712BRequested();
  void nlD1713BRequested();
  void nlD1714BRequested();
  void nlD1715BRequested();
  void nlD1716BRequested();
  void nlD1717BRequested();
  void nlD1718BRequested();
  void nlD1719BRequested();
  void nlD1720BRequested();
  void nlD1721BRequested();
  void nlD1722BRequested();
  void nlD1723BRequested();
  void nlD1724BRequested();
  void nlD1725BRequested();
  void nlD1726BRequested();
/** D390 ★B：导出冻且有指针址Ⅱ。 */
  void exportFrozenPointerAddressesOnly2Requested();
  /** D391 ★B：导出未冻无指针址。 */
  void exportUnfrozenNonPointerAddressesOnlyRequested();
  /** D392 ★B：复制冻且无组址Ⅱ。 */
  void copyFrozenUngroupedAddressesOnly2Requested();
  /** D393 ★B：复制未冻有组址。 */
  void copyUnfrozenGroupedAddressesOnlyRequested();
  /** D157 ★B：复制冻结且有分组行有效址。 */
  void copyFrozenGroupedAddressesRequested();
  /** D159 ★B：复制冻结且有备注行有效址。 */
  void copyFrozenDescribedAddressesRequested();
  /** D161 ★B：复制未冻且有分组行有效址。 */
  void copyUnfrozenGroupedAddressesRequested();
  /** D163 ★B：复制未冻且有备注行有效址。 */
  void copyUnfrozenDescribedAddressesRequested();
  /** D166 ★B：复制冻结且为指针基行有效址。 */
  void copyFrozenPointerAddressesRequested();
  /** D168 ★B：复制未冻且为指针基行有效址。 */
  void copyUnfrozenPointerAddressesRequested();
  /** D170 ★B：复制有分组且为指针基行有效址。 */
  void copyGroupedPointerAddressesRequested();
  /** D172 ★B：复制有备注且为指针基行有效址。 */
  void copyDescribedPointerAddressesRequested();
  /** D174 ★B：复制无分组且为指针基行有效址。 */
  void copyUngroupedPointerAddressesRequested();
  /** D176 ★B：导出有分组且为指针基表行。 */
  void exportGroupedPointerRowsRequested();
  /** D177 ★B：导出无分组且为指针基表行。 */
  void exportUngroupedPointerRowsRequested();
  /** D178 ★B：导出有备注且为指针基表行。 */
  void exportDescribedPointerRowsRequested();
  /** D179 ★B：导出冻结且为指针基表行。 */
  void exportFrozenPointerRowsRequested();
  /** D180 ★B：导出未冻且为指针基表行。 */
  void exportUnfrozenPointerRowsRequested();
  /** D181 ★B：导出冻结且有分组表行。 */
  void exportFrozenGroupedRowsRequested();
  /** D182 ★B：导出冻结且有备注表行。 */
  void exportFrozenDescribedRowsRequested();
  /** D183 ★B：导出未冻且有分组表行。 */
  void exportUnfrozenGroupedRowsRequested();
  /** D184 ★B：导出未冻且有备注表行。 */
  void exportUnfrozenDescribedRowsRequested();
  /** D185 ★B：导出未冻且无分组表行。 */
  void exportUnfrozenUngroupedRowsRequested();
  /** D186 ★B：导出冻结且无分组表行。 */
  void exportFrozenUngroupedRowsRequested();
  /** D187 ★B：导出未冻且无备注表行。 */
  void exportUnfrozenUndescribedRowsRequested();
  /** D188 ★B：导出冻结且无备注表行。 */
  void exportFrozenUndescribedRowsRequested();
  /** D189 ★B：复制未冻且无备注有效址。 */
  void copyUnfrozenUndescribedAddressesRequested();
  /** D190 ★B：复制冻结且无备注有效址。 */
  void copyFrozenUndescribedAddressesRequested();
  /** D191 ★B：复制未冻且无分组有效址。 */
  void copyUnfrozenUngroupedAddressesRequested();
  /** D192 ★B：复制冻结且无分组有效址。 */
  void copyFrozenUngroupedAddressesRequested();
  /** D193 ★B：导出未冻且无指针表行。 */
  void exportUnfrozenNonPointerRowsRequested();
  /** D194 ★B：导出冻结且无指针表行。 */
  void exportFrozenNonPointerRowsRequested();
  /** D203 ★B：导出有备注且无指针表行。 */
  void exportDescribedNonPointerRowsRequested();
  /** D204 ★B：导出无备注且无指针表行。 */
  void exportUndescribedNonPointerRowsRequested();
  /** D205 ★B：复制有备注且无指针有效址。 */
  void copyDescribedNonPointerAddressesRequested();
  /** D206 ★B：复制无备注且无指针有效址。 */
  void copyUndescribedNonPointerAddressesRequested();
  /** D207 ★B：导出无组且无指针表行。 */
  void exportUngroupedNonPointerRowsRequested();
  /** D208 ★B：导出有组且无指针表行。 */
  void exportGroupedNonPointerRowsRequested();
  /** D209 ★B：复制无组且无指针有效址。 */
  void copyUngroupedNonPointerAddressesRequested();
  /** D210 ★B：复制有组且无指针有效址。 */
  void copyGroupedNonPointerAddressesRequested();
  /** D212 ★B：复制无备注且有指针有效址。 */
  void copyUndescribedPointerAddressesRequested();
  /** D213 ★B：导出无备注且有指针表行。 */
  void exportUndescribedPointerRowsRequested();
  /** D195 ★B：复制未冻且无指针有效址。 */
  void copyUnfrozenNonPointerAddressesRequested();
  /** D196 ★B：复制冻结且无指针有效址。 */
  void copyFrozenNonPointerAddressesRequested();
  /** D71 ★A：表存盘/加载。 */
  void tableSaveRequested();
  void tableLoadRequested();
  /** D73 ★B：设分组。 */
  void tableGroupRequested(int index, const QString& group);
  /** D96 ★B：设备注。 */
  void tableDescriptionRequested(int index, const QString& description);
  /** D80 ★B：折叠/展开分组（空=未分组哨兵）。 */
  void tableToggleGroupRequested(const QString& group);
  /** D92 ★A：挂一级子项（父下标 + 偏移）。 */
  void tableChildRequested(int parentIndex, qint64 offset);
  /** D93 ★A：指针基开关 / 跟随刷新。 */
  void tablePointerBaseRequested(int index, bool on);
  void tablePointerFollowRequested(int parentIndex);

public slots:
  void setScanRunning(bool running);
  void setNextScanEnabled(bool enabled);
  void setResultsStub(const QStringList& rows);
  /** G-T3-WALK：选中第一条可见结果。 */
  void focusFirstResult();
  /** R-594：AOB 扫完状态条命中+限模块提示。 */
  void setAobHitHint(int hitCount, const QString& moduleName);
  /** D77：texts 含组头；rowIndices 组头=-1，否则为表下标。 */
  void setAddressTableRows(const QStringList& displayRows, const QVector<int>& rowIndices = {});
  /** R-511：当前过滤可见的真实表下标（去重；不含组头）。 */
  QVector<int> visibleTableRowIndices() const;
  /** R-515：刷值状态标签。 */
  void setTableRefreshStatus(int ok, int fail, int changed);
  /** D80 ★A：Float/Double 舍入比较。 */
  bool floatRounded() const;
  /** D91 ★A：位数窗 1–8（未勾舍入时忽略）。 */
  int floatDigits() const;

private:
  bool parseResultLine(const QString& line, quint64* address, quint64* value) const;
  /** D94：解析 `pN@0x… →+0x…→ …`；只取最外基址与第一跳偏移。 */
  bool parsePointerChainLine(const QString& line, quint64* base, qint64* offset,
                             quint64* target) const;
  /** D101：解析全段基址与偏移（p2/p3/p4）。 */
  bool parsePointerChainDeep(const QString& line, QVector<quint64>* bases, QVector<qint64>* offsets,
                             quint64* target) const;
  void refreshNextScanButton();
  void refreshValuePlaceholder();
  void refreshFloatRoundChrome();
  /** D98 ★B：按 filterEdit_ 重刷结果列表（不改源数据）。 */
  void applyResultsFilter();
  /** D102 ★B：按 tableFilterEdit_ 重刷地址表显示。 */
  void applyTableFilter();
  /** 当前选中对应真实表下标；组头/空返回 -1。 */
  int currentTableIndex() const;
  static QString groupNameFromHeader(const QString& text);
  bool eventFilter(QObject* watched, QEvent* event) override;
  void hidePageCommandChrome();
  void setupObjectContextMenus();
  void showTableFilterDialog();
  static void addMenuActionForButton(QMenu* menu, QPushButton* btn);

  QWidget* banner_ = nullptr;
  QPushButton* bannerAttach_ = nullptr;
  QWidget* scanActionBar_ = nullptr;     // G-UX-SCAN-BAR：专项扫 + 结果主操作
  QWidget* resultActionBar_ = nullptr;   // 结果列表下：入表 / 复制 / 跟到反汇
  QWidget* hiddenChromeHost_ = nullptr;
  QWidget* tableFilterHost_ = nullptr;
  QWidget* tableSuiteBar_ = nullptr;
  QMenu* tableArchiveMenu_ = nullptr;
  QPushButton* pointerScanBtn_ = nullptr;
  QPushButton* aobScanBtn_ = nullptr;
  QPushButton* stringScanBtn_ = nullptr;
  QPushButton* thinAaBtn_ = nullptr;
  QPushButton* clearResultsBtn_ = nullptr;
  QPushButton* exportResultsBtn_ = nullptr;
  QPushButton* resultStatsBtn_ = nullptr;
  QComboBox* widthBox_ = nullptr;
  QComboBox* firstModeBox_ = nullptr;
  QComboBox* nextModeBox_ = nullptr;
  QCheckBox* floatRoundBox_ = nullptr;
  QWidget* floatRoundHost_ = nullptr;
  QSpinBox* floatDigitsSpin_ = nullptr;
  QLineEdit* valueEdit_ = nullptr;
  QPushButton* scanBtn_ = nullptr;
  QPushButton* nextScanBtn_ = nullptr;
  QLabel* pathHint_ = nullptr;  // 教程条已藏；指针保留以免断菜单接线
  QLineEdit* resultsFilterEdit_ = nullptr;
  QCheckBox* resultsInvertFilterBox_ = nullptr;  // R-471
  QLabel* resultsCountLabel_ = nullptr;          // R-472
  QListWidget* results_ = nullptr;
  QStringList allResultRows_;  // D98：过滤源
  bool nextScanAllowed_ = false;
  QLineEdit* tableFilterEdit_ = nullptr;
  QCheckBox* tableFrozenOnlyBox_ = nullptr;      // D106 ★B
  QCheckBox* tableUnfrozenOnlyBox_ = nullptr;    // D149 ★B
  QCheckBox* tableUngroupedOnlyBox_ = nullptr;   // D144 ★B
  QCheckBox* tableDescribedOnlyBox_ = nullptr;     // D146 ★B
  QCheckBox* tableUndescribedOnlyBox_ = nullptr;   // D151 ★B
  QCheckBox* tableGroupedOnlyBox_ = nullptr;       // D148 ★B
  QCheckBox* tablePtrOnlyBox_ = nullptr;                 // D158 ★B
  QCheckBox* tableNonPointerOnlyBox_ = nullptr;          // D254 ★B
  QCheckBox* tableFrozenGroupedOnlyBox_ = nullptr;       // D160 ★B
  QCheckBox* tableFrozenDescribedOnlyBox_ = nullptr;     // D162 ★B
  QCheckBox* tableFrozenUndescribedOnlyBox_ = nullptr;   // D214 ★B
  QCheckBox* tableFrozenUngroupedOnlyBox_ = nullptr;     // D216 ★B
  QCheckBox* tableUnfrozenUngroupedOnlyBox_ = nullptr;   // D217 ★B
  QCheckBox* tableUnfrozenGroupedOnlyBox_ = nullptr;     // D164 ★B
  QCheckBox* tableUnfrozenDescribedOnlyBox_ = nullptr;   // D165 ★B
  QCheckBox* tableUnfrozenUndescribedOnlyBox_ = nullptr; // D215 ★B
  QCheckBox* tableDescribedGroupedOnlyBox_ = nullptr;      // D218 ★B
  QCheckBox* tableUndescribedGroupedOnlyBox_ = nullptr;    // D219 ★B
  QCheckBox* tableDescribedUngroupedOnlyBox_ = nullptr;      // D220 ★B
  QCheckBox* tableUndescribedUngroupedOnlyBox_ = nullptr;    // D221 ★B
  QCheckBox* tableFrozenPointerOnlyBox_ = nullptr;           // D167 ★B
  QCheckBox* tableUnfrozenPointerOnlyBox_ = nullptr;     // D169 ★B
  QCheckBox* tableUnfrozenNonPointerOnlyBox_ = nullptr;  // D197 ★B
  QCheckBox* tableFrozenNonPointerOnlyBox_ = nullptr;    // D198 ★B
  QCheckBox* tableGroupedPointerOnlyBox_ = nullptr;      // D171 ★B
  QCheckBox* tableDescribedPointerOnlyBox_ = nullptr;    // D173 ★B
  QCheckBox* tableUndescribedPointerOnlyBox_ = nullptr;  // D211 ★B
  QCheckBox* tableUngroupedPointerOnlyBox_ = nullptr;    // D175 ★B
  QCheckBox* tableUngroupedNonPointerOnlyBox_ = nullptr; // D199 ★B
  QCheckBox* tableGroupedNonPointerOnlyBox_ = nullptr;   // D200 ★B
  QCheckBox* tableDescribedNonPointerOnlyBox_ = nullptr; // D201 ★B
  QCheckBox* tableUndescribedNonPointerOnlyBox_ = nullptr; // D202 ★B
  QListWidget* addressTable_ = nullptr;
  QStringList allTableTexts_;     // D102：过滤源
  QVector<int> allTableIndices_;  // D102：与 texts 对齐
  QLineEdit* tableValueEdit_ = nullptr;
  QPushButton* tableWriteBtn_ = nullptr;
  QPushButton* tableFreezeBtn_ = nullptr;
  QPushButton* tableRemoveBtn_ = nullptr;
  QLabel* tableRefreshStatusLabel_ = nullptr;  // R-515
  QLabel* status_ = nullptr;
  bool scanRunning_ = false;
  int dragSourceIndex_ = -1;  // D81：拖拽改组源行
};
