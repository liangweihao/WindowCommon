#include "WindowCommon/wc_pe.h"

#include <pe-parse/parse.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

thread_local std::string g_last_error;

void set_err(const std::string &s) { g_last_error = s; }

struct SecAcc {
  char *brief;
  size_t brief_cap;
  uint32_t *listed;
  uint32_t max_list;
};

int on_section(void *N,
               const peparse::VA & /*secBase*/,
               const std::string &secName,
               const peparse::image_section_header & /*s*/,
               const peparse::bounded_buffer * /*data*/) {
  auto *acc = static_cast<SecAcc *>(N);
  if (!acc || !acc->brief || !acc->listed) return 0;
  if (*acc->listed >= acc->max_list) return 0;

  std::string name = secName;
  if (name.empty()) name = "?";
  /* trim trailing spaces/nulls typical of section names */
  while (!name.empty() && (name.back() == '\0' || name.back() == ' ')) name.pop_back();

  char piece[48];
  std::snprintf(piece, sizeof(piece), "%s%s", (*acc->listed == 0) ? "" : " ", name.c_str());
  size_t cur = std::strlen(acc->brief);
  size_t add = std::strlen(piece);
  if (cur + add + 1 >= acc->brief_cap) return 0;
  std::memcpy(acc->brief + cur, piece, add + 1);
  (*acc->listed)++;
  return 0;
}

WC_PeStatus fill_from_parsed(peparse::parsed_pe *pe, WC_PeInfo *out) {
  if (!pe || !out) return WC_PE_ERR_NULL;
  std::memset(out, 0, sizeof(*out));

  const auto &fh = pe->peHeader.nt.FileHeader;
  out->machine = fh.Machine;
  out->number_of_sections = fh.NumberOfSections;
  out->e_lfanew = static_cast<uint32_t>(pe->peHeader.dos.e_lfanew);

  const auto magic = pe->peHeader.nt.OptionalMagic;
  if (magic == 0x20B) {
    const auto &oh = pe->peHeader.nt.OptionalHeader64;
    out->is_64bit = 1;
    out->entry_point_rva = oh.AddressOfEntryPoint;
    out->image_base = oh.ImageBase;
    out->size_of_image = oh.SizeOfImage;
    out->size_of_headers = oh.SizeOfHeaders;
    out->subsystem = oh.Subsystem;
    out->section_alignment = oh.SectionAlignment;
    out->file_alignment = oh.FileAlignment;
  } else if (magic == 0x10B) {
    const auto &oh = pe->peHeader.nt.OptionalHeader;
    out->is_64bit = 0;
    out->entry_point_rva = oh.AddressOfEntryPoint;
    out->image_base = oh.ImageBase;
    out->size_of_image = oh.SizeOfImage;
    out->size_of_headers = oh.SizeOfHeaders;
    out->subsystem = oh.Subsystem;
    out->section_alignment = oh.SectionAlignment;
    out->file_alignment = oh.FileAlignment;
  } else {
    set_err("pe-parse: unknown optional magic");
    return WC_PE_ERR_BAD_OPTIONAL;
  }

  SecAcc sacc{out->sections_brief, sizeof(out->sections_brief), &out->section_listed, 24};
  peparse::IterSec(pe, on_section, &sacc);

  /* Count unique-ish import DLL rows via IterImpVAString (dll, func). */
  struct DllSet {
    uint32_t *count;
    std::string last;
  } dset{&out->import_dll_count, {}};
  peparse::IterImpVAString(
      pe,
      [](void *N, const peparse::VA &, const std::string &dll, const std::string &) -> int {
        auto *d = static_cast<DllSet *>(N);
        if (!d || !d->count) return 0;
        if (dll != d->last) {
          d->last = dll;
          (*d->count)++;
        }
        return 0;
      },
      &dset);

  return WC_PE_OK;
}

} // namespace

extern "C" WC_API const char *wc_pe_last_error(void) {
  return g_last_error.empty() ? "" : g_last_error.c_str();
}

