#include "backend/AddressTableClient.h"

#include "novus_scan/MemoryDword.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QVector>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <Psapi.h>

#include <cstring>
#include <functional>
#include <vector>

AddressTableClient::AddressTableClient(QObject* parent)
    : QObject(parent), freeze_(std::make_unique<novus_scan::DwordFreezeService>()) {}

AddressTableClient::~AddressTableClient() {
  if (freeze_) {
    freeze_->clear();
  }
}

quint8 AddressTableClient::normalizeSize(quint8 sizeBytes) {
  if (sizeBytes == 1 || sizeBytes == 2 || sizeBytes == 4 || sizeBytes == 8) return sizeBytes;
  return 4;
}

QStringList AddressTableClient::displayRows() const {
  QStringList texts;
  QVector<int> idx;
  displayTree(&texts, &idx);
  return texts;
}

void AddressTableClient::displayTree(QStringList* texts, QVector<int>* rowIndices) const {
  if (!texts || !rowIndices) return;
  texts->clear();
  rowIndices->clear();
  if (rows_.isEmpty()) return;

  QMap<QString, QVector<int>> byGroup;
  QVector<int> ungrouped;
  for (int i = 0; i < rows_.size(); ++i) {
    const QString g = rows_[i].group.trimmed();
    if (g.isEmpty()) {
      ungrouped.push_back(i);
    } else {
      byGroup[g].push_back(i);
    }
  }

  auto appendFamily = [&](int i, int baseIndent) {
    // 只展示根；子项挂在父下（D92 一层）
    if (rows_[i].parentIndex >= 0) return;
    const QString pad = QString(baseIndent * 2, QLatin1Char(' '));
    texts->append(pad + formatRow(i));
    rowIndices->append(i);
    for (int c = 0; c < rows_.size(); ++c) {
      if (rows_[c].parentIndex != i) continue;
      texts->append(pad + QStringLiteral("  ") + formatRow(c));
      rowIndices->append(c);
    }
  };

  for (auto it = byGroup.constBegin(); it != byGroup.constEnd(); ++it) {
    const bool collapsed = collapsedGroups_.contains(it.key());
    if (collapsed) {
      texts->append(QStringLiteral("▸ %1 (%2)").arg(it.key()).arg(it.value().size()));
      rowIndices->append(-1);
    } else {
      texts->append(QStringLiteral("▾ %1").arg(it.key()));
      rowIndices->append(-1);
      for (int i : it.value()) appendFamily(i, 1);
    }
  }
  if (!ungrouped.isEmpty()) {
    if (!byGroup.isEmpty()) {
      const bool collapsed = collapsedGroups_.contains(QString());
      if (collapsed) {
        texts->append(QStringLiteral("▸ （未分组） (%1)").arg(ungrouped.size()));
        rowIndices->append(-1);
      } else {
        texts->append(QStringLiteral("▾ （未分组）"));
        rowIndices->append(-1);
        for (int i : ungrouped) appendFamily(i, 1);
      }
    } else {
      for (int i : ungrouped) appendFamily(i, 0);
    }
  }
}

static QString ctVariableType(quint8 sizeBytes) {
  switch (sizeBytes) {
    case 1:
      return QStringLiteral("Byte");
    case 2:
      return QStringLiteral("2 Bytes");
    case 8:
      return QStringLiteral("8 Bytes");
    case 4:
    default:
      return QStringLiteral("4 Bytes");
  }
}

static quint8 ctSizeFromType(const QString& type) {
  const QString t = type.trimmed();
  if (t.compare(QStringLiteral("Byte"), Qt::CaseInsensitive) == 0 ||
      t.compare(QStringLiteral("Binary"), Qt::CaseInsensitive) == 0)
    return 1;
  if (t.contains(QStringLiteral("2 Bytes"), Qt::CaseInsensitive) ||
      t.compare(QStringLiteral("Word"), Qt::CaseInsensitive) == 0)
    return 2;
  if (t.contains(QStringLiteral("8 Bytes"), Qt::CaseInsensitive) ||
      t.compare(QStringLiteral("Qword"), Qt::CaseInsensitive) == 0)
    return 8;
  if (t.contains(QStringLiteral("Float"), Qt::CaseInsensitive) ||
      t.contains(QStringLiteral("Double"), Qt::CaseInsensitive))
    return 4;
  return 4;
}

void AddressTableClient::setPid(quint32 pid) {
  if (pid_ == pid) {
    return;
  }
  pid_ = pid;
  if (pid_ == 0) {
    clear();
    return;
  }
  syncFreeze();
}

void AddressTableClient::clear() {
  if (rows_.isEmpty() && pid_ == 0) {
    if (freeze_) {
      freeze_->clear();
    }
    return;
  }
  rows_.clear();
  pid_ = 0;
  if (freeze_) {
    freeze_->clear();
  }
  emit rowsChanged();
  emit log(QStringLiteral("AddressTable：已清空"));
}

void AddressTableClient::addRow(quint64 address, quint64 value, quint8 sizeBytes) {
  if (address == 0) {
    emit failed(QStringLiteral("无效地址"));
    return;
  }
  const quint8 sz = normalizeSize(sizeBytes);
  for (const auto& r : rows_) {
    if (r.address == address) {
      emit log(QStringLiteral("AddressTable：地址已在表中 0x%1")
                   .arg(address, 16, 16, QLatin1Char('0')));
      return;
    }
  }
  AddressTableRow row;
  row.address = address;
  row.value = value;
  row.sizeBytes = sz;
  row.frozen = false;
  rows_.push_back(row);
  emit rowsChanged();
  emit log(QStringLiteral("AddressTable：加入 %1").arg(formatRow(row)));
}

namespace {

bool readRemotePtr(quint32 pid, quint64 addr, quint8 sizeBytes, quint64* out) {
  if (!out || pid == 0 || addr == 0) return false;
  if (sizeBytes != 4 && sizeBytes != 8) sizeBytes = sizeof(void*);
  HANDLE h = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, pid);
  if (!h) return false;
  std::uint8_t buf[8] = {};
  SIZE_T got = 0;
  const bool ok =
      ReadProcessMemory(h, reinterpret_cast<LPCVOID>(addr), buf, sizeBytes, &got) && got == sizeBytes;
  CloseHandle(h);
  if (!ok) return false;
  quint64 v = 0;
  std::memcpy(&v, buf, sizeBytes);
  *out = v;
  return true;
}

}  // namespace

quint64 AddressTableClient::effectiveAddress(int index) const {
  if (index < 0 || index >= rows_.size()) return 0;
  const auto& r = rows_[index];
  if (r.parentIndex < 0 || r.parentIndex >= rows_.size() || r.parentIndex == index) {
    return r.address;
  }
  // 一层：父须为根
  const auto& p = rows_[r.parentIndex];
  if (p.parentIndex >= 0) return r.address;
  quint64 base = p.address;
  if (p.pointerBase) {
    quint64 ptr = 0;
    const quint8 psz = normalizeSize(p.sizeBytes);
    const quint8 rd = (psz == 8) ? 8 : 4;
    if (pid_ != 0 && readRemotePtr(pid_, p.address, rd, &ptr) && ptr != 0) {
      base = ptr;
    }
    // 读失败：沿用缓存的子项 address（由 refresh 更新）
    else {
      return r.address;
    }
  }
  return static_cast<quint64>(static_cast<qint64>(base) + r.offset);
}

void AddressTableClient::setPointerBaseAt(int index, bool on) {
  if (index < 0 || index >= rows_.size()) return;
  if (rows_[index].parentIndex >= 0) {
    emit failed(QStringLiteral("指针基：仅根行可标记"));
    return;
  }
  rows_[index].pointerBase = on;
  emit rowsChanged();
  emit log(on ? QStringLiteral("AddressTable：指针基 ON %1").arg(formatRow(index))
              : QStringLiteral("AddressTable：指针基 OFF 0x%1")
                    .arg(rows_[index].address, 0, 16));
}

void AddressTableClient::togglePointerBaseAt(int index) {
  if (index < 0 || index >= rows_.size()) return;
  setPointerBaseAt(index, !rows_[index].pointerBase);
}

