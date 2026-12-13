/*
 * Topic 02 - Data types, sizes, limits and conversions
 * ----------------------------------------------------
 * Concepts:
 *   - Basic types: char, short, int, long, long long, float, double, _Bool
 *   - Sizes are implementation-defined: only minimums are guaranteed
 *       (Windows x64 "LLP64": long = 4 bytes;  Linux x64 "LP64": long = 8 bytes)
 *   - <limits.h>, <float.h>, <stdint.h> fixed-width types (uint8_t ... int64_t)
 *   - Literals: 42, 052 (octal!), 0x2A, 42u, 42L, 42LL, 3.0f, 'A', "text"
 *   - Integer promotion and the usual arithmetic conversions
 *   - Signed vs unsigned comparison trap:  -1 < 1u  is FALSE
 *   - Floating-point is binary: 0.1 + 0.2 != 0.3
 */
#include "topics.h"
#include <limits.h>
#include <float.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>

void topic_02_data_types(void)
{
    unsigned char uc = 200;
    signed char sc = (signed char)100;
    int promoted;
    double d = 0.1 + 0.2;
    int i = -1;
    unsigned int one = 1u;
    uint8_t wrap = 255;

    title("02 Data types");

    sub("sizes on this platform (bytes)");
    printf("  char %zu, short %zu, int %zu, long %zu, long long %zu\n",
           sizeof(char), sizeof(short), sizeof(int), sizeof(long), sizeof(long long));
    printf("  float %zu, double %zu, long double %zu, pointer %zu, _Bool %zu\n",
           sizeof(float), sizeof(double), sizeof(long double), sizeof(void *), sizeof(bool));

    sub("limits");
    printf("  INT_MIN %d, INT_MAX %d, UINT_MAX %u\n", INT_MIN, INT_MAX, UINT_MAX);
    printf("  LLONG_MAX %lld\n", LLONG_MAX);
    printf("  FLT_EPSILON %g, DBL_EPSILON %g, DBL_MAX %g\n", FLT_EPSILON, DBL_EPSILON, DBL_MAX);

    sub("literals");
    printf("  42 = 052 (octal) = 0x2A (hex): %d %d %d\n", 42, 052, 0x2A);

    sub("integer promotion: small types become int before arithmetic");
    promoted = uc + sc;               /* both promoted to int: 300, no overflow */
    printf("  (unsigned char)200 + (signed char)100 = %d\n", promoted);
    EXPECT(promoted == 300);

    sub("unsigned wrap-around is defined (modulo 2^N)");
    wrap = (uint8_t)(wrap + 1);
    printf("  uint8_t 255 + 1 = %u\n", (unsigned)wrap);
    EXPECT(wrap == 0);

    sub("signed vs unsigned comparison trap");
    /* -1 is converted to unsigned (UINT_MAX) before comparing! */
    printf("  (-1 < 1u) is %s\n", (i < (int)one) ? "true (after cast)" : "false");
    EXPECT((unsigned)i > one);        /* this is what really happens without the cast */

    sub("floating point is approximate");
    printf("  0.1 + 0.2 = %.17f\n", d);
    EXPECT(d != 0.3);
    EXPECT(fabs(d - 0.3) < 1e-9);     /* compare with a tolerance instead */

    sub("explicit casts");
    printf("  (int)3.99 = %d (truncates), 7/2 = %d, 7/2.0 = %.1f\n", (int)3.99, 7 / 2, 7 / 2.0);
    EXPECT((int)3.99 == 3);
    EXPECT(sizeof(int32_t) == 4 && sizeof(uint64_t) == 8);
}
