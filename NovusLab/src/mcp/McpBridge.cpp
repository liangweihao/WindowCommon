#include "mcp/McpBridge.h"

#include "backend/AddressTableClient.h"
#include "backend/DebugBackendClient.h"
#include "backend/ScanWorkerClient.h"

#include <QEventLoop>
#include <QMetaObject>
#include <QStringList>
#include <QTimer>
#include <QVector>
#include <QtGlobal>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#endif

namespace {

QString hexOf(quint64 v) {
  return QStringLiteral("0x%1").arg(v, 0, 16);
}

QByteArray appendNewline(QByteArray body) {
  if (!body.endsWith('\n')) body.append('\n');
  return body;
}

}  // namespace

McpBridge::McpBridge(DebugBackendClient* backend, ScanWorkerClient* scan,
                     AddressTableClient* table, QObject* parent)
    : QObject(parent), backend_(backend), scan_(scan), table_(table) {}

McpBridge::~McpBridge() { stop(); }

bool McpBridge::start(quint16 port) {
  if (listening_.load()) return true;
  if (!backend_) {
    emit log(QStringLiteral("MCP：无 DebugBackend，未开桥"));
    return false;
  }

#ifdef _WIN32
  WSADATA wsa{};
  if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
    emit log(QStringLiteral("MCP：WSAStartup 失败"));
    return false;
  }

  SOCKET listenSock = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (listenSock == INVALID_SOCKET) {
    emit log(QStringLiteral("MCP：socket 失败"));
    WSACleanup();
    return false;
  }

  BOOL reuse = TRUE;
  setsockopt(listenSock, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse),
             sizeof(reuse));

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

  if (::bind(listenSock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0 ||
      ::listen(listenSock, 8) != 0) {
    emit log(QStringLiteral("MCP：listen 127.0.0.1:%1 失败（端口占用？）").arg(port));
    closesocket(listenSock);
    WSACleanup();
    return false;
  }

  listenSock_ = static_cast<quintptr>(listenSock);
  port_.store(port);
  run_.store(true);
  listening_.store(true);
  thread_ = std::thread([this]() { acceptLoop(); });
  emit log(QStringLiteral("MCP：桥已开 127.0.0.1:%1（Cursor → novuslab_mcp.py）").arg(port));
  return true;
#else
  Q_UNUSED(port);
  emit log(QStringLiteral("MCP：仅 Windows 支持本机桥"));
  return false;
#endif
}

void McpBridge::stop() {
  if (!listening_.load() && !run_.load()) return;
  run_.store(false);
#ifdef _WIN32
  if (listenSock_ != 0) {
    closesocket(static_cast<SOCKET>(listenSock_));
    listenSock_ = 0;
  }
#endif
  if (thread_.joinable()) {
    if (thread_.get_id() != std::this_thread::get_id()) thread_.join();
  }
  listening_.store(false);
  port_.store(0);
#ifdef _WIN32
  WSACleanup();
#endif
}

void McpBridge::acceptLoop() {
#ifdef _WIN32
  SOCKET listenSock = static_cast<SOCKET>(listenSock_);
  while (run_.load()) {
    sockaddr_in clientAddr{};
    int clientLen = sizeof(clientAddr);
    SOCKET client = ::accept(listenSock, reinterpret_cast<sockaddr*>(&clientAddr), &clientLen);
    if (client == INVALID_SOCKET) {
      if (!run_.load()) break;
      continue;
    }

    QByteArray req;
    char buf[4096];
    while (req.indexOf('\n') < 0) {
      const int n = ::recv(client, buf, sizeof(buf), 0);
      if (n <= 0) break;
      req.append(buf, n);
      if (req.size() > 65536) break;
    }

    QByteArray reply = jsonErr(QStringLiteral("empty request"));
    const int nl = req.indexOf('\n');
    if (nl >= 0) {
      const QByteArray line = req.left(nl).trimmed();
      if (!line.isEmpty()) {
        const bool ok = QMetaObject::invokeMethod(
            this, "handleRequest", Qt::BlockingQueuedConnection, Q_RETURN_ARG(QByteArray, reply),
            Q_ARG(QByteArray, line));
        if (!ok) reply = jsonErr(QStringLiteral("GUI invoke failed (is NovusLab event loop alive?)"));
      }
    }

    const QByteArray out = appendNewline(reply);
    ::send(client, out.constData(), out.size(), 0);
    closesocket(client);
  }
#else
  (void)0;
#endif
}

QByteArray McpBridge::handleRequest(const QByteArray& line) {
  const QString req = QString::fromUtf8(line).trimmed();
  if (req.isEmpty()) return jsonErr(QStringLiteral("empty"));
  return dispatchOnGui(req);
}