int AddressTableClient::addPointerChain(quint64 base, qint64 offset, quint64 targetValue,
                                         quint8 ptrSize) {
  if (base == 0) {
    emit failed(QStringLiteral("指针入表：基址为空"));
    return -1;
  }
  const quint8 psz = normalizeSize(ptrSize == 0 ? 8 : ptrSize);
  addRow(base, /*value=*/0, psz);
  const int parent = rows_.size() - 1;
  setPointerBaseAt(parent, true);
  const int child = addChildRow(parent, offset, targetValue, /*sizeBytes=*/4);
  if (child < 0) return parent;
  emit log(QStringLiteral("AddressTable：指针扫入表 base=0x%1 +0x%2 → 目标值=%3")
               .arg(base, 0, 16)
               .arg(offset, 0, 16)
               .arg(targetValue));
  return parent;
}

int AddressTableClient::addPointerChainDeep(const QVector<quint64>& bases,
                                            const QVector<qint64>& offsets, quint64 targetValue,
                                            quint8 ptrSize) {
  if (bases.isEmpty() || bases.size() != offsets.size()) {
    emit failed(QStringLiteral("多级指针入表：基址/偏移数量不匹配"));
    return -1;
  }
  if (bases.size() == 1) {
    return addPointerChain(bases[0], offsets[0], targetValue, ptrSize);
  }
  const quint8 psz = normalizeSize(ptrSize == 0 ? 8 : ptrSize);
  int first = -1;
  for (int i = 0; i < bases.size(); ++i) {
    if (bases[i] == 0) {
      emit failed(QStringLiteral("多级指针入表：第 %1 层基址为空").arg(i));
      return first;
    }
    addRow(bases[i], /*value=*/0, psz);
    const int parent = rows_.size() - 1;
    if (first < 0) first = parent;
    setPointerBaseAt(parent, true);
    const bool last = (i + 1 == bases.size());
    addChildRow(parent, offsets[i], last ? targetValue : 0, /*sizeBytes=*/4);
  }
  emit log(QStringLiteral("AddressTable：多级指针入表 %1 层 → 目标值=%2")
               .arg(bases.size())
               .arg(targetValue));
  return first;
}

bool AddressTableClient::refreshPointerFollow(int parentIndex) {
  if (parentIndex < 0 || parentIndex >= rows_.size()) {
    emit failed(QStringLiteral("指针跟随：父行无效"));
    return false;
  }
  if (rows_[parentIndex].parentIndex >= 0) {
    emit failed(QStringLiteral("指针跟随：父须为根"));
    return false;
  }
  if (!rows_[parentIndex].pointerBase) {
    emit failed(QStringLiteral("指针跟随：请先标记「指针基」"));
    return false;
  }
  if (pid_ == 0) {
    emit failed(QStringLiteral("指针跟随：无 pid"));
    return false;
  }
  quint64 ptr = 0;
  const quint8 psz = normalizeSize(rows_[parentIndex].sizeBytes);
  const quint8 rd = (psz == 8) ? 8 : 4;
  if (!readRemotePtr(pid_, rows_[parentIndex].address, rd, &ptr) || ptr == 0) {
    emit failed(QStringLiteral("指针跟随：读取 *[0x%1] 失败")
                    .arg(rows_[parentIndex].address, 0, 16));
    return false;
  }
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].parentIndex != parentIndex) continue;
    rows_[i].address = static_cast<quint64>(static_cast<qint64>(ptr) + rows_[i].offset);
    ++n;
  }
  syncFreeze();
  emit rowsChanged();
  emit log(QStringLiteral("AddressTable：指针跟随 *0x%1 → 0x%2 · 更新 %3 子项")
               .arg(rows_[parentIndex].address, 0, 16)
               .arg(ptr, 0, 16)
               .arg(n));
  return true;
}

void AddressTableClient::refreshChildAddressesFrom(int parentIndex) {
  if (parentIndex < 0 || parentIndex >= rows_.size()) return;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].parentIndex != parentIndex) continue;
    rows_[i].address = effectiveAddress(i);
  }
}

int AddressTableClient::addChildRow(int parentIndex, qint64 offset, quint64 value,
                                    quint8 sizeBytes) {
  if (parentIndex < 0 || parentIndex >= rows_.size()) {
    emit failed(QStringLiteral("挂子项：父行无效"));
    return -1;
  }
  if (rows_[parentIndex].parentIndex >= 0) {
    emit failed(QStringLiteral("挂子项：父须为根（仅一层）"));
    return -1;
  }
  AddressTableRow row;
  row.parentIndex = parentIndex;
  row.offset = offset;
  // 初值：若父已是指针基则先尝试读指针
  quint64 base = rows_[parentIndex].address;
  if (rows_[parentIndex].pointerBase && pid_ != 0) {
    quint64 ptr = 0;
    const quint8 rd = (normalizeSize(rows_[parentIndex].sizeBytes) == 8) ? 8 : 4;
    if (readRemotePtr(pid_, rows_[parentIndex].address, rd, &ptr) && ptr != 0) base = ptr;
  }
  row.address = static_cast<quint64>(static_cast<qint64>(base) + offset);
  row.value = value;
  row.sizeBytes = normalizeSize(sizeBytes);
  row.group = rows_[parentIndex].group;
  rows_.push_back(row);
  const int idx = rows_.size() - 1;
  emit rowsChanged();
  emit log(QStringLiteral("AddressTable：挂子项 %1").arg(formatRow(idx)));
  return idx;
}

void AddressTableClient::removeAt(int index) {
  if (index < 0 || index >= rows_.size()) {
    return;
  }
  // 删父：子项升为根（保留绝对址）
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].parentIndex == index) {
      rows_[i].address = effectiveAddress(i);
      rows_[i].parentIndex = -1;
      rows_[i].offset = 0;
    } else if (rows_[i].parentIndex > index) {
      rows_[i].parentIndex -= 1;
    }
  }
  rows_.removeAt(index);
  syncFreeze();
  emit rowsChanged();
}

void AddressTableClient::setValueAt(int index, quint64 value) {
  if (index < 0 || index >= rows_.size()) {
    return;
  }
  if (pid_ == 0) {
    emit failed(QStringLiteral("无 pid（请先附加）"));
    return;
  }
  const quint8 sz = normalizeSize(rows_[index].sizeBytes);
  const quint64 addr = effectiveAddress(index);
  rows_[index].address = addr;
  const auto wr = novus_scan::writeValue(pid_, addr, value, sz);
  if (!wr.ok) {
    emit failed(QString::fromStdString(wr.error));
    return;
  }
  rows_[index].value = value;
  rows_[index].sizeBytes = sz;
  if (rows_[index].parentIndex < 0) refreshChildAddressesFrom(index);
  syncFreeze();
  emit rowsChanged();
  emit log(QStringLiteral("AddressTable：已写入 %1").arg(formatRow(index)));
}

