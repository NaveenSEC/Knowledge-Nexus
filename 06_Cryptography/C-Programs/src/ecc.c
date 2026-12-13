/* ecc.c - elliptic curves: ECDSA P-256 (UDS 0x29-style challenge), ECDH P-256 and X25519. */
#include "common.h"

/* ---------- ECDSA P-256: tester signs the ECU's random challenge ---------- */
static int demo_ecdsa(void)
{
    BCRYPT_ALG_HANDLE alg = NULL;
    BCRYPT_KEY_HANDLE key = NULL;
    result_t res = RES_PASS;
    unsigned char challenge[32], hash[32], sig[64], other[32];
    ULONG ns = 0;
    NTSTATUS st;

    CHECK(BCryptOpenAlgorithmProvider(&alg, BCRYPT_ECDSA_P256_ALGORITHM, NULL, 0));
    CHECK(BCryptGenerateKeyPair(alg, &key, 256, 0));
    CHECK(BCryptFinalizeKeyPair(key, 0));

    CHECK(BCryptGenRandom(NULL, challenge, 32, BCRYPT_USE_SYSTEM_PREFERRED_RNG));   /* ECU -> tester */
    CHECK(hash_buffer(BCRYPT_SHA256_ALGORITHM, NULL, 0, challenge, 32, hash, 32));
    CHECK(BCryptSignHash(key, NULL, hash, 32, sig, sizeof sig, &ns, 0));            /* tester proof */
    print_hex("challenge", challenge, 32);
    print_hex("ECDSA r||s", sig, ns);
    st = BCryptVerifySignature(key, NULL, hash, 32, sig, ns, 0);                     /* ECU verifies */
    report("ECDSA P-256 proof of ownership", NT_SUCCESS(st) ? RES_PASS : RES_FAIL, "UDS 0x29 ACR idea");

    CHECK(BCryptGenRandom(NULL, other, 32, BCRYPT_USE_SYSTEM_PREFERRED_RNG));        /* next session */
    CHECK(hash_buffer(BCRYPT_SHA256_ALGORITHM, NULL, 0, other, 32, hash, 32));
    st = BCryptVerifySignature(key, NULL, hash, 32, sig, ns, 0);
    report("old proof replayed on new challenge", st == STATUS_INVALID_SIGNATURE ? RES_PASS : RES_FAIL, "rejected");
cleanup:
    if (res != RES_PASS) report("ECDSA", res, NULL);
    if (key) BCryptDestroyKey(key);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    return res == RES_FAIL;
}

/* Agree on a secret between my private key and the peer's exported public blob, hash it with SHA-256. */
static NTSTATUS agree(BCRYPT_ALG_HANDLE alg, BCRYPT_KEY_HANDLE mine, const unsigned char *peer_blob,
                      ULONG bloblen, unsigned char out[32])
{
    BCRYPT_KEY_HANDLE peer = NULL;
    BCRYPT_SECRET_HANDLE secret = NULL;
    BCryptBuffer buf;
    BCryptBufferDesc desc;
    ULONG n = 0;
    NTSTATUS st;

    buf.BufferType = KDF_HASH_ALGORITHM;
    buf.cbBuffer = (ULONG)((wcslen(BCRYPT_SHA256_ALGORITHM) + 1) * sizeof(WCHAR));
    buf.pvBuffer = (PVOID)BCRYPT_SHA256_ALGORITHM;
    desc.ulVersion = BCRYPTBUFFER_VERSION;
    desc.cBuffers = 1;
    desc.pBuffers = &buf;

    st = BCryptImportKeyPair(alg, NULL, BCRYPT_ECCPUBLIC_BLOB, &peer, (PUCHAR)peer_blob, bloblen, 0);
    if (NT_SUCCESS(st)) st = BCryptSecretAgreement(mine, peer, &secret, 0);
    if (NT_SUCCESS(st)) st = BCryptDeriveKey(secret, BCRYPT_KDF_HASH, &desc, out, 32, &n, 0);
    if (secret) BCryptDestroySecret(secret);
    if (peer) BCryptDestroyKey(peer);
    return st;
}

/* Run an ECDH exchange on an already-opened algorithm handle. */
static int ecdh_exchange(const char *name, BCRYPT_ALG_HANDLE alg, ULONG bits)
{
    BCRYPT_KEY_HANDLE a = NULL, b = NULL;
    result_t res = RES_PASS;
    unsigned char pubA[256], pubB[256], kA[32], kB[32];
    ULONG la = 0, lb = 0;

    CHECK(BCryptGenerateKeyPair(alg, &a, bits, 0));
    CHECK(BCryptFinalizeKeyPair(a, 0));
    CHECK(BCryptGenerateKeyPair(alg, &b, bits, 0));
    CHECK(BCryptFinalizeKeyPair(b, 0));
    CHECK(BCryptExportKey(a, NULL, BCRYPT_ECCPUBLIC_BLOB, pubA, sizeof pubA, &la, 0));
    CHECK(BCryptExportKey(b, NULL, BCRYPT_ECCPUBLIC_BLOB, pubB, sizeof pubB, &lb, 0));
    CHECK(agree(alg, a, pubB, lb, kA));     /* Alice: her private + Bob's public */
    CHECK(agree(alg, b, pubA, la, kB));     /* Bob:   his private + Alice's public */
    print_hex("session key", kA, 32);
    report(name, ct_equal(kA, kB, 32) ? RES_PASS : RES_FAIL, "both sides derive the same key");
cleanup:
    if (res != RES_PASS) report(name, res, NULL);
    if (a) BCryptDestroyKey(a);
    if (b) BCryptDestroyKey(b);
    return res == RES_FAIL;
}

static int demo_ecdh(void)
{
    BCRYPT_ALG_HANDLE alg = NULL;
    result_t res = RES_PASS;
    int fails = 0;

    CHECK(BCryptOpenAlgorithmProvider(&alg, BCRYPT_ECDH_P256_ALGORITHM, NULL, 0));
    fails += ecdh_exchange("ECDH P-256", alg, 256);
    BCryptCloseAlgorithmProvider(alg, 0);
    alg = NULL;

    /* X25519: generic ECDH provider + curve name property (Windows 10 and later) */
    CHECK(BCryptOpenAlgorithmProvider(&alg, BCRYPT_ECDH_ALGORITHM, NULL, 0));
    CHECK(BCryptSetProperty(alg, BCRYPT_ECC_CURVE_NAME, (PUCHAR)BCRYPT_ECC_CURVE_25519,
                            (ULONG)((wcslen(BCRYPT_ECC_CURVE_25519) + 1) * sizeof(WCHAR)), 0));
    fails += ecdh_exchange("X25519", alg, 255);
cleanup:
    if (res != RES_PASS) report("ECDH provider", res, NULL);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    return fails + (res == RES_FAIL);
}

int demo_ecc(void)
{
    section("ECC: ECDSA P-256 / ECDH P-256 / X25519");
    return demo_ecdsa() + demo_ecdh();
}
