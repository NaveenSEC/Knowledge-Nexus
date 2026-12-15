/* HOST STUB of Csm -> CryIf -> Crypto -> "HSM": AES-128-CMAC (portable, RFC 4493) and the
 * OS random generator. In the ECU, keys live in HSM slots and are never in source code. */
#include <string.h>
#include "Csm_HostStub.h"
#include "Aes128Cmac.h"
#include "HostRng.h"

/* "HSM key slots" for the lab (RFC 4493 example key for SecOC, a test pattern for Dcm) */
static const uint8 HsmSlot_SecOC[16] = {0x2b,0x7e,0x15,0x16,0x28,0xae,0xd2,0xa6,
                                        0xab,0xf7,0x15,0x88,0x09,0xcf,0x4f,0x3c};
static const uint8 HsmSlot_Dcm[16]   = {0x00,0x11,0x22,0x33,0x44,0x55,0x66,0x77,
                                        0x88,0x99,0xaa,0xbb,0xcc,0xdd,0xee,0xff};

static const uint8* key_for_job(uint32 jobId)
{
    switch (jobId) {
    case CsmConf_CsmJob_SecOC_MacGen_Speed:
    case CsmConf_CsmJob_SecOC_MacVer_Speed: return HsmSlot_SecOC;
    case CsmConf_CsmJob_Dcm_KeyCheck:       return HsmSlot_Dcm;
    default:                                return NULL;
    }
}

Std_ReturnType Csm_MacGenerate(uint32 jobId, Crypto_OperationModeType mode,
                               const uint8* dataPtr, uint32 dataLength,
                               uint8* macPtr, uint32* macLengthPtr)
{
    uint8 full[16];
    const uint8* k = key_for_job(jobId);
    if ((k == NULL) || (mode != CRYPTO_OPERATIONMODE_SINGLECALL) || (*macLengthPtr == 0u)) { return E_NOT_OK; }
    Aes128_Cmac(k, dataPtr, dataLength, full);
    if (*macLengthPtr > 16u) { *macLengthPtr = 16u; }
    memcpy(macPtr, full, *macLengthPtr);                 /* length in BYTES for MacGenerate */
    return E_OK;
}

Std_ReturnType Csm_MacVerify(uint32 jobId, Crypto_OperationModeType mode,
                             const uint8* dataPtr, uint32 dataLength,
                             const uint8* macPtr, const uint32 macLength,
                             Crypto_VerifyResultType* verifyPtr)
{
    uint8 full[16];
    const uint8* k = key_for_job(jobId);
    uint32 bytes = macLength / 8u, rem = macLength % 8u;
    int diff;
    if ((k == NULL) || (mode != CRYPTO_OPERATIONMODE_SINGLECALL) || (macLength == 0u) || (macLength > 128u)) { return E_NOT_OK; }
    Aes128_Cmac(k, dataPtr, dataLength, full);
    diff = Ct_Compare(full, macPtr, bytes);              /* constant time; length in BITS */
    if (rem != 0u) {
        uint8 m = (uint8)(0xFFu << (8u - rem));
        diff |= (int)((full[bytes] ^ macPtr[bytes]) & m);
    }
    *verifyPtr = (diff == 0) ? CRYPTO_E_VER_OK : CRYPTO_E_VER_NOT_OK;
    return E_OK;
}

Std_ReturnType Csm_RandomGenerate(uint32 jobId, uint8* resultPtr, uint32* resultLengthPtr)
{
    if (jobId != CsmConf_CsmJob_Dcm_Random) { return E_NOT_OK; }
    return (HostRng_Get(resultPtr, *resultLengthPtr) == 0) ? E_OK : E_NOT_OK;
}
