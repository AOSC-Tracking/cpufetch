#ifndef __UARCH_LOONGARCH__
#define __UARCH_LOONGARCH__

#include "loongarch.h"
#include <stdint.h>

struct uarch;

char *get_arch_cpuinfo_str(struct cpuInfo *cpu);
char *get_str_uarch(struct cpuInfo *cpu);
void free_uarch_struct(struct uarch *arch);
struct uarch *get_uarch(struct cpuInfo *cpu);

#endif