QStringList AddressTableClient::buildMemoryMapRows() const {
  QStringList rows;
  if (pid_ == 0) {
    rows << QStringLiteral("（无 pid · 请先附加）");
    return rows;
  }
  HANDLE h = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid_);
  if (!h) {
    rows << QStringLiteral("（OpenProcess 失败）");
    return rows;
  }
  struct SecSpan {
    quint64 start = 0;
    quint64 end = 0;
    QString name;
  };
  auto rpmExact = [](HANDLE ph, quint64 a, void* buf, SIZE_T n) -> bool {
    SIZE_T got = 0;
    return ReadProcessMemory(ph, reinterpret_cast<LPCVOID>(a), buf, n, &got) && got == n;
  };
  QVector<SecSpan> spans;
  {
    HMODULE mods[512] = {};
    DWORD needed = 0;
    if (EnumProcessModules(h, mods, sizeof(mods), &needed)) {
      const int n = static_cast<int>(needed / sizeof(HMODULE));
      for (int i = 0; i < n && i < 512; ++i) {
        const quint64 base = reinterpret_cast<quintptr>(mods[i]);
        IMAGE_DOS_HEADER dos{};
        if (!rpmExact(h, base, &dos, sizeof(dos)) || dos.e_magic != IMAGE_DOS_SIGNATURE) continue;
        IMAGE_NT_HEADERS64 nt64{};
        if (!rpmExact(h, base + dos.e_lfanew, &nt64, sizeof(nt64)) ||
            nt64.Signature != IMAGE_NT_SIGNATURE)
          continue;
        WORD nSec = 0;
        quint64 secOff = 0;
        if (nt64.OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
          nSec = nt64.FileHeader.NumberOfSections;
          secOff = base + dos.e_lfanew + offsetof(IMAGE_NT_HEADERS64, OptionalHeader) +
                   nt64.FileHeader.SizeOfOptionalHeader;
        } else if (nt64.OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC) {
          IMAGE_NT_HEADERS32 nt32{};
          if (!rpmExact(h, base + dos.e_lfanew, &nt32, sizeof(nt32))) continue;
          nSec = nt32.FileHeader.NumberOfSections;
          secOff = base + dos.e_lfanew + offsetof(IMAGE_NT_HEADERS32, OptionalHeader) +
                   nt32.FileHeader.SizeOfOptionalHeader;
        } else {
          continue;
        }
        for (WORD si = 0; si < nSec && si < 96; ++si) {
          IMAGE_SECTION_HEADER sh{};
          if (!rpmExact(h, secOff + si * sizeof(sh), &sh, sizeof(sh))) break;
          char name[9] = {};
          memcpy(name, sh.Name, 8);
          const quint64 va = base + sh.VirtualAddress;
          quint64 vsz = sh.Misc.VirtualSize;
          if (vsz == 0) vsz = sh.SizeOfRawData;
          if (vsz == 0) continue;
          spans.push_back(SecSpan{va, va + vsz, QString::fromLatin1(name).trimmed()});
        }
      }
    }
  }
  auto secAt = [&spans](quint64 a) -> QString {
    for (const SecSpan& s : spans) {
      if (a >= s.start && a < s.end && !s.name.isEmpty()) return s.name;
    }
    return QStringLiteral("—");
  };
  rows << QStringLiteral("基址              大小        状态     类型  保护   节名");
  MEMORY_BASIC_INFORMATION mbi{};
  quint64 addr = 0;
  int count = 0;
  constexpr int kMaxRegions = 4096;
  auto stateLabel = [](DWORD s) -> QString {
    if (s == MEM_COMMIT) return QStringLiteral("COMMIT");
    if (s == MEM_RESERVE) return QStringLiteral("RESERVE");
    return QStringLiteral("OTHER");
  };
  auto typeLabel = [](DWORD t) -> QString {
    if (t == MEM_IMAGE) return QStringLiteral("IMG");
    if (t == MEM_MAPPED) return QStringLiteral("MAP");
    if (t == MEM_PRIVATE) return QStringLiteral("PRV");
    return QStringLiteral("?");
  };
  auto protectLabel = [](DWORD prot) -> QString {
    const DWORD p = prot & 0xFF;
    switch (p) {
      case PAGE_NOACCESS:
        return QStringLiteral("---");
      case PAGE_READONLY:
        return QStringLiteral("R--");
      case PAGE_READWRITE:
        return QStringLiteral("RW-");
      case PAGE_WRITECOPY:
        return QStringLiteral("RC-");
      case PAGE_EXECUTE:
        return QStringLiteral("--X");
      case PAGE_EXECUTE_READ:
        return QStringLiteral("R-X");
      case PAGE_EXECUTE_READWRITE:
        return QStringLiteral("RWX");
      case PAGE_EXECUTE_WRITECOPY:
        return QStringLiteral("RCX");
      default:
        return QStringLiteral("0x%1").arg(p, 0, 16);
    }
  };
  while (count < kMaxRegions) {
    SIZE_T got = VirtualQueryEx(h, reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi));
    if (got == 0) break;
    if (mbi.State != MEM_FREE) {
      const quint64 base = reinterpret_cast<quintptr>(mbi.BaseAddress);
      rows << QStringLiteral("0x%1  0x%2  %3  %4  %5  %6")
                  .arg(base, 16, 16, QLatin1Char('0'))
                  .arg(static_cast<quint64>(mbi.RegionSize), 8, 16, QLatin1Char('0'))
                  .arg(stateLabel(mbi.State), -8)
                  .arg(typeLabel(mbi.Type), -4)
                  .arg(protectLabel(mbi.Protect), -6)
                  .arg(secAt(base));
      ++count;
    }
    const quint64 next =
        static_cast<quint64>(reinterpret_cast<quintptr>(mbi.BaseAddress)) + mbi.RegionSize;
    if (next <= addr) break;
    addr = next;
  }
  CloseHandle(h);
  if (count == 0) rows << QStringLiteral("（0 区划）");
  rows.prepend(QStringLiteral("（D103/R-621 ★A · 附加 Map · %1 区）").arg(count));
  return rows;
}

QString AddressTableClient::buildAttachedHexDump(quint64 addr, quint32 byteCount,
                                                 bool withAsciiRuns, bool withUtf16Runs) const {
  if (pid_ == 0) return QStringLiteral("（无 pid · 请先附加）");
  if (addr == 0) return QStringLiteral("（地址为 0）");
  const auto rd = novus_scan::readBytes(pid_, addr, byteCount);
  if (!rd.ok) {
    return QStringLiteral("Dump 失败：%1").arg(QString::fromStdString(rd.error));
  }
  QString out;
  out += QStringLiteral("; Dump（D100 ★B · 【ForgeLab】F-08 / 【NovusDbg】N-16 子集 · 附加可读）\n");
  out += QStringLiteral("; 址=0x%1  读到=%2\n\n")
             .arg(addr, 0, 16)
             .arg(static_cast<qulonglong>(rd.data.size()));
  const size_t n = rd.data.size();
  for (size_t off = 0; off < n; off += 16) {
    out += QStringLiteral("%1  ").arg(addr + off, 16, 16, QLatin1Char('0'));
    QString ascii;
    for (size_t i = 0; i < 16; ++i) {
      if (off + i < n) {
        const unsigned char b = rd.data[off + i];
        out += QStringLiteral("%1 ").arg(b, 2, 16, QLatin1Char('0'));
        ascii += (b >= 32 && b < 127) ? QChar(static_cast<char>(b)) : QLatin1Char('.');
      } else {
        out += QStringLiteral("   ");
        ascii += QLatin1Char(' ');
      }
    }
    out += QStringLiteral(" |") + ascii + QStringLiteral("|\n");
  }
  if (withAsciiRuns) {
    out += QStringLiteral("\n; --- ASCII 串旁注（≥4 可打印 · 上限 24）---\n");
    int runs = 0;
    size_t i = 0;
    while (i < n && runs < 24) {
      while (i < n && !(rd.data[i] >= 32 && rd.data[i] < 127)) ++i;
      if (i >= n) break;
      const size_t start = i;
      while (i < n && rd.data[i] >= 32 && rd.data[i] < 127) ++i;
      const size_t len = i - start;
      if (len < 4) continue;
      QString s;
      for (size_t k = start; k < start + len; ++k) s += QChar(static_cast<char>(rd.data[k]));
      s.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
      s.replace(QLatin1Char('"'), QStringLiteral("\\\""));
      out += QStringLiteral("; ascii @+0x%1: \"%2\"\n").arg(start, 0, 16).arg(s);
      ++runs;
    }
    if (runs == 0) out += QStringLiteral("; （无 ≥4 可打印串）\n");
  }
  if (withUtf16Runs) {
    out += QStringLiteral("\n; --- UTF-16LE 串旁注（≥4 可打印 · 上限 24 · R-841）---\n");
    int runs = 0;
    size_t i = 0;
    auto isPrintU16 = [](quint16 c) -> bool { return c >= 32 && c < 127; };
    while (i + 1 < n && runs < 24) {
      while (i + 1 < n) {
        quint16 c = 0;
        memcpy(&c, rd.data.data() + i, 2);
        if (isPrintU16(c)) break;
        i += 2;
      }
      if (i + 1 >= n) break;
      const size_t start = i;
      QString s;
      while (i + 1 < n) {
        quint16 c = 0;
        memcpy(&c, rd.data.data() + i, 2);
        if (!isPrintU16(c)) break;
        s += QChar(c);
        i += 2;
      }
      if (s.size() < 4) continue;
      s.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
      s.replace(QLatin1Char('"'), QStringLiteral("\\\""));
      out += QStringLiteral("; u16 @+0x%1: \"%2\"\n").arg(start, 0, 16).arg(s);
      ++runs;
    }
    if (runs == 0) out += QStringLiteral("; （无 ≥4 UTF-16 可打印串）\n");
  }
  return out;
}

