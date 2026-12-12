#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/utsname.h>
void print_memory_info(void);
void print_process_info(void);
void write_health_report(void);
int main(void)
{
    struct utsname system_info;

    printf("\n=================================\n");
    printf("       QNX SENTINEL v1.0\n");
    printf("  Real-Time System Diagnostics\n");
    printf("=================================\n");

    if (uname(&system_info) == 0)
    {
        printf("\nSYSTEM INFORMATION\n");
        printf("-------------------------\n");
        printf("Operating System : %s\n", system_info.sysname);
        printf("Node Name        : %s\n", system_info.nodename);
        printf("Release          : %s\n", system_info.release);
        printf("Version          : %s\n", system_info.version);
        printf("Machine          : %s\n", system_info.machine);
    }
    else
    {
        perror("System information error");
    }
    print_memory_info();
    print_process_info();
    write_health_report();
    printf("\nDiagnostics completed.\n");

    return 0;
}
