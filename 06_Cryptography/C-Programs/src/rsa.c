/* rsa.c - RSA-3072 key generation, OAEP encryption and PSS signatures. */
#include "common.h"

int demo_rsa(void)
{
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_KEY_HANDLE key = NULL;
    result_t res = RES_PASS;
    const char *msg = "pay 100";
    unsigned char ct1[384], ct2[384], back[384], hash[32], sig[384];
    ULONG n1 = 0, n2 = 0, nb = 0, ns = 0;
    BCRYPT_OAEP_PADDING_INFO oaep = { BCRYPT_SHA256_ALGORITHM, NULL, 0 };
    BCRYPT_PSS_PADDING_INFO pss = { BCRYPT_SHA256_ALGORITHM, 32 };
    NTSTATUS st;

    section("RSA: RSA-3072 OAEP / PSS");
    CHECK(BCryptOpenAlgorithmProvider(&alg, BCRYPT_RSA_ALGORITHM, NULL, 0));
    printf("    generating a 3072-bit key (takes a moment)...\n");
    CHECK(BCryptGenerateKeyPair(alg, &key, 3072, 0));
    CHECK(BCryptFinalizeKeyPair(key, 0));

    CHECK(BCryptEncrypt(key, (PUCHAR)msg, (ULONG)strlen(msg), &oaep, NULL, 0, ct1, sizeof ct1, &n1, BCRYPT_PAD_OAEP));
    CHECK(BCryptEncrypt(key, (PUCHAR)msg, (ULONG)strlen(msg), &oaep, NULL, 0, ct2, sizeof ct2, &n2, BCRYPT_PAD_OAEP));
    print_hex("OAEP ct", ct1, n1);
    report("OAEP is randomised (same msg, new ct)", memcmp(ct1, ct2, n1) ? RES_PASS : RES_FAIL, NULL);
    CHECK(BCryptDecrypt(key, ct1, n1, &oaep, NULL, 0, back, sizeof back, &nb, BCRYPT_PAD_OAEP));
    report("OAEP decrypt", (nb == strlen(msg) && memcmp(back, msg, nb) == 0) ? RES_PASS : RES_FAIL, NULL);

    /* Sign SHA-256(message) with PSS */
    CHECK(hash_buffer(BCRYPT_SHA256_ALGORITHM, NULL, 0, (const unsigned char *)"firmware v2.4.1", 15, hash, 32));
    CHECK(BCryptSignHash(key, &pss, hash, 32, sig, sizeof sig, &ns, BCRYPT_PAD_PSS));
    print_hex("PSS signature", sig, ns);
    st = BCryptVerifySignature(key, &pss, hash, 32, sig, ns, BCRYPT_PAD_PSS);
    report("PSS verify", NT_SUCCESS(st) ? RES_PASS : RES_FAIL, NULL);
    hash[0] ^= 1;    /* different message */
    st = BCryptVerifySignature(key, &pss, hash, 32, sig, ns, BCRYPT_PAD_PSS);
    report("PSS rejects altered message", st == STATUS_INVALID_SIGNATURE ? RES_PASS : RES_FAIL, NULL);
cleanup:
    if (res != RES_PASS) report("RSA", res, NULL);
    if (key) BCryptDestroyKey(key);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    return res == RES_FAIL;
}
