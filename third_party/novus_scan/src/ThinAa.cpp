#include "novus_scan/ThinAa.h"

#include "novus_scan/AobScan.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cctype>
#include <cstdio>
#include <map>
#include <sstream>
#include <vector>

namespace novus_scan {
namespace {

std::string winErrorMessage(DWORD code) {
  char buf[256] = {};
  FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, code, 0, buf,
                 static_cast<DWORD>(sizeof(buf)), nullptr);
  std::string s(buf);
  while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
  if (s.empty()) s = "Win32 error " + std::to_string(code);
  return s;
}

std::string trim(std::string s) {
  while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.erase(s.begin());
  while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
  return s;
}

bool parseU64(const std::string& t, std::uint64_t* out) {
  if (!out || t.empty()) return false;
  char* end = nullptr;
  if (t.size() > 2 && t[0] == '0' && (t[1] == 'x' || t[1] == 'X')) {
    *out = std::strtoull(t.c_str() + 2, &end, 16);
  } else {
    *out = std::strtoull(t.c_str(), &end, 10);
  }
  return end && *end == '\0';
}

bool parseHexByte(const std::string& t, std::uint8_t* out) {
  if (!out || t.empty() || t.size() > 2) return false;
  char* end = nullptr;
  unsigned long v = std::strtoul(t.c_str(), &end, 16);
  if (!end || *end != '\0' || v > 0xFF) return false;
  *out = static_cast<std::uint8_t>(v);
  return true;
}

bool isIdentChar(char c) {
  return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
}

bool writeBytes(HANDLE h, std::uint64_t addr, const std::uint8_t* data, std::size_t n,
                std::string* err) {
  SIZE_T written = 0;
  if (!WriteProcessMemory(h, reinterpret_cast<LPVOID>(addr), data, n, &written) || written != n) {
    *err = "WriteProcessMemory failed: " + winErrorMessage(GetLastError());
    return false;
  }
  return true;
}

}  // namespace

