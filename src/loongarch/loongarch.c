#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include <asm/hwcap.h>
#include <sys/auxv.h>

#include "../common/global.h"
#include "../common/udev.h"
#include "loongarch.h"
#include "uarch.h"
#include "udev.h"

unsigned long parse_cpu_cores(void) {
  int filelen;
  char *buf;

  // 读取核心列表文件
  if ((buf =
           read_file("/sys/devices/system/cpu/cpu0/topology/core_siblings_list",
                     &filelen)) == NULL) {
    printWarn("read_file: %s: %s",
              "/sys/devices/system/cpu/cpu0/topology/core_siblings_list",
              strerror(errno));
    return 0;
  }

  char *dash = strchr(buf, '-');
  if (dash == NULL) {
    free(buf);
    return 0;
  }

  char *end;
  errno = 0;
  unsigned long start = strtoul(buf, NULL, 10);
  if (errno != 0) {
    free(buf);
    return 0;
  }

  unsigned long end_num = strtoul(dash + 1, &end, 10);
  if (errno != 0 || dash + 1 == end) {
    free(buf);
    return 0;
  }

  free(buf);
  return end_num - start + 1;
}

unsigned long parse_cpu_threads(void) {
  int filelen;
  char *buf;

  // 读取线程列表文件
  if ((buf = read_file(
           "/sys/devices/system/cpu/cpu0/topology/thread_siblings_list",
           &filelen)) == NULL) {
    printWarn("read_file: %s: %s",
              "/sys/devices/system/cpu/cpu0/topology/thread_siblings_list",
              strerror(errno));
    return 0;
  }

  char *dash = strchr(buf, '-');
  if (dash == NULL) {
    free(buf);
    return 0;
  }

  char *end;
  errno = 0;
  unsigned long start = strtoul(buf, NULL, 10);
  if (errno != 0) {
    free(buf);
    return 0;
  }

  unsigned long end_num = strtoul(dash + 1, &end, 10);
  if (errno != 0 || dash + 1 == end) {
    free(buf);
    return 0;
  }

  free(buf);
  return end_num - start + 1;
}

float parse_cpuinfo_field_float(char *field_str) {
  int filelen;
  char *buf;
  if ((buf = read_file(_PATH_CPUINFO, &filelen)) == NULL) {
    printWarn("read_file: %s: %s", _PATH_CPUINFO, strerror(errno));
    return 0.0f;
  }

  char *tmp = strstr(buf, field_str);
  if (tmp == NULL)
    return 0.0f;
  tmp += strlen(field_str);

  char *end;
  errno = 0;
  float ret = strtof(tmp, &end);
  if (errno != 0) {
    printWarn("strtof: %s: %s", strerror(errno), tmp);
    return 0.0f;
  }

  return ret;
}

struct cache *get_cache_info(struct cpuInfo *cpu) {
  struct cache *cach = emalloc(sizeof(struct cache));
  init_cache_struct(cach);

  cach->L1i->size = get_l1i_cache_size(0);
  cach->L1d->size = get_l1d_cache_size(0);
  cach->L2->size = get_l2_cache_size(0);
  cach->L3->size = get_l3_cache_size(0);

  if (cach->L1i->size > 0) {
    cach->L1i->exists = true;
    cach->L1i->num_caches = get_num_caches_by_level(cpu, 0);
    cach->max_cache_level = 1;
  }
  if (cach->L1d->size > 0) {
    cach->L1d->exists = true;
    cach->L1d->num_caches = get_num_caches_by_level(cpu, 1);
    cach->max_cache_level = 2;
  }
  if (cach->L2->size > 0) {
    cach->L2->exists = true;
    cach->L2->num_caches = get_num_caches_by_level(cpu, 2);
    cach->max_cache_level = 3;
  }
  if (cach->L3->size > 0) {
    cach->L3->exists = true;
    cach->L3->num_caches = get_num_caches_by_level(cpu, 3);
    cach->max_cache_level = 4;
  }

  return cach;
}

struct frequency *get_frequency_info(uint32_t core) {
  struct frequency *freq = emalloc(sizeof(struct frequency));

  freq->measured = false;
  freq->base = UNKNOWN_DATA;
  freq->max = parse_cpuinfo_field_float("CPU MHz\t\t\t:");

  return freq;
}

int64_t get_peak_performance(struct cpuInfo *cpu) {
  // First check we have consistent data
  if (get_freq(cpu->freq) == UNKNOWN_DATA) {
    return -1;
  }

  struct features *feat = cpu->feat;
  int64_t flops = cpu->topo->total_cores * (get_freq(cpu->freq) * 1000000);

  if (feat->LASX)
    flops = flops * 8;
  else if (feat->LSX)
    flops = flops * 4;

  if (1)
    flops = flops * 2; // We assume FMA is always supported, which is the case
                       // for all LoongArch 64-bit CPUs

  return flops;
}

struct features *get_features_info(void) {
  struct features *feat = emalloc(sizeof(struct features));
  bool *ptr = &(feat->AES);
  for (uint32_t i = 0; i < sizeof(struct features) / sizeof(bool); i++, ptr++) {
    *ptr = false;
  }

  errno = 0;
  long hwcaps = getauxval(AT_HWCAP);