QByteArray McpBridge::dispatchOnGui(const QString& req) {
  if (!backend_) return jsonErr(QStringLiteral("no backend"));

  const QStringList parts = req.split(QLatin1Char(' '), Qt::SkipEmptyParts);
  if (parts.isEmpty()) return jsonErr(QStringLiteral("empty"));
  const QString op = parts[0].toLower();

  if (op == QLatin1String("ping") || op == QLatin1String("hello")) {
    QVariantMap m;
    m.insert(QStringLiteral("bridge"), QStringLiteral("novuslab"));
    m.insert(QStringLiteral("wave"), QStringLiteral("C"));
    m.insert(QStringLiteral("port"), port_.load());
    m.insert(QStringLiteral("debugging"), backend_->isDebugging());
    m.insert(QStringLiteral("atGate"), backend_->isAtEventGate());
    m.insert(QStringLiteral("pid"), static_cast<qulonglong>(resolvePid()));
    m.insert(QStringLiteral("has_scan"), scan_ != nullptr);
    m.insert(QStringLiteral("has_table"), table_ != nullptr);
    return jsonOk(m);
  }

  if (op == QLatin1String("state")) {
    QVariantMap m;
    m.insert(QStringLiteral("debugging"), backend_->isDebugging());
    m.insert(QStringLiteral("anchored"), backend_->hasAnchor());
    m.insert(QStringLiteral("atGate"), backend_->isAtEventGate());
    m.insert(QStringLiteral("softPaused"), backend_->isSoftPaused());
    m.insert(QStringLiteral("initSession"), backend_->isInitSession());
    m.insert(QStringLiteral("pid"), static_cast<qulonglong>(resolvePid()));
    const quint64 cip = backend_->currentCip();
    const quint64 csp = backend_->currentCsp();
    m.insert(QStringLiteral("cip"), hexOf(cip));
    m.insert(QStringLiteral("csp"), hexOf(csp));
    m.insert(QStringLiteral("cip_u"), static_cast<qulonglong>(cip));
    m.insert(QStringLiteral("csp_u"), static_cast<qulonglong>(csp));
    m.insert(QStringLiteral("regs"), backend_->currentRegsText());
    m.insert(QStringLiteral("module"), backend_->moduleShortNameFromAddress(cip));
    m.insert(QStringLiteral("symbol"), backend_->symbolNameFromAddress(cip));
    m.insert(QStringLiteral("bps"), backend_->userBreakpointRows());
    QStringList disasm;
    QString err;
    if (cip != 0 && backend_->disassembleWindow(cip, 12, &disasm, &err)) {
      m.insert(QStringLiteral("disasm"), disasm);
    } else if (!err.isEmpty()) {
      m.insert(QStringLiteral("disasm_error"), err);
    }
    return jsonOk(m);
  }

  if (op == QLatin1String("disasm")) {
    quint64 addr = backend_->currentCip();
    int count = 16;
    if (parts.size() >= 2) {
      if (!parseAddrToken(parts[1], &addr)) return jsonErr(QStringLiteral("bad addr"));
    }
    if (parts.size() >= 3) {
      bool ok = false;
      const int n = parts[2].toInt(&ok);
      if (ok) count = qBound(1, n, 128);
    }
    if (!backend_->isDebugging()) return jsonErr(QStringLiteral("not debugging"));
    QStringList lines;
    QString err;
    if (!backend_->disassembleWindow(addr, count, &lines, &err)) {
      return jsonErr(err.isEmpty() ? QStringLiteral("disasm failed") : err);
    }
    QVariantMap m;
    m.insert(QStringLiteral("addr"), hexOf(addr));
    m.insert(QStringLiteral("count"), count);
    m.insert(QStringLiteral("lines"), lines);
    return jsonOk(m);
  }

  if (op == QLatin1String("mem") || op == QLatin1String("memread")) {
    if (parts.size() < 2) return jsonErr(QStringLiteral("usage: mem ADDR [SIZE]"));
    quint64 addr = 0;
    if (!parseAddrToken(parts[1], &addr)) return jsonErr(QStringLiteral("bad addr"));
    int size = 64;
    if (parts.size() >= 3) {
      bool ok = false;
      const int n = parts[2].toInt(&ok);
      if (ok) size = qBound(1, n, 4096);
    }
    if (!backend_->isDebugging()) return jsonErr(QStringLiteral("not debugging"));
    QByteArray data;
    QString err;
    if (!backend_->readMemoryBytes(addr, size, &data, &err)) {
      return jsonErr(err.isEmpty() ? QStringLiteral("read failed") : err);
    }
    QVariantMap m;
    m.insert(QStringLiteral("addr"), hexOf(addr));
    m.insert(QStringLiteral("size"), data.size());
    m.insert(QStringLiteral("hex"), QString::fromLatin1(data.toHex()));
    return jsonOk(m);
  }

  if (op == QLatin1String("memwrite") || op == QLatin1String("memw")) {
    if (parts.size() < 3) return jsonErr(QStringLiteral("usage: memwrite ADDR HEX confirm=1"));
    if (!hasConfirmToken(parts)) {
      return jsonErr(QStringLiteral("write requires confirm=1"),
                     {{QStringLiteral("hint"), QStringLiteral("memwrite ADDR HEX confirm=1")}});
    }
    quint64 addr = 0;
    if (!parseAddrToken(parts[1], &addr)) return jsonErr(QStringLiteral("bad addr"));
    QString hex = parts[2];
    hex.remove(QLatin1Char(' '));
    if (hex.startsWith(QLatin1String("0x"), Qt::CaseInsensitive)) hex = hex.mid(2);
    const QByteArray data = QByteArray::fromHex(hex.toLatin1());
    if (data.isEmpty()) return jsonErr(QStringLiteral("empty/invalid hex"));
    if (!backend_->isDebugging()) return jsonErr(QStringLiteral("not debugging"));
    QString err;
    if (!backend_->writePatchedBytes(addr, data, QStringLiteral("mcp-memwrite"), &err)) {
      return jsonErr(err.isEmpty() ? QStringLiteral("write failed") : err);
    }
    QVariantMap m;
    m.insert(QStringLiteral("addr"), hexOf(addr));
    m.insert(QStringLiteral("wrote"), data.size());
    return jsonOk(m);
  }

  if (op == QLatin1String("bplist") || op == QLatin1String("bps")) {
    QVariantMap m;
    m.insert(QStringLiteral("rows"), backend_->userBreakpointRows());
    return jsonOk(m);
  }

  if (op == QLatin1String("bp") || op == QLatin1String("setbp")) {
    if (parts.size() < 2) return jsonErr(QStringLiteral("usage: bp ADDR confirm=1"));
    if (!hasConfirmToken(parts)) {
      return jsonErr(QStringLiteral("write requires confirm=1"),
                     {{QStringLiteral("hint"), QStringLiteral("bp ADDR confirm=1")}});
    }
    quint64 addr = 0;
    if (!parseAddrToken(parts[1], &addr)) return jsonErr(QStringLiteral("bad addr"));
    if (!backend_->isDebugging()) return jsonErr(QStringLiteral("not debugging"));
    backend_->setUserBreakpoint(addr);
    QVariantMap m;
    m.insert(QStringLiteral("addr"), hexOf(addr));
    m.insert(QStringLiteral("rows"), backend_->userBreakpointRows());
    return jsonOk(m);
  }

  if (op == QLatin1String("bc") || op == QLatin1String("delbp")) {
    if (parts.size() < 2) return jsonErr(QStringLiteral("usage: bc ADDR confirm=1"));
    if (!hasConfirmToken(parts)) {
      return jsonErr(QStringLiteral("write requires confirm=1"),
                     {{QStringLiteral("hint"), QStringLiteral("bc ADDR confirm=1")}});
    }
    quint64 addr = 0;
    if (!parseAddrToken(parts[1], &addr)) return jsonErr(QStringLiteral("bad addr"));
    backend_->deleteUserBreakpoint(addr);
    QVariantMap m;
    m.insert(QStringLiteral("addr"), hexOf(addr));
    m.insert(QStringLiteral("rows"), backend_->userBreakpointRows());
    return jsonOk(m);
  }

  if (op == QLatin1String("goto") || op == QLatin1String("view")) {
    if (parts.size() < 2) return jsonErr(QStringLiteral("usage: goto ADDR"));
    quint64 addr = 0;
    if (!parseAddrToken(parts[1], &addr)) return jsonErr(QStringLiteral("bad addr"));
    if (!backend_->isDebugging()) return jsonErr(QStringLiteral("not debugging"));
    QStringList disasm;
    QString regs;
    QString err;
    if (!backend_->viewDisasmAt(addr, &disasm, &regs, &err)) {
      return jsonErr(err.isEmpty() ? QStringLiteral("goto failed") : err);
    }
    backend_->recentGotoPush(addr);
    QVariantMap m;
    m.insert(QStringLiteral("addr"), hexOf(addr));
    m.insert(QStringLiteral("disasm"), disasm);
    m.insert(QStringLiteral("regs"), regs);
    return jsonOk(m);
  }

  if (op == QLatin1String("ctrl") || op == QLatin1String("cmd")) {
    if (parts.size() < 2) {
      return jsonErr(QStringLiteral("usage: ctrl continue|pause|into|over|out|detach|stop"),
                     {{QStringLiteral("hint"), QStringLiteral("stop/detach need confirm=1")}});
    }
    const QString action = parts[1].toLower();
    const bool dangerous = (action == QLatin1String("stop") || action == QLatin1String("detach"));
    if (dangerous && !hasConfirmToken(parts)) {
      return jsonErr(QStringLiteral("destructive ctrl requires confirm=1"),
                     {{QStringLiteral("action"), action}});
    }
    if (!backend_->isDebugging() && action != QLatin1String("detach") &&
        action != QLatin1String("stop")) {
      return jsonErr(QStringLiteral("not debugging"));
    }

    if (action == QLatin1String("continue") || action == QLatin1String("run") ||
        action == QLatin1String("go")) {
      backend_->continueDebug();
    } else if (action == QLatin1String("pause")) {
      if (!backend_->pauseDebug()) return jsonErr(QStringLiteral("pause failed"));
    } else if (action == QLatin1String("into") || action == QLatin1String("stepinto")) {
      backend_->stepInto();
    } else if (action == QLatin1String("over") || action == QLatin1String("stepover") ||
               action == QLatin1String("step")) {
      backend_->stepOver();
    } else if (action == QLatin1String("out") || action == QLatin1String("stepout")) {
      QString err;
      if (!backend_->armStepOut(&err)) {
        return jsonErr(err.isEmpty() ? QStringLiteral("step out failed") : err);
      }
      backend_->continueDebug();
    } else if (action == QLatin1String("detach")) {
      backend_->detachDebug();
    } else if (action == QLatin1String("stop")) {
      backend_->stopDebug();
    } else {
      return jsonErr(QStringLiteral("unknown ctrl action"),
                     {{QStringLiteral("action"), action},
                      {QStringLiteral("allowed"),
                       QStringList{QStringLiteral("continue"), QStringLiteral("pause"),
                                   QStringLiteral("into"), QStringLiteral("over"),
                                   QStringLiteral("out"), QStringLiteral("detach"),
                                   QStringLiteral("stop")}}});
    }
    QVariantMap m;
    m.insert(QStringLiteral("action"), action);
    m.insert(QStringLiteral("debugging"), backend_->isDebugging());
    m.insert(QStringLiteral("atGate"), backend_->isAtEventGate());
    m.insert(QStringLiteral("cip"), hexOf(backend_->currentCip()));
    return jsonOk(m);
  }

  // ── Wave B ──────────────────────────────────────────────────────────
  if (op == QLatin1String("modules") || op == QLatin1String("mods")) {
    if (!backend_->isDebugging()) return jsonErr(QStringLiteral("not debugging"));
    QVariantMap m;
    m.insert(QStringLiteral("rows"), backend_->buildModuleRows());
    return jsonOk(m);
  }

  if (op == QLatin1String("callstack") || op == QLatin1String("stack")) {
    if (!backend_->isDebugging()) return jsonErr(QStringLiteral("not debugging"));
    QStringList frames;
    QVector<quint64> pcs;
    QString err;
    if (!backend_->buildCallStackFrames(&frames, &pcs, &err)) {
      return jsonErr(err.isEmpty() ? QStringLiteral("callstack failed") : err);
    }
    QStringList pcsHex;
    pcsHex.reserve(pcs.size());
    for (quint64 p : pcs) pcsHex.append(hexOf(p));
    QVariantMap m;
    m.insert(QStringLiteral("frames"), frames);
    m.insert(QStringLiteral("pcs"), pcsHex);
    return jsonOk(m);
  }

  if (op == QLatin1String("dump")) {
    quint64 addr = backend_->currentCip();
    quint32 nbytes = 256;
    if (parts.size() >= 2) {
      if (!parseAddrToken(parts[1], &addr)) return jsonErr(QStringLiteral("bad addr"));
    }
    if (parts.size() >= 3) {
      bool ok = false;
      const int n = parts[2].toInt(&ok);
      if (ok) nbytes = static_cast<quint32>(qBound(1, n, 4096));
    }
    if (!backend_->isDebugging()) return jsonErr(QStringLiteral("not debugging"));
    const QString text = backend_->buildMemoryDump(addr, nbytes, true, false);
    QVariantMap m;
    m.insert(QStringLiteral("addr"), hexOf(addr));
    m.insert(QStringLiteral("size"), static_cast<int>(nbytes));
    m.insert(QStringLiteral("text"), text);
    return jsonOk(m);
  }

  if (op == QLatin1String("map") || op == QLatin1String("memmap")) {
    if (!backend_->isDebugging()) return jsonErr(QStringLiteral("not debugging"));
    QVariantMap m;
    m.insert(QStringLiteral("rows"), backend_->buildMemoryMapRows());
    return jsonOk(m);
  }

  if (op == QLatin1String("notes")) {
    QVariantMap m;
    m.insert(QStringLiteral("rows"), backend_->sessionNoteRows());
    return jsonOk(m);
  }

  if (op == QLatin1String("note")) {
    // note ADDR TEXT... confirm=1  |  note clear ADDR confirm=1
    if (parts.size() < 3) {
      return jsonErr(QStringLiteral("usage: note ADDR TEXT confirm=1 | note clear ADDR confirm=1"));
    }
    if (!hasConfirmToken(parts)) {
      return jsonErr(QStringLiteral("write requires confirm=1"));
    }
    if (parts[1].toLower() == QLatin1String("clear")) {
      quint64 addr = 0;
      if (!parseAddrToken(parts[2], &addr)) return jsonErr(QStringLiteral("bad addr"));
      backend_->sessionNoteSet(addr, QString());
      QVariantMap m;
      m.insert(QStringLiteral("addr"), hexOf(addr));
      m.insert(QStringLiteral("cleared"), true);
      m.insert(QStringLiteral("rows"), backend_->sessionNoteRows());
      return jsonOk(m);
    }
    quint64 addr = 0;
    if (!parseAddrToken(parts[1], &addr)) return jsonErr(QStringLiteral("bad addr"));
    QStringList textParts;
    for (int i = 2; i < parts.size(); ++i) {
      const QString low = parts[i].toLower();
      if (low.startsWith(QLatin1String("confirm"))) continue;
      textParts.append(parts[i]);
    }
    const QString text = textParts.join(QLatin1Char(' '));
    backend_->sessionNoteSet(addr, text);
    QVariantMap m;
    m.insert(QStringLiteral("addr"), hexOf(addr));
    m.insert(QStringLiteral("text"), text);
    m.insert(QStringLiteral("rows"), backend_->sessionNoteRows());
    return jsonOk(m);
  }

  if (op == QLatin1String("scan")) {
    if (!scan_) return jsonErr(QStringLiteral("scan client not wired"));
    if (parts.size() < 2) {
      return jsonErr(QStringLiteral("usage: scan exact|next|aob|string|status|hits|clear ..."));
    }
    const QString sub = parts[1].toLower();
    if (sub == QLatin1String("status") || sub == QLatin1String("hits")) {
      QVariantMap m;
      m.insert(QStringLiteral("busy"), scan_->isBusy());
      m.insert(QStringLiteral("hitCount"), scan_->hitCount());
      m.insert(QStringLiteral("hasHits"), scan_->hasHits());
      m.insert(QStringLiteral("lastKind"), scan_->lastScanKind());
      m.insert(QStringLiteral("lastWidth"), scan_->lastWidthIndex());
      m.insert(QStringLiteral("rows"), lastScanRows_);
      return jsonOk(m);
    }
    if (sub == QLatin1String("clear")) {
      if (!hasConfirmToken(parts)) return jsonErr(QStringLiteral("write requires confirm=1"));
      scan_->clearHits();
      lastScanRows_.clear();
      return jsonOk({{QStringLiteral("cleared"), true}});
    }
    const quint32 pid = resolvePid();
    if (pid == 0) return jsonErr(QStringLiteral("no pid (attach/debug first)"));
    if (scan_->isBusy()) return jsonErr(QStringLiteral("scan busy"));

    if (sub == QLatin1String("exact")) {
      // scan exact VALUE [widthIndex=2] [firstMode=0]
      if (parts.size() < 3) return jsonErr(QStringLiteral("usage: scan exact VALUE [width] [mode]"));
      const QString value = parts[2];
      int width = 2;
      int mode = 0;
      if (parts.size() >= 4) {
        bool ok = false;
        width = parts[3].toInt(&ok);
        if (!ok) width = 2;
      }
      if (parts.size() >= 5) {
        bool ok = false;
        mode = parts[4].toInt(&ok);
        if (!ok) mode = 0;
      }
      return runScanAndWait([=]() { scan_->startExactScan(pid, value, width, mode); });
    }
    if (sub == QLatin1String("next")) {
      if (parts.size() < 3) return jsonErr(QStringLiteral("usage: scan next VALUE [width] [nextMode]"));
      const QString value = parts[2];
      int width = scan_->lastWidthIndex();
      int mode = 0;
      if (parts.size() >= 4) {
        bool ok = false;
        width = parts[3].toInt(&ok);
        if (!ok) width = scan_->lastWidthIndex();
      }
      if (parts.size() >= 5) {
        bool ok = false;
        mode = parts[4].toInt(&ok);
        if (!ok) mode = 0;
      }
      return runScanAndWait([=]() { scan_->startNextScan(pid, value, width, mode); });
    }
    if (sub == QLatin1String("aob")) {
      if (parts.size() < 3) return jsonErr(QStringLiteral("usage: scan aob PATTERN [module]"));
      const QString pattern = parts[2];
      QString module;
      if (parts.size() >= 4 && !parts[3].startsWith(QLatin1String("confirm"), Qt::CaseInsensitive))
        module = parts[3];
      return runScanAndWait([=]() { scan_->startAobScan(pid, pattern, module); });
    }
    if (sub == QLatin1String("string")) {
      // scan string utf8|utf16 [ci] TEXT...  (TEXT may contain spaces)
      if (parts.size() < 4)
        return jsonErr(QStringLiteral("usage: scan string utf8|utf16 [ci] TEXT"));
      const QString enc = parts[2].toLower();
      const bool utf16 = (enc == QLatin1String("utf16") || enc == QLatin1String("utf-16"));
      if (!utf16 && enc != QLatin1String("utf8") && enc != QLatin1String("utf-8") &&
          enc != QLatin1String("ascii")) {
        return jsonErr(QStringLiteral("encoding must be utf8|utf16"));
      }
      int textAt = 3;
      bool ci = false;
      if (parts.size() > 3) {
        const QString flag = parts[3].toLower();
        if (flag == QLatin1String("ci") || flag == QLatin1String("ci=1") ||
            flag == QLatin1String("ignorecase")) {
          ci = true;
          textAt = 4;
        }
      }
      if (parts.size() <= textAt) return jsonErr(QStringLiteral("empty string text"));
      const QString text = parts.mid(textAt).join(QLatin1Char(' '));
      return runScanAndWait(
          [=]() { scan_->startStringScan(pid, text, utf16, ci, /*regex=*/false); });
    }
    return jsonErr(QStringLiteral("unknown scan sub"),
                   {{QStringLiteral("allowed"),
                     QStringList{QStringLiteral("exact"), QStringLiteral("next"),
                                 QStringLiteral("aob"), QStringLiteral("string"),
                                 QStringLiteral("status"), QStringLiteral("hits"),
                                 QStringLiteral("clear")}}});
  }

  if (op == QLatin1String("table")) {
    if (!table_) return jsonErr(QStringLiteral("table client not wired"));
    const QString sub = parts.size() >= 2 ? parts[1].toLower() : QStringLiteral("list");
    if (sub == QLatin1String("list") || parts.size() == 1) {
      QVariantMap m;
      m.insert(QStringLiteral("rows"), table_->displayRows());
      m.insert(QStringLiteral("empty"), table_->isEmpty());
      return jsonOk(m);
    }
    if (sub == QLatin1String("refresh")) {
      int okN = 0, failN = 0, chg = 0;
      table_->refreshValuesFromProcess({}, false, &okN, &failN, &chg);
      QVariantMap m;
      m.insert(QStringLiteral("ok"), okN);
      m.insert(QStringLiteral("fail"), failN);
      m.insert(QStringLiteral("changed"), chg);
      m.insert(QStringLiteral("rows"), table_->displayRows());
      return jsonOk(m);
    }
    if (sub == QLatin1String("add")) {
      // table add ADDR [VALUE] [SIZE] confirm=1
      if (parts.size() < 3) return jsonErr(QStringLiteral("usage: table add ADDR [VALUE] [SIZE] confirm=1"));
      if (!hasConfirmToken(parts)) return jsonErr(QStringLiteral("write requires confirm=1"));
      quint64 addr = 0;
      if (!parseAddrToken(parts[2], &addr)) return jsonErr(QStringLiteral("bad addr"));
      quint64 value = 0;
      quint8 size = 4;
      int idx = 3;
      if (parts.size() > idx && !parts[idx].toLower().startsWith(QLatin1String("confirm"))) {
        bool ok = false;
        if (parts[idx].startsWith(QLatin1String("0x"), Qt::CaseInsensitive))
          value = parts[idx].mid(2).toULongLong(&ok, 16);
        else
          value = parts[idx].toULongLong(&ok, 10);
        if (!ok) return jsonErr(QStringLiteral("bad value"));
        ++idx;
      }
      if (parts.size() > idx && !parts[idx].toLower().startsWith(QLatin1String("confirm"))) {
        bool ok = false;
        const int s = parts[idx].toInt(&ok);
        if (ok && (s == 1 || s == 2 || s == 4 || s == 8)) size = static_cast<quint8>(s);
      }
      const quint32 pid = resolvePid();
      if (pid != 0) table_->setPid(pid);
      table_->addRow(addr, value, size);
      QVariantMap m;
      m.insert(QStringLiteral("addr"), hexOf(addr));
      m.insert(QStringLiteral("rows"), table_->displayRows());
      return jsonOk(m);
    }
    if (sub == QLatin1String("set")) {
      // table set INDEX VALUE confirm=1
      if (parts.size() < 4) return jsonErr(QStringLiteral("usage: table set INDEX VALUE confirm=1"));
      if (!hasConfirmToken(parts)) return jsonErr(QStringLiteral("write requires confirm=1"));
      bool ok = false;
      const int index = parts[2].toInt(&ok);
      if (!ok || index < 0) return jsonErr(QStringLiteral("bad index"));
      quint64 value = 0;
      if (parts[3].startsWith(QLatin1String("0x"), Qt::CaseInsensitive))
        value = parts[3].mid(2).toULongLong(&ok, 16);
      else
        value = parts[3].toULongLong(&ok, 10);
      if (!ok) return jsonErr(QStringLiteral("bad value"));
      table_->setValueAt(index, value);
      QVariantMap m;
      m.insert(QStringLiteral("index"), index);
      m.insert(QStringLiteral("rows"), table_->displayRows());
      return jsonOk(m);
    }
    if (sub == QLatin1String("freeze")) {
      // table freeze INDEX 0|1 confirm=1
      if (parts.size() < 4) return jsonErr(QStringLiteral("usage: table freeze INDEX 0|1 confirm=1"));
      if (!hasConfirmToken(parts)) return jsonErr(QStringLiteral("write requires confirm=1"));
      bool ok = false;
      const int index = parts[2].toInt(&ok);
      if (!ok || index < 0) return jsonErr(QStringLiteral("bad index"));
      const bool on = parts[3] != QLatin1String("0") && parts[3].toLower() != QLatin1String("false");
      table_->setFrozenAt(index, on);
      QVariantMap m;
      m.insert(QStringLiteral("index"), index);
      m.insert(QStringLiteral("frozen"), on);
      m.insert(QStringLiteral("rows"), table_->displayRows());
      return jsonOk(m);
    }
    if (sub == QLatin1String("remove") || sub == QLatin1String("del")) {
      if (parts.size() < 3) return jsonErr(QStringLiteral("usage: table remove INDEX confirm=1"));
      if (!hasConfirmToken(parts)) return jsonErr(QStringLiteral("write requires confirm=1"));
      bool ok = false;
      const int index = parts[2].toInt(&ok);
      if (!ok || index < 0) return jsonErr(QStringLiteral("bad index"));
      table_->removeAt(index);
      QVariantMap m;
      m.insert(QStringLiteral("index"), index);
      m.insert(QStringLiteral("rows"), table_->displayRows());
      return jsonOk(m);
    }
    return jsonErr(QStringLiteral("unknown table sub"),
                   {{QStringLiteral("allowed"),
                     QStringList{QStringLiteral("list"), QStringLiteral("add"),
                                 QStringLiteral("set"), QStringLiteral("freeze"),
                                 QStringLiteral("remove"), QStringLiteral("refresh")}}});
  }

  // ── Wave C ──────────────────────────────────────────────────────────
  if (op == QLatin1String("xref")) {
    // xref TARGET [scopeKind=0] [matchMode=0] [customStart] [customSize]
    if (parts.size() < 2) return jsonErr(QStringLiteral("usage: xref TARGET [scope] [match]"));
    if (!backend_->isDebugging()) return jsonErr(QStringLiteral("not debugging"));
    quint64 target = 0;
    if (!parseAddrToken(parts[1], &target)) return jsonErr(QStringLiteral("bad target"));
    int scopeKind = 0;
    int matchMode = 0;
    quint64 customStart = 0;
    quint64 customSize = 0;
    if (parts.size() >= 3) {
      bool ok = false;
      scopeKind = parts[2].toInt(&ok);
      if (!ok) scopeKind = 0;
    }
    if (parts.size() >= 4) {
      bool ok = false;
      matchMode = parts[3].toInt(&ok);
      if (!ok) matchMode = 0;
    }
    if (parts.size() >= 6) {
      parseAddrToken(parts[4], &customStart);
      parseAddrToken(parts[5], &customSize);
    }
    QStringList incoming, outgoing;
    QString scopeLabel, err;
    if (!backend_->findXrefsTo(target, scopeKind, customStart, customSize, &incoming, &outgoing,
                              &scopeLabel, &err, matchMode)) {
      return jsonErr(err.isEmpty() ? QStringLiteral("xref failed") : err);
    }
    const int cap = 150;
    const bool truncIn = incoming.size() > cap;
    const bool truncOut = outgoing.size() > cap;
    if (truncIn) incoming = incoming.mid(0, cap);
    if (truncOut) outgoing = outgoing.mid(0, cap);
    QVariantMap m;
    m.insert(QStringLiteral("target"), hexOf(target));
    m.insert(QStringLiteral("scope"), scopeLabel);
    m.insert(QStringLiteral("incoming"), incoming);
    m.insert(QStringLiteral("outgoing"), outgoing);
    m.insert(QStringLiteral("truncated"), truncIn || truncOut);
    return jsonOk(m);
  }

  if (op == QLatin1String("analyze")) {
    if (!backend_->isDebugging()) return jsonErr(QStringLiteral("not debugging"));
    quint64 tip = backend_->currentCip();
    if (parts.size() >= 2) {
      if (!parseAddrToken(parts[1], &tip)) return jsonErr(QStringLiteral("bad addr"));
    }
    if (tip == 0) return jsonErr(QStringLiteral("no tip addr"));
    int added = 0, tableSize = 0, xrefEdges = 0;
    QString modLabel, err;
    if (!backend_->analyzeModuleFunctions(tip, &added, &tableSize, &modLabel, &err, &xrefEdges)) {
      return jsonErr(err.isEmpty() ? QStringLiteral("analyze failed") : err);
    }
    QVariantMap m;
    m.insert(QStringLiteral("tip"), hexOf(tip));
    m.insert(QStringLiteral("module"), modLabel);
    m.insert(QStringLiteral("added"), added);
    m.insert(QStringLiteral("tableSize"), tableSize);
    m.insert(QStringLiteral("xrefEdges"), xrefEdges);
    m.insert(QStringLiteral("sessionFunctions"), backend_->sessionFunctionCount());
    return jsonOk(m);
  }

  if (op == QLatin1String("pseudo") || op == QLatin1String("pseudocode")) {
    if (!backend_->isDebugging()) return jsonErr(QStringLiteral("not debugging"));
    quint64 tip = backend_->currentCip();
    if (parts.size() >= 2) {
      if (!parseAddrToken(parts[1], &tip)) return jsonErr(QStringLiteral("bad addr"));
    }
    QString text, err;
    if (!backend_->buildFunctionPseudocode(tip, &text, &err)) {
      return jsonErr(err.isEmpty() ? QStringLiteral("pseudocode failed") : err);
    }
    QVariantMap m;
    m.insert(QStringLiteral("addr"), hexOf(tip));
    m.insert(QStringLiteral("text"), text);
    return jsonOk(m);
  }

  if (op == QLatin1String("cfg")) {
    if (!backend_->isDebugging()) return jsonErr(QStringLiteral("not debugging"));
    quint64 tip = backend_->currentCip();
    if (parts.size() >= 2) {
      if (!parseAddrToken(parts[1], &tip)) return jsonErr(QStringLiteral("bad addr"));
    }
    QVariantMap m;
    m.insert(QStringLiteral("addr"), hexOf(tip));
    m.insert(QStringLiteral("text"), backend_->buildFunctionCfgText(tip));
    return jsonOk(m);
  }

  if (op == QLatin1String("eval")) {
    if (parts.size() < 2) return jsonErr(QStringLiteral("usage: eval EXPR..."));
    if (!backend_->isDebugging()) return jsonErr(QStringLiteral("not debugging"));
    QStringList exprParts;
    for (int i = 1; i < parts.size(); ++i) exprParts.append(parts[i]);
    const QString expr = exprParts.join(QLatin1Char(' '));
    const int r = backend_->evalConditionExpr(expr);
    QVariantMap m;
    m.insert(QStringLiteral("expr"), expr);
    m.insert(QStringLiteral("result"), r);  // 1 true / 0 false / -1 fail
    m.insert(QStringLiteral("ok_eval"), r >= 0);
    return jsonOk(m);
  }

  if (op == QLatin1String("bpcnd") || op == QLatin1String("bpc")) {
    // bpcnd ADDR EXPR... confirm=1
    if (parts.size() < 3) return jsonErr(QStringLiteral("usage: bpcnd ADDR EXPR confirm=1"));
    if (!hasConfirmToken(parts)) return jsonErr(QStringLiteral("write requires confirm=1"));
    quint64 addr = 0;
    if (!parseAddrToken(parts[1], &addr)) return jsonErr(QStringLiteral("bad addr"));
    QStringList exprParts;
    for (int i = 2; i < parts.size(); ++i) {
      if (parts[i].toLower().startsWith(QLatin1String("confirm"))) continue;
      exprParts.append(parts[i]);
    }
    backend_->setUserBreakpointCondition(addr, exprParts.join(QLatin1Char(' ')));
    QVariantMap m;
    m.insert(QStringLiteral("addr"), hexOf(addr));
    m.insert(QStringLiteral("condition"), backend_->conditionAtAddress(addr));
    return jsonOk(m);
  }

  if (op == QLatin1String("hwbp")) {
    // hwbp ADDR [exec|write|access] [size] confirm=1
    if (parts.size() < 2) return jsonErr(QStringLiteral("usage: hwbp ADDR [exec|write|access] [size] confirm=1"));
    if (!hasConfirmToken(parts)) return jsonErr(QStringLiteral("write requires confirm=1"));
    if (!backend_->isDebugging()) return jsonErr(QStringLiteral("not debugging"));
    quint64 addr = 0;
    if (!parseAddrToken(parts[1], &addr)) return jsonErr(QStringLiteral("bad addr"));
    QString kind = QStringLiteral("exec");
    quint32 sizeBytes = 1;
    if (parts.size() >= 3 && !parts[2].toLower().startsWith(QLatin1String("confirm"))) {
      kind = parts[2].toLower();
    }
    if (parts.size() >= 4 && !parts[3].toLower().startsWith(QLatin1String("confirm"))) {
      bool ok = false;
      const int s = parts[3].toInt(&ok);
      if (ok) sizeBytes = static_cast<quint32>(s);
    }
    if (kind == QLatin1String("write") || kind == QLatin1String("w")) {
      backend_->setUserHardwareWriteBreakpoint(addr, sizeBytes);
    } else if (kind == QLatin1String("access") || kind == QLatin1String("rw") ||
               kind == QLatin1String("read")) {
      backend_->setUserHardwareAccessBreakpoint(addr, sizeBytes);
    } else {
      backend_->setUserHardwareBreakpoint(addr);
    }
    QVariantMap m;
    m.insert(QStringLiteral("addr"), hexOf(addr));
    m.insert(QStringLiteral("kind"), kind);
    m.insert(QStringLiteral("rows"), backend_->userBreakpointRows());
    return jsonOk(m);
  }

  if (op == QLatin1String("membp")) {
    // membp BASE SIZE [write|read|execute] confirm=1
    if (parts.size() < 3) return jsonErr(QStringLiteral("usage: membp BASE SIZE [kind] confirm=1"));
    if (!hasConfirmToken(parts)) return jsonErr(QStringLiteral("write requires confirm=1"));
    if (!backend_->isDebugging()) return jsonErr(QStringLiteral("not debugging"));
    quint64 base = 0;
    if (!parseAddrToken(parts[1], &base)) return jsonErr(QStringLiteral("bad base"));
    bool ok = false;
    quint64 sizeBytes = parts[2].toULongLong(&ok, 0);
    if (!ok || sizeBytes == 0) return jsonErr(QStringLiteral("bad size"));
    QString kind = QStringLiteral("write");
    if (parts.size() >= 4 && !parts[3].toLower().startsWith(QLatin1String("confirm")))
      kind = parts[3].toLower();
    DebugBackendClient::MemKind mk = DebugBackendClient::MemKind::Write;
    if (kind == QLatin1String("read") || kind == QLatin1String("r"))
      mk = DebugBackendClient::MemKind::Read;
    else if (kind == QLatin1String("execute") || kind == QLatin1String("x") ||
             kind == QLatin1String("exec"))
      mk = DebugBackendClient::MemKind::Execute;
    backend_->setUserMemoryBreakpoint(base, sizeBytes, mk);
    QVariantMap m;
    m.insert(QStringLiteral("base"), hexOf(base));
    m.insert(QStringLiteral("size"), static_cast<qulonglong>(sizeBytes));
    m.insert(QStringLiteral("kind"), kind);
    m.insert(QStringLiteral("rows"), backend_->userBreakpointRows());
    return jsonOk(m);
  }

  if (op == QLatin1String("patches") || op == QLatin1String("patchlog")) {
    QVariantMap m;
    m.insert(QStringLiteral("rows"), backend_->sessionPatchLogRows());
    return jsonOk(m);
  }

  if (op == QLatin1String("rollback")) {
    // rollback INDEX confirm=1  |  rollback addr ADDR confirm=1
    if (!hasConfirmToken(parts)) return jsonErr(QStringLiteral("write requires confirm=1"));
    if (!backend_->isDebugging()) return jsonErr(QStringLiteral("not debugging"));
    int index = -1;
    if (parts.size() >= 2 && parts[1].toLower() == QLatin1String("addr")) {
      if (parts.size() < 3) return jsonErr(QStringLiteral("usage: rollback addr ADDR confirm=1"));
      quint64 addr = 0;
      if (!parseAddrToken(parts[2], &addr)) return jsonErr(QStringLiteral("bad addr"));
      index = backend_->sessionPatchLatestRollbackIndexAt(addr);
      if (index < 0) return jsonErr(QStringLiteral("no rollback patch at addr"));
    } else {
      if (parts.size() < 2) return jsonErr(QStringLiteral("usage: rollback INDEX confirm=1"));
      bool ok = false;
      index = parts[1].toInt(&ok);
      if (!ok) return jsonErr(QStringLiteral("bad index"));
    }
    QString err;
    if (!backend_->sessionPatchRollbackAt(index, &err)) {
      return jsonErr(err.isEmpty() ? QStringLiteral("rollback failed") : err);
    }
    QVariantMap m;
    m.insert(QStringLiteral("index"), index);
    m.insert(QStringLiteral("rows"), backend_->sessionPatchLogRows());
    return jsonOk(m);
  }

  if (op == QLatin1String("assemble") || op == QLatin1String("asm")) {
    // assemble TEXT...  (preview only)
    if (parts.size() < 2) return jsonErr(QStringLiteral("usage: assemble TEXT"));
    QStringList textParts;
    for (int i = 1; i < parts.size(); ++i) textParts.append(parts[i]);
    const QString text = textParts.join(QLatin1Char(' '));
    QByteArray raw;
    QString err;
    if (!backend_->assembleMini(text, &raw, &err)) {
      return jsonErr(err.isEmpty() ? QStringLiteral("assemble failed") : err);
    }
    QVariantMap m;
    m.insert(QStringLiteral("text"), text);
    m.insert(QStringLiteral("hex"), QString::fromLatin1(raw.toHex()));
    m.insert(QStringLiteral("size"), raw.size());
    return jsonOk(m);
  }

  if (op == QLatin1String("asmwrite")) {
    // asmwrite ADDR TEXT... confirm=1
    if (parts.size() < 3) return jsonErr(QStringLiteral("usage: asmwrite ADDR TEXT confirm=1"));
    if (!hasConfirmToken(parts)) return jsonErr(QStringLiteral("write requires confirm=1"));
    if (!backend_->isDebugging()) return jsonErr(QStringLiteral("not debugging"));
    quint64 addr = 0;
    if (!parseAddrToken(parts[1], &addr)) return jsonErr(QStringLiteral("bad addr"));
    QStringList textParts;
    for (int i = 2; i < parts.size(); ++i) {
      if (parts[i].toLower().startsWith(QLatin1String("confirm"))) continue;
      textParts.append(parts[i]);
    }
    const QString text = textParts.join(QLatin1Char(' '));
    QByteArray raw;
    QString err;
    if (!backend_->assembleMini(text, &raw, &err)) {
      return jsonErr(err.isEmpty() ? QStringLiteral("assemble failed") : err);
    }
    if (!backend_->writePatchedBytes(addr, raw, QStringLiteral("mcp-asm:%1").arg(text), &err)) {
      return jsonErr(err.isEmpty() ? QStringLiteral("write failed") : err);
    }
    QVariantMap m;
    m.insert(QStringLiteral("addr"), hexOf(addr));
    m.insert(QStringLiteral("text"), text);
    m.insert(QStringLiteral("hex"), QString::fromLatin1(raw.toHex()));
    m.insert(QStringLiteral("wrote"), raw.size());
    return jsonOk(m);
  }

  return jsonErr(QStringLiteral("unknown command"),
                 {{QStringLiteral("got"), op},
                  {QStringLiteral("wave_a"),
                   QStringList{QStringLiteral("ping"), QStringLiteral("state"),
                               QStringLiteral("disasm"), QStringLiteral("mem"),
                               QStringLiteral("memwrite"), QStringLiteral("bp"),
                               QStringLiteral("bc"), QStringLiteral("bplist"),
                               QStringLiteral("goto"), QStringLiteral("ctrl")}},
                  {QStringLiteral("wave_b"),
                   QStringList{QStringLiteral("modules"), QStringLiteral("callstack"),
                               QStringLiteral("dump"), QStringLiteral("map"),
                               QStringLiteral("notes"), QStringLiteral("note"),
                               QStringLiteral("scan"), QStringLiteral("table")}},
                  {QStringLiteral("wave_c"),
                   QStringList{QStringLiteral("xref"), QStringLiteral("analyze"),
                               QStringLiteral("pseudo"), QStringLiteral("cfg"),
                               QStringLiteral("eval"), QStringLiteral("bpcnd"),
                               QStringLiteral("hwbp"), QStringLiteral("membp"),
                               QStringLiteral("patches"), QStringLiteral("rollback"),
                               QStringLiteral("assemble"), QStringLiteral("asmwrite")}}});
}

