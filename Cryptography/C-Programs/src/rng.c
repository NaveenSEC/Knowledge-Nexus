/* rng.c - random numbers: BCryptGenRandom (the system CSPRNG). Never use rand() for keys. */
#include "common.h"

int demo_rng(void)
{
    unsigned char a[32], b[32];
    unsigned int ones = 0, i;
    result_t res = RES_PASS;

    section("RNG: BCryptGenRandom");
    CHECK(BCryptGenRandom(NULL, a, sizeof a, BCRYPT_USE_SYSTEM_PREFERRED_RNG));
    CHECK(BCryptGenRandom(NULL, b, sizeof b, BCRYPT_USE_SYSTEM_PREFERRED_RNG));
    print_hex("random #1", a, sizeof a);
    print_hex("random #2", b, sizeof b);
    report("two calls give different output", memcmp(a, b, sizeof a) ? RES_PASS : RES_FAIL, NULL);

    for (i = 0; i < sizeof a; i++) {
        unsigned char v = a[i];
        while (v) { ones += v & 1u; v >>= 1; }
    }
    /* 256 bits: expect ~128 ones; 80..176 is a very loose sanity check, not a real test. */
    report("bit balance sanity check", (ones > 80 && ones < 176) ? RES_PASS : RES_FAIL, NULL);
    return 0;

cleanup:
    report("BCryptGenRandom", res, NULL);
    return res == RES_FAIL;
}
