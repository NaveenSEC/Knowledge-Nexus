/* Minimal PID 1 for a tiny Linux kernel: mount pseudo file systems, print info, power off. */
#include <stdio.h>
#include <sys/mount.h>
#include <sys/utsname.h>
#include <sys/reboot.h>
#include <unistd.h>
int main(void) {
    struct utsname u;
    mount("proc", "/proc", "proc", 0, NULL);
    mount("sysfs", "/sys", "sysfs", 0, NULL);
    uname(&u);
    printf("\n*** Hello from PID %d on %s %s (%s) ***\n", getpid(), u.sysname, u.release, u.machine);
    FILE *f = fopen("/proc/meminfo", "r"); char line[128];
    if (f && fgets(line, sizeof line, f)) printf("%s", line);
    fflush(stdout); sync();
    reboot(RB_POWER_OFF);   /* PID 1 must never return */
    return 0;
}
