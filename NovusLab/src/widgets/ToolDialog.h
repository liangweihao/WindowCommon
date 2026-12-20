#pragma once

#include <QDialog>
#include <QWidget>

/**
 * 非模态、可独立拖出的工具窗（勿用页面 this 当 parent，否则像嵌在页里）。
 * 打开后须 `show()` / `raise()`，**禁止 `exec()`**——否则变成模态挡主窗，不算独立窗。
 * 内容工具窗一律同族：设置 / 伪代码 / CFG / 调用栈 / MapDump / Source / 旁观 /
 * 模块函数包 / Trace / Notes·书签·标签·Watches / 地址列表 / SEH / 技巧 /
 * 附加进程 / 薄 AA / 汇编 / 调试事件 / 地址表过滤 … — **禁止 `exec()`**。
 * （系统 QFileDialog / QInputDialog / QMessageBox 仍可模态。）
 */
inline QDialog* makeIndependentDialog(QWidget* host, const QString& title) {
  QWidget* owner = host ? host->window() : nullptr;
  auto* dlg = new QDialog(owner);
  dlg->setAttribute(Qt::WA_DeleteOnClose);
  dlg->setWindowTitle(title);
  dlg->setWindowModality(Qt::NonModal);
  dlg->setWindowFlags(Qt::Window | Qt::WindowCloseButtonHint | Qt::WindowMinMaxButtonsHint);
  return dlg;
}
