#ifndef __LOONGARCH__
#define __LOONGARCH__

#include "../common/cpu.h"

struct cpuInfo *get_cpu_info(void);
char *get_str_topology(struct cpuInfo *cpu, struct topology *topo,
                       bool dual_socket);
char *get_str_features(struct cpuInfo *cpu);
void print_debug(struct cpuInfo *cpu);

#endif