quint32 McpBridge::resolvePid() const {
  if (!backend_) return 0;
  const quint32 dbg = backend_->debugPid();
  if (dbg != 0) return dbg;
  if (backend_->hasAnchor()) return backend_->anchor().pid;
  return 0;
}

QByteArray McpBridge::runScanAndWait(const std::function<void()>& startFn) {
  QEventLoop loop;
  QStringList rows;
  QString fail;
  bool finished = false;
  const auto c1 = connect(scan_, &ScanWorkerClient::scanFinished, &loop,
                          [&](const QStringList& r) {
                            rows = r;
                            finished = true;
                            loop.quit();
                          });
  const auto c2 = connect(scan_, &ScanWorkerClient::scanFailed, &loop, [&](const QString& e) {
    fail = e;
    finished = true;
    loop.quit();
  });
  QTimer::singleShot(120000, &loop, &QEventLoop::quit);
  startFn();
  loop.exec();
  disconnect(c1);
  disconnect(c2);
  if (!finished) {
    if (scan_->isBusy()) scan_->cancel();
    return jsonErr(QStringLiteral("scan timeout (120s)"));
  }
  if (!fail.isEmpty()) return jsonErr(fail);
  lastScanRows_ = rows;
  // Cap payload for MCP
  QStringList out = rows;
  const int cap = 200;
  const bool truncated = out.size() > cap;
  if (truncated) out = out.mid(0, cap);
  QVariantMap m;
  m.insert(QStringLiteral("hitCount"), scan_->hitCount());
  m.insert(QStringLiteral("kind"), scan_->lastScanKind());
  m.insert(QStringLiteral("width"), scan_->lastWidthIndex());
  m.insert(QStringLiteral("rows"), out);
  m.insert(QStringLiteral("truncated"), truncated);
  return jsonOk(m);
}

