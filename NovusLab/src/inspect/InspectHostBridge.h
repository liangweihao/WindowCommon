#pragma once

#include <WindowCommon/wc_api.h>
#include <WindowCommon/wc_path.h>

#include <QObject>
#include <QString>

#include <cstdint>

class DebugBackendClient;
class SessionState;

/**
 * I2 HostOps + I3 α SetBPX（R1 解析 · SoftBP 命中闸 · V2 停住）。
 */
class InspectHostBridge : public QObject {
  Q_OBJECT
public:
  explicit InspectHostBridge(QObject* parent = nullptr);

  void bind(DebugBackendClient* client, SessionState* session);
  void installPathHost();
  void installApiHost();
  void uninstall();

  bool bound() const { return client_ != nullptr && session_ != nullptr; }
  bool installed() const { return installed_; }
  bool hostReady() const;
  /** D54 ★X：址是否已被 I3 API SoftBP 占用。 */
  bool isApiProbeArmed(std::uint64_t addr) const;
  /**
   * D65 ★B：命中策略。
   * true=V2 闸停（默认）；false=只记日志不停闸（防「假卡死」）。
   */
  void setApiHitStopEnabled(bool stopOnHit);
  bool apiHitStopEnabled() const { return apiHitStop_; }

  WC_PathHostOps pathOps() const { return pathOps_; }
  WC_ApiHostOps apiOps() const { return apiOps_; }

signals:
  void hostReadyChanged(bool ready);
  void apiEventLogged(const QString& line);

private:
  struct ArmedBp {
    std::uint64_t addr = 0;
    char name[WC_API_NAME_LEN] = {};
    int active = 0;
  };

  static InspectHostBridge* fromUser(void* userdata);
  static void softBpThunk();

  static int cbExecDirect(void* userdata, const char* cmd);
  static int cbExecAsync(void* userdata, const char* cmd);
  static int cbIsDebugging(void* userdata);
  static int cbIsRunning(void* userdata);
  static int cbRequestPause(void* userdata);
  static void cbLog(void* userdata, const char* line);
  static void cbOpenTraceFile(void* userdata, const char* path);

  static int cbApiIsDebugging(void* userdata);
  static int cbSetApiBp(void* userdata, const char* module, const char* api, int enable);
  static int cbSetApiBpOnlyMain(void* userdata, const char* module, const char* api);
  static void cbClearAllApiBps(void* userdata);
  static void cbApiLog(void* userdata, const char* line);
  static int cbApiResume(void* userdata);

  void fillOps();
  void emitReadyChanged();
  void handleSoftBpOnWorker();
  void armedClear();
  void armedAdd(std::uint64_t addr, const char* module, const char* api);
  void armedDeactivate(std::uint64_t addr);
  const char* armedName(std::uint64_t addr) const;
  std::uint64_t resolveRemoteProc(const char* module, const char* api) const;

  DebugBackendClient* client_ = nullptr;
  SessionState* session_ = nullptr;
  bool installed_ = false;
  bool apiHitStop_ = true;  // D65 ★B：默认仍 V2 停住
  /** D87 ★B：Path StartTraceRecording 落盘路径（Lab Trace 文本，非 .trace64）。 */
  QString pathTraceFile_;
  WC_PathHostOps pathOps_{};
  WC_ApiHostOps apiOps_{};

  static constexpr int kMaxArmed = 64;
  ArmedBp armed_[kMaxArmed]{};
  int armedCount_ = 0;

  static InspectHostBridge* s_active;
};