void AddressTableClient::refreshValuesFromProcess(const QVector<int>& onlyIndices,
                                                  bool restrictToIndices, int* okOut, int* failOut,
                                                  int* changedOut) {
  if (okOut) *okOut = 0;
  if (failOut) *failOut = 0;
  if (changedOut) *changedOut = 0;
  if (pid_ == 0) {
    emit failed(QStringLiteral("无 pid（请先附加）"));
    return;
  }
  if (rows_.isEmpty()) {
    emit log(QStringLiteral("AddressTable：无行可刷新"));
    return;
  }
  QVector<int> targets;
  if (!restrictToIndices) {
    targets.reserve(rows_.size());
    for (int i = 0; i < rows_.size(); ++i) targets.append(i);
  } else {
    for (int i : onlyIndices) {
      if (i >= 0 && i < rows_.size()) targets.append(i);
    }
  }
  if (targets.isEmpty()) {
    emit log(QStringLiteral("AddressTable：可见行无可刷"));
    return;
  }
  for (int i = 0; i < rows_.size(); ++i) rows_[i].valueChanged = false;
  int okN = 0;
  int failN = 0;
  int changedN = 0;
  for (int i : targets) {
    const quint8 sz = normalizeSize(rows_[i].sizeBytes);
    const quint64 addr = effectiveAddress(i);
    rows_[i].address = addr;
    const quint64 oldVal = rows_[i].value;
    const auto rd = novus_scan::readValue(pid_, addr, sz);
    if (!rd.ok) {
      ++failN;
      emit log(QStringLiteral("AddressTable：刷新失败 0x%1 · %2")
                   .arg(addr, 0, 16)
                   .arg(QString::fromStdString(rd.error)));
      continue;
    }
    rows_[i].value = rd.value;
    if (rd.value != oldVal) {
      rows_[i].valueChanged = true;
      ++changedN;
    }
    ++okN;
  }
  if (okOut) *okOut = okN;
  if (failOut) *failOut = failN;
  if (changedOut) *changedOut = changedN;
  emit rowsChanged();
  emit log(QStringLiteral("AddressTable：已刷新值 成功 %1 / 失败 %2 / 变化 %3")
               .arg(okN)
               .arg(failN)
               .arg(changedN));
}

void AddressTableClient::setFrozenAt(int index, bool frozen) {
  if (index < 0 || index >= rows_.size()) {
    return;
  }
  if (pid_ == 0) {
    emit failed(QStringLiteral("无 pid（请先附加）"));
    return;
  }
  rows_[index].frozen = frozen;
  if (frozen) {
    const quint8 sz = normalizeSize(rows_[index].sizeBytes);
    const quint64 addr = effectiveAddress(index);
    rows_[index].address = addr;
    const auto wr = novus_scan::writeValue(pid_, addr, rows_[index].value, sz);
    if (!wr.ok) {
      rows_[index].frozen = false;
      emit failed(QString::fromStdString(wr.error));
      emit rowsChanged();
      return;
    }
  }
  syncFreeze();
  emit rowsChanged();
  emit log(frozen ? QStringLiteral("AddressTable：冻结 %1").arg(formatRow(index))
                  : QStringLiteral("AddressTable：解冻 0x%1")
                        .arg(effectiveAddress(index), 16, 16, QLatin1Char('0')));
}

int AddressTableClient::removeAllFrozen() {
  int removed = 0;
  for (int i = rows_.size() - 1; i >= 0; --i) {
    if (!rows_[i].frozen) continue;
    removeAt(i);
    ++removed;
  }
  if (removed > 0) {
    emit log(QStringLiteral("AddressTable：已删冻结行 %1（D111 ★B）").arg(removed));
  } else {
    emit log(QStringLiteral("AddressTable：无冻结行可删"));
  }
  return removed;
}

int AddressTableClient::removeAllUnfrozen() {
  int removed = 0;
  for (int i = rows_.size() - 1; i >= 0; --i) {
    if (rows_[i].frozen) continue;
    removeAt(i);
    ++removed;
  }
  if (removed > 0) {
    emit log(QStringLiteral("AddressTable：已删未冻行 %1（D116 ★B）").arg(removed));
  } else {
    emit log(QStringLiteral("AddressTable：无未冻行可删"));
  }
  return removed;
}

int AddressTableClient::duplicateAt(int index) {
  if (index < 0 || index >= rows_.size()) return -1;
  if (rows_[index].parentIndex >= 0) {
    emit failed(QStringLiteral("子项不可再加入（请选根行）"));
    return -1;
  }
  AddressTableRow src = rows_[index];
  const quint64 addr = effectiveAddress(index);
  AddressTableRow row;
  row.address = addr;
  row.value = src.value;
  row.sizeBytes = normalizeSize(src.sizeBytes);
  row.frozen = false;
  row.group = src.group;
  row.description = src.description;
  row.parentIndex = -1;
  row.offset = 0;
  row.pointerBase = false;
  rows_.push_back(row);
  const int idx = rows_.size() - 1;
  emit rowsChanged();
  emit log(QStringLiteral("AddressTable：再加入 %1（D115 ★B）").arg(formatRow(idx)));
  return idx;
}

void AddressTableClient::setAllFrozen(bool frozen) {
  if (pid_ == 0) {
    emit failed(QStringLiteral("无 pid（请先附加）"));
    return;
  }
  if (rows_.isEmpty()) {
    emit log(QStringLiteral("AddressTable：无行可全冻/全解"));
    return;
  }
  int okN = 0;
  int failN = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    rows_[i].frozen = frozen;
    if (frozen) {
      const quint8 sz = normalizeSize(rows_[i].sizeBytes);
      const quint64 addr = effectiveAddress(i);
      rows_[i].address = addr;
      const auto wr = novus_scan::writeValue(pid_, addr, rows_[i].value, sz);
      if (!wr.ok) {
        rows_[i].frozen = false;
        ++failN;
        emit log(QStringLiteral("AddressTable：全冻失败 0x%1 · %2")
                     .arg(addr, 0, 16)
                     .arg(QString::fromStdString(wr.error)));
        continue;
      }
    }
    ++okN;
  }
  syncFreeze();
  emit rowsChanged();
  emit log(frozen ? QStringLiteral("AddressTable：全冻 成功 %1 / 失败 %2").arg(okN).arg(failN)
                  : QStringLiteral("AddressTable：全解 %1 行").arg(okN));
}

int AddressTableClient::invertAllFrozen() {
  if (pid_ == 0) {
    emit failed(QStringLiteral("无 pid（请先附加）"));
    return 0;
  }
  if (rows_.isEmpty()) {
    emit log(QStringLiteral("AddressTable：无行可反转冻结"));
    return 0;
  }
  int flipped = 0;
  int failN = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    const bool next = !rows_[i].frozen;
    rows_[i].frozen = next;
    if (next) {
      const quint8 sz = normalizeSize(rows_[i].sizeBytes);
      const quint64 addr = effectiveAddress(i);
      rows_[i].address = addr;
      const auto wr = novus_scan::writeValue(pid_, addr, rows_[i].value, sz);
      if (!wr.ok) {
        rows_[i].frozen = false;
        ++failN;
        emit log(QStringLiteral("AddressTable：反转冻失败 0x%1 · %2")
                     .arg(addr, 0, 16)
                     .arg(QString::fromStdString(wr.error)));
        continue;
      }
    }
    ++flipped;
  }
  syncFreeze();
  emit rowsChanged();
  emit log(QStringLiteral("AddressTable：反转冻结 成功 %1 / 失败 %2（D138 ★B）")
               .arg(flipped)
               .arg(failN));
  return flipped;
}

void AddressTableClient::syncFreeze() {
  if (!freeze_) {
    return;
  }
  if (pid_ == 0) {
    freeze_->clear();
    return;
  }
  std::vector<novus_scan::FreezeEntry> entries;
  for (int i = 0; i < rows_.size(); ++i) {
    if (!rows_[i].frozen) continue;
    novus_scan::FreezeEntry e;
    e.address = effectiveAddress(i);
    e.value = rows_[i].value;
    e.sizeBytes = normalizeSize(rows_[i].sizeBytes);
    entries.push_back(e);
  }
  freeze_->replaceEntries(pid_, std::move(entries));
}

QString AddressTableClient::formatRow(int index) const {
  if (index < 0 || index >= rows_.size()) return {};
  AddressTableRow copy = rows_[index];
  copy.address = effectiveAddress(index);
  return formatRow(copy);
}

QString AddressTableClient::formatRow(const AddressTableRow& r) const {
  const QString w = QStringLiteral("%1B").arg(normalizeSize(r.sizeBytes));
  QString g;
  if (!r.group.isEmpty()) g = QStringLiteral(" [g:%1]").arg(r.group);
  QString desc;
  if (!r.description.isEmpty()) desc = QStringLiteral(" 「%1」").arg(r.description);
  QString child;
  if (r.parentIndex >= 0) {
    child = QStringLiteral(" [+%1]").arg(r.offset, 0, 16);
  }
  const QString ptr = r.pointerBase ? QStringLiteral(" [ptr]") : QString();
  const QString chg = r.valueChanged ? QStringLiteral(" [Δ]") : QString();
  return QStringLiteral("0x%1  = %2  [%3]%4%5%6%7%8%9")
      .arg(r.address, 16, 16, QLatin1Char('0'))
      .arg(r.value)
      .arg(w)
      .arg(r.frozen ? QStringLiteral(" [冻]") : QString())
      .arg(g)
      .arg(desc)
      .arg(ptr)
      .arg(child)
      .arg(chg);
}