  if (errno == ENOENT) {
    printWarn("Unable to retrieve AT_HWCAP using getauxval");
  } else {
    feat->CPUCFG = hwcaps & HWCAP_LOONGARCH_CPUCFG;
    feat->LAM = hwcaps & HWCAP_LOONGARCH_LAM;
    feat->UAL = hwcaps & HWCAP_LOONGARCH_UAL;
    feat->FPU = hwcaps & HWCAP_LOONGARCH_FPU;
    feat->LSX = hwcaps & HWCAP_LOONGARCH_LSX;
    feat->LASX = hwcaps & HWCAP_LOONGARCH_LASX;
    feat->CRC32 = hwcaps & HWCAP_LOONGARCH_CRC32;
    feat->COMPLEX = hwcaps & HWCAP_LOONGARCH_COMPLEX;
    feat->CRYPTO = hwcaps & HWCAP_LOONGARCH_CRYPTO;
    feat->LVZ = hwcaps & HWCAP_LOONGARCH_LVZ;
    feat->LBT_X86 = hwcaps & HWCAP_LOONGARCH_LBT_X86;
    feat->LBT_ARM = hwcaps & HWCAP_LOONGARCH_LBT_ARM;
    feat->LBT_MIPS = hwcaps & HWCAP_LOONGARCH_LBT_MIPS;
    feat->PTW = hwcaps & HWCAP_LOONGARCH_PTW;
    feat->LSPW = hwcaps & HWCAP_LOONGARCH_LSPW;
  }

  return feat;
}

struct cpuInfo *get_cpu_info(void) {
  struct cpuInfo *cpu = malloc(sizeof(struct cpuInfo));
  struct topology *topo = emalloc(sizeof(struct topology));
  topo->logical_cores = topo->total_cores = get_ncores_from_cpuinfo();
  unsigned long smt = parse_cpu_threads();
  topo->smt_supported = smt;
  topo->physical_cores = topo->logical_cores / smt;
  topo->cach = NULL;
  cpu->topo = topo;
  cpu->cpu_name = get_field_from_cpuinfo("Model Name\t\t: ");
  cpu->feat = get_features_info();

  cpu->hv = emalloc(sizeof(struct hypervisor));
  cpu->hv->present = false;
  cpu->arch = get_uarch(cpu);
  cpu->cach = get_cache_info(cpu);
  cpu->freq = get_frequency_info(0);
  cpu->peak_performance = get_peak_performance(cpu);

  return cpu;
}

char *get_str_features(struct cpuInfo *cpu) {
  struct features *feat = cpu->feat;
  uint32_t max_len = strlen("CPUCFG,LAM,UAL,FPU,LSX,LASX,CRC32,COMPLEX,CRYPTO,"
                            "LVZ,LBT_X86,LBT_ARM,LBT_MIPS,PTW,LSPW") +
                     1;
  uint32_t len = 0;
  char *string = ecalloc(max_len, sizeof(char));

  if (feat->CPUCFG) {
    strcat(string, "CPUCFG,");
    len += 7;
  }
  if (feat->LAM) {
    strcat(string, "LAM,");
    len += 4;
  }
  if (feat->UAL) {
    strcat(string, "UAL,");
    len += 4;
  }
  if (feat->FPU) {
    strcat(string, "FPU,");
    len += 4;
  }
  if (feat->LSX) {
    strcat(string, "LSX,");
    len += 4;
  }
  if (feat->LASX) {
    strcat(string, "LASX,");
    len += 5;
  }
  if (feat->CRC32) {
    strcat(string, "CRC32,");
    len += 6;
  }
  if (feat->COMPLEX) {
    strcat(string, "COMPLEX,");
    len += 8;
  }
  if (feat->CRYPTO) {
    strcat(string, "CRYPTO,");
    len += 6;
  }
  if (feat->LVZ) {
    strcat(string, "LVZ,");
    len += 4;
  }
  if (feat->LBT_X86) {
    strcat(string, "LBT_X86,");
    len += 8;
  }
  if (feat->LBT_ARM) {
    strcat(string, "LBT_ARM,");
    len += 8;
  }
  if (feat->LBT_MIPS) {
    strcat(string, "LBT_MIPS,");
    len += 9;
  }
  if (feat->PTW) {
    strcat(string, "PTW,");
    len += 4;
  }
  if (feat->LSPW) {
    strcat(string, "LSPW,");
    len += 5;
  }

  if (len > 0) {
    string[len - 1] = '\0';
    return string;
  } else
    return NULL;
}

char *get_str_topology(struct cpuInfo *cpu, struct topology *topo,
                       bool dual_socket) {
  int topo_sockets = dual_socket ? topo->sockets : 1;
  char *string;

  if (topo->logical_cores == UNKNOWN_DATA) {
    string = emalloc(sizeof(char) * (strlen(STRING_UNKNOWN) + 1));
    strcpy(string, STRING_UNKNOWN);
  } else {
    char cores_str[6];
    memset(cores_str, 0, sizeof(char) * 6);
    if (topo->physical_cores * topo_sockets > 1)
      strcpy(cores_str, "cores");
    else
      strcpy(cores_str, "core");

    if (topo->smt_supported > 1) {
      // 4 for digits, 21 for ' cores (SMT disabled)' which is the longest
      // possible output
      uint32_t max_size = 4 + 21 + 1;
      string = emalloc(sizeof(char) * max_size);

      snprintf(string, max_size, "%d %s (%d threads)",
               topo->physical_cores * topo_sockets, cores_str,
               topo->logical_cores * topo_sockets);
    } else {
      uint32_t max_size = 4 + 7 + 1;
      string = emalloc(sizeof(char) * max_size);
      snprintf(string, max_size, "%d %s", topo->physical_cores * topo_sockets,
               cores_str);
    }
  }

  return string;
}

void print_debug(struct cpuInfo *cpu) {
  printf("- uarch: ");
  char *arch_cpuinfo_str = get_arch_cpuinfo_str(cpu);
  if (arch_cpuinfo_str == NULL) {
    printf("NULL\n");
  } else {
    printf("'%s'\n", arch_cpuinfo_str);
  }
}
