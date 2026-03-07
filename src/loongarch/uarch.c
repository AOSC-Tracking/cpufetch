#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../common/global.h"
#include "uarch.h"
#include "udev.h"

typedef uint32_t MICROARCH;

struct uarch {
  MICROARCH uarch;
  char *uarch_str;
  char *cpuinfo_str;
  struct loongarch_cpuinfo *ci;
};

enum {
  UARCH_UNKNOWN,
  // Loongson
  UARCH_LA132,
  UARCH_LA264,
  UARCH_LA364,
  UARCH_LA464,
  UARCH_LA664,
};

#define PRID_SERIES_START                                                      \
  if (false) {                                                                 \
  }
#define CHECK_PRID_SERIES(arch, prid_val, str, uarch, vendor)                  \
  else if ((arch->ci->prid & 0xf000) == (unsigned long)prid_val)               \
      fill_uarch(arch, cpu, str, uarch, vendor);
#define PRID_SERIES_END                                                        \
  else {                                                                       \
    printWarn("Unknown microarchitecture detected: prid=0x%.8X",               \
              arch->ci->prid);                                                 \
    fill_uarch(arch, cpu, "Unknown", UARCH_UNKNOWN, CPU_VENDOR_UNKNOWN);       \
  }

void fill_uarch(struct uarch *arch, struct cpuInfo *cpu, char *str, MICROARCH u,
                VENDOR vendor) {
  arch->uarch = u;
  cpu->cpu_vendor = vendor;
  arch->uarch_str = emalloc(sizeof(char) * (strlen(str) + 1));
  strcpy(arch->uarch_str, str);
}

// Use prid to get the microarchitecture
// linux kernel arch/loongarch/include/asm/cpu.h
struct uarch *get_uarch_from_loongarch_cpuinfo(struct cpuInfo *cpu,
                                               struct uarch *arch) {

  PRID_SERIES_START
  CHECK_PRID_SERIES(arch, 0x8000, "LA132", UARCH_LA132, CPU_VENDOR_LOONGSON)
  CHECK_PRID_SERIES(arch, 0xa000, "LA264", UARCH_LA264, CPU_VENDOR_LOONGSON)
  CHECK_PRID_SERIES(arch, 0xb000, "LA364", UARCH_LA364, CPU_VENDOR_LOONGSON)
  CHECK_PRID_SERIES(arch, 0xc000, "LA464", UARCH_LA464, CPU_VENDOR_LOONGSON)
  CHECK_PRID_SERIES(arch, 0xd000, "LA664", UARCH_LA664, CPU_VENDOR_LOONGSON)
  PRID_SERIES_END

  return arch;
}

struct uarch *get_uarch(struct cpuInfo *cpu) {
  struct uarch *arch = emalloc(sizeof(struct uarch));
  arch->uarch = UARCH_UNKNOWN;
  arch->ci = get_loongarch_cpuinfo();

  if (arch->ci == NULL || arch->ci->prid == 0)
    printWarn("get_loongarch_cpuinfo: Unable to get prid from udev");
  else
    arch = get_uarch_from_loongarch_cpuinfo(cpu, arch);

  if (arch->uarch == UARCH_UNKNOWN)
    fill_uarch(arch, cpu, "Unknown", UARCH_UNKNOWN, CPU_VENDOR_UNKNOWN);

  return arch;
}

char *get_str_uarch(struct cpuInfo *cpu) { return cpu->arch->uarch_str; }

char *get_arch_cpuinfo_str(struct cpuInfo *cpu) {
  return cpu->arch->cpuinfo_str;
}

void free_uarch_struct(struct uarch *arch) {
  free(arch->uarch_str);
  free(arch->cpuinfo_str);
  free(arch);
}