extern "C" WC_API const char *wc_pe_status_string(WC_PeStatus st) {
  switch (st) {
    case WC_PE_OK: return "ok";
    case WC_PE_ERR_NULL: return "null argument";
    case WC_PE_ERR_TOO_SMALL: return "buffer too small";
    case WC_PE_ERR_NOT_MZ: return "not MZ";
    case WC_PE_ERR_BAD_LFANEW: return "bad e_lfanew";
    case WC_PE_ERR_NOT_PE: return "not PE";
    case WC_PE_ERR_BAD_OPTIONAL: return "bad optional header";
    case WC_PE_ERR_TRUNCATED: return "truncated PE";
    case WC_PE_ERR_IO: return "file io error";
    case WC_PE_ERR_PEPARSE: return "pe-parse failed";
    default: return "unknown";
  }
}

extern "C" WC_API int wc_pe_looks_like_mz(const void *data, size_t size) {
  const auto *p = static_cast<const uint8_t *>(data);
  if (!data || size < 2) return 0;
  return (p[0] == 'M' && p[1] == 'Z') ? 1 : 0;
}

extern "C" WC_API WC_PeStatus wc_pe_parse_memory(const void *data, size_t size, WC_PeInfo *out) {
  g_last_error.clear();
  if (!data || !out) return WC_PE_ERR_NULL;
  if (size < 64) return WC_PE_ERR_TOO_SMALL;
  if (!wc_pe_looks_like_mz(data, size)) return WC_PE_ERR_NOT_MZ;
  if (size > 0xffffffffu) {
    set_err("buffer too large for pe-parse");
    return WC_PE_ERR_TRUNCATED;
  }

  std::vector<std::uint8_t> buf(static_cast<const std::uint8_t *>(data),
                                static_cast<const std::uint8_t *>(data) + size);
  peparse::parsed_pe *pe = peparse::ParsePEFromPointer(buf.data(), static_cast<std::uint32_t>(buf.size()));
  if (!pe) {
    set_err(std::string("pe-parse: ") + peparse::GetPEErrString() + " @ " + peparse::GetPEErrLoc());
    return WC_PE_ERR_PEPARSE;
  }

  WC_PeStatus st = fill_from_parsed(pe, out);
  peparse::DestructParsedPE(pe);
  return st;
}

extern "C" WC_API WC_PeStatus wc_pe_parse_file(const char *path, WC_PeInfo *out) {
  g_last_error.clear();
  if (!path || !out) return WC_PE_ERR_NULL;

  peparse::parsed_pe *pe = peparse::ParsePEFromFile(path);
  if (!pe) {
    set_err(std::string("pe-parse: ") + peparse::GetPEErrString() + " @ " + peparse::GetPEErrLoc());
    return WC_PE_ERR_PEPARSE;
  }

  WC_PeStatus st = fill_from_parsed(pe, out);
  peparse::DestructParsedPE(pe);
  return st;
}

extern "C" WC_API int wc_pe_format_summary(const WC_PeInfo *info, char *buf, size_t buf_size) {
  if (!info || !buf || buf_size < 8) return -1;
  return std::snprintf(
      buf, buf_size,
      "WindowCommon PE (pe-parse)\n"
      "  arch           : %s\n"
      "  machine        : 0x%04X\n"
      "  sections       : %u\n"
      "  section names  : %s\n"
      "  import DLLs    : %u\n"
      "  entry_point_rva: 0x%08X\n"
      "  image_base     : 0x%llX\n"
      "  size_of_image  : 0x%08X\n"
      "  size_of_headers: 0x%08X\n"
      "  entry_va(pref) : 0x%llX\n",
      info->is_64bit ? "PE32+" : "PE32",
      (unsigned)info->machine,
      (unsigned)info->number_of_sections,
      info->sections_brief[0] ? info->sections_brief : "(none)",
      (unsigned)info->import_dll_count,
      (unsigned)info->entry_point_rva,
      (unsigned long long)info->image_base,
      (unsigned)info->size_of_image,
      (unsigned)info->size_of_headers,
      (unsigned long long)(info->image_base + (uint64_t)info->entry_point_rva));
}

