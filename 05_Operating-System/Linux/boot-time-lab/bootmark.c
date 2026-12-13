/* bootmark (Linux): print a boot marker with the time since the kernel started.
 *
 *   bootmark CRITICAL_READY   ->   MARK_CRITICAL_READY t=1234 ms
 *
 * CLOCK_BOOTTIME counts from the kernel's clock start (early in kernel boot),
 * including time spent suspended. It does NOT include the Pi firmware stage:
 * use boot_times.py on the laptop for power-on -> marker.
 *
 * Build (Buildroot toolchain): see make_extras.sh
 */
#include <stdio.h>
#include <time.h>

int main(int argc, char *argv[])
{
    struct timespec ts;
    const char *name = (argc > 1) ? argv[1] : "UNNAMED";

    if (clock_gettime(CLOCK_BOOTTIME, &ts) != 0) {
        perror("clock_gettime");
        return 1;
    }
    printf("MARK_%s t=%lld ms\n", name,
           (long long)ts.tv_sec * 1000LL + (long long)(ts.tv_nsec / 1000000L));
    fflush(stdout);
    return 0;
}
