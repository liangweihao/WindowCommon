#include "WindowCommon/wc_pe.h"

#include <stdio.h>

int main(int argc, char **argv) {
  WC_PeInfo info;
  WC_PeStatus st;
  char summary[512];

  if (argc < 2) {
    fprintf(stderr, "usage: wc_peinfo <path-to-pe>\n");
    return 2;
  }

  st = wc_pe_parse_file(argv[1], &info);
  if (st != WC_PE_OK) {
    fprintf(stderr, "wc_pe_parse_file failed: %s (%d)\n", wc_pe_status_string(st), (int)st);
    if (wc_pe_last_error() && wc_pe_last_error()[0])
      fprintf(stderr, "  detail: %s\n", wc_pe_last_error());
    return 1;
  }

  if (wc_pe_format_summary(&info, summary, sizeof(summary)) < 0) return 1;
  fputs(summary, stdout);
  return 0;
}