extern "C" WC_API int wc_pe_format_sections(const char *path, char *buf, size_t buf_size) {
  if (!path || !buf || buf_size < 32) return -1;
  buf[0] = '\0';

  peparse::parsed_pe *pe = peparse::ParsePEFromFile(path);
  if (!pe) {
    set_err(std::string("pe-parse: ") + peparse::GetPEErrString() + " @ " + peparse::GetPEErrLoc());
    return -1;
  }

  struct Lines {
    char *buf;
    size_t cap;
    size_t used;
    int count;
    int stopped;
  } lines{buf, buf_size, 0, 0, 0};

  peparse::IterSec(
      pe,
      [](void *N, const peparse::VA &, const std::string &secName,
         const peparse::image_section_header &s, const peparse::bounded_buffer *) -> int {
        auto *a = static_cast<Lines *>(N);
        if (!a || a->stopped) return 1;
        std::string name = secName;
        while (!name.empty() && (name.back() == '\0' || name.back() == ' ')) name.pop_back();
        if (name.empty()) name = "?";
        for (char &ch : name) {
          if (ch == '\n' || ch == '\r' || ch == '\t') ch = ' ';
        }
        char line[160];
        const int n = std::snprintf(line, sizeof(line), "%s  RVA 0x%X  虚大小 0x%X  文件 0x%X\n",
                                    name.c_str(), (unsigned)s.VirtualAddress,
                                    (unsigned)s.Misc.VirtualSize, (unsigned)s.SizeOfRawData);
        if (n <= 0) {
          a->stopped = 1;
          return 1;
        }
        const size_t need = static_cast<size_t>(n);
        if (a->used + need + 48 >= a->cap) {
          a->stopped = 1;
          return 1;
        }
        std::memcpy(a->buf + a->used, line, need);
        a->used += need;
        a->buf[a->used] = '\0';
        a->count++;
        return 0;
      },
      &lines);

  peparse::DestructParsedPE(pe);

  if (lines.count == 0) {
    std::snprintf(buf, buf_size, "这个 PE 没有区段\n");
    return 0;
  }
  if (lines.stopped) {
    const char *more = "还有区段没列全\n";
    const size_t moreN = std::strlen(more);
    if (lines.used + moreN + 1 < lines.cap) {
      std::memcpy(buf + lines.used, more, moreN + 1);
    }
  }
  return lines.count;
}

extern "C" WC_API int wc_pe_format_exports(const char *path, char *buf, size_t buf_size) {
  if (!path || !buf || buf_size < 32) return -1;
  buf[0] = '\0';

  peparse::parsed_pe *pe = peparse::ParsePEFromFile(path);
  if (!pe) {
    set_err(std::string("pe-parse: ") + peparse::GetPEErrString() + " @ " + peparse::GetPEErrLoc());
    return -1;
  }

  uint64_t imageBase = 0;
  const auto magic = pe->peHeader.nt.OptionalMagic;
  if (magic == 0x20B) imageBase = pe->peHeader.nt.OptionalHeader64.ImageBase;
  else if (magic == 0x10B) imageBase = pe->peHeader.nt.OptionalHeader.ImageBase;

  struct Lines {
    char *buf;
    size_t cap;
    size_t used;
    int count;
    int stopped;
    uint64_t imageBase;
  } lines{buf, buf_size, 0, 0, 0, imageBase};

  peparse::IterExpFull(
      pe,
      [](void *N, const peparse::VA &addr, std::uint16_t ordinal, const std::string &,
         const std::string &symbol, const std::string &forward) -> int {
        auto *a = static_cast<Lines *>(N);
        if (!a || a->stopped) return 1;
        std::string name = symbol;
        while (!name.empty() && (name.back() == '\0' || name.back() == ' ')) name.pop_back();
        if (name.empty()) name = std::string("序号 ") + std::to_string(ordinal);
        for (char &ch : name) {
          if (ch == '\n' || ch == '\r' || ch == '\t') ch = ' ';
        }
        char line[256];
        int n = 0;
        if (!forward.empty() || addr == 0) {
          std::string fwd = forward.empty() ? "?" : forward;
          for (char &ch : fwd) {
            if (ch == '\n' || ch == '\r' || ch == '\t') ch = ' ';
          }
          n = std::snprintf(line, sizeof(line), "%s  转发 %s\n", name.c_str(), fwd.c_str());
        } else if (a->imageBase != 0 && addr >= a->imageBase) {
          const auto rva = static_cast<unsigned long long>(addr - a->imageBase);
          n = std::snprintf(line, sizeof(line), "%s  RVA 0x%llX\n", name.c_str(), rva);
        } else {
          n = std::snprintf(line, sizeof(line), "%s  VA 0x%llX\n", name.c_str(),
                            static_cast<unsigned long long>(addr));
        }
        if (n <= 0) {
          a->stopped = 1;
          return 1;
        }
        const size_t need = static_cast<size_t>(n);
        if (a->used + need + 48 >= a->cap) {
          a->stopped = 1;
          return 1;
        }
        std::memcpy(a->buf + a->used, line, need);
        a->used += need;
        a->buf[a->used] = '\0';
        a->count++;
        return 0;
      },
      &lines);

  peparse::DestructParsedPE(pe);

  if (lines.count == 0) {
    std::snprintf(buf, buf_size, "这个 PE 没有导出\n");
    return 0;
  }
  if (lines.stopped) {
    const char *more = "还有导出没列全\n";
    const size_t moreN = std::strlen(more);
    if (lines.used + moreN + 1 < lines.cap) std::memcpy(buf + lines.used, more, moreN + 1);
  }
  return lines.count;
}