bool McpBridge::parseAddrToken(const QString& tok, quint64* out) {
  if (!out || tok.isEmpty()) return false;
  QString t = tok.trimmed();
  bool ok = false;
  quint64 v = 0;
  if (t.startsWith(QLatin1String("0x"), Qt::CaseInsensitive)) {
    v = t.mid(2).toULongLong(&ok, 16);
  } else {
    v = t.toULongLong(&ok, 16);
    if (!ok) v = t.toULongLong(&ok, 10);
  }
  if (!ok) return false;
  *out = v;
  return true;
}

bool McpBridge::hasConfirmToken(const QStringList& parts) {
  for (const QString& p : parts) {
    const QString low = p.toLower();
    if (low == QLatin1String("confirm=1") || low == QLatin1String("confirm:1") ||
        low == QLatin1String("--confirm") || low == QLatin1String("confirm")) {
      return true;
    }
  }
  return false;
}

QString McpBridge::jsonEscape(const QString& s) {
  QString out;
  out.reserve(s.size() + 8);
  for (QChar ch : s) {
    const ushort u = ch.unicode();
    if (ch == QLatin1Char('\\') || ch == QLatin1Char('"')) {
      out += QLatin1Char('\\');
      out += ch;
    } else if (u == '\n') {
      out += QStringLiteral("\\n");
    } else if (u == '\r') {
      out += QStringLiteral("\\r");
    } else if (u == '\t') {
      out += QStringLiteral("\\t");
    } else if (u < 0x20) {
      continue;
    } else {
      out += ch;
    }
  }
  return out;
}

