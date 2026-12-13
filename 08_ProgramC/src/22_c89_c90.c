/*
 * Topic 22 - C89 / C90 (ANSI C, ISO/IEC 9899:1990)
 * ------------------------------------------------
 * The first standard. Still the baseline many embedded toolchains and MISRA C:2004 assumed.
 * This file is written in STRICT C89 so it also compiles with:  gcc -std=c89 -pedantic
 *
 * What C89 gave us (vs "K&R C"):
 *   - Function prototypes:  int add(int a, int b);   (K&R had no parameter checking)
 *   - void, void *, const, volatile, enum, signed
 *   - The standard library headers: <stdio.h> <stdlib.h> <string.h> <limits.h> <float.h> ...
 *   - Rules on integer promotion and conversions
 *
 * C89 restrictions you will notice (all lifted in C99):
 *   - Only block comments (no //)
 *   - All declarations at the start of a block
 *   - No 'long long', no <stdint.h>, no bool, no inline, no designated initialisers
 *   - Implicit int: a missing return type used to mean int (removed in C99)
 */
#include "topics.h"
#include <string.h>
#include <limits.h>

/* A prototype: the compiler now checks argument count and types. */
static int add(int a, int b);

static int add(int a, int b)
{
    return a + b;
}

typedef enum { RED, GREEN, BLUE } Colour;

void topic_22_c89_c90(void)
{
    /* every declaration first: C89 rule */
    const char *greeting = "hello C89";
    volatile int sensor = 5;
    volatile void *generic;
    char buf[32];
    unsigned long big = ULONG_MAX;
    Colour c = GREEN;
    int i, total = 0;

    title("22 C89 / C90");

    sub("prototypes, const, volatile, void *");
    generic = &sensor;
    EXPECT(add(2, 3) == 5);
    EXPECT(*(volatile int *)generic == 5);   /* cast back before use */
    printf("  %s, ULONG_MAX = %lu\n", greeting, big);

    sub("enum and the standard library");
    strcpy(buf, "C");
    strcat(buf, "89");
    EXPECT(strcmp(buf, "C89") == 0);
    EXPECT(c == 1);

    sub("loop variable declared at the top of the block");
    for (i = 1; i <= 4; i++) total += i;
    EXPECT(total == 10);

#ifdef __STDC_VERSION__
    printf("  __STDC_VERSION__ = %ld (C89 itself does not define this macro)\n", (long)__STDC_VERSION__);
#else
    printf("  compiled as pure C89/C90: __STDC_VERSION__ is not defined\n");
#endif
}
