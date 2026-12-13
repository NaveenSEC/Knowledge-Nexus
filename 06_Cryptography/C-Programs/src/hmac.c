/* hmac.c - HMAC-SHA256 (RFC 4231 test case 2) and why tags are compared in constant time. */
#include "common.h"

int demo_hmac(void)
{
    const char *key = "Jefe";
    const char *msg = "what do ya want for nothing?";
    unsigned char tag[32], exp[32], tag2[32];
    NTSTATUS st;

    section("HMAC: HMAC-SHA256");
    st = hash_buffer(BCRYPT_SHA256_ALGORITHM, (const unsigned char *)key, (ULONG)strlen(key),
                     (const unsigned char *)msg, (ULONG)strlen(msg), tag, sizeof tag);
    if (!NT_SUCCESS(st)) { report("HMAC-SHA256", nt_fail("hash_buffer", st), NULL); return 1; }
    from_hex("5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843", exp, sizeof exp);
    print_hex("HMAC tag", tag, sizeof tag);
    report("HMAC-SHA256 RFC 4231 #2", ct_equal(tag, exp, 32) ? RES_PASS : RES_FAIL, NULL);

    /* A different key must give a different tag */
    hash_buffer(BCRYPT_SHA256_ALGORITHM, (const unsigned char *)"Jeff", 4,
                (const unsigned char *)msg, (ULONG)strlen(msg), tag2, sizeof tag2);
    report("wrong key -> different tag", ct_equal(tag, tag2, 32) ? RES_FAIL : RES_PASS,
           "compare with ct_equal(), not memcmp()");
    return !ct_equal(tag, exp, 32);
}