ThinAaResult ThinAaRunner::run(const ThinAaRequest& req) {
  ThinAaResult out;
  if (req.pid == 0) {
    out.error = "pid is 0";
    return out;
  }
  if (req.script.empty()) {
    out.error = "empty script";
    return out;
  }

  HANDLE h = OpenProcess(PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ |
                             PROCESS_QUERY_INFORMATION,
                         FALSE, req.pid);
  if (!h) {
    out.error = "OpenProcess failed: " + winErrorMessage(GetLastError());
    return out;
  }

  std::map<std::string, std::uint64_t> sym;
  std::map<std::string, std::uint32_t> allocSize;  // D86：dealloc
  std::uint64_t cursor = 0;
  bool haveCursor = false;
  std::ostringstream log;

  std::istringstream iss(req.script);
  std::string rawLine;
  int lineNo = 0;
  while (std::getline(iss, rawLine)) {
    ++lineNo;
    std::string line = trim(rawLine);
    if (line.empty()) continue;
    if (line[0] == '#' || (line.size() >= 2 && line[0] == '/' && line[1] == '/')) continue;

    // name:
    if (!line.empty() && line.back() == ':') {
      std::string name = trim(line.substr(0, line.size() - 1));
      if (name.empty() || !isIdentChar(name[0])) {
        out.error = "line " + std::to_string(lineNo) + ": bad label";
        CloseHandle(h);
        return out;
      }
      auto it = sym.find(name);
      if (it == sym.end()) {
        out.error = "line " + std::to_string(lineNo) + ": unknown label " + name;
        CloseHandle(h);
        return out;
      }
      cursor = it->second;
      haveCursor = true;
      log << "label " << name << " @ 0x" << std::hex << cursor << std::dec << "\n";
      continue;
    }

    // alloc(name, size)
    if (line.rfind("alloc(", 0) == 0 && line.back() == ')') {
      const std::string inside = line.substr(6, line.size() - 7);
      const auto comma = inside.find(',');
      if (comma == std::string::npos) {
        out.error = "line " + std::to_string(lineNo) + ": alloc(name,size)";
        CloseHandle(h);
        return out;
      }
      const std::string name = trim(inside.substr(0, comma));
      const std::string sizeTok = trim(inside.substr(comma + 1));
      std::uint64_t size = 0;
      if (name.empty() || !parseU64(sizeTok, &size) || size == 0 || size > 0x100000) {
        out.error = "line " + std::to_string(lineNo) + ": bad alloc args";
        CloseHandle(h);
        return out;
      }
      if (sym.count(name)) {
        out.error = "line " + std::to_string(lineNo) + ": duplicate " + name;
        CloseHandle(h);
        return out;
      }
      void* mem = VirtualAllocEx(h, nullptr, static_cast<SIZE_T>(size), MEM_COMMIT | MEM_RESERVE,
                                 PAGE_EXECUTE_READWRITE);
      if (!mem) {
        out.error = "VirtualAllocEx failed: " + winErrorMessage(GetLastError());
        CloseHandle(h);
        return out;
      }
      const auto addr = reinterpret_cast<std::uint64_t>(mem);
      sym[name] = addr;
      allocSize[name] = static_cast<std::uint32_t>(size);
      ThinAaAlloc a;
      a.name = name;
      a.address = addr;
      a.size = static_cast<std::uint32_t>(size);
      out.allocs.push_back(a);
      cursor = addr;
      haveCursor = true;
      log << "alloc " << name << " size=" << size << " @ 0x" << std::hex << addr << std::dec
          << "\n";
      continue;
    }

    // aobscan(name, pattern…) — D88：首命中绑名（复用 AobScanner；≠ 多命中/替换）
    if (line.rfind("aobscan(", 0) == 0 && line.back() == ')') {
      const std::string inside = line.substr(8, line.size() - 9);
      const auto comma = inside.find(',');
      if (comma == std::string::npos) {
        out.error = "line " + std::to_string(lineNo) + ": aobscan(name, pattern)";
        CloseHandle(h);
        return out;
      }
      const std::string name = trim(inside.substr(0, comma));
      const std::string pattern = trim(inside.substr(comma + 1));
      if (name.empty() || pattern.empty() || !isIdentChar(name[0])) {
        out.error = "line " + std::to_string(lineNo) + ": bad aobscan args";
        CloseHandle(h);
        return out;
      }
      if (sym.count(name)) {
        out.error = "line " + std::to_string(lineNo) + ": symbol already exists: " + name;
        CloseHandle(h);
        return out;
      }
      AobScanner scanner;
      AobScanRequest areq;
      areq.pid = req.pid;
      areq.pattern = pattern;
      areq.maxHits = 1;
      ExactDwordScanResult ares = scanner.scan(areq);
      if (!ares.ok) {
        out.error = "line " + std::to_string(lineNo) + ": aobscan failed: " + ares.error;
        CloseHandle(h);
        return out;
      }
      if (ares.hits.empty()) {
        out.error = "line " + std::to_string(lineNo) + ": aobscan no hit";
        CloseHandle(h);
        return out;
      }
      const std::uint64_t hit = ares.hits.front().address;
      sym[name] = hit;
      cursor = hit;
      haveCursor = true;
      log << "aobscan " << name << " @ 0x" << std::hex << hit << std::dec << "\n";
      continue;
    }

    // aobreplace(pattern, hex…) 或 aobreplace(module, pattern, hex…) — D90/D93
    if (line.rfind("aobreplace(", 0) == 0 && line.back() == ')') {
      const std::string inside = line.substr(11, line.size() - 12);
      const auto c1 = inside.find(',');
      if (c1 == std::string::npos) {
        out.error = "line " + std::to_string(lineNo) + ": aobreplace(pattern, bytes)";
        CloseHandle(h);
        return out;
      }
      const auto c2 = inside.find(',', c1 + 1);
      std::string moduleName;
      std::string pattern;
      std::string replToks;
      if (c2 != std::string::npos) {
        // D93：三参 · 模块, 模式, 替换
        moduleName = trim(inside.substr(0, c1));
        pattern = trim(inside.substr(c1 + 1, c2 - (c1 + 1)));
        replToks = trim(inside.substr(c2 + 1));
      } else {
        pattern = trim(inside.substr(0, c1));
        replToks = trim(inside.substr(c1 + 1));
      }
      if (pattern.empty() || replToks.empty() || (c2 != std::string::npos && moduleName.empty())) {
        out.error = "line " + std::to_string(lineNo) + ": bad aobreplace args";
        CloseHandle(h);
        return out;
      }
      std::vector<std::uint8_t> repl;
      {
        std::istringstream toks(replToks);
        std::string tok;
        while (toks >> tok) {
          if (!tok.empty() && tok.back() == ',') tok.pop_back();
          std::uint8_t b = 0;
          if (!parseHexByte(tok, &b)) {
            out.error = "line " + std::to_string(lineNo) + ": bad replace byte " + tok;
            CloseHandle(h);
            return out;
          }
          repl.push_back(b);
        }
      }
      if (repl.empty() || repl.size() > 0x1000) {
        out.error = "line " + std::to_string(lineNo) + ": empty/oversized replace";
        CloseHandle(h);
        return out;
      }
      AobScanner scanner;
      AobScanRequest areq;
      areq.pid = req.pid;
      areq.pattern = pattern;
      areq.moduleName = moduleName;
      areq.maxHits = 1;
      ExactDwordScanResult ares = scanner.scan(areq);
      if (!ares.ok) {
        out.error = "line " + std::to_string(lineNo) + ": aobreplace scan: " + ares.error;
        CloseHandle(h);
        return out;
      }
      if (ares.hits.empty()) {
        out.error = "line " + std::to_string(lineNo) + ": aobreplace no hit";
        CloseHandle(h);
        return out;
      }
      const std::uint64_t hit = ares.hits.front().address;
      std::string err;
      if (!writeBytes(h, hit, repl.data(), repl.size(), &err)) {
        out.error = "line " + std::to_string(lineNo) + ": " + err;
        CloseHandle(h);
        return out;
      }
      cursor = hit;
      haveCursor = true;
      log << "aobreplace @ 0x" << std::hex << hit << std::dec << " wrote " << repl.size()
          << " bytes\n";
      continue;
    }

    // dealloc(name) — D86
    if (line.rfind("dealloc(", 0) == 0 && line.back() == ')') {
      const std::string name = trim(line.substr(8, line.size() - 9));
      auto it = sym.find(name);
      auto sit = allocSize.find(name);
      if (it == sym.end() || sit == allocSize.end()) {
        out.error = "line " + std::to_string(lineNo) + ": dealloc unknown alloc " + name;
        CloseHandle(h);
        return out;
      }
      if (!VirtualFreeEx(h, reinterpret_cast<LPVOID>(it->second), 0, MEM_RELEASE)) {
        out.error = "VirtualFreeEx failed: " + winErrorMessage(GetLastError());
        CloseHandle(h);
        return out;
      }
      log << "dealloc " << name << " @ 0x" << std::hex << it->second << std::dec << "\n";
      if (haveCursor && cursor == it->second) haveCursor = false;
      sym.erase(it);
      allocSize.erase(sit);
      for (auto ait = out.allocs.begin(); ait != out.allocs.end(); ++ait) {
        if (ait->name == name) {
          out.allocs.erase(ait);
          break;
        }
      }
      continue;
    }

    // fill(count, byte) — D86
    if (line.rfind("fill(", 0) == 0 && line.back() == ')') {
      const std::string inside = line.substr(5, line.size() - 6);
      const auto comma = inside.find(',');
      if (comma == std::string::npos || !haveCursor) {
        out.error = "line " + std::to_string(lineNo) + ": fill(count,byte) needs cursor";
        CloseHandle(h);
        return out;
      }
      std::uint64_t count = 0;
      std::uint8_t b = 0;
      if (!parseU64(trim(inside.substr(0, comma)), &count) || count == 0 || count > 0x10000 ||
          !parseHexByte(trim(inside.substr(comma + 1)), &b)) {
        out.error = "line " + std::to_string(lineNo) + ": bad fill args";
        CloseHandle(h);
        return out;
      }
      std::vector<std::uint8_t> bytes(static_cast<size_t>(count), b);
      std::string err;
      if (!writeBytes(h, cursor, bytes.data(), bytes.size(), &err)) {
        out.error = "line " + std::to_string(lineNo) + ": " + err;
        CloseHandle(h);
        return out;
      }
      cursor += bytes.size();
      log << "fill " << count << " * 0x" << std::hex << static_cast<int>(b) << std::dec << "\n";
      continue;
    }

    // label(name) — alias current cursor
    if (line.rfind("label(", 0) == 0 && line.back() == ')') {
      const std::string name = trim(line.substr(6, line.size() - 7));
      if (!haveCursor || name.empty()) {
        out.error = "line " + std::to_string(lineNo) + ": label needs cursor";
        CloseHandle(h);
        return out;
      }
      sym[name] = cursor;
      log << "label() " << name << " @ 0x" << std::hex << cursor << std::dec << "\n";
      continue;
    }

    // org addr
    if (line.rfind("org ", 0) == 0 || line.rfind("org\t", 0) == 0) {
      std::uint64_t addr = 0;
      if (!parseU64(trim(line.substr(3)), &addr) || addr == 0) {
        out.error = "line " + std::to_string(lineNo) + ": bad org";
        CloseHandle(h);
        return out;
      }
      cursor = addr;
      haveCursor = true;
      log << "org 0x" << std::hex << addr << std::dec << "\n";
      continue;
    }

    // db / dw / dd / dq
    auto emitInt = [&](std::uint64_t v, std::size_t width) -> bool {
      if (!haveCursor) {
        out.error = "line " + std::to_string(lineNo) + ": no cursor (alloc/org first)";
        return false;
      }
      std::uint8_t buf[8] = {};
      for (std::size_t i = 0; i < width; ++i) buf[i] = static_cast<std::uint8_t>((v >> (8 * i)) & 0xFF);
      std::string err;
      if (!writeBytes(h, cursor, buf, width, &err)) {
        out.error = "line " + std::to_string(lineNo) + ": " + err;
        return false;
      }
      cursor += width;
      return true;
    };

    if (line.rfind("db ", 0) == 0 || line.rfind("db\t", 0) == 0) {
      if (!haveCursor) {
        out.error = "line " + std::to_string(lineNo) + ": no cursor";
        CloseHandle(h);
        return out;
      }
      const std::string rest = trim(line.substr(2));
      std::vector<std::uint8_t> bytes;
      // D86：db "ascii" 或 db 'ascii'
      if ((rest.size() >= 2 && rest.front() == '"' && rest.back() == '"') ||
          (rest.size() >= 2 && rest.front() == '\'' && rest.back() == '\'')) {
        const std::string lit = rest.substr(1, rest.size() - 2);
        bytes.assign(lit.begin(), lit.end());
      } else {
        std::istringstream toks(rest);
        std::string tok;
        while (toks >> tok) {
          if (!tok.empty() && tok.back() == ',') tok.pop_back();
          std::uint8_t b = 0;
          if (!parseHexByte(tok, &b)) {
            out.error = "line " + std::to_string(lineNo) + ": bad db byte " + tok;
            CloseHandle(h);
            return out;
          }
          bytes.push_back(b);
        }
      }
      if (bytes.empty()) {
        out.error = "line " + std::to_string(lineNo) + ": empty db";
        CloseHandle(h);
        return out;
      }
      std::string err;
      if (!writeBytes(h, cursor, bytes.data(), bytes.size(), &err)) {
        out.error = "line " + std::to_string(lineNo) + ": " + err;
        CloseHandle(h);
        return out;
      }
      cursor += bytes.size();
      log << "db " << bytes.size() << " bytes\n";
      continue;
    }

    auto tryWord = [&](const char* prefix, std::size_t width) -> bool {
      const std::string p = prefix;
      if (line.rfind(p + " ", 0) != 0 && line.rfind(p + "\t", 0) != 0) return false;
      std::uint64_t v = 0;
      if (!parseU64(trim(line.substr(p.size())), &v)) {
        out.error = "line " + std::to_string(lineNo) + ": bad " + p;
        return true;  // handled as error
      }
      if (!emitInt(v, width)) return true;
      log << p << " ok\n";
      return true;
    };
    if (tryWord("dw", 2) || tryWord("dd", 4) || tryWord("dq", 8)) {
      if (!out.error.empty()) {
        CloseHandle(h);
        return out;
      }
      continue;
    }

    // D97 ★B：薄助记符（固定字节，非真汇编码）
    if (line == "nop" || line == "ret" || line == "int3") {
      if (!haveCursor) {
        out.error = "line " + std::to_string(lineNo) + ": " + line + " needs cursor (alloc/org first)";
        CloseHandle(h);
        return out;
      }
      const std::uint8_t b = (line == "nop") ? 0x90 : (line == "ret") ? 0xC3 : 0xCC;
      std::string err;
      if (!writeBytes(h, cursor, &b, 1, &err)) {
        out.error = "line " + std::to_string(lineNo) + ": " + err;
        CloseHandle(h);
        return out;
      }
      cursor += 1;
      log << line << " -> 0x" << std::hex << static_cast<int>(b) << std::dec << "\n";
      continue;
    }

    out.error = "line " + std::to_string(lineNo) + ": unsupported (thin AA subset): " + line;
    CloseHandle(h);
    return out;
  }

  CloseHandle(h);
  out.ok = true;
  out.log = log.str();
  if (out.log.empty()) out.log = "(no ops)\n";
  return out;
}

}  // namespace novus_scan
