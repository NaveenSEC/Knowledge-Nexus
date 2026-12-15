/* Minimal model of SecOC Tx/Rx processing for ONE PDU, to show the data layout.
 * Real SecOC is generated BSW; this is for learning and unit tests only. */
#ifndef MINISECOC_H
#define MINISECOC_H
#include "Autosar_Stub_Types.h"
#define SECOC_DATA_ID_SPEED   0x0123u   /* SecOCDataId */
#define SECOC_FV_ID_SPEED     0u        /* SecOCFreshnessValueId */
#ifndef SECOC_AUTH_PDU_LEN
#define SECOC_AUTH_PDU_LEN    8u        /* 3u for classic CAN (3 + 1 FV + 4 MAC = 8 bytes) */
#endif
#define SECOC_MAC_TRUNC_BITS  32u       /* SecOCAuthInfoTruncLength */
#define SECOC_VERIFY_ATTEMPTS 2u        /* SecOCAuthenticationVerifyAttempts */
#define SECOC_SECURED_LEN     (SECOC_AUTH_PDU_LEN + 1u + SECOC_MAC_TRUNC_BITS / 8u)

Std_ReturnType MiniSecOC_Tx(const uint8 authPdu[SECOC_AUTH_PDU_LEN], uint8 secured[SECOC_SECURED_LEN]);
Std_ReturnType MiniSecOC_Rx(const uint8 secured[SECOC_SECURED_LEN], uint8 authPduOut[SECOC_AUTH_PDU_LEN]);
#endif
