/*
 * Topic 19 - Secure coding in C
 * -----------------------------
 * Most real-world C vulnerabilities come from a few patterns. Each block shows the
 * UNSAFE version in a comment and runs only the SAFE version.
 *
 *   Pattern                     CWE        Safe habit
 *   ------------------------    -------    -------------------------------------------
 *   Buffer overflow (strcpy)    CWE-120    bounded copy (snprintf), check lengths
 *   Off-by-one                  CWE-193    < not <=, room for '\0'
 *   Integer overflow in size    CWE-190    check before multiplying (n > SIZE_MAX / sz)
 *   Signed overflow             CWE-190    it is undefined behaviour: check limits first
 *   Format string               CWE-134    printf("%s", user), never printf(user)
 *   Use after free / double free CWE-416   set pointer to NULL after free
 *   Timing leak in compare      CWE-208    constant-time compare for secrets
 *   Secrets left in memory      CWE-226    wipe with a volatile write (or SecureZeroMemory)
 *   Unchecked return values     CWE-252    check every malloc/fopen/read
 *
 * References: SEI CERT C Coding Standard, MISRA C:2012/2023, CWE Top 25.
 */
#include "topics.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

static int safe_copy(char *dst, size_t dst_size, const char *src)
{
    /* UNSAFE: strcpy(dst, src);  -> writes past dst if src is longer */
    size_t len = strlen(src);
    if (len >= dst_size) return 0;          /* refuse instead of truncating silently */
    memcpy(dst, src, len + 1);
    return 1;
}

static void *alloc_array(size_t count, size_t size)
{
    /* UNSAFE: malloc(count * size);  -> the product can wrap to a small number */
    if (size != 0 && count > SIZE_MAX / size) return NULL;
    return malloc(count * size);
}

static int add_checked(int a, int b, int *out)
{
    /* UNSAFE: int r = a + b;  -> signed overflow is undefined behaviour */
    if ((b > 0 && a > INT_MAX - b) || (b < 0 && a < INT_MIN - b)) return 0;
    *out = a + b;
    return 1;
}

static int ct_equal(const unsigned char *a, const unsigned char *b, size_t n)
{
    /* UNSAFE: memcmp(a, b, n) == 0  -> stops at the first difference: timing reveals how much matched */
    unsigned char diff = 0;
    size_t i;
    for (i = 0; i < n; i++) diff |= (unsigned char)(a[i] ^ b[i]);
    return diff == 0;
}

static void secure_zero(void *p, size_t n)
{
    /* UNSAFE: memset(key, 0, n) right before free -> the compiler may delete it as a "dead store" */
    volatile unsigned char *v = p;
    while (n--) *v++ = 0;
}

void topic_19_secure_coding(void)
{
    char small[8];
    const char *user_input = "%s%s%n";          /* attacker-controlled text */
    unsigned char key[16] = "0123456789ABCDE";
    unsigned char guess[16] = "0123456789ABCDX";
    int r = 0, ok;
    int *p;
    void *big;

    title("19 Secure coding");

    sub("bounded copy");
    ok = safe_copy(small, sizeof small, "this is far too long");
    printf("  long input rejected: %s\n", ok ? "no" : "yes");
    EXPECT(!ok);
    EXPECT(safe_copy(small, sizeof small, "short"));

    sub("size overflow check");
    big = alloc_array(SIZE_MAX / 2, 4);
    printf("  alloc_array(SIZE_MAX/2, 4) -> %s\n", big ? "allocated?!" : "refused (would overflow)");
    EXPECT(big == NULL);

    sub("signed overflow check");
    printf("  INT_MAX + 1 allowed: %d\n", add_checked(INT_MAX, 1, &r));
    EXPECT(!add_checked(INT_MAX, 1, &r) && add_checked(40, 2, &r) && r == 42);

    sub("format string");
    /* UNSAFE: printf(user_input);  -> %n writes memory, %s reads it */
    printf("  printed safely: %s\n", user_input);

    sub("use after free prevention");
    p = malloc(sizeof *p);
    free(p);
    p = NULL;                                   /* later use crashes cleanly instead of corrupting */
    EXPECT(p == NULL);

    sub("constant-time compare and wiping secrets");
    printf("  ct_equal(key, guess) = %d\n", ct_equal(key, guess, sizeof key));
    EXPECT(!ct_equal(key, guess, sizeof key));
    secure_zero(key, sizeof key);
    EXPECT(key[0] == 0 && key[15] == 0);

    sub("compiler and tool help");
    printf("  MSVC: /W4 /sdl /guard:cf /fsanitize=address, Code Analysis (/analyze)\n");
    printf("  GCC/Clang: -Wall -Wextra -fstack-protector-strong -D_FORTIFY_SOURCE=2 -fsanitize=address,undefined\n");
}
