/*
 * Topic 21 - Modern C (C11 / C17, with C23 notes)
 * -----------------------------------------------
 * C11/C17 features (Visual Studio 2019 16.8+ with /std:c11 or /std:c17):
 *   _Static_assert     compile-time checks
 *   _Generic           choose an expression by type (type-generic macros)
 *   _Alignof/_Alignas  query/force alignment
 *   _Noreturn          function never returns
 *   anonymous structs/unions, compound literals, designated initialisers (C99)
 *   <stdbool.h>, <stdint.h>, // comments, mixed declarations and code (C99)
 * Not in MSVC: variable-length arrays (VLAs, optional since C11).
 * C23 (newer GCC/Clang): bool/true/false keywords, nullptr, typeof, constexpr, [[attributes]], #embed
 */
#include "topics.h"
#include <stdalign.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(sizeof(uint32_t) == 4, "uint32_t must be 4 bytes");
_Static_assert(sizeof(void *) >= 4, "need 32-bit pointers or wider");

#define TYPE_NAME(x) _Generic((x), \
    int: "int", unsigned int: "unsigned int", long: "long", long long: "long long", \
    float: "float", double: "double", char *: "char *", const char *: "const char *", \
    default: "other")

#define ABS(x) _Generic((x), int: abs, long: labs, long long: llabs, default: abs)(x)

typedef struct {
    int kind;
    union {                       /* anonymous union: members accessed directly */
        int   i;
        float f;
    };
} Value;

typedef struct { int x, y; } Point;

static int dot(Point a, Point b) { return a.x * b.x + a.y * b.y; }

void topic_21_modern_c(void)
{
    alignas(16) unsigned char buffer[32];
    Value v;
    char *msg = "hi";
    bool done = true;
    int d;

    title("21 Modern C");

    sub("_Generic: pick by type");
    printf("  1 -> %s, 1u -> %s, 1.0f -> %s, 1.0 -> %s, \"hi\" -> %s\n",
           TYPE_NAME(1), TYPE_NAME(1u), TYPE_NAME(1.0f), TYPE_NAME(1.0), TYPE_NAME(msg));
    EXPECT(strcmp(TYPE_NAME(1.0f), "float") == 0);
    EXPECT(ABS(-5) == 5 && ABS(-5LL) == 5LL);

    sub("alignment");
    printf("  alignof(double)=%zu, buffer address %% 16 = %zu\n",
           (size_t)alignof(double), (size_t)((uintptr_t)buffer % 16));
    EXPECT((uintptr_t)buffer % 16 == 0);

    sub("anonymous union");
    v.kind = 1;
    v.f = 2.5f;
    EXPECT(v.f == 2.5f);

    sub("compound literals and designated initialisers");
    d = dot((Point){ .x = 2, .y = 3 }, (Point){ 4, 5 });
    printf("  dot((2,3),(4,5)) = %d\n", d);
    EXPECT(d == 23);

    sub("bool");
    EXPECT(done == true && sizeof(bool) == 1);

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201710L
    printf("  compiled as C17 or newer\n");
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
    printf("  compiled as C11\n");
#endif
}
