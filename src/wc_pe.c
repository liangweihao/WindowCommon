#include "WindowCommon/wc_pe.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#  define WIN32_LEAN_AND_MEAN
#  include <windows.h>
#endif

#pragma pack(push, 1)
typedef struct WC_IMAGE_DOS_HEADER {
  uint16_t e_magic;
  uint16_t e_cblp;
  uint16_t e_cp;
  uint16_t e_crlc;
  uint16_t e_cparhdr;
  uint16_t e_minalloc;
  uint16_t e_maxalloc;
  uint16_t e_ss;
  uint16_t e_sp;
  uint16_t e_csum;
  uint16_t e_ip;
  uint16_t e_cs;
  uint16_t e_lfarlc;
  uint16_t e_ovno;
  uint16_t e_res[4];
  uint16_t e_oemid;
  uint16_t e_oeminfo;
  uint16_t e_res2[10];
  int32_t e_lfanew;
} WC_IMAGE_DOS_HEADER;

typedef struct WC_IMAGE_FILE_HEADER {
  uint16_t Machine;
  uint16_t NumberOfSections;
  uint32_t TimeDateStamp;
  uint32_t PointerToSymbolTable;
  uint32_t NumberOfSymbols;
  uint16_t SizeOfOptionalHeader;
  uint16_t Characteristics;
} WC_IMAGE_FILE_HEADER;

typedef struct WC_IMAGE_OPTIONAL_HEADER32 {
  uint16_t Magic;
  uint8_t MajorLinkerVersion;
  uint8_t MinorLinkerVersion;
  uint32_t SizeOfCode;
  uint32_t SizeOfInitializedData;
  uint32_t SizeOfUninitializedData;
  uint32_t AddressOfEntryPoint;
  uint32_t BaseOfCode;
  uint32_t BaseOfData;
  uint32_t ImageBase;
  uint32_t SectionAlignment;
  uint32_t FileAlignment;
  uint16_t MajorOperatingSystemVersion;
  uint16_t MinorOperatingSystemVersion;
  uint16_t MajorImageVersion;
  uint16_t MinorImageVersion;
  uint16_t MajorSubsystemVersion;
  uint16_t MinorSubsystemVersion;
  uint32_t Win32VersionValue;
  uint32_t SizeOfImage;
  uint32_t SizeOfHeaders;
  uint32_t CheckSum;
  uint16_t Subsystem;
  uint16_t DllCharacteristics;
} WC_IMAGE_OPTIONAL_HEADER32;

typedef struct WC_IMAGE_OPTIONAL_HEADER64 {
  uint16_t Magic;
  uint8_t MajorLinkerVersion;
  uint8_t MinorLinkerVersion;
  uint32_t SizeOfCode;
  uint32_t SizeOfInitializedData;
  uint32_t SizeOfUninitializedData;
  uint32_t AddressOfEntryPoint;
  uint32_t BaseOfCode;
  uint64_t ImageBase;
  uint32_t SectionAlignment;
  uint32_t FileAlignment;
  uint16_t MajorOperatingSystemVersion;
  uint16_t MinorOperatingSystemVersion;
  uint16_t MajorImageVersion;
  uint16_t MinorImageVersion;
  uint16_t MajorSubsystemVersion;
  uint16_t MinorSubsystemVersion;
  uint32_t Win32VersionValue;
  uint32_t SizeOfImage;
  uint32_t SizeOfHeaders;
  uint32_t CheckSum;
  uint16_t Subsystem;
  uint16_t DllCharacteristics;
} WC_IMAGE_OPTIONAL_HEADER64;
#pragma pack(pop)

#define WC_MZ 0x5A4D
#define WC_PE 0x00004550
#define WC_OPT32 0x10B
#define WC_OPT64 0x20B

static int wc_range_ok(size_t size, size_t off, size_t need) {
  if (need > size) return 0;
  if (off > size - need) return 0;
  return 1;
}

WC_API const char *wc_pe_status_string(WC_PeStatus st) {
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
    default: return "unknown";
  }
}

