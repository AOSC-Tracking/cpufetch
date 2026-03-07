#ifndef __UDEV_LOONGARCH__
#define __UDEV_LOONGARCH__

#include "../common/udev.h"

struct loongarch_cpuinfo {
  unsigned long prid;
};

struct loongarch_cpuinfo *get_loongarch_cpuinfo(void);

#endif
