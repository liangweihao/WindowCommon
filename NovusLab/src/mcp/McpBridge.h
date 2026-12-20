#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>

#include <atomic>
#include <functional>
#include <thread>

class DebugBackendClient;
class ScanWorkerClient;
class AddressTableClient;

/**
 * NovusLab MCP 本机桥（Wave A+B+C）。
 * 监听 127.0.0.1:52774；一行命令 → 一行 JSON。
 * 请求在接受线程收，经 BlockingQueuedConnection 落到 GUI 线程。
 */
class McpBridge : public QObject {
  Q_OBJECT
public:
  static constexpr quint16 kDefaultPort = 52774;

  explicit McpBridge(DebugBackendClient* backend, ScanWorkerClient* scan = nullptr,
                     AddressTableClient* table = nullptr, QObject* parent = nullptr);
  ~McpBridge() override;

  bool start(quint16 port = kDefaultPort);
  void stop();
  bool isListening() const { return listening_.load(); }
  quint16 port() const { return port_.load(); }

public slots:
  /** GUI 线程：处理一行命令，返回 JSON（无换行）。 */
  QByteArray handleRequest(const QByteArray& line);

signals:
  void log(const QString& line);

private:
  void acceptLoop();
  QByteArray dispatchOnGui(const QString& req);
  quint32 resolvePid() const;
  QByteArray runScanAndWait(const std::function<void()>& startFn);
  static bool parseAddrToken(const QString& tok, quint64* out);
  static bool hasConfirmToken(const QStringList& parts);
  static QByteArray jsonOk(const QVariantMap& extra = {});
  static QByteArray jsonErr(const QString& error, const QVariantMap& extra = {});
  static QString jsonEscape(const QString& s);
  static QByteArray mapToJson(bool ok, const QVariantMap& fields);

  DebugBackendClient* backend_ = nullptr;
  ScanWorkerClient* scan_ = nullptr;
  AddressTableClient* table_ = nullptr;
  QStringList lastScanRows_;

  std::atomic<bool> run_{false};
  std::atomic<bool> listening_{false};
  std::atomic<quint16> port_{0};
  std::thread thread_;
  quintptr listenSock_ = 0;
};