WC_API WC_PeStatus wc_pe_parse_memory(const void *data, size_t size, WC_PeInfo *out) {
  const uint8_t *p;
  const WC_IMAGE_DOS_HEADER *dos;
  uint32_t lfanew;
  uint32_t pe_sig;
  const WC_IMAGE_FILE_HEADER *fh;
  size_t opt_off;
  uint16_t magic;

  if (!data || !out) return WC_PE_ERR_NULL;
  memset(out, 0, sizeof(*out));

  if (size < sizeof(WC_IMAGE_DOS_HEADER)) return WC_PE_ERR_TOO_SMALL;

  p = (const uint8_t *)data;
  dos = (const WC_IMAGE_DOS_HEADER *)p;
  if (dos->e_magic != WC_MZ) return WC_PE_ERR_NOT_MZ;
  if (dos->e_lfanew <= 0) return WC_PE_ERR_BAD_LFANEW;

  lfanew = (uint32_t)dos->e_lfanew;
  if (!wc_range_ok(size, lfanew, 4 + sizeof(WC_IMAGE_FILE_HEADER))) return WC_PE_ERR_BAD_LFANEW;

  memcpy(&pe_sig, p + lfanew, 4);
  if (pe_sig != WC_PE) return WC_PE_ERR_NOT_PE;

  fh = (const WC_IMAGE_FILE_HEADER *)(p + lfanew + 4);
  opt_off = lfanew + 4 + sizeof(WC_IMAGE_FILE_HEADER);
  if (!wc_range_ok(size, opt_off, 2)) return WC_PE_ERR_TRUNCATED;
  if (fh->SizeOfOptionalHeader < 2) return WC_PE_ERR_BAD_OPTIONAL;
  if (!wc_range_ok(size, opt_off, fh->SizeOfOptionalHeader)) return WC_PE_ERR_TRUNCATED;

  memcpy(&magic, p + opt_off, 2);

  out->e_lfanew = lfanew;
  out->machine = fh->Machine;
  out->number_of_sections = fh->NumberOfSections;

  if (magic == WC_OPT64) {
    const WC_IMAGE_OPTIONAL_HEADER64 *oh;
    if (fh->SizeOfOptionalHeader < sizeof(WC_IMAGE_OPTIONAL_HEADER64)) return WC_PE_ERR_BAD_OPTIONAL;
    oh = (const WC_IMAGE_OPTIONAL_HEADER64 *)(p + opt_off);
    out->is_64bit = 1;
    out->entry_point_rva = oh->AddressOfEntryPoint;
    out->image_base = oh->ImageBase;
    out->size_of_image = oh->SizeOfImage;
    out->size_of_headers = oh->SizeOfHeaders;
    out->subsystem = oh->Subsystem;
    out->section_alignment = oh->SectionAlignment;
    out->file_alignment = oh->FileAlignment;
    return WC_PE_OK;
  }

  if (magic == WC_OPT32) {
    const WC_IMAGE_OPTIONAL_HEADER32 *oh;
    if (fh->SizeOfOptionalHeader < sizeof(WC_IMAGE_OPTIONAL_HEADER32)) return WC_PE_ERR_BAD_OPTIONAL;
    oh = (const WC_IMAGE_OPTIONAL_HEADER32 *)(p + opt_off);
    out->is_64bit = 0;
    out->entry_point_rva = oh->AddressOfEntryPoint;
    out->image_base = oh->ImageBase;
    out->size_of_image = oh->SizeOfImage;
    out->size_of_headers = oh->SizeOfHeaders;
    out->subsystem = oh->Subsystem;
    out->section_alignment = oh->SectionAlignment;
    out->file_alignment = oh->FileAlignment;
    return WC_PE_OK;
  }

  return WC_PE_ERR_BAD_OPTIONAL;
}

WC_API WC_PeStatus wc_pe_parse_file(const char *path, WC_PeInfo *out) {
  FILE *f;
  long sz;
  void *buf;
  size_t n;
  WC_PeStatus st;

  if (!path || !out) return WC_PE_ERR_NULL;

  f = fopen(path, "rb");
  if (!f) return WC_PE_ERR_IO;
  if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return WC_PE_ERR_IO; }
  sz = ftell(f);
  if (sz <= 0 || sz > 512 * 1024 * 1024) { fclose(f); return WC_PE_ERR_IO; }
  if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return WC_PE_ERR_IO; }

  buf = malloc((size_t)sz);
  if (!buf) { fclose(f); return WC_PE_ERR_IO; }
  n = fread(buf, 1, (size_t)sz, f);
  fclose(f);
  if (n != (size_t)sz) { free(buf); return WC_PE_ERR_IO; }

  st = wc_pe_parse_memory(buf, n, out);
  free(buf);
  return st;
}

WC_API int wc_pe_looks_like_mz(const void *data, size_t size) {
  const uint8_t *p;
  if (!data || size < 2) return 0;
  p = (const uint8_t *)data;
  return (p[0] == 'M' && p[1] == 'Z') ? 1 : 0;
}

WC_API int wc_pe_format_summary(const WC_PeInfo *info, char *buf, size_t buf_size) {
  int n;
  if (!info || !buf || buf_size < 8) return -1;
  n = snprintf(
      buf, buf_size,
      "WindowCommon PE summary\n"
      "  arch           : %s\n"
      "  machine        : 0x%04X\n"
      "  sections       : %u\n"
      "  entry_point_rva: 0x%08X\n"
      "  image_base     : 0x%llX\n"
      "  size_of_image  : 0x%08X\n"
      "  size_of_headers: 0x%08X\n"
      "  entry_va(pref) : 0x%llX\n",
      info->is_64bit ? "PE32+" : "PE32",
      (unsigned)info->machine,
      (unsigned)info->number_of_sections,
      (unsigned)info->entry_point_rva,
      (unsigned long long)info->image_base,
      (unsigned)info->size_of_image,
      (unsigned)info->size_of_headers,
      (unsigned long long)(info->image_base + (uint64_t)info->entry_point_rva));
  return n;
}