QByteArray McpBridge::mapToJson(bool ok, const QVariantMap& fields) {
  QString body = QStringLiteral("{\"ok\":%1").arg(ok ? QStringLiteral("true") : QStringLiteral("false"));
  for (auto it = fields.constBegin(); it != fields.constEnd(); ++it) {
    body += QLatin1Char(',');
    body += QLatin1Char('"');
    body += jsonEscape(it.key());
    body += QStringLiteral("\":");
    const QVariant& v = it.value();
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    const int tid = v.typeId();
    const bool isBool = tid == QMetaType::Bool;
    const bool isNum = tid == QMetaType::Int || tid == QMetaType::UInt || tid == QMetaType::LongLong ||
                       tid == QMetaType::ULongLong || tid == QMetaType::Double;
    const bool isList = tid == QMetaType::QStringList;
#else
    const QVariant::Type tid = v.type();
    const bool isBool = tid == QVariant::Bool;
    const bool isNum = tid == QVariant::Int || tid == QVariant::UInt || tid == QVariant::LongLong ||
                       tid == QVariant::ULongLong || tid == QVariant::Double;
    const bool isList = tid == QVariant::StringList;
#endif
    if (isBool) {
      body += v.toBool() ? QStringLiteral("true") : QStringLiteral("false");
    } else if (isNum) {
      body += QString::number(v.toLongLong());
    } else if (isList) {
      body += QLatin1Char('[');
      const QStringList list = v.toStringList();
      for (int i = 0; i < list.size(); ++i) {
        if (i) body += QLatin1Char(',');
        body += QLatin1Char('"');
        body += jsonEscape(list[i]);
        body += QLatin1Char('"');
      }
      body += QLatin1Char(']');
    } else {
      body += QLatin1Char('"');
      body += jsonEscape(v.toString());
      body += QLatin1Char('"');
    }
  }
  body += QLatin1Char('}');
  return body.toUtf8();
}

QByteArray McpBridge::jsonOk(const QVariantMap& extra) { return mapToJson(true, extra); }

QByteArray McpBridge::jsonErr(const QString& error, const QVariantMap& extra) {
  QVariantMap m = extra;
  m.insert(QStringLiteral("error"), error);
  return mapToJson(false, m);
}
