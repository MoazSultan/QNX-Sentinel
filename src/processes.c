
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <ctype.h>
#include <limits.h>
#include <errno.h>
#include <time.h>
#include <devctl.h>
#include <sys/procfs.h>
#include <sys/syspage.h>

#define MAX_PROCS 256
double g_cpu_pct = 0.0;
int g_proc_alerts = 0;

typedef struct {
    int pid;
    char name[64];
    unsigned threads;
    uint64_t cpu1;
    uint64_t cpu2;
    double cpu_pct;
} sentinel_proc_t;

static int read_proc(int pid, char *name, size_t nlen,
                     unsigned *threads, uint64_t *cpu_ns)
{
    char path[64];
    int fd, rc;
    procfs_info info;
    struct {
        procfs_debuginfo info;
        char buf[PATH_MAX];
    } dinfo;

    snprintf(path, sizeof(path), "/proc/%d/ctl", pid);
    fd = open(path, O_RDONLY);
    if (fd == -1) return -1;

    rc = devctl(fd, DCMD_PROC_INFO, &info, sizeof(info), NULL);
    if (rc != EOK) { close(fd); return -1; }

    *threads = info.num_threads;
    *cpu_ns = info.utime + info.stime;

    if (name != NULL) {
        memset(&dinfo, 0, sizeof(dinfo));
        rc = devctl(fd, DCMD_PROC_MAPDEBUG_BASE, &dinfo, sizeof(dinfo), NULL);
        if (rc == EOK) {
            const char *base = strrchr(dinfo.info.path, '/');
            base = base ? base + 1 : dinfo.info.path;
            snprintf(name, nlen, "%s", base);
        } else {
            snprintf(name, nlen, "?");
        }
    }
    close(fd);
    return 0;
}

static int cmp_cpu(const void *x, const void *y)
{
    const sentinel_proc_t *a = x, *b = y;
    if (a->cpu_pct < b->cpu_pct) return 1;
    if (a->cpu_pct > b->cpu_pct) return -1;
    return 0;
}

void print_process_info(void)
{
    static sentinel_proc_t p[MAX_PROCS];
    int count = 0, i, alerts = 0;
    struct timespec t1, t2;
    DIR *d;
    struct dirent *e;
    double wall_ns, busy_ns = 0.0, sys_pct;
    unsigned ncpu = _syspage_ptr->num_cpu;
    if (ncpu == 0) ncpu = 1;

    d = opendir("/proc");
    if (d == NULL) { printf("Cannot open /proc\n"); return; }
    while ((e = readdir(d)) != NULL && count < MAX_PROCS) {
        if (!isdigit((unsigned char)e->d_name[0])) continue;
        p[count].pid = atoi(e->d_name);
        if (read_proc(p[count].pid, p[count].name, sizeof(p[count].name),
                      &p[count].threads, &p[count].cpu1) == 0)
            count++;
    }
    closedir(d);

    clock_gettime(CLOCK_MONOTONIC, &t1);
    sleep(1);

    for (i = 0; i < count; i++) {
        unsigned th;
        if (read_proc(p[i].pid, NULL, 0, &th, &p[i].cpu2) != 0)
            p[i].cpu2 = p[i].cpu1;
    }
    clock_gettime(CLOCK_MONOTONIC, &t2);

    wall_ns = (t2.tv_sec - t1.tv_sec) * 1e9 + (t2.tv_nsec - t1.tv_nsec);
    if (wall_ns <= 0) wall_ns = 1e9;

    for (i = 0; i < count; i++) {
        double delta = (double)(p[i].cpu2 - p[i].cpu1);
        p[i].cpu_pct = delta * 100.0 / wall_ns;
        if (p[i].pid != 1) busy_ns += delta;
    }
    sys_pct = busy_ns * 100.0 / (wall_ns * ncpu);
    g_cpu_pct = sys_pct;

    qsort(p, count, sizeof(p[0]), cmp_cpu);

    printf("\nCPU MONITOR\n");
    printf("------------------------\n");
    printf("CPU Cores       : %u\n", ncpu);
    printf("Approx. CPU Use : %.1f%%\n", sys_pct);
    if (sys_pct > 80.0) printf("[ALERT] High system CPU usage!\n");
    else printf("[OK] CPU usage normal.\n");

    printf("\nPROCESS MONITOR (top 10 by CPU)\n");
    printf("------------------------\n");
    printf("Running processes: %d\n", count);
    printf("%-7s %-24s %7s %7s\n", "PID", "NAME", "THREADS", "CPU%");
    for (i = 0; i < count && i < 10; i++)
        printf("%-7d %-24s %7u %6.1f%%\n",
               p[i].pid, p[i].name, p[i].threads, p[i].cpu_pct);

    for (i = 0; i < count; i++) {
        if (p[i].pid != 1 && p[i].cpu_pct > 50.0) {
            printf("[ALERT] Process %s (PID %d) uses %.1f%% CPU\n",
                   p[i].name, p[i].pid, p[i].cpu_pct);
            alerts++;
        }
    }
    if (alerts == 0) printf("[OK] No process with unusually high CPU.\n");
    printf("Note: PID 1 (procnto) includes idle time.\n");
    g_proc_alerts = alerts;
}
