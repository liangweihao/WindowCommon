#include "console.h"

#include <cstdio>

void dputs(_In_z_ const char* Text) {
  if (Text) {
    fputs(Text, stderr);
    fputc('\n', stderr);
  }
}

void dprintf_args(_In_z_ _Printf_format_string_ const char* Format, va_list Args) {
  if (!Format) return;
  vfprintf(stderr, Format, Args);
}

void dprintf(_In_z_ _Printf_format_string_ const char* Format, ...) {
  va_list args;
  va_start(args, Format);
  dprintf_args(Format, args);
  va_end(args);
}

void dputs_untranslated(_In_z_ const char* Text) { dputs(Text); }

void dprintf_args_untranslated(_In_z_ _Printf_format_string_ const char* Format, va_list Args) {
  dprintf_args(Format, Args);
}

void dprintf_untranslated(_In_z_ _Printf_format_string_ const char* Format, ...) {
  va_list args;
  va_start(args, Format);
  dprintf_args(Format, args);
  va_end(args);
}
