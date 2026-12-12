#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/syspage.h>
double g_mem_pct = 0.0;

static uint64_t get_free_mem(void)
{
    struct stat64 sbuf;
    if (stat64("/proc", &sbuf) == -1) return 0;
    return (uint64_t)sbuf.st_size;
}

static uint64_t get_total_mem(void)
{
    char *str = SYSPAGE_ENTRY(strings)->data;
    struct asinfo_entry *as = SYSPAGE_ENTRY(asinfo);
    uint64_t total = 0;
    unsigned num = _syspage_ptr->asinfo.entry_size / sizeof(*as);

    for (; num > 0; --num, ++as) {
        if (strcmp(&str[as->name], "ram") == 0)
            total += as->end - as->start + 1;
    }
    return total;
}

void print_memory_info(void)
{
    uint64_t total = get_total_mem();
    uint64_t free_m = get_free_mem();
    uint64_t used = (total > free_m) ? total - free_m : 0;
    double pct = total ? (used * 100.0) / total : 0.0;
    g_mem_pct = pct;

    printf("\nMEMORY MONITOR\n");
    printf("------------------------\n");
    printf("Total Memory    : %llu MB\n", (unsigned long long)(total / 1048576));
    printf("Free Memory     : %llu MB\n", (unsigned long long)(free_m / 1048576));
    printf("Used Memory     : %llu MB (%.1f%%)\n", (unsigned long long)(used / 1048576), pct);

    if (pct > 80.0)
        printf("[ALERT] High memory usage!\n");
    else
        printf("[OK] Memory usage normal.\n");
}