void AddressTableClient::setGroupAt(int index, const QString& group) {
  if (index < 0 || index >= rows_.size()) return;
  rows_[index].group = group.trimmed();
  emit rowsChanged();
  emit log(rows_[index].group.isEmpty()
               ? QStringLiteral("AddressTable：已清分组 0x%1")
                     .arg(rows_[index].address, 0, 16)
               : QStringLiteral("AddressTable：分组 %1").arg(formatRow(rows_[index])));
}

void AddressTableClient::setDescriptionAt(int index, const QString& description) {
  if (index < 0 || index >= rows_.size()) return;
  rows_[index].description = description.trimmed();
  emit rowsChanged();
  emit log(rows_[index].description.isEmpty()
               ? QStringLiteral("AddressTable：已清备注 0x%1")
                     .arg(effectiveAddress(index), 0, 16)
               : QStringLiteral("AddressTable：备注 %1").arg(formatRow(index)));
}

void AddressTableClient::toggleGroupCollapsed(const QString& group) {
  const QString key = group;  // 空=未分组
  if (collapsedGroups_.contains(key)) {
    collapsedGroups_.remove(key);
    emit log(key.isEmpty() ? QStringLiteral("AddressTable：展开（未分组）")
                           : QStringLiteral("AddressTable：展开「%1」").arg(key));
  } else {
    collapsedGroups_.insert(key);
    emit log(key.isEmpty() ? QStringLiteral("AddressTable：折叠（未分组）")
                           : QStringLiteral("AddressTable：折叠「%1」").arg(key));
  }
  emit rowsChanged();
}

void AddressTableClient::setAllGroupsCollapsed(bool collapsed) {
  QSet<QString> keys;
  keys.insert(QString());  // 未分组哨兵
  for (const auto& r : rows_) {
    const QString g = r.group.trimmed();
    if (!g.isEmpty()) keys.insert(g);
  }
  if (collapsed) {
    collapsedGroups_ = keys;
    emit log(QStringLiteral("AddressTable：全折 %1 组（D120 ★B）").arg(keys.size()));
  } else {
    collapsedGroups_.clear();
    emit log(QStringLiteral("AddressTable：全展（D120 ★B）"));
  }
  emit rowsChanged();
}

int AddressTableClient::clearAllGroups() {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].group.isEmpty()) continue;
    rows_[i].group.clear();
    ++n;
  }
  collapsedGroups_.clear();
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已清分组 %1 行（D121 ★B）").arg(n));
  } else {
    emit log(QStringLiteral("AddressTable：无分组可清"));
  }
  return n;
}

void AddressTableClient::countRows(int* totalOut, int* frozenOut) const {
  if (totalOut) *totalOut = rows_.size();
  int fz = 0;
  for (const auto& r : rows_) {
    if (r.frozen) ++fz;
  }
  if (frozenOut) *frozenOut = fz;
}

void AddressTableClient::countDescriptions(int* describedOut, int* undescribedOut) const {
  int d = 0;
  int u = 0;
  for (const auto& r : rows_) {
    if (r.description.trimmed().isEmpty())
      ++u;
    else
      ++d;
  }
  if (describedOut) *describedOut = d;
  if (undescribedOut) *undescribedOut = u;
}

int AddressTableClient::clearAllDescriptions() {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].description.isEmpty()) continue;
    rows_[i].description.clear();
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已清备注 %1 行（D123 ★B）").arg(n));
  } else {
    emit log(QStringLiteral("AddressTable：无备注可清"));
  }
  return n;
}

int AddressTableClient::removeAllUndescribed() {
  int removed = 0;
  for (int i = rows_.size() - 1; i >= 0; --i) {
    if (!rows_[i].description.trimmed().isEmpty()) continue;
    removeAt(i);
    ++removed;
  }
  if (removed > 0) {
    emit log(QStringLiteral("AddressTable：已删无备注行 %1（D135 ★B）").arg(removed));
  } else {
    emit log(QStringLiteral("AddressTable：无无备注行可删"));
  }
  return removed;
}

int AddressTableClient::removeAllUngrouped() {
  int removed = 0;
  for (int i = rows_.size() - 1; i >= 0; --i) {
    if (!rows_[i].group.trimmed().isEmpty()) continue;
    removeAt(i);
    ++removed;
  }
  if (removed > 0) {
    emit log(QStringLiteral("AddressTable：已删无分组行 %1（D139 ★B）").arg(removed));
  } else {
    emit log(QStringLiteral("AddressTable：无无分组行可删"));
  }
  return removed;
}

int AddressTableClient::removeAllPointer() {
  int removed = 0;
  for (int i = rows_.size() - 1; i >= 0; --i) {
    if (!rows_[i].pointerBase) continue;
    removeAt(i);
    ++removed;
  }
  if (removed > 0) {
    emit log(QStringLiteral("AddressTable：已删有指针行 %1（D255 ★B）").arg(removed));
  } else {
    emit log(QStringLiteral("AddressTable：无有指针行可删"));
  }
  return removed;
}

int AddressTableClient::removeAllNonPointer() {
  int removed = 0;
  for (int i = rows_.size() - 1; i >= 0; --i) {
    if (rows_[i].pointerBase) continue;
    removeAt(i);
    ++removed;
  }
  if (removed > 0) {
    emit log(QStringLiteral("AddressTable：已删无指针行 %1（D256 ★B）").arg(removed));
  } else {
    emit log(QStringLiteral("AddressTable：无无指针行可删"));
  }
  return removed;
}

int AddressTableClient::clearAllPointerBases() {
  return setAllPointerBases(false);
}

int AddressTableClient::setAllPointerBases(bool on) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].parentIndex >= 0) continue;
    if (rows_[i].pointerBase == on) continue;
    rows_[i].pointerBase = on;
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(on ? QStringLiteral("AddressTable：已标指针 %1 根行（D258 ★B）").arg(n)
                : QStringLiteral("AddressTable：已取消指针 %1 根行（D257/D259 ★B）").arg(n));
  } else {
    emit log(on ? QStringLiteral("AddressTable：无根行可标指针")
                : QStringLiteral("AddressTable：无指针标记可清"));
  }
  return n;
}

int AddressTableClient::invertAllPointerBases() {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].parentIndex >= 0) continue;
    rows_[i].pointerBase = !rows_[i].pointerBase;
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：指针标记取反 %1 根行（D266 ★B）").arg(n));
  } else {
    emit log(QStringLiteral("AddressTable：无根行可取反指针"));
  }
  return n;
}

void AddressTableClient::countPointers(int* pointerOut, int* nonPointerOut) const {
  int p = 0;
  int np = 0;
  for (const auto& r : rows_) {
    if (r.pointerBase) ++p;
    else ++np;
  }
  if (pointerOut) *pointerOut = p;
  if (nonPointerOut) *nonPointerOut = np;
}

int AddressTableClient::setFrozenByPointer(bool wantPointer, bool frozen) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].pointerBase != wantPointer) continue;
    if (rows_[i].frozen == frozen) continue;
    rows_[i].frozen = frozen;
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：%1 %2 行 %3（D262–D265 ★B）")
                 .arg(frozen ? QStringLiteral("已冻") : QStringLiteral("已解冻"))
                 .arg(wantPointer ? QStringLiteral("有指针") : QStringLiteral("无指针"))
                 .arg(n));
  } else {
    emit log(QStringLiteral("AddressTable：无匹配行可改冻态"));
  }
  return n;
}
int AddressTableClient::clearDescriptionsByPointer(bool wantPointer) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].pointerBase != wantPointer) continue;
    if (rows_[i].description.isEmpty()) continue;
    rows_[i].description.clear();
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已清%1备注 %2（D267/D268 ★B）")
                 .arg(wantPointer ? QStringLiteral("有指针") : QStringLiteral("无指针"))
                 .arg(n));
  } else {
    emit log(QStringLiteral("AddressTable：无匹配备注可清"));
  }
  return n;
}

