/* Csm API subset (signatures as in the AUTOSAR SWS Crypto Service Manager).
 * HOST STUB: implemented with OpenSSL instead of an HSM. Lab keys only. */
#ifndef CSM_HOSTSTUB_H
#define CSM_HOSTSTUB_H
#include "Autosar_Stub_Types.h"

/* Job IDs as they would come from the generated Csm_Cfg.h */
#define CsmConf_CsmJob_SecOC_MacGen_Speed   ((uint32)10u)
#define CsmConf_CsmJob_SecOC_MacVer_Speed   ((uint32)11u)
#define CsmConf_CsmJob_Dcm_Random           ((uint32)20u)
#define CsmConf_CsmJob_Dcm_KeyCheck         ((uint32)21u)

Std_ReturnType Csm_MacGenerate(uint32 jobId, Crypto_OperationModeType mode,
                               const uint8* dataPtr, uint32 dataLength,
                               uint8* macPtr, uint32* macLengthPtr);
Std_ReturnType Csm_MacVerify(uint32 jobId, Crypto_OperationModeType mode,
                             const uint8* dataPtr, uint32 dataLength,
                             const uint8* macPtr, const uint32 macLength, /* in BITS */
                             Crypto_VerifyResultType* verifyPtr);
Std_ReturnType Csm_RandomGenerate(uint32 jobId, uint8* resultPtr, uint32* resultLengthPtr);
#endif
