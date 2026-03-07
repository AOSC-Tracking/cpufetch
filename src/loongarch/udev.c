#include <errno.h>
#include <string.h>

#include "../common/global.h"
#include "udev.h"

#define CPUINFO_LOONGARCH_PRID "PRID\t\t\t:"

unsigned long parse_cpuinfo_prid(char *field_str) {
  int filelen;
  char *buf;
  if ((buf = read_file(_PATH_CPUINFO, &filelen)) == NULL) {
    printWarn("read_file: %s: %s", _PATH_CPUINFO, strerror(errno));
    return 0;
  }

  char *tmp = strstr(buf, field_str);
  if (tmp == NULL) {
    free(buf);
    return 0;
  }

  char *paren = strchr(tmp, '(');
  if (paren != NULL) {
    tmp = paren + 1;
  } else {
    tmp += strlen(field_str);
  }

  char *end;
  errno = 0;
  unsigned long ret = strtoul(tmp, &end, 16);
  if (errno != 0 || tmp == end) {
    free(buf);
    return 0;
  }

  free(buf);
  return ret;
}

struct loongarch_cpuinfo *get_loongarch_cpuinfo(void) {
  struct loongarch_cpuinfo *ci = emalloc(sizeof(struct loongarch_cpuinfo));

  ci->prid = parse_cpuinfo_prid(CPUINFO_LOONGARCH_PRID);

  if (ci->prid == 0)
    return NULL;

  return ci;
}
