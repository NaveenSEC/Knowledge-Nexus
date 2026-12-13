/*
 * Topic 26 - C23 (ISO/IEC 9899:2024)
 * ----------------------------------
 *   bool, true, false, alignas, alignof, static_assert, thread_local are KEYWORDS (no headers needed)
 *   nullptr and nullptr_t                  typeof / typeof_unqual
 *   constexpr objects                      auto type inference for objects
 *   [[nodiscard]] [[maybe_unused]] [[deprecated]] [[fallthrough]] [[noreturn]] attributes
 *   binary literals 0b1010 and digit separators 1'000'000
 *   #embed (include a binary file as bytes), #elifdef / #elifndef, __has_include
 *   <stdbit.h> (stdc_count_ones ...), <stdckdint.h> (ckd_add: checked integer arithmetic)
 *   empty initialiser = {}, unnamed parameters in definitions
 *   K&R-style function definitions REMOVED; two's complement REQUIRED for signed integers
 *   __STDC_VERSION__ == 202311L
 * Compilers: GCC 13/14+ (-std=c23 or -std=c2x), Clang 18+ (-std=c23), MSVC partly (/std:clatest).
 * When this project is built as C17, the C23 parts below are skipped and the topic says so.
 */
#include "topics.h"

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L
#define IS_C23 1
#if __has_include(<stdckdint.h>)
#include <stdckdint.h>
#define HAVE_CKD 1
#endif
#endif

#ifdef IS_C23
[[nodiscard]] static int checked_double(int x, bool *overflow)
{
    int r = 0;
#ifdef HAVE_CKD
    *overflow = ckd_add(&r, x, x);         /* true if x + x overflowed */
#else
    *overflow = false;
    r = x + x;
#endif
    return r;
}
#endif

void topic_26_c23(void)
{
    title("26 C23");
#ifdef IS_C23
    sub("keywords without headers, nullptr, typeof, constexpr, auto");
    bool flag = true;                      /* no <stdbool.h> needed */
    int *p = nullptr;
#if defined(__clang__) && __clang_major__ < 19
    const int kSize = 4;                   /* Clang 18 lacks C23 constexpr: falls back to const */
#else
    constexpr int kSize = 4;
#endif
    auto count = 10;                       /* int */
    typeof(count) copy = count;
    static_assert(sizeof(int) >= 2);       /* keyword now, and the message is optional */
    EXPECT(flag && p == nullptr && copy == 10 && kSize == 4);

    sub("binary literals (digit separators: see note)");
    /* C23 also allows digit separators: 0b1010'0101 and 1'000'000. They are not written out
     * here because older compilers reject the ' character even inside #if-skipped code. */
#if defined(__clang__) && __clang_major__ < 19
    unsigned mask = 0xA5u;                 /* Clang 18 still treats 0b... as an extension */
#else
    unsigned mask = 0b10100101;
#endif
    long million = 1000000;
    printf("  0b10100101 = 0x%X, million = %ld\n", mask, million);
    EXPECT(mask == 0xA5u && million == 1000000L);

    sub("empty initialiser and checked arithmetic");
    int zeros[4] = {};
    bool ovf = false;
    int r = checked_double(1 << 30, &ovf);
    printf("  (1<<30)*2 overflowed: %s\n", ovf ? "yes" : "no");
    (void)r;
    EXPECT(zeros[3] == 0);
#ifdef HAVE_CKD
    EXPECT(ovf);
#endif
#else
    printf("  This build is not C23 (__STDC_VERSION__ < 202311L), so the demos are skipped.\n");
    printf("  To see them: gcc -std=c23 (GCC 14+), clang -std=c23 (Clang 18+), or the\n");
    printf("  'standards' build described in ProgramC/standards/README.md.\n");
    EXPECT(1);
#endif
}
