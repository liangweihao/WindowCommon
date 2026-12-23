#include "novus_scan/StringScan.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cctype>
#include <cstdint>
#include <cstring>
#include <regex>
#include <string>
#include <vector>

namespace novus_scan {
namespace {

bool regionReadable(DWORD protect) {
  const DWORD p = protect & 0xFF;
  switch (p) {
    case PAGE_READONLY:
    case PAGE_READWRITE:
    case PAGE_WRITECOPY:
    case PAGE_EXECUTE_READ:
    case PAGE_EXECUTE_READWRITE:
    case PAGE_EXECUTE_WRITECOPY:
      return true;
    default:
      return false;
  }
}

std::string winErrorMessage(DWORD code) {
  char buf[256] = {};
  FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, code, 0, buf,
                 static_cast<DWORD>(sizeof(buf)), nullptr);
  std::string s(buf);
  while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
  if (s.empty()) s = "Win32 error " + std::to_string(code);
  return s;
}

bool patternHasWildcard(const std::string& text) {
  return text.find('*') != std::string::npos || text.find('?') != std::string::npos;
}

std::vector<std::uint8_t> encodeNeedle(const std::string& text, StringEncoding enc,
                                       std::string* error) {
  std::vector<std::uint8_t> needle;
  if (text.empty()) {
    *error = "empty string";
    return needle;
  }
  if (enc == StringEncoding::Ascii) {
    needle.assign(text.begin(), text.end());
    return needle;
  }
  int wlen = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), nullptr, 0);
  if (wlen <= 0) {
    *error = "MultiByteToWideChar failed";
    return needle;
  }
  std::vector<wchar_t> wide(static_cast<size_t>(wlen));
  MultiByteToWideChar(CP_UTF8, 0, text.c_str(), static_cast<int>(text.size()), &wide[0], wlen);
  needle.resize(static_cast<size_t>(wlen) * 2);
  std::memcpy(needle.data(), wide.data(), needle.size());
  return needle;
}

bool matchAtExact(const std::uint8_t* hay, const std::uint8_t* needle, std::size_t nlen,
                  StringEncoding enc, bool caseInsensitive) {
  if (!caseInsensitive) {
    return std::memcmp(hay, needle, nlen) == 0;
  }
  if (enc == StringEncoding::Ascii) {
    for (std::size_t i = 0; i < nlen; ++i) {
      if (std::tolower(hay[i]) != std::tolower(needle[i])) return false;
    }
    return true;
  }
  if (nlen % 2 != 0) return false;
  const auto* ha = reinterpret_cast<const wchar_t*>(hay);
  const auto* ne = reinterpret_cast<const wchar_t*>(needle);
  const std::size_t nchars = nlen / 2;
  for (std::size_t i = 0; i < nchars; ++i) {
    if (towlower(ha[i]) != towlower(ne[i])) return false;
  }
  return true;
}

bool charEq(unsigned char a, unsigned char b, bool caseInsensitive) {
  return caseInsensitive ? (std::tolower(a) == std::tolower(b)) : (a == b);
}

bool wcharEq(wchar_t a, wchar_t b, bool caseInsensitive) {
  return caseInsensitive ? (towlower(a) == towlower(b)) : (a == b);
}

/** 从 hay[0] 起做 glob；成功返回消耗字节数（>0），失败 0。* 最多吞 maxStar 字节。 */
std::size_t matchGlobAscii(const std::uint8_t* hay, std::size_t hayAvail, const std::string& pat,
                           bool caseInsensitive, std::size_t maxStar) {
  std::size_t hi = 0;
  std::size_t pi = 0;
  std::size_t starHi = static_cast<std::size_t>(-1);
  std::size_t starPi = static_cast<std::size_t>(-1);
  std::size_t starUsed = 0;

  while (hi < hayAvail || pi < pat.size()) {
    if (pi < pat.size() && pat[pi] == '*') {
      starPi = ++pi;
      starHi = hi;
      starUsed = 0;
      continue;
    }
    if (pi < pat.size() && hi < hayAvail &&
        (pat[pi] == '?' || charEq(hay[hi], static_cast<unsigned char>(pat[pi]), caseInsensitive))) {
      ++hi;
      ++pi;
      continue;
    }
    if (starPi != static_cast<std::size_t>(-1) && starUsed < maxStar && starHi < hayAvail) {
      ++starUsed;
      hi = ++starHi;
      pi = starPi;
      continue;
    }
    if (pi >= pat.size()) return hi;
    return 0;
  }
  return (pi >= pat.size()) ? hi : 0;
}

