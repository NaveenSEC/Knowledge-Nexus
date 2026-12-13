/* symmetric.c - AES: ECB known answer + pattern leak, CBC with padding, GCM with tamper detection. */
#include "common.h"

/* Open AES with a chaining mode and import a raw key. */
static NTSTATUS aes_key(LPCWSTR mode, const unsigned char *key, ULONG keylen,
                        BCRYPT_ALG_HANDLE *alg, BCRYPT_KEY_HANDLE *k)
{
    NTSTATUS st = BCryptOpenAlgorithmProvider(alg, BCRYPT_AES_ALGORITHM, NULL, 0);
    if (NT_SUCCESS(st))
        st = BCryptSetProperty(*alg, BCRYPT_CHAINING_MODE, (PUCHAR)mode,
                               (ULONG)((wcslen(mode) + 1) * sizeof(WCHAR)), 0);
    if (NT_SUCCESS(st))
        st = BCryptGenerateSymmetricKey(*alg, k, NULL, 0, (PUCHAR)key, keylen, 0);
    return st;
}

static int demo_ecb(void)
{
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_KEY_HANDLE k = NULL;
    result_t res = RES_PASS;
    unsigned char key[16], pt[16], exp[16], ct[16];
    unsigned char img[64], ctimg[64];
    ULONG n = 0;

    from_hex("000102030405060708090a0b0c0d0e0f", key, 16);
    from_hex("00112233445566778899aabbccddeeff", pt, 16);
    from_hex("69c4e0d86a7b0430d8cdb78070b4c55a", exp, 16);
    CHECK(aes_key(BCRYPT_CHAIN_MODE_ECB, key, 16, &alg, &k));
    CHECK(BCryptEncrypt(k, pt, 16, NULL, NULL, 0, ct, 16, &n, 0));
    print_hex("AES-128 ct", ct, 16);
    report("AES-128 FIPS-197 known answer", ct_equal(ct, exp, 16) ? RES_PASS : RES_FAIL, NULL);

    /* ECB pattern leak: 4 blocks, block 0 == block 2 in plaintext */
    memset(img, 'A', 16); memset(img + 16, 'B', 16); memset(img + 32, 'A', 16); memset(img + 48, 'C', 16);
    CHECK(BCryptEncrypt(k, img, 64, NULL, NULL, 0, ctimg, 64, &n, 0));
    report("ECB leaks equal blocks (why not to use it)",
           memcmp(ctimg, ctimg + 32, 16) == 0 ? RES_PASS : RES_FAIL, "ct block 0 == ct block 2");
cleanup:
    if (res != RES_PASS) report("AES-ECB", res, NULL);
    if (k) BCryptDestroyKey(k);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    return res == RES_FAIL;
}

static int demo_cbc(void)
{
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_KEY_HANDLE k = NULL;
    result_t res = RES_PASS;
    unsigned char key[32], iv[16], ivw[16], ct[64], back[64];
    const char *msg = "CBC needs a random IV and a MAC on top.";   /* 39 bytes -> padded to 48 */
    ULONG ctlen = 0, ptlen = 0;

    CHECK(BCryptGenRandom(NULL, key, sizeof key, BCRYPT_USE_SYSTEM_PREFERRED_RNG));
    CHECK(BCryptGenRandom(NULL, iv, sizeof iv, BCRYPT_USE_SYSTEM_PREFERRED_RNG));
    CHECK(aes_key(BCRYPT_CHAIN_MODE_CBC, key, 32, &alg, &k));
    memcpy(ivw, iv, 16);    /* CNG updates the IV buffer in place, so pass a copy */
    CHECK(BCryptEncrypt(k, (PUCHAR)msg, (ULONG)strlen(msg), NULL, ivw, 16, ct, sizeof ct, &ctlen, BCRYPT_BLOCK_PADDING));
    print_hex("AES-256-CBC", ct, ctlen);
    memcpy(ivw, iv, 16);
    CHECK(BCryptDecrypt(k, ct, ctlen, NULL, ivw, 16, back, sizeof back, &ptlen, BCRYPT_BLOCK_PADDING));
    report("AES-256-CBC + PKCS#7 round trip",
           (ptlen == strlen(msg) && memcmp(back, msg, ptlen) == 0) ? RES_PASS : RES_FAIL,
           "no integrity: add HMAC or use GCM");
cleanup:
    if (res != RES_PASS) report("AES-CBC", res, NULL);
    if (k) BCryptDestroyKey(k);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    return res == RES_FAIL;
}

static int demo_gcm(void)
{
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_KEY_HANDLE k = NULL;
    result_t res = RES_PASS;
    unsigned char key[32], nonce[12], tag[16], ct[64], back[64];
    const char *aad = "CAN-ID=0x123";
    const char *msg = "brake_pressure=042";
    ULONG len = (ULONG)strlen(msg), n = 0;
    NTSTATUS st;
    BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO info;

    CHECK(BCryptGenRandom(NULL, key, sizeof key, BCRYPT_USE_SYSTEM_PREFERRED_RNG));
    CHECK(BCryptGenRandom(NULL, nonce, sizeof nonce, BCRYPT_USE_SYSTEM_PREFERRED_RNG));
    CHECK(aes_key(BCRYPT_CHAIN_MODE_GCM, key, 32, &alg, &k));

    BCRYPT_INIT_AUTH_MODE_INFO(info);
    info.pbNonce = nonce; info.cbNonce = sizeof nonce;
    info.pbAuthData = (PUCHAR)aad; info.cbAuthData = (ULONG)strlen(aad);
    info.pbTag = tag; info.cbTag = sizeof tag;
    CHECK(BCryptEncrypt(k, (PUCHAR)msg, len, &info, NULL, 0, ct, sizeof ct, &n, 0));
    print_hex("AES-256-GCM", ct, n);
    print_hex("GCM tag", tag, sizeof tag);

    CHECK(BCryptDecrypt(k, ct, n, &info, NULL, 0, back, sizeof back, &n, 0));
    report("AES-256-GCM round trip", (n == len && memcmp(back, msg, len) == 0) ? RES_PASS : RES_FAIL, NULL);

    ct[0] ^= 0x01;    /* flip one bit */
    st = BCryptDecrypt(k, ct, len, &info, NULL, 0, back, sizeof back, &n, 0);
    report("GCM rejects a flipped bit", st == STATUS_AUTH_TAG_MISMATCH ? RES_PASS : RES_FAIL, "STATUS_AUTH_TAG_MISMATCH");
    ct[0] ^= 0x01;
    info.pbAuthData = (PUCHAR)"CAN-ID=0x124";
    st = BCryptDecrypt(k, ct, len, &info, NULL, 0, back, sizeof back, &n, 0);
    report("GCM rejects a changed header (AAD)", st == STATUS_AUTH_TAG_MISMATCH ? RES_PASS : RES_FAIL, NULL);
cleanup:
    if (res != RES_PASS) report("AES-GCM", res, NULL);
    if (k) BCryptDestroyKey(k);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    return res == RES_FAIL;
}

int demo_symmetric(void)
{
    section("Symmetric: AES-ECB / AES-CBC / AES-GCM");
    return demo_ecb() + demo_cbc() + demo_gcm();
}
