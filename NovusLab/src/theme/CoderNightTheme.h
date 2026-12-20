#pragma once

#include <QColor>
#include <QString>

class QApplication;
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

/** Fusion + QPalette + 嵌入 QSS；启动时调一次。 */
void applyToApplication(QApplication* app);
/** 给等宽面板（反汇/寄存器/日志）套 mono 字体。 */
void applyMonoFont(QWidget* w, int pointSize = 12);

/** 从反汇行抽助记符色（整行着色用；CIP/焦点行仍由状态底色接管）。 */
QColor mnemonicColorForDisasmLine(const QString& displayLine);

QString themeBrief();

}  // namespace CoderNight