extern "C" WC_API int wc_pe_format_imports(const char *path, char *buf, size_t buf_size) {
  if (!path || !buf || buf_size < 32) return -1;
  buf[0] = '\0';

  peparse::parsed_pe *pe = peparse::ParsePEFromFile(path);
  if (!pe) {
    set_err(std::string("pe-parse: ") + peparse::GetPEErrString() + " @ " + peparse::GetPEErrLoc());
    return -1;
  }

  struct Lines {
    char *buf;
    size_t cap;
    size_t used;
    int count;
    int stopped;
    std::string lastDll;
  } lines{buf, buf_size, 0, 0, 0, {}};

  peparse::IterImpVAString(
      pe,
      [](void *N, const peparse::VA &, const std::string &mod, const std::string &symbol) -> int {
        auto *a = static_cast<Lines *>(N);
        if (!a || a->stopped) return 1;
        auto put = [](Lines *dst, const char *text, int n) -> bool {
          if (!dst || n <= 0) return false;
          const size_t need = static_cast<size_t>(n);
          if (dst->used + need + 48 >= dst->cap) {
            dst->stopped = 1;
            return false;
          }
          std::memcpy(dst->buf + dst->used, text, need);
          dst->used += need;
          dst->buf[dst->used] = '\0';
          return true;
        };
        auto clean = [](std::string s) {
          while (!s.empty() && (s.back() == '\0' || s.back() == ' ')) s.pop_back();
          for (char &ch : s) {
            if (ch == '\n' || ch == '\r' || ch == '\t') ch = ' ';
          }
          return s;
        };
        std::string dll = clean(mod);
        if (dll.empty()) dll = "?";
        std::string name = clean(symbol);
        if (name.empty()) name = "（序号）";
        char line[320];
        if (dll != a->lastDll) {
          const int n = std::snprintf(line, sizeof(line), "%s\n", dll.c_str());
          if (!put(a, line, n)) return 1;
          a->lastDll = dll;
        }
        const int n = std::snprintf(line, sizeof(line), "  %s\n", name.c_str());
        if (!put(a, line, n)) return 1;
        a->count++;
        return 0;
      },
      &lines);

  peparse::DestructParsedPE(pe);

  if (lines.count == 0 && !lines.stopped) {
    std::snprintf(buf, buf_size, "这个 PE 没有导入\n");
    return 0;
  }
  if (lines.stopped) {
    const char *more = "还有导入没列全\n";
    const size_t moreN = std::strlen(more);
    if (lines.used + moreN + 1 < lines.cap) std::memcpy(buf + lines.used, more, moreN + 1);
  }
  return lines.count;
}