std::size_t matchGlobUtf16(const std::uint8_t* hay, std::size_t hayAvail, const std::wstring& pat,
                           bool caseInsensitive, std::size_t maxStarChars) {
  if (hayAvail % 2 != 0) hayAvail -= 1;
  const auto* ha = reinterpret_cast<const wchar_t*>(hay);
  const std::size_t hayChars = hayAvail / 2;
  std::size_t hi = 0;
  std::size_t pi = 0;
  std::size_t starHi = static_cast<std::size_t>(-1);
  std::size_t starPi = static_cast<std::size_t>(-1);
  std::size_t starUsed = 0;

  while (hi < hayChars || pi < pat.size()) {
    if (pi < pat.size() && pat[pi] == L'*') {
      starPi = ++pi;
      starHi = hi;
      starUsed = 0;
      continue;
    }
    if (pi < pat.size() && hi < hayChars &&
        (pat[pi] == L'?' || wcharEq(ha[hi], pat[pi], caseInsensitive))) {
      ++hi;
      ++pi;
      continue;
    }
    if (starPi != static_cast<std::size_t>(-1) && starUsed < maxStarChars && starHi < hayChars) {
      ++starUsed;
      hi = ++starHi;
      pi = starPi;
      continue;
    }
    if (pi >= pat.size()) return hi * 2;
    return 0;
  }
  return (pi >= pat.size()) ? hi * 2 : 0;
}

}  // namespace

void StringScanner::requestCancel() { cancel_.store(true); }

