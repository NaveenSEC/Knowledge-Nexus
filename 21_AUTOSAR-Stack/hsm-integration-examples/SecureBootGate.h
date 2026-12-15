#ifndef SECUREBOOTGATE_H
#define SECUREBOOTGATE_H
#include "Autosar_Stub_Types.h"
/* Placeholder status encodings (non-trivial values, not a real HSM API) */
#define SB_STATUS_IN_PROGRESS ((uint32)0x0000005Au)
#define SB_STATUS_PASSED      ((uint32)0x0000A5C3u)
#define SB_STATUS_FAILED      ((uint32)0x00003C3Cu)
typedef enum { MODE_LIMP_HOME = 0, MODE_RUN_SECURE = 1 } EcuSecurityModeType;
EcuSecurityModeType BswM_Rule_SecureBoot(volatile uint32 statusA, volatile uint32 statusB);
#endif
