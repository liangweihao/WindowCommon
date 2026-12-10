#pragma once

/*
 * WindowCommon — safe PE header summary (C API).
 * Never walks Import/Export directories unchecked; out-of-range RVAs return errors.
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
  WC_PE_ERR_IO = 8
} WC_PeStatus;

typedef struct WC_PeInfo {
  int is_64bit;
  uint32_t e_lfanew;
  uint16_t machine;
  uint16_t number_of_sections;
  uint32_t entry_point_rva;   /* AddressOfEntryPoint */
  uint64_t image_base;       /* Preferred ImageBase */
  uint32_t size_of_image;
  uint32_t size_of_headers;
  uint16_t subsystem;
  uint32_t section_alignment;
  uint32_t file_alignment;
} WC_PeInfo;

/* Parse an already-mapped PE image or raw file bytes. Bounds-checked. */
WC_API WC_PeStatus wc_pe_parse_memory(const void *data, size_t size, WC_PeInfo *out);

/* Load entire file then parse. */
WC_API WC_PeStatus wc_pe_parse_file(const char *path, WC_PeInfo *out);

/* Human-readable status. */
WC_API const char *wc_pe_status_string(WC_PeStatus st);

/* Format a short multi-line summary into buf (UTF-8 / ASCII). Returns bytes written (excl NUL) or -1. */
WC_API int wc_pe_format_summary(const WC_PeInfo *info, char *buf, size_t buf_size);

/* Quick check: size>=2 and starts with MZ. */
WC_API int wc_pe_looks_like_mz(const void *data, size_t size);

#ifdef __cplusplus
}
#endif
