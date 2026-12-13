/* bootmark: print a boot marker with the time since the Arm counter started.
 *
 * Usage in the buildfile .script:   bootmark CRITICAL_READY
 * Console output:                   MARK_CRITICAL_READY t=1234 ms
 *
 * ClockCycles() reads the CPU's free-running counter; cycles_per_sec comes from
 * the system page. This is the method from QNX's Boot Optimization Guide
 * ("Measuring Boot Times"). On the Pi 4 the counter is started by the firmware,
 * so t= does NOT include the firmware stage: use it to compare stages inside
 * one boot, and boot_times.py on the laptop for power-on -> marker.
 *
 * Build: qcc -Vgcc_ntoaarch64le -O2 -Wall -o bootmark bootmark.c
 */
#include <stdio.h>
#include <stdint.h>
#include <sys/neutrino.h>
#include <sys/syspage.h>

int main(int argc, char *argv[])
{
    const char *name = (argc > 1) ? argv[1] : "UNNAMED";
    uint64_t cps = SYSPAGE_ENTRY(qtime)->cycles_per_sec;
    uint64_t cc  = ClockCycles();
    /* split the division so cc * 1000 cannot overflow */
    uint64_t ms  = (cc / cps) * 1000u + ((cc % cps) * 1000u) / cps;

    printf("MARK_%s t=%llu ms\n", name, (unsigned long long)ms);
    fflush(stdout);
    return 0;
}
