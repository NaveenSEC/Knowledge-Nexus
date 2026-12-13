/*
 * Topic 23 - C99 (ISO/IEC 9899:1999)
 * ----------------------------------
 * The biggest update. Most "modern C" you see in embedded code is C99.
 *   //-comments                          mixed declarations and code, for (int i = 0; ...)
 *   long long, <stdint.h> (uint32_t),    <stdbool.h> (bool, true, false), <inttypes.h> (PRIu32)
 *   inline functions                     restrict pointers (no aliasing promise)
 *   designated initialisers {.x = 1}     compound literals (struct P){1, 2}
 *   flexible array members               variable-length arrays (VLAs) - optional since C11, not in MSVC
 *   snprintf, va_copy, __func__          hex float literals 0x1.8p1, <complex.h>, <tgmath.h>, <fenv.h>
 *   __STDC_VERSION__ == 199901L
 * Build alone:  gcc -std=c99 -pedantic -DSTANDALONE_TOPIC=topic_23_c99 -Iinclude standards/standalone_main.c src/23_c99.c
 */
#include "topics.h"
#include <stdint.h>
#include <inttypes.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>

typedef struct { int x, y; } Point;
typedef struct { size_t len; uint8_t data[]; } Frame;          /* flexible array member */

static inline uint32_t rotl32(uint32_t v, unsigned s) { return (v << s) | (v >> ((32u - s) & 31u)); }

/* restrict: promise that dst and src never overlap -> compiler may optimise more */
static void copy_words(uint32_t *restrict dst, const uint32_t *restrict src, size_t n)
{
    for (size_t i = 0; i < n; i++) dst[i] = src[i];          /* declaration inside for: C99 */
}

static int dot(Point a, Point b) { return a.x * b.x + a.y * b.y; }

void topic_23_c99(void)
{
    title("23 C99");

    sub("fixed-width integers, long long, bool, inttypes");
    uint32_t id = 0x7E0u;
    int64_t big = INT64_MAX;
    bool ok = true;
    long long ll = 1LL << 40;
    printf("  id = 0x%" PRIX32 ", INT64_MAX = %" PRId64 ", 2^40 = %lld\n", id, big, ll);
    EXPECT(ok && sizeof(uint32_t) == 4 && ll == 1099511627776LL);

    sub("inline and restrict");
    EXPECT(rotl32(0x80000001u, 1) == 0x00000003u);
    uint32_t a[3] = { 1, 2, 3 }, b[3];
    copy_words(b, a, 3);
    EXPECT(b[2] == 3);

    sub("designated initialisers and compound literals");
    int table[6] = { [1] = 10, [4] = 40 };
    Point p = { .y = 5, .x = 2 };
    EXPECT(table[4] == 40 && table[0] == 0 && p.x == 2);
    EXPECT(dot((Point){ 1, 2 }, (Point){ 3, 4 }) == 11);

    sub("flexible array member");
    Frame *f = malloc(sizeof *f + 4);
    if (f) {
        f->len = 4;
        memcpy(f->data, "\x01\x02\x03\x04", 4);
        EXPECT(f->data[3] == 4);
        free(f);
    }

    sub("snprintf and __func__");
    char buf[16];
    int n = snprintf(buf, sizeof buf, "%s", __func__);
    printf("  __func__ = %s (%d chars)\n", buf, n);
    EXPECT(n > 0);

    sub("hex float literal");
    double h = 0x1.8p1;              /* 1.5 * 2^1 = 3.0 */
    EXPECT(h == 3.0);

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 199901L && !defined(__STDC_NO_VLA__) && !defined(_MSC_VER)
    sub("variable-length array (optional; not supported by MSVC)");
    int n_items = 4;
    int vla[n_items];
    for (int i = 0; i < n_items; i++) vla[i] = i * i;
    EXPECT(vla[3] == 9);
#else
    printf("  (VLA demo skipped: this compiler does not support VLAs)\n");
#endif
}