int AddressTableClient::clearGroupsByPointer(bool wantPointer) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].pointerBase != wantPointer) continue;
    if (rows_[i].group.isEmpty()) continue;
    rows_[i].group.clear();
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已清%1分组 %2（D269/D270 ★B）")
                 .arg(wantPointer ? QStringLiteral("有指针") : QStringLiteral("无指针"))
                 .arg(n));
  } else {
    emit log(QStringLiteral("AddressTable：无匹配分组可清"));
  }
  return n;
}

void AddressTableClient::countDescriptionsByPointer(bool wantPointer, int* describedOut,
                                                    int* undescribedOut) const {
  int d = 0;
  int u = 0;
  for (const auto& r : rows_) {
    if (r.pointerBase != wantPointer) continue;
    if (r.description.trimmed().isEmpty()) ++u;
    else ++d;
  }
  if (describedOut) *describedOut = d;
  if (undescribedOut) *undescribedOut = u;
}

void AddressTableClient::countGroupsByPointer(bool wantPointer, int* groupedOut,
                                              int* ungroupedOut) const {
  int g = 0;
  int u = 0;
  for (const auto& r : rows_) {
    if (r.pointerBase != wantPointer) continue;
    if (r.group.trimmed().isEmpty()) ++u;
    else ++g;
  }
  if (groupedOut) *groupedOut = g;
  if (ungroupedOut) *ungroupedOut = u;
}

int AddressTableClient::setFrozenByPointerDescribed(bool wantPointer, bool wantDescribed,
                                                    bool frozen) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].pointerBase != wantPointer) continue;
    const bool hasDesc = !rows_[i].description.trimmed().isEmpty();
    if (hasDesc != wantDescribed) continue;
    if (rows_[i].frozen == frozen) continue;
    rows_[i].frozen = frozen;
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：%1 %2%3 %4（D275–D278 ★B）")
                 .arg(frozen ? QStringLiteral("已冻") : QStringLiteral("已解冻"))
                 .arg(wantPointer ? QStringLiteral("有指针") : QStringLiteral("无指针"))
                 .arg(wantDescribed ? QStringLiteral("有备注") : QStringLiteral("无备注"))
                 .arg(n));
  } else {
    emit log(QStringLiteral("AddressTable：无匹配行可改冻态"));
  }
  return n;
}

int AddressTableClient::setFrozenByPointerGrouped(bool wantPointer, bool wantGrouped,
                                                  bool frozen) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].pointerBase != wantPointer) continue;
    const bool hasGroup = !rows_[i].group.trimmed().isEmpty();
    if (hasGroup != wantGrouped) continue;
    if (rows_[i].frozen == frozen) continue;
    rows_[i].frozen = frozen;
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：%1 %2%3 %4（D279–D282 ★B）")
                 .arg(frozen ? QStringLiteral("已冻") : QStringLiteral("已解冻"))
                 .arg(wantPointer ? QStringLiteral("有指针") : QStringLiteral("无指针"))
                 .arg(wantGrouped ? QStringLiteral("有组") : QStringLiteral("无组"))
                 .arg(n));
  } else {
    emit log(QStringLiteral("AddressTable：无匹配行可改冻态"));
  }
  return n;
}
int AddressTableClient::setFrozenByGroupedDescribed(bool wantGrouped, bool wantDescribed, bool frozen) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    const bool grouped = !rows_[i].group.trimmed().isEmpty();
    if (grouped != wantGrouped) continue;
    const bool described = !rows_[i].description.trimmed().isEmpty();
    if (described != wantDescribed) continue;
    if (rows_[i].frozen == frozen) continue;
    rows_[i].frozen = frozen;
    ++n;
  }
  if (n > 0) {
    syncFreeze();
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已%1有组×备注筛选 %2（D319+ ★B）")
                 .arg(frozen ? QStringLiteral("冻结") : QStringLiteral("解冻"))
                 .arg(n));
  } else {
    emit log(QStringLiteral("AddressTable：无匹配行可改冻结"));
  }
  return n;
}
int AddressTableClient::setFrozenByGrouped(bool wantGrouped, bool frozen) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    const bool grouped = !rows_[i].group.trimmed().isEmpty();
    if (grouped != wantGrouped) continue;
    if (rows_[i].frozen == frozen) continue;
    rows_[i].frozen = frozen;
    ++n;
  }
  if (n > 0) {
    syncFreeze();
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已%1%2 %3（D346+ ★B）")
                 .arg(frozen ? QStringLiteral("冻结") : QStringLiteral("解冻"))
                 .arg(wantGrouped ? QStringLiteral("有组") : QStringLiteral("无组"))
                 .arg(n));
  }
  return n;
}

int AddressTableClient::setFrozenByDescribed(bool wantDescribed, bool frozen) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    const bool described = !rows_[i].description.trimmed().isEmpty();
    if (described != wantDescribed) continue;
    if (rows_[i].frozen == frozen) continue;
    rows_[i].frozen = frozen;
    ++n;
  }
  if (n > 0) {
    syncFreeze();
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已%1%2 %3（D348+ ★B）")
                 .arg(frozen ? QStringLiteral("冻结") : QStringLiteral("解冻"))
                 .arg(wantDescribed ? QStringLiteral("有备注") : QStringLiteral("无备注"))
                 .arg(n));
  }
  return n;
}

int AddressTableClient::setAllDescriptions(const QString& description) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].description == description) continue;
    rows_[i].description = description;
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：全表统一备注 %1（D358 ★B）").arg(n));
  }
  return n;
}

int AddressTableClient::setAllGroups(const QString& group) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].group == group) continue;
    rows_[i].group = group;
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：全表统一分组 %1（D360 ★B）").arg(n));
  }
  return n;
}
int AddressTableClient::removeByFrozenPointer(bool wantFrozen, bool wantPointer) {
  int n = 0;
  for (int i = rows_.size() - 1; i >= 0; --i) {
    if (rows_[i].frozen != wantFrozen) continue;
    if (rows_[i].pointerBase != wantPointer) continue;
    rows_.removeAt(i);
    ++n;
  }
  if (n > 0) {
    syncFreeze();
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已删冻×指针筛选 %1（D382+ ★B）").arg(n));
  }
  return n;
}

int AddressTableClient::removeByGroupedDescribed(bool wantGrouped, bool wantDescribed) {
  int n = 0;
  for (int i = rows_.size() - 1; i >= 0; --i) {
    const bool grouped = !rows_[i].group.trimmed().isEmpty();
    if (grouped != wantGrouped) continue;
    const bool described = !rows_[i].description.trimmed().isEmpty();
    if (described != wantDescribed) continue;
    rows_.removeAt(i);
    ++n;
  }
  if (n > 0) {
    syncFreeze();
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已删组×备注筛选 %1（D384+ ★B）").arg(n));
  }
  return n;
}

int AddressTableClient::setDescriptionByGrouped(bool wantGrouped, const QString& description) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    const bool grouped = !rows_[i].group.trimmed().isEmpty();
    if (grouped != wantGrouped) continue;
    if (rows_[i].description == description) continue;
    rows_[i].description = description;
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已设%1备注 %2（D386+ ★B）")
                 .arg(wantGrouped ? QStringLiteral("有组") : QStringLiteral("无组"))
                 .arg(n));
  }
  return n;
}

int AddressTableClient::setGroupByDescribed(bool wantDescribed, const QString& group) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    const bool described = !rows_[i].description.trimmed().isEmpty();
    if (described != wantDescribed) continue;
    if (rows_[i].group == group) continue;
    rows_[i].group = group;
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已设%1分组 %2（D388+ ★B）")
                 .arg(wantDescribed ? QStringLiteral("有备注") : QStringLiteral("无备注"))
                 .arg(n));
  }
  return n;
}




int AddressTableClient::setDescriptionByPointer(bool wantPointer, const QString& description) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].pointerBase != wantPointer) continue;
    if (rows_[i].description == description) continue;
    rows_[i].description = description;
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已设%1备注 %2（D283 ★B）")
                 .arg(wantPointer ? QStringLiteral("有指针") : QStringLiteral("无指针"))
                 .arg(n));
  } else {
    emit log(QStringLiteral("AddressTable：无匹配行可设备注"));
  }
  return n;
}
int AddressTableClient::setGroupByPointer(bool wantPointer, const QString& group) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].pointerBase != wantPointer) continue;
    if (rows_[i].group == group) continue;
    rows_[i].group = group;
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已设%1分组 %2（D293/D294 ★B）")
                 .arg(wantPointer ? QStringLiteral("有指针") : QStringLiteral("无指针"))
                 .arg(n));
  } else {
    emit log(QStringLiteral("AddressTable：无匹配行可设分组"));
  }
  return n;
}