ExactDwordScanResult StringScanner::scan(const StringScanRequest& req) {
  cancel_.store(false);
  ExactDwordScanResult out;
  if (req.pid == 0) {
    out.error = "pid is 0";
    return out;
  }
  if (req.text.empty()) {
    out.error = "empty string";
    return out;
  }

  const bool useRegex = req.regex;
  std::regex re;
  std::wregex wre;
  if (useRegex) {
    try {
      auto flags = std::regex_constants::ECMAScript;
      if (req.caseInsensitive) flags |= std::regex_constants::icase;
      if (req.encoding == StringEncoding::Ascii) {
        re = std::regex(req.text, flags);
      } else {
        int wlen = MultiByteToWideChar(CP_UTF8, 0, req.text.c_str(),
                                       static_cast<int>(req.text.size()), nullptr, 0);
        if (wlen <= 0) {
          out.error = "regex pattern MultiByteToWideChar failed";
          return out;
        }
        std::wstring wpat(static_cast<size_t>(wlen), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, req.text.c_str(), static_cast<int>(req.text.size()),
                            &wpat[0], wlen);
        wre = std::wregex(wpat, flags);
      }
    } catch (const std::regex_error& e) {
      out.error = std::string("invalid regex: ") + e.what();
      return out;
    }
  }

  const bool useWild =
      !useRegex && (req.wildcard || patternHasWildcard(req.text));
  std::string encErr;
  std::vector<std::uint8_t> needle;
  std::wstring widePat;
  if (!useWild && !useRegex) {
    needle = encodeNeedle(req.text, req.encoding, &encErr);
    if (needle.empty()) {
      out.error = encErr.empty() ? "empty needle" : encErr;
      return out;
    }
  } else if (useWild && req.encoding == StringEncoding::Utf16Le) {
    int wlen =
        MultiByteToWideChar(CP_UTF8, 0, req.text.c_str(), static_cast<int>(req.text.size()), nullptr, 0);
    if (wlen <= 0) {
      out.error = "MultiByteToWideChar failed";
      return out;
    }
    widePat.resize(static_cast<size_t>(wlen));
    MultiByteToWideChar(CP_UTF8, 0, req.text.c_str(), static_cast<int>(req.text.size()), &widePat[0],
                        wlen);
  }

  HANDLE h = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, req.pid);
  if (!h) {
    out.error = "OpenProcess failed: " + winErrorMessage(GetLastError());
    return out;
  }

  SYSTEM_INFO si{};
  GetSystemInfo(&si);
  auto* addr = reinterpret_cast<std::uint8_t*>(si.lpMinimumApplicationAddress);
  auto* maxAddr = reinterpret_cast<std::uint8_t*>(si.lpMaximumApplicationAddress);
  const std::size_t unit = (req.encoding == StringEncoding::Utf16Le) ? 2u : 1u;
  const std::size_t minNeed =
      (useWild || useRegex) ? unit : (needle.empty() ? unit : needle.size());

  constexpr SIZE_T kChunk = 1024 * 1024;
  std::vector<std::uint8_t> buf(kChunk + 64);

  for (auto* p = addr; p < maxAddr && !cancel_.load();) {
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQueryEx(h, p, &mbi, sizeof(mbi)) == 0) break;
    auto* next = static_cast<std::uint8_t*>(mbi.BaseAddress) + mbi.RegionSize;
    const bool scanIt =
        mbi.State == MEM_COMMIT && regionReadable(mbi.Protect) && !(mbi.Protect & PAGE_GUARD) &&
        mbi.RegionSize >= minNeed;
    if (scanIt) {
      auto* regionBase = static_cast<std::uint8_t*>(mbi.BaseAddress);
      SIZE_T offset = 0;
      std::vector<std::uint8_t> carry;
      while (offset < mbi.RegionSize && !cancel_.load()) {
        const SIZE_T toRead = (std::min)(kChunk, mbi.RegionSize - offset);
        SIZE_T got = 0;
        if (!ReadProcessMemory(h, regionBase + offset, buf.data(), toRead, &got) || got == 0) {
          break;
        }
        out.progress.bytesScanned += got;
        std::vector<std::uint8_t> window;
        window.reserve(carry.size() + got);
        window.insert(window.end(), carry.begin(), carry.end());
        window.insert(window.end(), buf.begin(), buf.begin() + static_cast<std::ptrdiff_t>(got));

        if (window.size() >= minNeed) {
          const SIZE_T carrySize = carry.size();
          auto pushHit = [&](SIZE_T i) -> bool {
            ScanHit sh;
            const std::int64_t rel =
                static_cast<std::int64_t>(offset) - static_cast<std::int64_t>(carrySize) +
                static_cast<std::int64_t>(i);
            if (rel < 0) return false;
            sh.address = reinterpret_cast<std::uint64_t>(regionBase + rel);
            sh.value = window[i];
            out.hits.push_back(sh);
            if (out.hits.size() >= req.maxHits) {
              out.ok = true;
              out.truncated = true;
              out.progress.hitCount = out.hits.size();
              return true;
            }
            return false;
          };

          if (useRegex && req.encoding == StringEncoding::Ascii) {
            // 有意差异：按可打印 ASCII 串跑，非全二进制正则
            SIZE_T i = 0;
            while (i < window.size() && !cancel_.load()) {
              if (window[i] < 32 || window[i] > 126) {
                ++i;
                continue;
              }
              SIZE_T j = i;
              while (j < window.size() && window[j] >= 32 && window[j] <= 126 && (j - i) < 512)
                ++j;
              const std::string run(reinterpret_cast<const char*>(window.data() + i), j - i);
              try {
                for (std::sregex_iterator it(run.begin(), run.end(), re), end; it != end; ++it) {
                  if (pushHit(i + static_cast<SIZE_T>(it->position()))) {
                    CloseHandle(h);
                    return out;
                  }
                }
              } catch (const std::regex_error&) {
              }
              i = j;
            }
          } else if (useRegex) {
            // D84：可打印 UTF-16LE run（按 wchar 步进）
            SIZE_T i = 0;
            while (i + 1 < window.size() && !cancel_.load()) {
              if ((i % 2) != 0) {
                ++i;
                continue;
              }
              wchar_t ch = 0;
              std::memcpy(&ch, window.data() + i, 2);
              if (ch < 32 || ch > 126) {
                i += 2;
                continue;
              }
              SIZE_T j = i;
              std::wstring run;
              while (j + 1 < window.size() && run.size() < 256) {
                wchar_t c = 0;
                std::memcpy(&c, window.data() + j, 2);
                if (c < 32 || c > 126) break;
                run.push_back(c);
                j += 2;
              }
              try {
                for (std::wsregex_iterator it(run.begin(), run.end(), wre), end; it != end; ++it) {
                  if (pushHit(i + static_cast<SIZE_T>(it->position()) * 2)) {
                    CloseHandle(h);
                    return out;
                  }
                }
              } catch (const std::regex_error&) {
              }
              i = j > i ? j : i + 2;
            }
          } else {
            const SIZE_T step = unit;
            const SIZE_T limit = window.size() - minNeed + 1;
            // UTF-16 must stay on even absolute addresses. An odd-sized carry from the
            // previous chunk would otherwise walk only odd addrs and miss most Unicode hits.
            SIZE_T iStart = 0;
            if (unit == 2) {
              const auto abs0 = reinterpret_cast<std::uintptr_t>(regionBase) + offset -
                                static_cast<std::uintptr_t>(carrySize);
              if ((abs0 & 1u) != 0u) iStart = 1;
            }
            for (SIZE_T i = iStart; i < limit; i += step) {
              bool hit = false;
              if (!useWild) {
                if (i + needle.size() <= window.size()) {
                  hit = matchAtExact(window.data() + i, needle.data(), needle.size(), req.encoding,
                                     req.caseInsensitive);
                }
              } else if (req.encoding == StringEncoding::Ascii) {
                hit = matchGlobAscii(window.data() + i, window.size() - i, req.text,
                                     req.caseInsensitive, 256) > 0;
              } else {
                hit = matchGlobUtf16(window.data() + i, window.size() - i, widePat,
                                     req.caseInsensitive, 256) > 0;
              }
              if (hit && pushHit(i)) {
                CloseHandle(h);
                return out;
              }
            }
          }
          // Keep overlap even for UTF-16 so the next chunk's abs0 stays even-friendly.
          const std::size_t keep =
              (useWild || useRegex)
                  ? 512
                  : (needle.empty() ? unit : (needle.size() > unit ? needle.size() - unit : 0));
          if (window.size() > keep) {
            carry.assign(window.end() - static_cast<std::ptrdiff_t>(keep), window.end());
          } else {
            carry = std::move(window);
          }
        } else {
          carry = std::move(window);
        }
        offset += got;
      }
      out.progress.bytesTotal += mbi.RegionSize;
    }
    if (next <= p) break;
    p = next;
  }

  CloseHandle(h);
  if (cancel_.load()) {
    out.error = "cancelled";
    return out;
  }
  out.ok = true;
  out.progress.hitCount = out.hits.size();
  return out;
}

}  // namespace novus_scan
