#include <stdio.h>
#include <time.h>
#include <sys/utsname.h>

extern double g_mem_pct;
extern double g_cpu_pct;
extern int g_proc_alerts;

#define REPORT_PATH "/tmp/sentinel_report.txt"

void write_health_report(void)
{
    FILE *f = fopen(REPORT_PATH, "w");
    struct utsname u;
    time_t now = time(NULL);
    char tbuf[64], line[256];
    int warnings = 0;

    if (f == NULL) {
        printf("\n[ERROR] Cannot write report file.\n");
        return;
    }
    uname(&u);
    strftime(tbuf, sizeof(tbuf), "%Y-%m-%d %H:%M:%S", localtime(&now));

    if (g_mem_pct > 80.0) warnings++;
    if (g_cpu_pct > 80.0) warnings++;
    warnings += g_proc_alerts;

    fprintf(f, "QNX SENTINEL - SYSTEM HEALTH REPORT\n");
    fprintf(f, "-----------------------------------\n");
    fprintf(f, "Time      : %s\n", tbuf);
    fprintf(f, "System    : %s %s (%s)\n", u.sysname, u.release, u.machine);
    fprintf(f, "Node      : %s\n", u.nodename);
    fprintf(f, "Memory    : %.1f%% used %s\n", g_mem_pct,
            g_mem_pct > 80.0 ? "[ALERT]" : "[OK]");
    fprintf(f, "CPU       : %.1f%% used %s\n", g_cpu_pct,
            g_cpu_pct > 80.0 ? "[ALERT]" : "[OK]");
    fprintf(f, "Process alerts : %d\n", g_proc_alerts);
    fprintf(f, "OVERALL STATUS : %s\n", warnings == 0 ? "HEALTHY" : "WARNING");
    fclose(f);

    printf("\nHEALTH REPORT (saved to %s)\n", REPORT_PATH);
    printf("------------------------\n");
    f = fopen(REPORT_PATH, "r");
    if (f != NULL) {
        while (fgets(line, sizeof(line), f) != NULL)
            printf("%s", line);
        fclose(f);
    }
}
