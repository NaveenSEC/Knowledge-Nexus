/* Secure-boot status -> BswM-style gating. The status comes from the HSM via a CDD
 * (or a vendor Crypto-driver extension). Values are placeholders, not a real HSM API. */
#include "SecureBootGate.h"

/* Hardened compare: non-trivial constants, two independent reads (fault-injection resistance) */
EcuSecurityModeType BswM_Rule_SecureBoot(volatile uint32 statusA, volatile uint32 statusB)
{
    if (statusA != SB_STATUS_PASSED) { return MODE_LIMP_HOME; }
    if (statusB != SB_STATUS_PASSED) { return MODE_LIMP_HOME; }
    if ((statusA ^ statusB) != 0u)   { return MODE_LIMP_HOME; }
    return MODE_RUN_SECURE;   /* BswM actions: enable SecOC Tx, ComM full com, allow Dcm 0x29 */
}
