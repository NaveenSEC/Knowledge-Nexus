/* Classic AUTOSAR ECU startup order, printed step by step (simulation, no real BSW).
 * Real ECU: reset -> C startup code -> main() -> EcuM_Init() [StartPreOS]
 *           -> StartOS() -> first task calls EcuM_StartupTwo() [StartPostOS]
 *           -> SchM_Init, BswM_Init -> BswM initialises the rest -> Rte_Start -> runnables
 * The BSW calls are only printed here; Trampoline provides the real OS part.
 * NOT TESTED in this repo (see the AUTOSAR page).                                  */
#include <stdio.h>
#include "tpl_os.h"

DeclareAlarm(Alarm10ms);
DeclareAlarm(AlarmStop);

int main(void)
{
    printf("[1] C startup done, main() entered\r\n");
    printf("[2] EcuM_Init: StartPreOS - interrupts, DriverInitList0/1 (Mcu, Port, ...)\r\n");
    printf("[3] StartOS(OSDEFAULTAPPMODE)\r\n");
    StartOS(OSDEFAULTAPPMODE);          /* does not return */
    return 0;
}

TASK(InitTask)
{
    printf("[4] InitTask: EcuM_StartupTwo - SchM_Init, BswM_Init\r\n");
    printf("[5] BswM: init CanIf, Com, PduR, Dcm, NvM ... (simulated)\r\n");
    printf("[6] Rte_Start: runnables may run now\r\n");
    SetRelAlarm(Alarm10ms, 10, 10);     /* cyclic task every 10 ticks */
    SetRelAlarm(AlarmStop, 200, 0);     /* end the demo after 200 ticks */
    TerminateTask();
}

TASK(Task10ms)
{
    static int n = 0;
    if (++n <= 3) {
        printf("[7] Task10ms: runnable cycle %d\r\n", n);
    }
    TerminateTask();
}

TASK(StopTask)
{
    CancelAlarm(Alarm10ms);
    printf("[8] EcuM shutdown requested -> ShutdownOS\r\n");
    ShutdownOS(E_OK);
    TerminateTask();
}
