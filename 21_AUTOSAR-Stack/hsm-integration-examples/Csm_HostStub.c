/* HOST STUB of Csm → CryIf → Crypto → "HSM": AES-128-CMAC + RNG via OpenSSL.
 * In the ECU, the key lives in an HSM slot and is never visible to this code. */
#include <string.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/crypto.h>
#include "Csm_HostStub.h"

/* "HSM key slots" for the lab (RFC 4493 example key for SecOC, another for Dcm) */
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

static int cmac(const uint8* key, const uint8* d, uint32 n, uint8 out[16])
{
    size_t len = 16; int ok = 0;
    EVP_MAC* mac = EVP_MAC_fetch(NULL, "CMAC", NULL);
    EVP_MAC_CTX* ctx = mac ? EVP_MAC_CTX_new(mac) : NULL;
    OSSL_PARAM p[] = { OSSL_PARAM_utf8_string("cipher", "AES-128-CBC", 0), OSSL_PARAM_END };
    if (ctx && EVP_MAC_init(ctx, key, 16, p) && EVP_MAC_update(ctx, d, n) &&
        EVP_MAC_final(ctx, out, &len, 16) && len == 16) { ok = 1; }
    EVP_MAC_CTX_free(ctx); EVP_MAC_free(mac);
    return ok;
}

Std_ReturnType Csm_MacGenerate(uint32 jobId, Crypto_OperationModeType mode,
                               const uint8* dataPtr, uint32 dataLength,
                               uint8* macPtr, uint32* macLengthPtr)
{
    uint8 full[16]; const uint8* k = key_for_job(jobId);
    if (k == NULL || mode != CRYPTO_OPERATIONMODE_SINGLECALL || *macLengthPtr == 0u) { return E_NOT_OK; }
    if (!cmac(k, dataPtr, dataLength, full)) { return E_NOT_OK; }
    if (*macLengthPtr > 16u) { *macLengthPtr = 16u; }
    memcpy(macPtr, full, *macLengthPtr);                  /* bytes for MacGenerate */
    return E_OK;
}

Std_ReturnType Csm_MacVerify(uint32 jobId, Crypto_OperationModeType mode,
                             const uint8* dataPtr, uint32 dataLength,
                             const uint8* macPtr, const uint32 macLength,
                             Crypto_VerifyResultType* verifyPtr)
{
    uint8 full[16]; const uint8* k = key_for_job(jobId);
    uint32 bytes = macLength / 8u, rem = macLength % 8u; int diff;
    if (k == NULL || mode != CRYPTO_OPERATIONMODE_SINGLECALL || macLength == 0u || macLength > 128u) { return E_NOT_OK; }
    if (!cmac(k, dataPtr, dataLength, full)) { return E_NOT_OK; }
    diff = CRYPTO_memcmp(full, macPtr, bytes);           /* constant time */
    if (rem != 0u) { uint8 m = (uint8)(0xFFu << (8u - rem)); diff |= ((full[bytes] ^ macPtr[bytes]) & m); }
    *verifyPtr = (diff == 0) ? CRYPTO_E_VER_OK : CRYPTO_E_VER_NOT_OK;
    return E_OK;
}

Std_ReturnType Csm_RandomGenerate(uint32 jobId, uint8* resultPtr, uint32* resultLengthPtr)
{
    if (jobId != CsmConf_CsmJob_Dcm_Random) { return E_NOT_OK; }
    return (RAND_bytes(resultPtr, (int)*resultLengthPtr) == 1) ? E_OK : E_NOT_OK;
}
