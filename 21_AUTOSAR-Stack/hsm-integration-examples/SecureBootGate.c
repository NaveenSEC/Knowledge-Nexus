/* Secure-boot status → BswM-style gating. The status comes from the HSM via a CDD
 * (or a vendor Crypto-driver extension). Values are placeholders, not a real HSM API. */
#include "Autosar_Stub_Types.h"

typedef enum { SB_IN_PROGRESS = 0x5A, SB_PASSED = 0xA5C3, SB_FAILED = 0x3C3C } SecureBootStatusType;
typedef enum { MODE_LIMP_HOME, MODE_RUN_SECURE } EcuSecurityModeType;

/* Hardened compare: non-trivial constants, checked twice (fault-injection resistance) */
EcuSecurityModeType BswM_Rule_SecureBoot(volatile uint32 statusA, volatile uint32 statusB)
{
    if (statusA != (uint32)SB_PASSED) { return MODE_LIMP_HOME; }
    if (statusB != (uint32)SB_PASSED) { return MODE_LIMP_HOME; }
    if ((statusA ^ statusB) != 0u)    { return MODE_LIMP_HOME; }
    return MODE_RUN_SECURE;   /* BswM actions: enable SecOC Tx, ComM full com, allow Dcm 0x29 */
}
