/* hash.c - SHA-2 family with known-answer tests (FIPS 180-4, message "abc"). */
#include "common.h"

static int check_hash(LPCWSTR alg, const char *name, ULONG outlen, const char *expected_hex)
{
    unsigned char out[64], exp[64];
    NTSTATUS st = hash_buffer(alg, NULL, 0, (const unsigned char *)"abc", 3, out, outlen);
    if (!NT_SUCCESS(st)) { report(name, nt_fail("hash_buffer", st), NULL); return 1; }
    from_hex(expected_hex, exp, sizeof exp);
    print_hex(name, out, outlen);
    report(name, ct_equal(out, exp, outlen) ? RES_PASS : RES_FAIL, "known answer for \"abc\"");
    return !ct_equal(out, exp, outlen);
}

int demo_hash(void)
{
    int fails = 0;
    unsigned char h1[32], h2[32];
    unsigned int diff = 0, i;
    section("Hash: SHA-256 / SHA-384 / SHA-512");
    fails += check_hash(BCRYPT_SHA256_ALGORITHM, "SHA-256", 32,
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    fails += check_hash(BCRYPT_SHA384_ALGORITHM, "SHA-384", 48,
        "cb00753f45a35e8bb5a03d699ac65007272c32ab0eded1631a8b605a43ff5bed"
        "8086072ba1e7cc2358baeca134c825a7");
    fails += check_hash(BCRYPT_SHA512_ALGORITHM, "SHA-512", 64,
        "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a"
        "2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f");

    /* Avalanche: one character changed -> about half the output bits flip */
    hash_buffer(BCRYPT_SHA256_ALGORITHM, NULL, 0, (const unsigned char *)"speed=100", 9, h1, 32);
    hash_buffer(BCRYPT_SHA256_ALGORITHM, NULL, 0, (const unsigned char *)"speed=101", 9, h2, 32);
    for (i = 0; i < 32; i++) {
        unsigned char v = (unsigned char)(h1[i] ^ h2[i]);
        while (v) { diff += v & 1u; v >>= 1; }
    }
    printf("    avalanche: %u of 256 bits differ between \"speed=100\" and \"speed=101\"\n", diff);
    report("avalanche effect", (diff > 90 && diff < 166) ? RES_PASS : RES_FAIL, NULL);
    return fails;
}
