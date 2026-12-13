/* kdf.c - key derivation: PBKDF2 (CNG built-in) and HKDF (RFC 5869, built from HMAC here). */
#include "common.h"

static int demo_pbkdf2(void)
{
    BCRYPT_ALG_HANDLE prf = NULL;
    result_t res = RES_PASS;
    unsigned char out[32], exp[32];

    from_hex("120fb6cffcf8b32c43e7225256c4f837a86548c92ccc35480805987cb70be17b", exp, 32);
    CHECK(BCryptOpenAlgorithmProvider(&prf, BCRYPT_SHA256_ALGORITHM, NULL, BCRYPT_ALG_HANDLE_HMAC_FLAG));
    CHECK(BCryptDeriveKeyPBKDF2(prf, (PUCHAR)"password", 8, (PUCHAR)"salt", 4, 1, out, 32, 0));
    print_hex("PBKDF2 (c=1)", out, 32);
    report("PBKDF2-HMAC-SHA256 known answer", ct_equal(out, exp, 32) ? RES_PASS : RES_FAIL,
           "use >= 600000 iterations for passwords");
cleanup:
    if (res != RES_PASS) report("PBKDF2", res, NULL);
    if (prf) BCryptCloseAlgorithmProvider(prf, 0);
    return res == RES_FAIL;
}

/* HKDF-SHA256: extract (PRK = HMAC(salt, IKM)) then expand (T(i) = HMAC(PRK, T(i-1) | info | i)). */
static NTSTATUS hkdf_sha256(const unsigned char *salt, ULONG saltlen, const unsigned char *ikm, ULONG ikmlen,
                            const unsigned char *info, ULONG infolen, unsigned char *okm, ULONG L)
{
    unsigned char prk[32], t[32] = {0}, buf[32 + 255 + 1];
    ULONG done = 0, tlen = 0;
    unsigned char i = 1;
    NTSTATUS st = hash_buffer(BCRYPT_SHA256_ALGORITHM, salt, saltlen, ikm, ikmlen, prk, 32);
    if (!NT_SUCCESS(st)) return st;
    if (L > 255 * 32 || infolen > 255) return STATUS_NOT_SUPPORTED;
    while (done < L) {
        ULONG n = 0, take;
        memcpy(buf, t, tlen); n += tlen;
        memcpy(buf + n, info, infolen); n += infolen;
        buf[n++] = i++;
        st = hash_buffer(BCRYPT_SHA256_ALGORITHM, prk, 32, buf, n, t, 32);
        if (!NT_SUCCESS(st)) return st;
        tlen = 32;
        take = (L - done < 32) ? L - done : 32;
        memcpy(okm + done, t, take);
        done += take;
    }
    return st;
}

static int demo_hkdf(void)
{
    unsigned char ikm[22], salt[13], info[10], okm[42], exp[42];
    unsigned char k1[16], k2[16];
    int i;
    NTSTATUS st;

    memset(ikm, 0x0b, sizeof ikm);
    for (i = 0; i < 13; i++) salt[i] = (unsigned char)i;
    for (i = 0; i < 10; i++) info[i] = (unsigned char)(0xf0 + i);
    from_hex("3cb25f25faacd57a90434f64d0362f2a2d2d0a90cf1a5a4c5db02d56ecc4c5bf34007208d5b887185865", exp, 42);
    st = hkdf_sha256(salt, 13, ikm, 22, info, 10, okm, 42);
    if (!NT_SUCCESS(st)) { report("HKDF", nt_fail("hkdf_sha256", st), NULL); return 1; }
    print_hex("HKDF OKM", okm, 42);
    report("HKDF-SHA256 RFC 5869 test 1", ct_equal(okm, exp, 42) ? RES_PASS : RES_FAIL, NULL);

    /* Same secret, different labels -> independent keys */
    hkdf_sha256(salt, 13, ikm, 22, (const unsigned char *)"enc key", 7, k1, 16);
    hkdf_sha256(salt, 13, ikm, 22, (const unsigned char *)"mac key", 7, k2, 16);
    report("different info -> different keys", ct_equal(k1, k2, 16) ? RES_FAIL : RES_PASS, NULL);
    return !ct_equal(okm, exp, 42);
}

int demo_kdf(void)
{
    section("KDF: PBKDF2 / HKDF");
    return demo_pbkdf2() + demo_hkdf();
}
