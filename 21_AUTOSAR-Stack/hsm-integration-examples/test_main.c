/* Host test of the examples: SecOC round trip, tamper, replay, FV wrap, restart without
 * NvM, Dcm 0x27 seed/key with attempt counter, secure-boot gating. */
#include <stdio.h>
#include <string.h>
#include "MiniSecOC.h"
#include "FvM.h"
#include "Csm_HostStub.h"

#include "Dcm_SecurityCallouts.h"
#include "SecureBootGate.h"
#include "Aes128Cmac.h"

static int fails = 0;
#define CHECK(c, msg) do { int _ok = (c); printf("[%s] %s\n", _ok ? "PASS" : "FAIL", msg); if (!_ok) fails++; } while (0)
static void hex(const char* t, const uint8* b, int n) { printf("  %-14s", t); for (int i = 0; i < n; i++) printf("%02x", b[i]); printf("\n"); }

int main(void)
{
    uint8 pdu[SECOC_AUTH_PDU_LEN] = {0x00,0x64,0x12,0x34,0,0,0,0}; /* speed = 100 */
    uint8 sec[SECOC_SECURED_LEN], out[SECOC_AUTH_PDU_LEN], old[SECOC_SECURED_LEN];

    printf("== AES-128-CMAC known-answer tests (RFC 4493) ==\n");
    {
        static const uint8 K[16] = {0x2b,0x7e,0x15,0x16,0x28,0xae,0xd2,0xa6,0xab,0xf7,0x15,0x88,0x09,0xcf,0x4f,0x3c};
        static const uint8 M[64] = {0x6b,0xc1,0xbe,0xe2,0x2e,0x40,0x9f,0x96,0xe9,0x3d,0x7e,0x11,0x73,0x93,0x17,0x2a,
                                    0xae,0x2d,0x8a,0x57,0x1e,0x03,0xac,0x9c,0x9e,0xb7,0x6f,0xac,0x45,0xaf,0x8e,0x51,
                                    0x30,0xc8,0x1c,0x46,0xa3,0x5c,0xe4,0x11,0xe5,0xfb,0xc1,0x19,0x1a,0x0a,0x52,0xef,
                                    0xf6,0x9f,0x24,0x45,0xdf,0x4f,0x9b,0x17,0xad,0x2b,0x41,0x7b,0xe6,0x6c,0x37,0x10};
        static const uint8 T0[16]  = {0xbb,0x1d,0x69,0x29,0xe9,0x59,0x37,0x28,0x7f,0xa3,0x7d,0x12,0x9b,0x75,0x67,0x46};
        static const uint8 T16[16] = {0x07,0x0a,0x16,0xb4,0x6b,0x4d,0x41,0x44,0xf7,0x9b,0xdd,0x9d,0xd0,0x4a,0x28,0x7c};
        static const uint8 T40[16] = {0xdf,0xa6,0x67,0x47,0xde,0x9a,0xe6,0x30,0x30,0xca,0x32,0x61,0x14,0x97,0xc8,0x27};
        static const uint8 T64[16] = {0x51,0xf0,0xbe,0xbf,0x7e,0x3b,0x9d,0x92,0xfc,0x49,0x74,0x17,0x79,0x36,0x3c,0xfe};
        uint8 t[16];
        Aes128_Cmac(K, M, 0u, t);  CHECK(memcmp(t, T0, 16) == 0,  "CMAC example 1 (empty message)");
        Aes128_Cmac(K, M, 16u, t); CHECK(memcmp(t, T16, 16) == 0, "CMAC example 2 (16 bytes)");
        Aes128_Cmac(K, M, 40u, t); CHECK(memcmp(t, T40, 16) == 0, "CMAC example 3 (40 bytes)");
        Aes128_Cmac(K, M, 64u, t); CHECK(memcmp(t, T64, 16) == 0, "CMAC example 4 (64 bytes)");
    }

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

    /* Transmitter reset WITHOUT NvM persistence -> counter restarts at 0 */
    FvM_NvMRestore(0u, 0u, 400u);  /* tx forgot its counter, rx remembers 400 */
    MiniSecOC_Tx(pdu, sec);
    CHECK(MiniSecOC_Rx(sec, out) == E_NOT_OK, "Transmitter counter reset (no NvM) -> receiver rejects (shows why persistence matters)");
    FvM_NvMRestore(0u, 400u, 400u); /* restored from NvM */
    MiniSecOC_Tx(pdu, sec);
    CHECK(MiniSecOC_Rx(sec, out) == E_OK, "With counter restored from NvM, communication works again");

    printf("== Dcm 0x27 via HSM ==\n");
    uint8 seed[16], key[16]; Dcm_NegativeResponseCodeType nrc = 0;
    static const uint8 testerKey[16] = {0x00,0x11,0x22,0x33,0x44,0x55,0x66,0x77,0x88,0x99,0xaa,0xbb,0xcc,0xdd,0xee,0xff};
    CHECK(App_GetSeed_Level1(DCM_INITIAL, seed, &nrc) == E_OK, "GetSeed uses HSM TRNG");
    hex("seed:", seed, 16);
    Aes128_Cmac(testerKey, seed, 16u, key);   /* tester side (OEM backend): key = CMAC(K_ecu, seed) */
    CHECK(App_CompareKey_Level1(key, DCM_INITIAL, &nrc) == E_OK, "Correct key unlocks");
    CHECK(App_CompareKey_Level1(key, DCM_INITIAL, &nrc) == E_NOT_OK, "Key reuse without new seed refused");
    for (int i = 0; i < 3; i++) { App_GetSeed_Level1(DCM_INITIAL, seed, &nrc); memset(key, 0xEE, 16); App_CompareKey_Level1(key, DCM_INITIAL, &nrc); }
    printf("  NRC after 3 wrong keys: 0x%02X\n", nrc);
    CHECK(nrc == DCM_E_EXCEEDNUMBEROFATTEMPTS, "3 wrong keys -> NRC 0x36 exceededNumberOfAttempts");
    CHECK(App_GetSeed_Level1(DCM_INITIAL, seed, &nrc) == E_NOT_OK && nrc == DCM_E_REQUIREDTIMEDELAYNOTEXPIRED, "Further seed requests -> NRC 0x37 (delay)");

    printf("== Secure-boot gating ==\n");
    CHECK(BswM_Rule_SecureBoot(SB_STATUS_PASSED, SB_STATUS_PASSED) == MODE_RUN_SECURE, "Status PASSED (read twice) -> secure RUN mode");
    CHECK(BswM_Rule_SecureBoot(SB_STATUS_FAILED, SB_STATUS_FAILED) == MODE_LIMP_HOME, "Status FAILED -> limp-home, keys locked");
    CHECK(BswM_Rule_SecureBoot(SB_STATUS_PASSED, SB_STATUS_IN_PROGRESS) == MODE_LIMP_HOME, "Inconsistent reads (glitch) -> limp-home");

    printf("\n%s (%d failure(s))\n", fails ? "SOME TESTS FAILED" : "ALL TESTS PASSED", fails);
    return fails ? 1 : 0;
}
