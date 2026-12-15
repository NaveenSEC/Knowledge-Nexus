/* Dcm 0x27 callouts using the HSM via Csm (USE_ASYNCH_FNC_CALL style, shown synchronous here).
 * Key = AES-CMAC(ECU-individual HSM key, seed), first 16 bytes. Attempt counter persisted. */
#include <string.h>
#include "Dcm_SecurityCallouts.h"
#include "Csm_HostStub.h"

#define SEED_LEN       16u
#define MAX_ATTEMPTS   3u

static uint8  currentSeed[SEED_LEN];
static boolean seedValid = FALSE;
static uint8  attemptCounter = 0u;     /* NvM immediate block in a real ECU */

Std_ReturnType App_GetSeed_Level1(Dcm_OpStatusType OpStatus, uint8* Seed,
                                  Dcm_NegativeResponseCodeType* ErrorCode)
{
    uint32 len = SEED_LEN; (void)OpStatus;
    if (attemptCounter >= MAX_ATTEMPTS) { *ErrorCode = DCM_E_REQUIREDTIMEDELAYNOTEXPIRED; return E_NOT_OK; }
    if (Csm_RandomGenerate(CsmConf_CsmJob_Dcm_Random, currentSeed, &len) != E_OK || len != SEED_LEN) {
        *ErrorCode = DCM_E_CONDITIONSNOTCORRECT; return E_NOT_OK;
    }
    seedValid = TRUE;
    memcpy(Seed, currentSeed, SEED_LEN);
    return E_OK;
}

Std_ReturnType App_CompareKey_Level1(const uint8* Key, Dcm_OpStatusType OpStatus,
                                     Dcm_NegativeResponseCodeType* ErrorCode)
{
    Crypto_VerifyResultType res = CRYPTO_E_VER_NOT_OK; (void)OpStatus;
    if (!seedValid) { *ErrorCode = DCM_E_CONDITIONSNOTCORRECT; return E_NOT_OK; }
    seedValid = FALSE;                                  /* one key try per seed */
    if (Csm_MacVerify(CsmConf_CsmJob_Dcm_KeyCheck, CRYPTO_OPERATIONMODE_SINGLECALL,
                      currentSeed, SEED_LEN, Key, 128u, &res) != E_OK) { return E_NOT_OK; }
    memset(currentSeed, 0, SEED_LEN);
    if (res == CRYPTO_E_VER_OK) { attemptCounter = 0u; return E_OK; }
    attemptCounter++;                                   /* + IdsM SEv "invalid key" */
    *ErrorCode = (attemptCounter >= MAX_ATTEMPTS) ? DCM_E_EXCEEDNUMBEROFATTEMPTS : DCM_E_INVALIDKEY;
    return DCM_E_COMPARE_KEY_FAILED;
}
