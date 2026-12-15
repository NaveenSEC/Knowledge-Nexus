#ifndef DCM_SECURITYCALLOUTS_H
#define DCM_SECURITYCALLOUTS_H
#include "Autosar_Stub_Types.h"
/* Prototypes of the Xxx_GetSeed / Xxx_CompareKey callouts (USE_ASYNCH_FNC_CALL) */
Std_ReturnType App_GetSeed_Level1(Dcm_OpStatusType OpStatus, uint8* Seed,
                                  Dcm_NegativeResponseCodeType* ErrorCode);
Std_ReturnType App_CompareKey_Level1(const uint8* Key, Dcm_OpStatusType OpStatus,
                                     Dcm_NegativeResponseCodeType* ErrorCode);
#endif