void AddressTableClient::countGroups(int* groupedOut, int* ungroupedOut,
                                     int* uniqueGroupsOut) const {
  int g = 0;
  int u = 0;
  QSet<QString> names;
  for (const auto& r : rows_) {
    const QString name = r.group.trimmed();
    if (name.isEmpty()) {
      ++u;
    } else {
      ++g;
      names.insert(name);
    }
  }
  if (groupedOut) *groupedOut = g;
  if (ungroupedOut) *ungroupedOut = u;
  if (uniqueGroupsOut) *uniqueGroupsOut = names.size();
}

bool AddressTableClient::saveToFile(const QString& path) {
  if (path.isEmpty()) {
    emit failed(QStringLiteral("保存路径为空"));
    return false;
  }
  QJsonObject root;
  root.insert(QStringLiteral("format"), QStringLiteral("novuslab.nltable"));
  root.insert(QStringLiteral("version"), 2);
  root.insert(QStringLiteral("note"),
              QStringLiteral("D71/D73/D92/D96 subset of ForgeLab .CT — not binary CT compatible"));
  QJsonArray arr;
  for (int i = 0; i < rows_.size(); ++i) {
    const auto& r = rows_[i];
    QJsonObject o;
    o.insert(QStringLiteral("address"),
             QStringLiteral("0x%1").arg(effectiveAddress(i), 0, 16));
    o.insert(QStringLiteral("value"), static_cast<double>(r.value));
    o.insert(QStringLiteral("sizeBytes"), static_cast<int>(normalizeSize(r.sizeBytes)));
    o.insert(QStringLiteral("frozen"), r.frozen);
    if (!r.group.isEmpty()) o.insert(QStringLiteral("group"), r.group);
    if (!r.description.isEmpty()) o.insert(QStringLiteral("description"), r.description);
    if (r.parentIndex >= 0) {
      o.insert(QStringLiteral("parentIndex"), r.parentIndex);
      o.insert(QStringLiteral("offset"), static_cast<double>(r.offset));
    }
    if (r.pointerBase) o.insert(QStringLiteral("pointerBase"), true);
    arr.append(o);
  }
  root.insert(QStringLiteral("rows"), arr);

  QFile f(path);
  if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    emit failed(QStringLiteral("无法写入：%1").arg(path));
    return false;
  }
  f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
  f.close();
  emit log(QStringLiteral("AddressTable：已保存 %1 行 → %2").arg(rows_.size()).arg(path));
  return true;
}

bool AddressTableClient::loadFromFile(const QString& path) {
  if (path.isEmpty()) {
    emit failed(QStringLiteral("加载路径为空"));
    return false;
  }
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) {
    emit failed(QStringLiteral("无法读取：%1").arg(path));
    return false;
  }
  QJsonParseError err{};
  const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
  f.close();
  if (err.error != QJsonParseError::NoError || !doc.isObject()) {
    emit failed(QStringLiteral("JSON 解析失败：%1").arg(err.errorString()));
    return false;
  }
  const QJsonObject root = doc.object();
  if (root.value(QStringLiteral("format")).toString() != QStringLiteral("novuslab.nltable")) {
    emit failed(QStringLiteral("不是 novuslab.nltable 格式"));
    return false;
  }
  const QJsonArray arr = root.value(QStringLiteral("rows")).toArray();
  QVector<AddressTableRow> loaded;
  loaded.reserve(arr.size());
  for (const auto& v : arr) {
    const QJsonObject o = v.toObject();
    QString a = o.value(QStringLiteral("address")).toString().trimmed();
    if (a.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) a = a.mid(2);
    bool okA = false;
    const quint64 addr = a.toULongLong(&okA, 16);
    if (!okA || addr == 0) continue;
    AddressTableRow row;
    row.address = addr;
    row.value = static_cast<quint64>(o.value(QStringLiteral("value")).toDouble());
    row.sizeBytes = normalizeSize(static_cast<quint8>(o.value(QStringLiteral("sizeBytes")).toInt(4)));
    row.frozen = o.value(QStringLiteral("frozen")).toBool(false);
    row.group = o.value(QStringLiteral("group")).toString();
    row.description = o.value(QStringLiteral("description")).toString();
    row.parentIndex = o.value(QStringLiteral("parentIndex")).toInt(-1);
    row.offset = static_cast<qint64>(o.value(QStringLiteral("offset")).toDouble(0));
    row.pointerBase = o.value(QStringLiteral("pointerBase")).toBool(false);
    if (row.parentIndex >= 0) row.pointerBase = false;
    loaded.push_back(row);
  }
  // 校验一层：非法父/孙项降为根
  for (int i = 0; i < loaded.size(); ++i) {
    int p = loaded[i].parentIndex;
    if (p < 0 || p >= loaded.size() || p == i || loaded[p].parentIndex >= 0) {
      loaded[i].parentIndex = -1;
      loaded[i].offset = 0;
    } else {
      loaded[i].address =
          static_cast<quint64>(static_cast<qint64>(loaded[p].address) + loaded[i].offset);
    }
  }
  rows_ = loaded;
  // 加载后先不解冻写盘（需已附加）；冻状态保留，sync 若有 pid
  syncFreeze();
  emit rowsChanged();
  emit log(QStringLiteral("AddressTable：已加载 %1 行 ← %2").arg(rows_.size()).arg(path));
  return true;
}

bool AddressTableClient::saveToCtFile(const QString& path) {
  if (path.isEmpty()) {
    emit failed(QStringLiteral("保存路径为空"));
    return false;
  }
  QFile f(path);
  if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
    emit failed(QStringLiteral("无法写入：%1").arg(path));
    return false;
  }

  QMap<QString, QVector<int>> byGroup;
  QVector<int> ungrouped;
  for (int i = 0; i < rows_.size(); ++i) {
    const QString g = rows_[i].group.trimmed();
    if (g.isEmpty())
      ungrouped.push_back(i);
    else
      byGroup[g].push_back(i);
  }

  QXmlStreamWriter xml(&f);
  xml.setAutoFormatting(true);
  xml.writeStartDocument();
  xml.writeStartElement(QStringLiteral("CheatTable"));
  xml.writeAttribute(QStringLiteral("CheatEngineTableVersion"), QStringLiteral("42"));
  xml.writeStartElement(QStringLiteral("CheatEntries"));

  int id = 0;
  auto writeEntry = [&](int rowIndex) {
    const auto& r = rows_[rowIndex];
    const QString desc =
        r.description.isEmpty() ? QStringLiteral("No description") : r.description;
    xml.writeStartElement(QStringLiteral("CheatEntry"));
    xml.writeTextElement(QStringLiteral("ID"), QString::number(id++));
    xml.writeTextElement(QStringLiteral("Description"), QStringLiteral("\"%1\"").arg(desc));
    xml.writeTextElement(QStringLiteral("VariableType"), ctVariableType(normalizeSize(r.sizeBytes)));
    xml.writeTextElement(QStringLiteral("Address"),
                         QStringLiteral("%1").arg(effectiveAddress(rowIndex), 0, 16).toUpper());
    if (r.frozen) xml.writeTextElement(QStringLiteral("Active"), QStringLiteral("1"));
    xml.writeEndElement();  // CheatEntry
  };

  for (auto it = byGroup.constBegin(); it != byGroup.constEnd(); ++it) {
    xml.writeStartElement(QStringLiteral("CheatEntry"));
    xml.writeTextElement(QStringLiteral("ID"), QString::number(id++));
    xml.writeTextElement(QStringLiteral("Description"), QStringLiteral("\"%1\"").arg(it.key()));
    xml.writeTextElement(QStringLiteral("GroupHeader"), QStringLiteral("1"));
    xml.writeStartElement(QStringLiteral("CheatEntries"));
    for (int i : it.value()) writeEntry(i);
    xml.writeEndElement();
    xml.writeEndElement();
  }
  for (int i : ungrouped) writeEntry(i);

  xml.writeEndElement();  // CheatEntries
  xml.writeEndElement();  // CheatTable
  xml.writeEndDocument();
  f.close();
  emit log(QStringLiteral("AddressTable：已导出 .CT %1 行 → %2").arg(rows_.size()).arg(path));
  return true;
}

