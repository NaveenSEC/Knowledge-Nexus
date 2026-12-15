/* Host test of the examples: SecOC round trip, tamper, replay, FV wrap, restart without
 * NvM, Dcm 0x27 seed/key with attempt counter, secure-boot gating. */
#include <stdio.h>
#include <string.h>
#include <openssl/evp.h>
#include "MiniSecOC.h"
#include "FvM.h"
#include "Csm_HostStub.h"

Std_ReturnType App_GetSeed_Level1(Dcm_OpStatusType, uint8*, Dcm_NegativeResponseCodeType*);
Std_ReturnType App_CompareKey_Level1(const uint8*, Dcm_OpStatusType, Dcm_NegativeResponseCodeType*);
typedef enum { MODE_LIMP_HOME, MODE_RUN_SECURE } EcuSecurityModeType;
EcuSecurityModeType BswM_Rule_SecureBoot(volatile uint32, volatile uint32);

static int fails = 0;
#define CHECK(c, msg) do { int _ok = (c); printf("[%s] %s\n", _ok ? "PASS" : "FAIL", msg); if (!_ok) fails++; } while (0)
static void hex(const char* t, const uint8* b, int n) { printf("  %-14s", t); for (int i = 0; i < n; i++) printf("%02x", b[i]); printf("\n"); }

int main(void)
{
    uint8 pdu[SECOC_AUTH_PDU_LEN] = {0x00,0x64,0x12,0x34,0,0,0,0}; /* speed = 100 */
    uint8 sec[SECOC_SECURED_LEN], out[SECOC_AUTH_PDU_LEN], old[SECOC_SECURED_LEN];

    printf("== SecOC (AES-128-CMAC, 8-bit FV, 32-bit MAC) ==\n");
    CHECK(MiniSecOC_Tx(pdu, sec) == E_OK, "Tx builds secured PDU");
    hex("secured PDU:", sec, SECOC_SECURED_LEN);
    CHECK(MiniSecOC_Rx(sec, out) == E_OK && memcmp(out, pdu, sizeof pdu) == 0, "Rx verifies and forwards authentic PDU");
    memcpy(old, sec, sizeof sec);
    CHECK(MiniSecOC_Rx(old, out) == E_NOT_OK, "Replay of the same secured PDU is rejected");
    MiniSecOC_Tx(pdu, sec); sec[1] ^= 0x01;
    CHECK(MiniSecOC_Rx(sec, out) == E_NOT_OK, "Tampered payload (1 bit) is rejected");

    /* Lost messages + LSB wrap: send 300 PDUs, receiver sees only the last */
    for (int i = 0; i < 300; i++) MiniSecOC_Tx(pdu, sec);
    CHECK(MiniSecOC_Rx(sec, out) == E_OK, "After 300 lost PDUs (FV LSBs wrapped) receiver resynchronises via retries");

    /* Transmitter reset WITHOUT NvM persistence → counter restarts at 0 */
    FvM_NvMRestore(0u, 0u, 400u);  /* tx forgot its counter, rx remembers 400 */
    MiniSecOC_Tx(pdu, sec);
    CHECK(MiniSecOC_Rx(sec, out) == E_NOT_OK, "Transmitter counter reset (no NvM) → receiver rejects (shows why persistence matters)");
    FvM_NvMRestore(0u, 400u, 400u); /* restored from NvM */
    MiniSecOC_Tx(pdu, sec);
    CHECK(MiniSecOC_Rx(sec, out) == E_OK, "With counter restored from NvM, communication works again");

    printf("== Dcm 0x27 via HSM ==\n");
    uint8 seed[16], key[16]; uint32 kl = 16; Dcm_NegativeResponseCodeType nrc = 0;
    static const uint8 testerKey[16] = {0x00,0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88,0x99,0xaa,0xbb,0xcc,0xdd,0xee,0xff};
    CHECK(App_GetSeed_Level1(DCM_INITIAL, seed, &nrc) == E_OK, "GetSeed uses HSM TRNG");
    hex("seed:", seed, 16);
    { /* tester side (OEM backend) computes key = CMAC(K_ecu, seed) */
      size_t l = 16; EVP_MAC* m = EVP_MAC_fetch(NULL, "CMAC", NULL); EVP_MAC_CTX* c = EVP_MAC_CTX_new(m);
      OSSL_PARAM p[] = { OSSL_PARAM_utf8_string("cipher", "AES-128-CBC", 0), OSSL_PARAM_END };
      EVP_MAC_init(c, testerKey, 16, p); EVP_MAC_update(c, seed, 16); EVP_MAC_final(c, key, &l, 16);
      EVP_MAC_CTX_free(c); EVP_MAC_free(m); (void)kl; }
    CHECK(App_CompareKey_Level1(key, DCM_INITIAL, &nrc) == E_OK, "Correct key unlocks");
    CHECK(App_CompareKey_Level1(key, DCM_INITIAL, &nrc) == E_NOT_OK, "Key reuse without new seed refused");
    for (int i = 0; i < 3; i++) { App_GetSeed_Level1(DCM_INITIAL, seed, &nrc); memset(key, 0xEE, 16); App_CompareKey_Level1(key, DCM_INITIAL, &nrc); }
    printf("  NRC after 3 wrong keys: 0x%02X\n", nrc);
    CHECK(nrc == DCM_E_EXCEEDNUMBEROFATTEMPTS, "3 wrong keys → NRC 0x36 exceededNumberOfAttempts");
    CHECK(App_GetSeed_Level1(DCM_INITIAL, seed, &nrc) == E_NOT_OK && nrc == DCM_E_REQUIREDTIMEDELAYNOTEXPIRED, "Further seed requests → NRC 0x37 (delay)");

    printf("== Secure-boot gating ==\n");
    CHECK(BswM_Rule_SecureBoot(0xA5C3u, 0xA5C3u) == MODE_RUN_SECURE, "Status PASSED (read twice) → secure RUN mode");
    CHECK(BswM_Rule_SecureBoot(0x3C3Cu, 0x3C3Cu) == MODE_LIMP_HOME, "Status FAILED → limp-home, keys locked");
    CHECK(BswM_Rule_SecureBoot(0xA5C3u, 0x0000u) == MODE_LIMP_HOME, "Inconsistent reads (glitch) → limp-home");

    printf("\n%s (%d failure(s))\n", fails ? "SOME TESTS FAILED" : "ALL TESTS PASSED", fails);
    return fails ? 1 : 0;
}
