/*
 * Topic 24 - C11 (ISO/IEC 9899:2011)
 * ----------------------------------
 *   _Static_assert              compile-time checks
 *   _Generic                    type-generic selection
 *   _Alignas / _Alignof         <stdalign.h>: alignas, alignof
 *   _Noreturn                   <stdnoreturn.h>
 *   anonymous structs/unions
 *   _Atomic + <stdatomic.h>     lock-free atomics          (optional: __STDC_NO_ATOMICS__)
 *   _Thread_local + <threads.h> portable threads           (optional: __STDC_NO_THREADS__)
 *   char16_t / char32_t, u"" U"" u8"" literals  (<uchar.h>)
 *   aligned_alloc, quick_exit, timespec_get
 *   VLAs became OPTIONAL; gets() REMOVED
 *   __STDC_VERSION__ == 201112L
 * Visual Studio: /std:c11 (VS 2019 16.8+). <threads.h> and <stdatomic.h> need VS 2022 17.8+ (VS 2026 / v145 has both).
 */
#include "topics.h"
#include <stdalign.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if !defined(__STDC_NO_ATOMICS__) && !defined(_MSC_VER)
#include <stdatomic.h>
#define HAVE_ATOMICS 1
#endif

_Static_assert(sizeof(int32_t) == 4, "int32_t must be 4 bytes");

#define KIND(x) _Generic((x), int: "int", double: "double", float: "float", char *: "char *", default: "other")

typedef struct {
    int tag;
    union { int i; float f; };       /* anonymous union */
} Var;

static _Noreturn void fatal_stop(void) { abort(); }   /* declared, not called: shows the keyword */

void topic_24_c11(void)
{
    alignas(32) unsigned char dma_buf[64];
    Var v;
    void *aligned;

    title("24 C11");
    (void)fatal_stop;

    sub("_Static_assert and _Generic");
    printf("  1 -> %s, 1.5 -> %s, 1.5f -> %s\n", KIND(1), KIND(1.5), KIND(1.5f));
    EXPECT(strcmp(KIND(2.0f), "float") == 0);

    sub("alignment");
    printf("  alignof(long double) = %zu, dma_buf %% 32 = %zu\n", (size_t)alignof(long double), (size_t)((uintptr_t)dma_buf % 32));
    EXPECT((uintptr_t)dma_buf % 32 == 0);

    sub("anonymous union");
    v.tag = 1; v.f = 0.5f;
    EXPECT(v.f == 0.5f);

    sub("aligned_alloc (not in the Windows C runtime: use _aligned_malloc there)");
#if defined(_WIN32)
    aligned = _aligned_malloc(64, 64);
    EXPECT(aligned && (uintptr_t)aligned % 64 == 0);
    _aligned_free(aligned);
#else
    aligned = aligned_alloc(64, 128);      /* size must be a multiple of alignment */
    EXPECT(aligned && (uintptr_t)aligned % 64 == 0);
    free(aligned);
#endif

    sub("atomics");
#ifdef HAVE_ATOMICS
    {
        atomic_int counter = 0;              /* ATOMIC_VAR_INIT is obsolescent since C17 */
        atomic_fetch_add(&counter, 5);
        EXPECT(atomic_load(&counter) == 5);
        printf("  atomic_int is lock-free: %d\n", atomic_is_lock_free(&counter));
    }
#else
    printf("  (<stdatomic.h> not available with this compiler/settings)\n");
#endif

    sub("Unicode literals");
    {
        const char *utf8 = u8"₹";           /* rupee sign: 3 bytes in UTF-8 */
        EXPECT(strlen(utf8) == 3);
    }
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
    printf("  __STDC_VERSION__ = %ldL\n", (long)__STDC_VERSION__);
#endif
}