bool AddressTableClient::loadFromCtFile(const QString& path) {
  if (path.isEmpty()) {
    emit failed(QStringLiteral("加载路径为空"));
    return false;
  }
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) {
    emit failed(QStringLiteral("无法读取：%1").arg(path));
    return false;
  }

  auto stripQuotes = [](QString s) {
    s = s.trimmed();
    if (s.size() >= 2 && s.startsWith(QLatin1Char('"')) && s.endsWith(QLatin1Char('"')))
      s = s.mid(1, s.size() - 2);
    return s;
  };

  // 递归：当前在 CheatEntry 的 StartElement 上。
  std::function<void(QXmlStreamReader&, const QString&, QVector<AddressTableRow>*)> parseEntry;
  parseEntry = [&](QXmlStreamReader& xml, const QString& parentGroup, QVector<AddressTableRow>* out) {
    QString description;
    QString varType = QStringLiteral("4 Bytes");
    QString addressText;
    bool groupHeader = false;
    bool active = false;

    while (!(xml.isEndElement() && xml.name() == QLatin1String("CheatEntry")) && !xml.atEnd()) {
      xml.readNext();
      if (!xml.isStartElement()) continue;
      const auto n = xml.name();
      if (n == QLatin1String("Description")) {
        description = stripQuotes(xml.readElementText());
      } else if (n == QLatin1String("VariableType")) {
        varType = xml.readElementText();
      } else if (n == QLatin1String("Address")) {
        addressText = xml.readElementText().trimmed();
      } else if (n == QLatin1String("GroupHeader")) {
        groupHeader = (xml.readElementText().trimmed() == QStringLiteral("1"));
      } else if (n == QLatin1String("Active")) {
        active = (xml.readElementText().trimmed() == QStringLiteral("1"));
      } else if (n == QLatin1String("CheatEntries")) {
        const QString childGroup = groupHeader ? description : parentGroup;
        while (!(xml.isEndElement() && xml.name() == QLatin1String("CheatEntries")) && !xml.atEnd()) {
          xml.readNext();
          if (xml.isStartElement() && xml.name() == QLatin1String("CheatEntry")) {
            parseEntry(xml, childGroup, out);
          }
        }
      } else {
        xml.skipCurrentElement();
      }
    }

    if (groupHeader) return;
    if (addressText.isEmpty()) return;
    QString a = addressText;
    if (a.startsWith(QStringLiteral("0x"), Qt::CaseInsensitive)) a = a.mid(2);
    bool okA = false;
    const quint64 addr = a.toULongLong(&okA, 16);
    if (!okA || addr == 0) return;
    AddressTableRow row;
    row.address = addr;
    row.value = 0;
    row.sizeBytes = ctSizeFromType(varType);
    row.frozen = active;
    row.group = parentGroup;
    if (!description.isEmpty() &&
        description.compare(QStringLiteral("No description"), Qt::CaseInsensitive) != 0) {
      row.description = description;
    }
    out->push_back(row);
  };

  QVector<AddressTableRow> loaded;
  QXmlStreamReader xml(&f);
  while (!xml.atEnd()) {
    xml.readNext();
    if (xml.isStartElement() && xml.name() == QLatin1String("CheatEntry")) {
      parseEntry(xml, QString(), &loaded);
    }
  }
  f.close();

  if (xml.hasError()) {
    emit failed(QStringLiteral(".CT 解析失败：%1").arg(xml.errorString()));
    return false;
  }
  if (loaded.isEmpty()) {
    emit failed(QStringLiteral(".CT 无可用地址条目（脚本/AA 项已跳过）"));
    return false;
  }

  rows_ = loaded;
  syncFreeze();
  emit rowsChanged();
  emit log(QStringLiteral("AddressTable：已导入 .CT %1 行 ← %2").arg(rows_.size()).arg(path));
  return true;
}

int AddressTableClient::removeByFrozenDescribed(bool wantFrozen, bool wantDescribed) {
  int n = 0;
  for (int i = rows_.size() - 1; i >= 0; --i) {
    if (rows_[i].frozen != wantFrozen) continue;
    const bool described = !rows_[i].description.trimmed().isEmpty();
    if (described != wantDescribed) continue;
    rows_.removeAt(i);
    ++n;
  }
  if (n > 0) {
    syncFreeze();
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已删冻×备注筛选 %1（D402+ ★B）").arg(n));
  }
  return n;
}

int AddressTableClient::removeByFrozenGrouped(bool wantFrozen, bool wantGrouped) {
  int n = 0;
  for (int i = rows_.size() - 1; i >= 0; --i) {
    if (rows_[i].frozen != wantFrozen) continue;
    const bool grouped = !rows_[i].group.trimmed().isEmpty();
    if (grouped != wantGrouped) continue;
    rows_.removeAt(i);
    ++n;
  }
  if (n > 0) {
    syncFreeze();
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已删冻×组筛选 %1（D404+ ★B）").arg(n));
  }
  return n;
}

int AddressTableClient::removeByPointerDescribed(bool wantPointer, bool wantDescribed) {
  int n = 0;
  for (int i = rows_.size() - 1; i >= 0; --i) {
    if (rows_[i].pointerBase != wantPointer) continue;
    const bool described = !rows_[i].description.trimmed().isEmpty();
    if (described != wantDescribed) continue;
    rows_.removeAt(i);
    ++n;
  }
  if (n > 0) {
    syncFreeze();
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已删指针×备注筛选 %1（D406+ ★B）").arg(n));
  }
  return n;
}

int AddressTableClient::removeByPointerGrouped(bool wantPointer, bool wantGrouped) {
  int n = 0;
  for (int i = rows_.size() - 1; i >= 0; --i) {
    if (rows_[i].pointerBase != wantPointer) continue;
    const bool grouped = !rows_[i].group.trimmed().isEmpty();
    if (grouped != wantGrouped) continue;
    rows_.removeAt(i);
    ++n;
  }
  if (n > 0) {
    syncFreeze();
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已删指针×组筛选 %1（D414+ ★B）").arg(n));
  }
  return n;
}

int AddressTableClient::setDescriptionByFrozen(bool wantFrozen, const QString& description) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].frozen != wantFrozen) continue;
    if (rows_[i].description == description) continue;
    rows_[i].description = description;
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已设%1备注 %2（D408+ ★B）")
                 .arg(wantFrozen ? QStringLiteral("冻行") : QStringLiteral("未冻"))
                 .arg(n));
  }
  return n;
}

int AddressTableClient::setGroupByFrozen(bool wantFrozen, const QString& group) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].frozen != wantFrozen) continue;
    if (rows_[i].group == group) continue;
    rows_[i].group = group;
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已设%1分组 %2（D410+ ★B）")
                 .arg(wantFrozen ? QStringLiteral("冻行") : QStringLiteral("未冻"))
                 .arg(n));
  }
  return n;
}


int AddressTableClient::setDescriptionByFrozenGrouped(bool wantFrozen, bool wantGrouped, const QString& description) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].frozen != wantFrozen) continue;
    const bool grouped = !rows_[i].group.trimmed().isEmpty();
    if (grouped != wantGrouped) continue;
    if (rows_[i].description == description) continue;
    rows_[i].description = description;
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已设冻×组备注 %1（D432+ ★B）").arg(n));
  }
  return n;
}

int AddressTableClient::setGroupByFrozenDescribed(bool wantFrozen, bool wantDescribed, const QString& group) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].frozen != wantFrozen) continue;
    const bool described = !rows_[i].description.trimmed().isEmpty();
    if (described != wantDescribed) continue;
    if (rows_[i].group == group) continue;
    rows_[i].group = group;
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已设冻×备注分组 %1（D434+ ★B）").arg(n));
  }
  return n;
}

int AddressTableClient::setDescriptionByPointerGrouped(bool wantPointer, bool wantGrouped, const QString& description) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].pointerBase != wantPointer) continue;
    const bool grouped = !rows_[i].group.trimmed().isEmpty();
    if (grouped != wantGrouped) continue;
    if (rows_[i].description == description) continue;
    rows_[i].description = description;
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已设指针×组备注 %1（D440+ ★B）").arg(n));
  }
  return n;
}

int AddressTableClient::setGroupByPointerDescribed(bool wantPointer, bool wantDescribed, const QString& group) {
  int n = 0;
  for (int i = 0; i < rows_.size(); ++i) {
    if (rows_[i].pointerBase != wantPointer) continue;
    const bool described = !rows_[i].description.trimmed().isEmpty();
    if (described != wantDescribed) continue;
    if (rows_[i].group == group) continue;
    rows_[i].group = group;
    ++n;
  }
  if (n > 0) {
    emit rowsChanged();
    emit log(QStringLiteral("AddressTable：已设指针×备注分组 %1（D442+ ★B）").arg(n));
  }
  return n;
}
