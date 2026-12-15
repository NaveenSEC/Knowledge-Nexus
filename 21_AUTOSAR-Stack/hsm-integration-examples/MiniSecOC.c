#include <string.h>
#include "MiniSecOC.h"
#include "FvM.h"
#include "Csm_HostStub.h"

/* MAC input = DataId(16) || authentic PDU || full FV(64) */
static uint32 build_mac_input(const uint8* pdu, const uint8 fv[8], uint8* out)
{
    out[0] = (uint8)(SECOC_DATA_ID_SPEED >> 8); out[1] = (uint8)SECOC_DATA_ID_SPEED;
    memcpy(&out[2], pdu, SECOC_AUTH_PDU_LEN);
    memcpy(&out[2 + SECOC_AUTH_PDU_LEN], fv, 8);
    return 2u + SECOC_AUTH_PDU_LEN + 8u;
}

Std_ReturnType MiniSecOC_Tx(const uint8 authPdu[SECOC_AUTH_PDU_LEN], uint8 secured[SECOC_SECURED_LEN])
{
    uint8 fv[8], in[32], mac[16]; uint32 fvLen = 64u, macLen = SECOC_MAC_TRUNC_BITS / 8u, n;
    if (SecOC_GetTxFreshness(SECOC_FV_ID_SPEED, fv, &fvLen) != E_OK) { return E_NOT_OK; }
    n = build_mac_input(authPdu, fv, in);
    if (Csm_MacGenerate(CsmConf_CsmJob_SecOC_MacGen_Speed, CRYPTO_OPERATIONMODE_SINGLECALL,
                        in, n, mac, &macLen) != E_OK) { return E_NOT_OK; }
    memcpy(secured, authPdu, SECOC_AUTH_PDU_LEN);
    secured[SECOC_AUTH_PDU_LEN] = fv[7];                                /* truncated FV: 8 LSBs */
    memcpy(&secured[SECOC_AUTH_PDU_LEN + 1u], mac, SECOC_MAC_TRUNC_BITS / 8u); /* truncated MAC */
    return E_OK;
}

Std_ReturnType MiniSecOC_Rx(const uint8 secured[SECOC_SECURED_LEN], uint8 authPduOut[SECOC_AUTH_PDU_LEN])
{
    const uint8* pdu = secured; const uint8* tfv = &secured[SECOC_AUTH_PDU_LEN];
    const uint8* tmac = &secured[SECOC_AUTH_PDU_LEN + 1u];
    for (uint16 attempt = 0u; attempt <= SECOC_VERIFY_ATTEMPTS; attempt++) {
        uint8 fv[8], in[32]; uint32 fvLen = 64u, n; Crypto_VerifyResultType res = CRYPTO_E_VER_NOT_OK;
        if (SecOC_GetRxFreshness(SECOC_FV_ID_SPEED, tfv, 8u, attempt, fv, &fvLen) != E_OK) { break; }
        n = build_mac_input(pdu, fv, in);
        if (Csm_MacVerify(CsmConf_CsmJob_SecOC_MacVer_Speed, CRYPTO_OPERATIONMODE_SINGLECALL,
                          in, n, tmac, SECOC_MAC_TRUNC_BITS, &res) == E_OK && res == CRYPTO_E_VER_OK) {
            FvM_RxVerified(SECOC_FV_ID_SPEED, fv);
            memcpy(authPduOut, pdu, SECOC_AUTH_PDU_LEN);
            return E_OK;                                       /* -> PduR -> Com */
        }
    }
    return E_NOT_OK;                                           /* drop + report SEv to IdsM */
}
