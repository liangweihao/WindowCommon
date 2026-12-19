#pragma once

/*
 * WindowCommon PE API — backed by vendored trailofbits/pe-parse (safe bounded parsing).
 */

#include <stddef.h>
#include <stdint.h>

#if defined(WC_STATIC)
#  define WC_API
#elif defined(_WIN32)
#  ifdef WC_BUILD_DLL
#    define WC_API __declspec(dllexport)
#  else
#    define WC_API __declspec(dllimport)
#  endif
#else
#  define WC_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef enum WC_PeStatus {
  WC_PE_OK = 0,
  WC_PE_ERR_NULL = 1,
  WC_PE_ERR_TOO_SMALL = 2,
  WC_PE_ERR_NOT_MZ = 3,
  WC_PE_ERR_BAD_LFANEW = 4,
  WC_PE_ERR_NOT_PE = 5,
  WC_PE_ERR_BAD_OPTIONAL = 6,
  WC_PE_ERR_TRUNCATED = 7,
  WC_PE_ERR_IO = 8,
  WC_PE_ERR_PEPARSE = 9
} WC_PeStatus;

typedef struct WC_PeInfo {
  int is_64bit;
  uint32_t e_lfanew;
  uint16_t machine;
  uint16_t number_of_sections;
  uint32_t entry_point_rva;
  uint64_t image_base;
  uint32_t size_of_image;
  uint32_t size_of_headers;
  uint16_t subsystem;
  uint32_t section_alignment;
  uint32_t file_alignment;
  /* Extra summary filled by pe-parse (ASCII, truncated). */
  char sections_brief[384];
  uint32_t section_listed;
  uint32_t import_dll_count;
} WC_PeInfo;

WC_API WC_PeStatus wc_pe_parse_memory(const void *data, size_t size, WC_PeInfo *out);
WC_API WC_PeStatus wc_pe_parse_file(const char *path, WC_PeInfo *out);
WC_API const char *wc_pe_status_string(WC_PeStatus st);
WC_API const char *wc_pe_last_error(void);
WC_API int wc_pe_format_summary(const WC_PeInfo *info, char *buf, size_t buf_size);
/** 每个区段一行：名字、RVA、虚大小、文件大小。返回行数；0=没有区段（buf 里有说明）；-1=打不开。 */
WC_API int wc_pe_format_sections(const char *path, char *buf, size_t buf_size);
/** 每个导出一行：名字、RVA，或转发目标。返回行数；0=没有导出；-1=打不开。 */
WC_API int wc_pe_format_exports(const char *path, char *buf, size_t buf_size);
/** 导入：DLL 一行，其下函数名。返回函数行数；0=没有导入；-1=打不开。 */
WC_API int wc_pe_format_imports(const char *path, char *buf, size_t buf_size);
WC_API int wc_pe_looks_like_mz(const void *data, size_t size);

#ifdef __cplusplus
}
#endif
