#pragma once

#include <QColor>
#include <QString>

class QAbstractScrollArea;
class QApplication;
class QGraphicsView;
class QWidget;

/**
 * NovusDbg / x64dbg「coder_night」→ NovusLab Qt 壳。
 * 色值对齐 MyAgents coder-night-theme/palette.md（与 bin/themes/coder_night/style.ini）。
 */
namespace CoderNight {

QColor editorBg();
QColor panelBg();
QColor floatBg();
QColor rowBg();
QColor border();
QColor fg();
QColor fgDim();
QColor disabled();

QColor selectionBg();
QColor cipBg();
QColor cipFg();
QColor breakpointBg();
QColor focusBg();  // 跟跳 ◇：略浅于 CIP 的选中蓝

QColor keyword();
QColor stringGreen();
QColor numberPurple();
QColor numberBright();
QColor functionWarm();
QColor parameterGold();
QColor fieldCyan();
QColor retPink();
QColor jccBlue();
QColor jmpBlue();
QColor annotationYellow();
QColor dimAddr();
QColor dimNop();
QColor separator();

QColor regRead();
QColor regWrite();
QColor regReadWrite();
QColor regChanged();
/** 寄存器行 ExtraSelection 底色（暗底可叠亮字；勿直接用上面的语法色当底）。 */
QColor regReadBg();
QColor regWriteBg();
QColor regReadWriteBg();
QColor regChangedBg();

/** 内存图分区行字色（可执行青 / 可写暖 / 只读绿 / 其余淡）。 */
QColor memoryMapProtectFg(const QString& row);

/** Fusion + QPalette + 嵌入 QSS；启动时调一次。 */
void applyToApplication(QApplication* app);
/** 给等宽面板（反汇/寄存器/日志）套 mono 字体。 */
void applyMonoFont(QWidget* w, int pointSize = 12);
/** QSettings 字号（8–28）；键如 disasm/fontPt、regs/fontPt。 */
int loadFontPt(const QString& key, int defaultPt = 11);
void saveFontPt(const QString& key, int pointSize);
/**
 * Ctrl+滚轮缩放等宽字号并写回 settingsKey。装在 area->viewport()；filter 归 area 管。
 * 已有其它 Ctrl+滚轮逻辑的控件勿重复装。
 */
void installCtrlWheelFontZoom(QAbstractScrollArea* area, const QString& settingsKey,
                              int defaultPt = 11);
/** 画布缩放（滚轮缩放的 QGraphicsView）；键如 graph/viewScale。 */
qreal loadViewScale(const QString& key, qreal defaultScale = 1.0);
void saveViewScale(const QString& key, qreal scale);
void applyViewScale(QGraphicsView* view, qreal scale);
/**
 * 提示/脚注文案色（青或淡字）。禁止 palette(mid)——在 coder_night 里 mid=边框灰，暗底看不见。
 */
QString tipLabelStyleSheet();
void applyTipStyle(QWidget* w);

/** 从反汇行抽助记符色（整行着色用；CIP/焦点行仍由状态底色接管）。 */
QColor mnemonicColorForDisasmLine(const QString& displayLine);

QString themeBrief();

}  // namespace CoderNight
